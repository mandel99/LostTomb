/**
 * Region refreshes of the wall and channel images after construction, demolition and collapse: the native
 * MapRefreshWallRegion (game/map/ConstructionRegionImages.c) and MapRefreshChannelRegion (game/map/ChannelImages.c).
 * Regions are given in map tiles (the building record coordinates); the grid index is state.mapOrigin plus the row stride.
 *
 * Not ported: the channel pass writes the canal water byte from the match record value of the selection (the canalWater
 * store of the C pass) and takes a refresh flag that forces the dry variant; refreshCanalImage keeps the byte it reads and
 * no caller of the web passes the flag.
 */
import { createWallWork, refreshWallDitchTile, IRRIGATION_DITCH_GROUP } from "./irrigationDitchImages.js";
import { groupRuntimeId } from "./buildingImages.js";
import { refreshSurroundingEmpty } from "./surfaceImages.js";
import { refreshCanalImage } from "./canalRouting.js";
import { floodListsOf } from "./floodBuild.js";

/** Row stride of the grids, and the canal water byte limit of the channel pass (native canalWater <= 15). */
const GRID_STRIDE = 228;
const CANAL_WATER_LIMIT = 15;
/** Terrain bits read by the passes (native TerrainFlag values). */
const TERRAIN_WATER = 4;
const TERRAIN_BUILDING = 8;
const TERRAIN_CANAL = 256;

/**
 * Image context kept by the UI (state.evolveContext.imageContext), or null before the images are loaded.
 * @param {Object} state city state
 * @returns {object | null} game image context
 */
function imageContextOf(state) {
  return state.evolveContext?.imageContext ?? null;
}

/**
 * Re-images the wall tiles of a square region (native MapRefreshWallRegion): the square of the given size starts one tile
 * up and left of the position and is clipped to the map; every wall tile without a building takes its ditch image and
 * the ground around it is redrawn.
 * @param {Object} state city state with grids, mapOrigin, mapWidth and mapHeight
 * @param {number} x map column of the position
 * @param {number} y map row of the position
 * @param {number} size side of the square in tiles
 * @param {Object} [grids] city grids; default state.grids
 * @returns {void}
 */
export function refreshWallRegion(state, x, y, size, grids = state.grids) {
  if (!grids?.terrain) return;
  const width = state.mapWidth ?? GRID_STRIDE;
  const height = state.mapHeight ?? GRID_STRIDE;
  let left = x - 1;
  let top = y - 1;
  let columns = size;
  let rows = size;
  if (left < 0) {
    columns = left + size;
    left = 0;
  } else if (left + size > width) {
    columns = width - left;
  }
  if (top < 0) {
    rows = top + size;
    top = 0;
  } else if (top + size > height) {
    rows = height - top;
  }
  const context = imageContextOf(state);
  const work = createWallWork(grids, groupRuntimeId(context, IRRIGATION_DITCH_GROUP));
  const origin = state.mapOrigin ?? 0;
  const lists = floodListsOf(state);
  for (let row = top; row < top + rows; row += 1) {
    for (let column = left; column < left + columns; column += 1) {
      const index = origin + row * GRID_STRIDE + column;
      if (!refreshWallDitchTile(grids, index, work)) continue;
      refreshSurroundingEmpty(grids, index % GRID_STRIDE, Math.floor(index / GRID_STRIDE), 1, context, grids.orientation ?? 0, lists);
    }
  }
}

/**
 * Re-images the canal tiles of a rectangle (native MapRefreshChannelRegion): the corners are put in order, the rectangle
 * grows by one tile and is clipped to the map; a canal tile without water or a building and with a canal water byte of at
 * most fifteen takes the image of its neighbours.
 * @param {Object} state city state with grids, mapOrigin, mapWidth and mapHeight
 * @param {number} leftIn map column of one corner
 * @param {number} topIn map row of one corner
 * @param {number} rightIn map column of the other corner
 * @param {number} bottomIn map row of the other corner
 * @param {Object} [grids] city grids; default state.grids
 * @returns {void}
 */
export function refreshChannelRegion(state, leftIn, topIn, rightIn, bottomIn, grids = state.grids) {
  if (!grids?.terrain) return;
  const width = state.mapWidth ?? GRID_STRIDE;
  const height = state.mapHeight ?? GRID_STRIDE;
  let left = Math.min(leftIn, rightIn) - 1;
  let right = Math.max(leftIn, rightIn) + 1;
  let top = Math.min(topIn, bottomIn) - 1;
  let bottom = Math.max(topIn, bottomIn) + 1;
  if (left < 0) left = 0;
  if (right >= width) right = width - 1;
  if (top < 0) top = 0;
  if (bottom >= height) bottom = height - 1;
  const context = imageContextOf(state);
  const origin = state.mapOrigin ?? 0;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      const index = origin + row * GRID_STRIDE + column;
      const flags = grids.terrain[index];
      if ((flags & TERRAIN_CANAL) === 0 || (flags & (TERRAIN_WATER | TERRAIN_BUILDING)) !== 0) continue;
      if (grids.canalWater && grids.canalWater[index] > CANAL_WATER_LIMIT) continue;
      refreshCanalImage(grids, state, context, index);
    }
  }
}
