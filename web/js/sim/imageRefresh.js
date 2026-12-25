/**
 * Region refreshes of the wall and channel images after construction, demolition and collapse: the native
 * MapRefreshWallRegion (game/map/ConstructionRegionImages.c), MapRefreshChannelRegion and MapUpdateChannelImages
 * (game/map/ChannelImages.c).
 * Regions are given in map tiles (the building record coordinates); the grid index is state.mapOrigin plus the row stride.
 *
 * The channel pass keeps the wet or dry variant of each canal image and writes the canal water byte from the matching
 * channel row (refreshCanalImage). The native has a flag that forces the dry variant, which none of its callers sets.
 */
import { createWallWork, refreshWallDitchTile, IRRIGATION_DITCH_GROUP } from "./irrigationDitchImages.js";
import { groupRuntimeId } from "./buildingImages.js";
import { refreshSurroundingEmpty } from "./surfaceImages.js";
import { CanalRefresh, refreshCanalImage } from "./canalRouting.js";
import { floodListsOf } from "./floodBuild.js";

/** Row stride of the grids, and the canal water byte limit of the channel pass (native canalWater <= 15). */
const GRID_STRIDE = 228;
const CANAL_WATER_LIMIT = 15;
/** Terrain bits read by the passes (native TerrainFlag values). */
const TERRAIN_WATER = 4;
const TERRAIN_BUILDING = 8;
const TERRAIN_CANAL = 256;
/** Property bit of a tile whose image is fixed, a plaza road (native propertyFlags 128). */
const PROPERTY_FIXED_IMAGE = 128;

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
 * @param {object | null} [context] game context for the images; default the image context of the state
 * @returns {void}
 */
export function refreshWallRegion(state, x, y, size, grids = state.grids, context = imageContextOf(state)) {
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
  const work = createWallWork(grids, groupRuntimeId(context, IRRIGATION_DITCH_GROUP));
  const origin = state.mapOrigin ?? 0;
  const lists = floodListsOf(state);
  for (let row = top; row < top + rows; row += 1) {
    for (let column = left; column < left + columns; column += 1) {
      const index = origin + row * GRID_STRIDE + column;
      if (!refreshWallDitchTile(grids, index, work)) continue;
      refreshSurroundingEmpty(grids, index % GRID_STRIDE, Math.floor(index / GRID_STRIDE), 1, context, grids.orientation ?? 0, lists, state);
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

/**
 * Gives the canal tiles of a rectangle their channel image with water (native MapUpdateChannelImages): the rectangle is
 * clipped to the map; a canal tile without water, a building or a fixed image takes the wet image of its neighbours and
 * the canal water byte of the matching channel row.
 * @param {Object} state city state with grids, mapOrigin, mapWidth and mapHeight
 * @param {number} leftIn first map column
 * @param {number} topIn first map row
 * @param {number} rightIn last map column
 * @param {number} bottomIn last map row
 * @param {Object} [grids] city grids; default state.grids
 * @returns {void}
 */
export function updateChannelImages(state, leftIn, topIn, rightIn, bottomIn, grids = state.grids) {
  if (!grids?.terrain) return;
  const width = state.mapWidth ?? GRID_STRIDE;
  const height = state.mapHeight ?? GRID_STRIDE;
  const left = leftIn < 0 ? 0 : leftIn;
  const top = topIn < 0 ? 0 : topIn;
  const right = rightIn >= width ? width - 1 : rightIn;
  const bottom = bottomIn >= height ? height - 1 : bottomIn;
  const context = imageContextOf(state);
  const origin = state.mapOrigin ?? 0;
  for (let row = top; row <= bottom; row += 1) {
    for (let column = left; column <= right; column += 1) {
      const index = origin + row * GRID_STRIDE + column;
      const flags = grids.terrain[index];
      if ((flags & TERRAIN_CANAL) === 0 || (flags & (TERRAIN_WATER | TERRAIN_BUILDING)) !== 0) continue;
      if (((grids.footprints?.[index] ?? 0) & PROPERTY_FIXED_IMAGE) !== 0) continue;
      refreshCanalImage(grids, state, context, index, CanalRefresh.set);
    }
  }
}
