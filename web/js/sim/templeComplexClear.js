/**
 * Clearing of a removed temple complex (native MonumentAreaClear of game/building/Lifecycle.c, called when the link of a
 * complex is released): the tiles of the 13 by 7 complex area that the complex still owns are cleared to land or water,
 * then the road, empty ground, meadow, floodplain, water, marsh and rubble images of the area are refreshed.
 */
import { MAP_SIDE, gridTileOfMap } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { clearedSurfaceOf, TERRAIN_KEPT_ON_CLEAR } from "./buildingTiles.js";
import { followLink } from "./fire.js";
import { templeDecorationUsed } from "./templeComplexImages.js";
import { refreshRoadRegion } from "./construction.js";
import { refreshEmptyGround, refreshMarshImages, refreshMeadowImages, refreshWaterShoreImages } from "./surfaceImages.js";
import { refreshFloodplainImages } from "./floodplainImages.js";
import { refreshRubbleImages } from "./surfaceLoadPasses.js";
import { updateDeepWater } from "./deepWater.js";
import { floodListsOf } from "./floodBuild.js";
import { sweepOfState } from "./mapSweep.js";

/** Area corner by complex facing quarter (native lifecycleCornerOffsets). */
const CORNER_OFFSETS = Object.freeze([[0, -2], [4, 2], [2, 4], [-2, 0]]);
/** Rows and columns of the complex area. */
const AREA_ROWS = 7;
const AREA_COLUMNS = 13;
/** Complex facings (native OrientationTop, Right, Bottom). */
const ORIENTATION_TOP = 0;
const ORIENTATION_RIGHT = 2;
const ORIENTATION_BOTTOM = 4;
/** Terrain flags the clear reads (native TerrainFlagBuilding, Water, Floodplain). */
const TERRAIN_BUILDING = 8;
const TERRAIN_WATER = 4;
const TERRAIN_FLOODPLAIN = 65536;
/** Footprint bits a cleared tile keeps, edge bits it keeps, and the draw flag it takes. */
const FOOTPRINT_KEPT_BITS = 224;
const EDGE_KEPT_BITS = 192;
const DRAW_TILE_FLAG = 64;
/** Margin of the deep water update around the water refresh (native MapRefreshWater with its flag set). */
const DEEP_WATER_MARGIN = 5;

/**
 * Clears the area of a removed temple complex (native MonumentAreaClear). The area corner follows the facing of the root
 * record; the walk over the 7 rows of 13 cells uses the same turn as the decoration. A used cell is cleared when the
 * complex owns its tile (directly or through its part links); its rubble type is noted unless the complex is a burning
 * ruin. The refresh rectangle runs from the corner to the far corner of the facing; for the right and bottom facings it
 * is reversed, and the native region loops run empty.
 * @param {Object} state city state with grids, buildings, gridStart, mapWidth, mapHeight and the flood lists
 * @param {number} buildingId root record id of the complex
 * @returns {void}
 */
