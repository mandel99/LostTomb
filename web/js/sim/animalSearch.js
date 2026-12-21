/**
 * Square-ring searches around a tile for the predators: the first tile with a terrain flag, and the first walker a
 * callback accepts (native MapRingActorSearch with a flag mask and MapSpiralCallbackSearch).
 *
 * Original owner: game/map/TerrainQueries.c (MapRingActorSearch, MapSpiralCallbackSearch, SpiralCallbackTile).
 */
import { gridOffsetOf } from "./migration.js";
import { ensureTileChain } from "./tileChain.js";

/** Cells per grid row (native 228). */
const ROW = 228;
/** Terrain flag of the outside of the map. */
const OUTSIDE_MAP = 524288;
/** Terrain flag of water. */
export const TERRAIN_WATER = 4;

/**
 * Walks the square rings around a tile, the way the native searches do: each ring is read top side, right side, bottom side
 * and left side, then the ring grows by two tiles.
 * @param {number} x centre column
 * @param {number} y centre row
 * @param {number} rings number of rings after the first
 * @param {number} limit highest ring number the loop may reach before it stops
 * @param {(tx: number, ty: number) => number} visit called per tile; a nonzero result stops the walk
 * @returns {number} the nonzero result of the visit, or 0
 */
function walkRings(x, y, rings, limit, visit) {
  let tx = x;
  let ty = y;
  let length = 1;
  let remaining = rings;
  for (let ring = 0; ring < limit; ring += 1) {
    let found;
    for (let i = 0; i < length; i += 1) { if ((found = visit(tx, ty))) return found; tx += 1; }
    tx -= 1;
    for (let i = 0; i < length; i += 1) { if ((found = visit(tx, ty))) return found; ty += 1; }
    ty -= 1;
    for (let i = 0; i < length; i += 1) { if ((found = visit(tx, ty))) return found; tx -= 1; }
    tx += 1;
    for (let i = 0; i < length; i += 1) { if ((found = visit(tx, ty))) return found; ty -= 1; }
    ty += 1;
    if (remaining === 0) return 0;
    length += 2;
    tx -= 1;
    ty -= 1;
    remaining -= 1;
  }
  return 0;
}

/**
 * Finds the nearest tile that carries a terrain flag and is not outside the map (native MapRingActorSearch with no walker
 * kind and a flag mask).
 * @param {Object} state city state with grids and map size
 * @param {number} x centre column
 * @param {number} y centre row
 * @param {number} flag terrain flag to find
 * @param {number} rings number of rings after the first
 * @returns {{x: number, y: number} | null} the tile found, or null
 */
export function ringTerrainSearch(state, x, y, flag, rings) {
  const terrain = state.grids.terrain;
  const width = state.mapWidth ?? ROW;
  const height = state.mapHeight ?? ROW;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  let hit = null;
  const stop = walkRings(x, y, rings, ROW, (tx, ty) => {
    if (tx < 0 || ty < 0 || tx >= width || ty >= height) return 0;
    const flags = terrain[gridOffsetOf(tx, ty, origin)];
    if ((flags & OUTSIDE_MAP) === 0 && (flags & flag) !== 0) { hit = { x: tx, y: ty }; return 1; }
    return 0;
  });
  return stop ? hit : null;
}

/**
 * Finds the first walker the callback accepts, searching square rings outward (native MapSpiralCallbackSearch): tiles outside
 * the map are skipped and the callback gets the grid index of the tile.
 * @param {Object} state city state with grids and map size
 * @param {number} x centre column
 * @param {number} y centre row
 * @param {number} rings number of rings after the first
 * @param {(tile: number) => number} callback walker id found on the tile, or 0
 * @returns {number} the walker id found, or 0
 */
export function spiralCallbackSearch(state, x, y, rings, callback) {
  const terrain = state.grids.terrain;
  const width = state.mapWidth ?? ROW;
  const height = state.mapHeight ?? ROW;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  return walkRings(x, y, rings, ROW, (tx, ty) => {
    if (tx < 0 || ty < 0 || tx >= width || ty >= height) return 0;
    const tile = gridOffsetOf(tx, ty, origin);
    if ((terrain[tile] & OUTSIDE_MAP) !== 0) return 0;
    return callback(tile);
  });
}

/** Walker types of boats (native WalkerTypeIsBoat): fishing boat, transport, warship and the enemy and Egyptian ships. */
const BOAT_TYPES = new Set([25, 77, 78, 92, 93, 100, 101]);

/**
 * Finds the first walker on a tile that a predator may attack (native WalkerTileTargetLive): alive, not a corpse, of a model
 * with a category, of another type than the searcher and not a boat.
 * @param {Object} state city state with walkers, walkerTypes and the tile chain
 * @param {number} tile grid index of the tile
 * @param {number} selfId walker id of the searcher
 * @returns {number} the walker id, or 0
 */
export function tileTarget(state, tile, selfId) {
  const chain = ensureTileChain(state);
  if (!chain) return 0;
  const self = state.walkers[selfId];
  let id = chain.gridHeads[tile];
  while (id !== 0) {
    const w = state.walkers[id];
    const model = state.walkerTypes?.[w.type];
    if (selfId !== id && w.state !== 0 && w.actionState !== 4 && (model?.category ?? 0) !== 0
      && self.type !== w.type && !BOAT_TYPES.has(w.type)) return id;
    id = w.nextWalkerIdOnSameTile;
  }
  return 0;
}
