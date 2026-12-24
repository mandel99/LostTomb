/**
 * Flood list builder of the web port: native FloodsReset and FloodsBuild (game/simulation/FloodLists.c and
 * FloodBuild.c, run by MapLoadResetLive when a map loads). The floodplain and water tiles of the map are grouped
 * into 30 lists by flood level; each list keeps its tiles sorted by the random byte of the tile (FloodListInsert).
 *
 * FloodsBuild also clears the meadow, marsh and dune bits of a grouped tile and sets its groundwater bit. The
 * sprite passes of the surface images (rotationImages.js) read the lists, so the lists are built at map load
 * before the images are refreshed. The lists are kept in state.floodLists and in the flood world of the city
 * (state.flood, floodWorld.js), which the build creates or refills (the end of FloodsBuild).
 *
 * The native also redraws the ground around each tile (MapRefreshSurroundingEmpty); the refresh of the whole map that ends
 * the build writes the same pictures again, so only that one runs.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { installFloodWorld } from "./floodWorld.js";

/** Number of flood lists (native FloodWorld lists, 30). */
export const FLOOD_LIST_COUNT = 30;

/** Labels of the visited grid: one byte per tile of the 228 by 228 grid. */
const VISITED_SIZE = MAP_SIDE * MAP_SIDE;

/** Neighbour offsets of the flood walk: top, top right, right, bottom right, bottom, bottom left, left, top left. */
const WALK_OFFSETS = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);

/** Neighbour offsets of the neighbour counts (native MapTerrainCountNeighbours*). */
const ALL_OFFSETS = Object.freeze([-229, -228, -227, -1, 1, 227, 228, 229]);

/** Terrain bits of the flood build (native TerrainFlag values in game/map/TerrainFlags.h). */
const TERRAIN_WATER = 4;
const TERRAIN_GROUNDWATER = 128;
const TERRAIN_MEADOW = 2048;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_MARSHLAND = 262144;
const TERRAIN_OUTSIDE_MAP = 524288;
const TERRAIN_DUNE = 33554432;

/** Terrain bits that a grouped tile loses (meadow, marshland, dune). */
const TERRAIN_CLEARED_ON_GROUP = TERRAIN_MEADOW | TERRAIN_MARSHLAND | TERRAIN_DUNE;

/** Group value of a tile that no neighbouring list supplies (native group 30, the last list). */
const DEFAULT_GROUP = 30;

/**
 * Creates the 30 empty flood lists (native FloodsReset): no tiles, no cursor and no receded passes.
 * @returns {Array<{tiles: Array<Object>, cursor: null, recedePasses: number}>} the empty lists
 */
export function createFloodLists() {
  return Array.from({ length: FLOOD_LIST_COUNT }, () => ({ tiles: [], cursor: null, recedePasses: 0 }));
}

/**
 * Inserts a tile into a list, keeping the list sorted by key (native FloodListInsert). The branch order matches the
 * native code: a new head when the list is empty or its head has a key of at least the new key, an append when the
 * tail key is at most the new key, otherwise an insert before the first entry whose key is not less.
 * @param {{tiles: Array<{key: number}>}} list the flood list
 * @param {object} tile the flood tile, with its sort key
 * @returns {void}
 */
function insertSorted(list, tile) {
  const tiles = list.tiles;
  if (tiles.length === 0 || tiles[0].key >= tile.key) {
    tiles.unshift(tile);
  } else if (tiles[tiles.length - 1].key <= tile.key) {
    tiles.push(tile);
  } else {
    let at = 0;
    while (tiles[at].key < tile.key) at += 1;
    tiles.splice(at, 0, tile);
  }
}

/**
 * Returns the terrain value of a grid index, 0 outside the array (the native border is flagged outside the map).
 * @param {Uint32Array} terrain terrain grid
 * @param {number} index grid index
 * @returns {number} terrain bits, or 0 when the index is outside the grid
 */
function terrainAt(terrain, index) {
  return terrain[index] ?? 0;
}

/**
 * Counts the 8 neighbours of a tile whose terrain has any of the given bits (native MapTerrainCountNeighboursWith).
 * @param {Uint32Array} terrain terrain grid
 * @param {number} bits terrain bits to match
 * @param {number} tile grid index of the centre tile
 * @returns {number} the number of matching neighbours
 */
function countNeighboursWith(terrain, bits, tile) {
  let count = 0;
  for (const offset of ALL_OFFSETS) {
    if ((terrainAt(terrain, tile + offset) & bits) !== 0) count += 1;
  }
  return count;
}

/**
 * Counts the walk neighbours that have the required bits and none of the forbidden bits (native
 * MapTerrainCountNeighboursMatching).
 * @param {Uint32Array} terrain terrain grid
 * @param {number} required terrain bits that a neighbour must have
 * @param {number} forbidden terrain bits that a neighbour must not have
 * @param {number} tile grid index of the centre tile
 * @returns {number} the number of matching neighbours
 */
function countNeighboursMatching(terrain, required, forbidden, tile) {
  let count = 0;
  for (const offset of WALK_OFFSETS) {
    const value = terrainAt(terrain, tile + offset);
    if ((value & required) !== 0 && (value & forbidden) === 0) count += 1;
  }
  return count;
}

