/**
 * Construction previews of the waterside buildings: the water lift and the wharves (native WaterLiftGhostDraw of
 * game/rendering/WaterLiftGhost.c) and the shipwright, the docks and the warship wharf (native WaterBuildingGhost3Draw
 * of game/rendering/WaterBuildingGhost3.c). The water search of the footprint picks the shore the picture faces; a
 * search that fits at no cost draws the picture in the valid colour, otherwise every tile shows a red mask, as it
 * does when the treasury is at its credit limit.
 *
 * The web places a footprint by its top-left map tile in every view, so the search runs at that tile and the picture is
 * drawn at the cursor tile the native search would have turned to it (the corner the view faces).
 *
 * The water lift picture comes from the lift picture state that the last lift map update left (native
 * WaterLiftImageState, kept in grids.waterLiftImageState by updateWaterLiftImage): its first picture per facing and its
 * water access flag. The flood variant is read again under the cursor; before any lift update the state is empty and,
 * as in the original, no lift picture is drawn.
 */
import { gridIndex, mapTileOfGrid } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS } from "./sphinxGhost.js";
import { BuildingType, BuildMenuRow } from "../sim/buildMenu.js";
import { WATER_ORIENTATION_REFUSED, floodLookup, waterOrientationSize2, waterOrientationSize3 } from "../sim/waterLifts.js";

/** Tile pixel halves. */
const TILE_HALF_WIDTH = 30;
const TILE_HALF_HEIGHT = 15;
/** Tint of the valid ghost (RGB565). */
const VALID_TINT = 8163;
/** Treasury below which the site is red. */
const CREDIT_LIMIT_TREASURY = -4999;
/** Floodplain terrain bit (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Picture offsets of the lift's flood variants (native MapWaterLiftImage: 4, or 8 with water access). */
const LIFT_VARIANT_WATER = 4;
const LIFT_VARIANT_HIGH_ACCESS = 8;
/** Map side of the 2x2 square whose flood picks the lift variant (native RegionHasBlockingTile 2, 2). */
const LIFT_FLOOD_SIDE = 2;

/**
 * Ghost kind and picture group by tool: the 2x2 water search (the lift with flood water allowed) with the tool's
 * picture group (native BuildingTypeProperties imageGroup), and the 3x3 kinds with the group their ghost is drawn from
 * (native CityBuildingGhost previewWaterside groups).
 */
const WATER_GHOSTS = new Map([
  [BuildMenuRow.WaterLiftTool, { size: 2, group: 547, lift: true }],
  [BuildingType.WaterLift, { size: 2, group: 547, lift: true }],
  [BuildingType.FishingWharf, { size: 2, group: 515, lift: false }],
  [BuildingType.TransportWharf, { size: 2, group: 514, lift: false }],
  [BuildingType.FerryLanding, { size: 2, group: 520, lift: false }],
  [BuildingType.Shipwright, { size: 3, group: 523, lift: false }],
  [BuildingType.WarshipWharf, { size: 3, group: 525, lift: false }],
  [BuildingType.Dock, { size: 3, group: 546, lift: false }],
  [BuildingType.DockUp, { size: 3, group: 524, lift: false }],
]);

/**
 * Whether a building tool draws a waterside ghost.
 * @param {number} type building type or build menu tool
 * @returns {boolean} true for the water lift, the wharves, the ferry landing (drawn by ferryGhost.js once its route is
 *   found), the shipwright and the docks
 */
export function isWaterGhostType(type) {
  return WATER_GHOSTS.has(type);
}

/**
 * Cursor tile of a footprint whose top-left tile is (x, y): the corner that the view faces (the inverse of the native
 * search's turn of the cursor by the footprint side minus one).
 * @param {number} x grid column of the top-left tile
 * @param {number} y grid row of the top-left tile
 * @param {number} size footprint side
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {{x: number, y: number}} the cursor tile
 */
export function waterGhostCursor(x, y, size, viewTurn) {
  const step = size - 1;
  switch (viewTurn) {
    case 1: return { x: x + step, y };
    case 2: return { x: x + step, y: y + step };
    case 3: return { x, y: y + step };
    default: return { x, y };
  }
}