export function templeComplexAreaClear(state, buildingId) {
  const grids = state.grids;
  const buildings = state.buildings;
  const b = buildings[buildingId];
  if (!grids || !b) return;
  const context = state.evolveContext?.imageContext ?? state.spriteSlotContext ?? null;
  const ground = clearedSurfaceOf(state, context);
  const gridStart = state.gridStart ?? 0;
  const orientation = b.orientation ?? 0;
  const corner = CORNER_OFFSETS[orientation >> 1] ?? CORNER_OFFSETS[0];
  const x0 = b.x + corner[0];
  const y0 = b.y + corner[1];
  let x1 = 0;
  let y1 = 0;
  for (let row = 0; row < AREA_ROWS; row++) {
    for (let column = 0; column < AREA_COLUMNS; column++) {
      let tx;
      let ty;
      if (orientation === ORIENTATION_TOP) {
        x1 = x0 + AREA_COLUMNS; y1 = y0 + AREA_ROWS; tx = x0 + column; ty = y0 + row;
      } else if (orientation === ORIENTATION_RIGHT) {
        x1 = x0 - AREA_ROWS; y1 = y0 - AREA_COLUMNS; tx = x0 - row; ty = y0 - column;
      } else if (orientation === ORIENTATION_BOTTOM) {
        x1 = x0 - AREA_COLUMNS; y1 = y0 - AREA_ROWS; tx = x0 - column; ty = y0 - row;
      } else {
        x1 = x0 + AREA_ROWS; y1 = y0 + AREA_COLUMNS; tx = x0 + row; ty = y0 + column;
      }
      const tile = gridStart + ty * MAP_SIDE + tx;
      if (!templeDecorationUsed(row * AREA_COLUMNS + column)) continue;
      // The parts freed after their root ask for the area of the zeroed root record, whose corner lies above the first
      // tile of a large map. The native code reads the memory before the grid there; no tile of the complex is met.
      if (tile < 0 || tile >= grids.buildingIds.length) continue;
      if (buildingId !== 0) {
        const owner = grids.buildingIds[tile];
        if (owner !== buildingId && followLink(buildings, owner) !== buildingId) continue;
        if (b.buildingType !== BuildingType.BurningRuin) (state.rubbleTypes ??= new Map()).set(tile, b.buildingType);
      }
      const terrain = grids.terrain[tile];
      grids.footprints[tile] &= FOOTPRINT_KEPT_BITS;
      grids.buildingIds[tile] = 0;
      if (grids.heat) grids.heat[tile] = 0;
      grids.edges[tile] = ((grids.edges[tile] & EDGE_KEPT_BITS) | DRAW_TILE_FLAG) & 255;
      if (grids.tileDirection) grids.tileDirection[tile] = 0;
      grids.terrain[tile] = (terrain & ~TERRAIN_BUILDING) >>> 0;
      if (grids.canalWater) grids.canalWater[tile] = 0;
      if ((terrain & TERRAIN_WATER) === 0 || (terrain & TERRAIN_FLOODPLAIN) !== 0) {
        grids.images[tile] = ground.land(tile);
        grids.terrain[tile] = (terrain & (TERRAIN_KEPT_ON_CLEAR | TERRAIN_WATER)) >>> 0;
      } else {
        grids.terrain[tile] = (terrain & TERRAIN_WATER) >>> 0;
        ground.water(tx, ty);
      }
    }
  }
  refreshArea(state, context, x0, y0, x1, y1);
}

/**
 * Refreshes the images of the complex area (the region calls that end native MonumentAreaClear): the road region, the
 * empty ground one tile wider, the meadow, the floodplain, the deep water five tiles wider and the water, the marsh and
 * the rubble. Every native region loop runs from the first to the last corner, so a reversed rectangle changes nothing.
 * @param {Object} state city state
 * @param {object | null} context game context
 * @param {number} x0 first map column
 * @param {number} y0 first map row
 * @param {number} x1 last map column
 * @param {number} y1 last map row
 * @returns {void}
 */
function refreshArea(state, context, x0, y0, x1, y1) {
  if (x0 > x1 || y0 > y1) return;
  const grids = state.grids;
  const gridStart = state.gridStart ?? 0;
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const rectOf = (left, top, right, bottom) => {
    const a = gridTileOfMap(Math.max(0, left), Math.max(0, top), gridStart);
    const z = gridTileOfMap(Math.min(width - 1, right), Math.min(height - 1, bottom), gridStart);
    return { left: a.x, top: a.y, right: z.x, bottom: z.y };
  };
  const rect = rectOf(x0, y0, x1, y1);
  const orientation = grids.orientation ?? 0;
  const lists = floodListsOf(state);
  const sweep = sweepOfState(state);
  refreshRoadRegion(grids, context, rect.left, rect.top, rect.right, rect.bottom, state);
  refreshEmptyGround(grids, context, orientation, lists, state, rectOf(x0 - 1, y0 - 1, x1 + 1, y1 + 1));
  refreshMeadowImages(grids, context, rect);
  refreshFloodplainImages(grids, context, lists, sweep, rect);
  updateDeepWater(grids.terrain, { origin: gridStart, width, height },
    x0 - DEEP_WATER_MARGIN, y0 - DEEP_WATER_MARGIN, x1 + DEEP_WATER_MARGIN, y1 + DEEP_WATER_MARGIN);
  refreshWaterShoreImages(grids, context, orientation, lists, rect, sweep);
  refreshMarshImages(grids, context, orientation, rect, sweep);
  refreshRubbleImages(grids, context, rect);
}
