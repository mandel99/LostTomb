/**
 * Deep water flags of the map (native game/map/Deepwater.c: MapUpdateDeepwater and MapShrinkDeepwaterAround, with the
 * square, row and column queries of game/map/SurfaceQueries.c and SurfaceDeepwaterHasTwoRun of
 * SurfaceRefreshInternal.h). A water tile is deep when no tile of its 3x3 square lacks water or has floodplain; deep
 * tiles without two deep neighbours in a row, a column or a run around them lose the flag, and the loss spreads.
 */
import { adjacentTerrainAny } from "./imageContextMatch.js";

/** Terrain flag bits (native TerrainFlagWater, Floodplain, OutsideMap, DeepWater). */
const TERRAIN_WATER = 4;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_OUTSIDE_MAP = 524288;
const TERRAIN_DEEP_WATER = 67108864;
/** Row stride of the 228 x 228 grid (native MapGridWidth). */
const GRID_WIDTH = 228;
/** Half size of the square the deep test reads (native size 2: the tile and one ring). */
const SQUARE_SIZE = 2;

/**
 * Whether any in-map tile of the square around a tile matches (native SquareMatches).
 * @param {{terrain: Uint32Array, origin: number, width: number, height: number}} map the terrain view
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} mask terrain bits
 * @param {boolean} requireMissing true to look for a tile without the bits, false for one with them
 * @returns {boolean} true when such a tile exists
 */
function squareMatches(map, x, y, mask, requireMissing) {
  for (let row = y + 1 - SQUARE_SIZE; row <= y + SQUARE_SIZE - 1; row++) {
    for (let column = x + 1 - SQUARE_SIZE; column <= x + SQUARE_SIZE - 1; column++) {
      if (column < 0 || row < 0 || column >= map.width || row >= map.height) continue;
      const missing = (map.terrain[map.origin + row * GRID_WIDTH + column] & mask) === 0;
      if (missing === requireMissing) return true;
    }
  }
  return false;
}

/**
 * Whether two or more of the three tiles of the row through a tile have the bits (native MapTerrainRowHasTwo).
 * @param {{terrain: Uint32Array, origin: number, width: number}} map the terrain view
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} mask terrain bits
 * @returns {boolean} true for two or three
 */
function rowHasTwo(map, x, y, mask) {
  let count = 0;
  for (let column = x - 1; column < x + 2; column++) {
    if (column >= 0 && column < map.width && (map.terrain[map.origin + y * GRID_WIDTH + column] & mask) !== 0) count++;
  }
  return count > 1;
}

/**
 * Whether two or more of the three tiles of the column through a tile have the bits (native MapTerrainColumnHasTwo).
 * @param {{terrain: Uint32Array, origin: number, height: number}} map the terrain view
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} mask terrain bits
 * @returns {boolean} true for two or three
 */
function columnHasTwo(map, x, y, mask) {
  let count = 0;
  for (let row = y - 1; row < y + 2; row++) {
    if (row >= 0 && row < map.height && (map.terrain[map.origin + row * GRID_WIDTH + x] & mask) !== 0) count++;
  }
  return count > 1;
}

/**
 * Whether the neighbour ring holds a run of exactly two set slots between clear ones (native
 * SurfaceDeepwaterHasTwoRun): the walk starts at the first clear slot and goes once around.
 * @param {Uint8Array} adjacent the eight neighbour slots
 * @returns {boolean} true when such a run exists
 */
function hasTwoRun(adjacent) {
  let index = 0;
  let limit = 16;
  let run = -1;
  do {
    if (run >= 8) break;
    if (adjacent[index & 7]) {
      if (run >= 0) run++;
    } else {
      if (run < 0) limit = index + 10;
      else if (run === 2) return true;
      run = 0;
    }
    index++;
  } while (index < limit);
  return false;
}

/**
 * Whether a deep tile has to lose its flag: fewer than two deep tiles in its column or row, or a run of two deep
 * neighbours.
 * @param {{terrain: Uint32Array, origin: number, width: number, height: number}} map the terrain view
 * @param {Uint8Array} adjacent scratch neighbour slots
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true to remove the flag
 */
function mustShrink(map, adjacent, x, y) {
  if (!columnHasTwo(map, x, y, TERRAIN_DEEP_WATER)) return true;
  if (!rowHasTwo(map, x, y, TERRAIN_DEEP_WATER)) return true;
  adjacentTerrainAny(adjacent, map.terrain, map.origin + y * GRID_WIDTH + x, TERRAIN_DEEP_WATER);
  return hasTwoRun(adjacent);
}

/**
 * Removes the deep flag around a tile where it no longer holds, and again around every tile that lost it (native
 * MapShrinkDeepwaterAround). The bounds run to the width and the height themselves, as in the native.
 * @param {{terrain: Uint32Array, origin: number, width: number, height: number}} map the terrain view
 * @param {Uint8Array} adjacent scratch neighbour slots
 * @param {number} x map column
 * @param {number} y map row
 * @returns {void}
 */
function shrinkAround(map, adjacent, x, y) {
  const xmin = Math.max(x - 1, 0);
  const xmax = Math.min(x + 1, map.width);
  const ymin = Math.max(y - 1, 0);
  const ymax = Math.min(y + 1, map.height);
  for (let row = ymin; row <= ymax; row++) {
    for (let column = xmin; column <= xmax; column++) {
      const index = map.origin + row * GRID_WIDTH + column;
      if (!(map.terrain[index] & TERRAIN_DEEP_WATER) || !mustShrink(map, adjacent, column, row)) continue;
      map.terrain[index] &= ~TERRAIN_DEEP_WATER;
      shrinkAround(map, adjacent, column, row);
    }
  }
}

/**
 * Updates the deep water flags of a map rectangle (native MapUpdateDeepwater): first every water tile inside the map
 * takes the flag when its square is all water without floodplain, then each deep tile's 3x3 block is shrunk.
 * @param {Uint32Array} terrain the terrain grid
 * @param {{origin: number, width: number, height: number}} bounds map origin (grid index of map tile 0,0) and size
 * @param {number} xmin left map column
 * @param {number} ymin top map row
 * @param {number} xmax right map column
 * @param {number} ymax bottom map row
 * @returns {void}
 */
export function updateDeepWater(terrain, bounds, xmin, ymin, xmax, ymax) {
  const map = { terrain, origin: bounds.origin, width: bounds.width, height: bounds.height };
  const left = Math.max(xmin, 0);
  const top = Math.max(ymin, 0);
  const right = Math.min(xmax, map.width - 1);
  const bottom = Math.min(ymax, map.height - 1);
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      const index = map.origin + row * GRID_WIDTH + column;
      if ((terrain[index] & (TERRAIN_WATER | TERRAIN_OUTSIDE_MAP)) !== TERRAIN_WATER) continue;
      const clear = squareMatches(map, column, row, TERRAIN_WATER, true)
        || squareMatches(map, column, row, TERRAIN_FLOODPLAIN, false);
      terrain[index] = clear ? terrain[index] & ~TERRAIN_DEEP_WATER : terrain[index] | TERRAIN_DEEP_WATER;
    }
  }
  const adjacent = new Uint8Array(8);
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      if (terrain[map.origin + row * GRID_WIDTH + column] & TERRAIN_DEEP_WATER) shrinkAround(map, adjacent, column, row);
    }
  }
}