/**
 * Whether the lift's 2x2 square from the cursor tile holds floodplain or flood water (native LiftRegionBlocked:
 * RegionHasBlockingTile with the floodplain mask, which also counts a flood tile that is not floodplain).
 * @param {Uint32Array} terrain terrain flags of the grid
 * @param {(index: number) => ({isFloodplain: boolean} | null)} floodAt flood tile at a grid index, or null
 * @param {{x: number, y: number}} cursor cursor tile
 * @returns {boolean} true when a tile of the square is flooded
 */
function liftSquareFlooded(terrain, floodAt, cursor) {
  for (let row = 0; row < LIFT_FLOOD_SIDE; row++) {
    for (let column = 0; column < LIFT_FLOOD_SIDE; column++) {
      const tile = gridIndex(cursor.x + column, cursor.y + row);
      const flood = floodAt(tile);
      if (flood && !flood.isFloodplain) return true;
      if (((terrain[tile] ?? 0) & TERRAIN_FLOODPLAIN) !== 0) return true;
    }
  }
  return false;
}

/**
 * Picture of a valid waterside ghost: the tool's group turned by the search's facing; the lift takes the lift picture
 * state's first picture of that facing and its flood variant (native MapWaterLiftImage with the primary set).
 * @param {(group: number) => number | null} first first runtime image of a group
 * @param {number} type building type or build menu tool
 * @param {number} facing orientation of the search in the view, 0 to 3
 * @param {{primary: number[], variantHigh: number} | null} liftState lift picture state, or null before any lift update
 * @param {boolean} flooded whether the lift's square is flooded
 * @returns {number | null} runtime image id, or null when nothing is drawn
 */
export function waterGhostImage(first, type, facing, liftState, flooded) {
  const ghost = WATER_GHOSTS.get(type);
  if (ghost.lift) {
    if (!liftState) return null;
    const variant = flooded ? (liftState.variantHigh ? LIFT_VARIANT_HIGH_ACCESS : LIFT_VARIANT_WATER) : 0;
    return liftState.primary[facing] + variant;
  }
  const base = first(ghost.group);
  return base === null ? null : base + facing;
}

/**
 * Draws the waterside ghost of a footprint.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function, viewTurn: number, tint: number}} renderer city renderer
 * @param {Object} state city state with grids, city, flood, gridStart, mapWidth and mapHeight
 * @param {{x: number, y: number}} anchor top-left tile of the footprint (grid coordinates)
 * @param {number} type building type or build menu tool
 * @returns {void}
 */
export function drawWaterGhost(ctx, renderer, state, anchor, type) {
  const ghost = WATER_GHOSTS.get(type);
  const grids = state.grids;
  const at = mapTileOfGrid(anchor.x, anchor.y, state.gridStart ?? 0);
  const bounds = { x: at.x, y: at.y, width: state.mapWidth ?? 0, height: state.mapHeight ?? 0 };
  const floodAt = floodLookup(state);
  const view = renderer.viewTurn * 2;
  const base = gridIndex(anchor.x, anchor.y);
  const found = ghost.size === 3
    ? waterOrientationSize3(grids.terrain, base, bounds, floodAt, view)
    : waterOrientationSize2(grids.terrain, base, bounds, floodAt, view, ghost.lift);
  const cursor = waterGhostCursor(anchor.x, anchor.y, ghost.size, renderer.viewTurn);
  const { sx, sy } = renderer.tileCentre(cursor.x, cursor.y);
  const result = (state.city?.treasury ?? 0) < CREDIT_LIMIT_TREASURY ? WATER_ORIENTATION_REFUSED : found.cost;
  if (result === 0) {
    const flooded = ghost.lift && liftSquareFlooded(grids.terrain, floodAt, cursor);
    const image = waterGhostImage((group) => renderer.groupRuntimeId(group), type, found.adjusted,
      grids.waterLiftImageState ?? null, flooded);
    if (image === null) return;
    renderer.tint = VALID_TINT;
    renderer.drawFootprintImage(image, sx - TILE_HALF_WIDTH, sy - TILE_HALF_HEIGHT);
    renderer.tint = 0;
    return;
  }
  for (let i = 0; i < ghost.size * ghost.size; i++) {
    drawMaskDiamond(ctx, sx + PIXEL_OFFSETS[i][0], sy + PIXEL_OFFSETS[i][1], false);
  }
}