/**
 * Finds the group of a floodplain tile with no water neighbour from the labels of its floodplain neighbours
 * (the group part of native FloodsBuild). Returns 0 when no neighbour labels it.
 * @param {Uint32Array} terrain terrain grid
 * @param {Uint8Array} visited label of each tile, 0 when not yet grouped
 * @param {number} tile grid index of the tile
 * @param {number} pass current pass counter (native pass, 30 down)
 * @returns {number} the group of the tile, 0 when it joins no list in this pass
 */
function groupFromNeighbours(terrain, visited, tile, pass) {
  let group = 0;
  for (const offset of WALK_OFFSETS) {
    const neighbour = tile + offset;
    if ((terrainAt(terrain, neighbour) & TERRAIN_FLOODPLAIN) === 0) continue;
    const label = visited[neighbour] ?? 0;
    if (label > group && (label === 1 || label !== pass)) {
      group = Math.max(1, label - 1);
    }
  }
  return group;
}

/**
 * Rebuilds the flood lists of the grid over a rectangle of map tiles (native FloodsReset, then FloodsBuild).
 * The rectangle is clamped to the map and widened by one tile on each side, as the native bounds are.
 * Tiles are grouped in passes from 30 down to the first pass that adds no tile; the terrain of a grouped
 * tile loses its meadow, marsh and dune bits and gains groundwater.
 * @param {{grids: {terrain: Uint32Array, random: Uint8Array}, gridStart?: number, mapOrigin?: number, mapWidth?: number, mapHeight?: number}} state city state with the grids and the map size
 * @param {number} [x0=0] first map x of the rectangle
 * @param {number} [y0=0] first map y of the rectangle
 * @param {number} [x1] last map x of the rectangle (default: the map width minus 1)
 * @param {number} [y1] last map y of the rectangle (default: the map height minus 1)
 * @returns {{lists: Array<Object>, hasFloodplain: boolean, progress: number}} the lists, whether a floodplain was found and the count of filled lists from the top
 */
export function buildFloodLists(state, x0 = 0, y0 = 0, x1 = undefined, y1 = undefined) {
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  const terrain = state.grids.terrain;
  const random = state.grids.random;
  const lists = createFloodLists();
  const visited = new Uint8Array(VISITED_SIZE);
  let hasFloodplain = false;

  const left = Math.max(0, Math.min(x0, x1 ?? width - 1) - 1);
  const right = Math.min(width - 1, Math.max(x0, x1 ?? width - 1) + 1);
  const top = Math.max(0, Math.min(y0, y1 ?? height - 1) - 1);
  const bottom = Math.min(height - 1, Math.max(y0, y1 ?? height - 1) + 1);

  let pass = 30;
  let changed;
  do {
    changed = false;
    for (let y = top; y <= bottom; y++) {
      for (let x = left; x <= right; x++) {
        const tile = origin + y * MAP_SIDE + x;
        if (visited[tile] !== 0) continue;
        const water = ((terrain[tile] >>> 16) & 1);
        const neighbours = countNeighboursWith(terrain, TERRAIN_FLOODPLAIN, tile);
        if (water === 0 && neighbours === 0) continue;
        const adjacent = countNeighboursMatching(terrain, TERRAIN_WATER, TERRAIN_FLOODPLAIN | TERRAIN_OUTSIDE_MAP, tile);
        if (adjacent + neighbours === 8 && (terrain[tile] & (TERRAIN_WATER | TERRAIN_FLOODPLAIN)) === TERRAIN_WATER) continue;
        let group = DEFAULT_GROUP;
        if (adjacent === 0) {
          group = groupFromNeighbours(terrain, visited, tile, pass);
          if (group === 0) continue;
        }
        terrain[tile] = ((terrain[tile] & ~TERRAIN_CLEARED_ON_GROUP) | TERRAIN_GROUNDWATER) >>> 0;
        visited[tile] = group;
        insertSorted(lists[group - 1], {
          gridOffset: tile, x, y, depth: group, isFloodplain: water !== 0, key: random[tile] ?? 0,
        });
        hasFloodplain = true;
        changed = true;
      }
    }
    pass -= 1;
  } while (changed);

  let progress = 0;
  for (let i = FLOOD_LIST_COUNT - 1; i >= 0; i--) {
    if (lists[i].tiles.length === 0) break;
    progress += 1;
  }
  state.floodLists = lists;
  installFloodWorld(state, { lists, hasFloodplain, progress });
  // Native FloodsBuild ends with MapRefreshAllTiles: the surface images follow the new flood lists.
  if (state.surfaceRefresh) state.surfaceRefresh(state);
  return { lists, hasFloodplain, progress };
}

/**
 * Returns the flood lists of a city state: the simulation lists (state.flood.lists) when the flood is set up, else
 * the lists built at map load (state.floodLists).
 * @param {{flood?: {lists?: Array<Object>}, floodLists?: Array<Object>}} state city state
 * @returns {Array<Object> | undefined} the flood lists, undefined before the map is loaded
 */
export function floodListsOf(state) {
  return state.flood?.lists ?? state.floodLists;
}
