/**
 * Construction preview of the statues (native RotatingBuildingGhostDraw of game/rendering/RotatingBuildingGhost.c). The
 * build rotation, which the R key steps through sixteen values, picks the statue's variant and facing; a free site draws
 * that picture in the valid colour, otherwise every tile shows its mask: red on floodplain, near the map edge, with
 * the treasury at its credit limit, or on a taken tile, green on a free one.
 */
import { gridIndex, mapTileOfGrid } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS, sphinxGhostTile } from "./sphinxGhost.js";
import { BuildingType } from "../sim/buildMenu.js";
import { TERRAIN_NOT_CLEAR_BITS } from "../sim/construction.js";
import { inactiveFloodTiles } from "../sim/farmTypes.js";
import { ensureTileChain } from "../sim/tileChain.js";

/** Tile pixel halves. */
const TILE_HALF_WIDTH = 30;
const TILE_HALF_HEIGHT = 15;
/** Tint of the valid ghost (RGB565). */
const VALID_TINT = 8163;
/** Highest build rotation; the next step goes back to 0. */
const LAST_ROTATION = 15;
/** Rotations per facing step. */
const QUARTERS = 4;
/** Pictures per statue variant (one per facing). */
const FACINGS = 4;
/** The first variant drawn from the variant group, whose first picture is two variants in. */
const VARIANT_GROUP_SHIFT = 8;
/** Tiles kept clear of the map edge. */
const EDGE_MARGIN = 3;
/** Treasury below which the site is red. */
const CREDIT_LIMIT_TREASURY = -4999;
/** Floodplain terrain bit. */
const TERRAIN_FLOODPLAIN = 65536;
/** Statue size and picture groups by type: the facings group and the variant group (native imageGroup and the variant groups). */
const STATUES = new Map([
  [BuildingType.SmallStatue, { size: 1, group: 330, variants: 747 }],
  [BuildingType.MediumStatue, { size: 2, group: 277, variants: 746 }],
  [BuildingType.LargeStatue, { size: 3, group: 276, variants: 745 }],
]);

/**
 * Whether a building type is a statue.
 * @param {number} type building type
 * @returns {boolean} true for the three statues
 */
export function isStatueType(type) {
  return STATUES.has(type);
}

/**
 * The R key on a statue ghost (native RotatingBuildingGhostDraw): one step on, back to 0 after 15.
 * @param {number} rotation current build rotation
 * @returns {number} the next rotation
 */
export function statueRotation(rotation) {
  const next = rotation + 1;
  return next > LAST_ROTATION ? 0 : next;
}

/**
 * Picture of the statue ghost for a build rotation: the variant block, then the facing frame.
 * @param {(group: number) => number | null} first first runtime image of a group
 * @param {number} type statue building type
 * @param {number} rotation build rotation 0 to 15
 * @returns {number | null} runtime image id
 */
export function statueGhostImage(first, type, rotation) {
  const statue = STATUES.get(type);
  const variant = rotation % QUARTERS;
  let frame = Math.trunc((rotation + QUARTERS) / QUARTERS);
  if (frame > 3) frame = 0;
  const base = first(variant < 2 ? statue.group : statue.variants);
  if (base === null) return null;
  const image = variant < 2 ? base + variant * FACINGS : base - VARIANT_GROUP_SHIFT + variant * FACINGS;
  return image + frame;
}

/**
 * Draws the statue ghost at the cursor tile.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function, viewTurn: number, tint: number}} renderer city renderer
 * @param {Object} state city state with grids, city, walkers, gridStart, mapWidth and mapHeight
 * @param {{x: number, y: number}} anchor cursor tile (grid coordinates)
 * @param {number} type statue building type
 * @returns {void}
 */
export function drawStatueGhost(ctx, renderer, state, anchor, type) {
  const statue = STATUES.get(type);
  const grids = state.grids;
  const map = mapTileOfGrid(anchor.x, anchor.y, state.gridStart ?? 0);
  const width = state.mapWidth ?? 0;
  const height = state.mapHeight ?? 0;
  let red = false;
  let blocked = false;
  if (map.x < EDGE_MARGIN || width - EDGE_MARGIN <= map.x - 1 + statue.size
    || map.y < EDGE_MARGIN || height - EDGE_MARGIN <= map.y - 1 + statue.size) {
    red = true;
    blocked = true;
  }
  const inactive = inactiveFloodTiles(state);
  const walkerHeads = ensureTileChain(state)?.gridHeads ?? null;
  const count = statue.size * statue.size;
  const tiles = [];
  for (let i = 0; i < count; i++) {
    const offset = sphinxGhostTile(renderer.viewTurn, i);
    const index = gridIndex(anchor.x + offset.dx, anchor.y + offset.dy);
    const terrain = grids.terrain[index] ?? 0;
    if ((terrain & TERRAIN_FLOODPLAIN) !== 0 || inactive.has(index)) {
      red = true;
      blocked = true;
    }
    const occupied = ((terrain & ~TERRAIN_NOT_CLEAR_BITS) >>> 0) !== 0 || (walkerHeads?.[index] ?? 0) !== 0;
    if (occupied) blocked = true;
    tiles.push(occupied);
  }
  const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
  if ((state.city?.treasury ?? 0) < CREDIT_LIMIT_TREASURY) red = true;
  else if (!blocked) {
    const image = statueGhostImage((group) => renderer.groupRuntimeId(group), type, state.buildRotation ?? 0);
    if (image === null) return;
    renderer.tint = VALID_TINT;
    renderer.drawFootprintImage(image, sx - TILE_HALF_WIDTH, sy - TILE_HALF_HEIGHT);
    renderer.tint = 0;
    return;
  }
  for (let i = 0; i < count; i++) {
    drawMaskDiamond(ctx, sx + PIXEL_OFFSETS[i][0], sy + PIXEL_OFFSETS[i][1], !(red || tiles[i]));
  }
}
