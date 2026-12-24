/**
 * Walker tile chain: the per-tile list of the walkers that stand on a map tile. The grid keeps the head walker of each
 * tile (state.grids.walkerIds, the native walker id grid); every walker links to the next one on its tile
 * (nextWalkerIdOnSameTile) and keeps its place in the list (tileChainOrdinal, at most 20).
 * Original owner: game/walker/TileChain.c (WalkerAttachToTile, WalkerDetachFromTile, WalkerRefreshTileOrdinal).
 *
 * The chain is built from the live walkers when it is first needed (ensureTileChain) and kept by walker creation
 * (walkerSpawn.js createWalkerRecord), the tile step (walkers.js moveToNextTile), walker removal (walkers.js
 * updateWalkers) and the monument travel and follow steps. A module that moves a walker to another tile without
 * detaching and attaching it leaves a stale link behind, as the native game would.
 */
import { WalkerState } from "./cityState.js";

/** Cells of the city grid (native 228 by 228 tile arrays). */
const GRID_CELLS = 228 * 228;
/** Largest ordinal a walker keeps in its tile list (native cap of 20). */
const MAX_ORDINAL = 20;

/**
 * Tile chain context: the walker table and the grid of head walker ids.
 * @typedef {{walkers: Array<Object>, gridHeads: Int16Array}} TileChain
 */

/**
 * Tells whether a grid offset lies on the walker id grid.
 * @param {TileChain} chain tile chain
 * @param {number} gridOffset grid offset of a walker
 * @returns {boolean} true when the offset names a cell of the grid
 */
function onGrid(chain, gridOffset) {
  return Number.isInteger(gridOffset) && gridOffset >= 0 && gridOffset < chain.gridHeads.length;
}

/**
 * Links a walker at the end of the walker list of its tile (native WalkerAttachToTile). The first walker of a tile
 * becomes the head with ordinal 0; later walkers get their place counted from the head, capped at 20. Like the native
 * code, a one-element list whose head is the walker itself becomes self-linked (kept as in the original).
 * @param {TileChain} chain tile chain of the city
 * @param {{id: number, gridOffset: number}} walker walker record to attach
 * @returns {void}
 */
export function attachToTile(chain, walker) {
  if (!onGrid(chain, walker.gridOffset)) return;
  const id = walker.id;
  let tail = chain.gridHeads[walker.gridOffset];
  walker.tileChainOrdinal = 0;
  if (tail === 0) {
    chain.gridHeads[walker.gridOffset] = id;
    return;
  }
  walker.tileChainOrdinal = 1;
  let next = chain.walkers[tail].nextWalkerIdOnSameTile ?? 0;
  while (next !== 0) {
    tail = next;
    if (tail === id) return;
    walker.tileChainOrdinal += 1;
    next = chain.walkers[tail].nextWalkerIdOnSameTile ?? 0;
  }
  if (walker.tileChainOrdinal > MAX_ORDINAL) walker.tileChainOrdinal = MAX_ORDINAL;
  chain.walkers[tail].nextWalkerIdOnSameTile = id;
}

/**
 * Unlinks a walker from the walker list of its tile (native WalkerDetachFromTile). A walker that is not in the list
 * of its tile leaves the lists as they are.
 * @param {TileChain} chain tile chain of the city
 * @param {{id: number, gridOffset: number, nextWalkerIdOnSameTile?: number}} walker walker record to detach
 * @returns {void}
 */
export function detachFromTile(chain, walker) {
  if (!onGrid(chain, walker.gridOffset)) return;
  const id = walker.id;
  let previous = chain.gridHeads[walker.gridOffset];
  if (previous === 0) return;
  if (previous === id) {
    chain.gridHeads[walker.gridOffset] = walker.nextWalkerIdOnSameTile ?? 0;
    walker.nextWalkerIdOnSameTile = 0;
    return;
  }
  let next = chain.walkers[previous].nextWalkerIdOnSameTile ?? 0;
  while (next !== id) {
    if (previous === 0) return;
    previous = next;
    /* Native visits record zero before testing previous on the next iteration; do not test the list end earlier. */
    next = chain.walkers[previous].nextWalkerIdOnSameTile ?? 0;
  }
  chain.walkers[previous].nextWalkerIdOnSameTile = walker.nextWalkerIdOnSameTile ?? 0;
  walker.nextWalkerIdOnSameTile = 0;
}

/**
 * Tells whether a walker is in the walker list of its tile (the lists the native map drawing walks).
 * @param {TileChain} chain tile chain of the city
 * @param {{id: number, gridOffset: number}} walker walker record
 * @returns {boolean} true when the walker is linked on its tile
 */
export function isOnTile(chain, walker) {
  if (!onGrid(chain, walker.gridOffset)) return false;
  let id = chain.gridHeads[walker.gridOffset];
  for (let guard = 0; id !== 0 && guard <= chain.walkers.length; guard += 1) {
    if (id === walker.id) return true;
    id = chain.walkers[id]?.nextWalkerIdOnSameTile ?? 0;
  }
  return false;
}

/**
 * Recounts the place of a walker in its tile list (native WalkerRefreshTileOrdinal): the number of walkers before it,
 * capped at 20 when the walker is not in the list.
 * @param {TileChain} chain tile chain of the city
 * @param {{id: number, gridOffset: number}} walker walker record
 * @returns {void}
 */
export function refreshTileOrdinal(chain, walker) {
  walker.tileChainOrdinal = 0;
  if (!onGrid(chain, walker.gridOffset)) return;
  let current = chain.gridHeads[walker.gridOffset];
  while (current !== 0) {
    if (current === walker.id) return;
    walker.tileChainOrdinal += 1;
    current = chain.walkers[current].nextWalkerIdOnSameTile ?? 0;
  }
  if (walker.tileChainOrdinal > MAX_ORDINAL) walker.tileChainOrdinal = MAX_ORDINAL;
}

/** Walker type of the fish shoals (WalkerTypeIds.h FishWalker). */
const FISH_SHOAL_TYPE = 95;
/** Walker types of the legion soldiers (WalkerTypeIds.h Archer, Infantry, Charioteer). */
const SOLDIER_TYPE_FIRST = 11;
const SOLDIER_TYPE_LAST = 13;
/** Action of a soldier aboard its transport ship (WalkerMotionIds.h SoldierActionOnShip). */
const SOLDIER_ON_SHIP = 18;

/**
 * Tells whether a walker is a soldier aboard a transport ship: boarding took it off its tile (native
 * TransportLegionBoard) and only the landing puts it back.
 * @param {{type: number, actionState: number}} walker walker record
 * @returns {boolean} true for a soldier aboard
 */
function isAboardShip(walker) {
  return walker.type >= SOLDIER_TYPE_FIRST && walker.type <= SOLDIER_TYPE_LAST && walker.actionState === SOLDIER_ON_SHIP;
}

/**
 * Returns the tile chain of a city, building it from the live walkers on first use: every walker that is in use is
 * attached to its tile in id order. While the river of blood sweeps the map (sweepCountdown above 0) the fish shoals
 * stay off their tiles, as the original left them when the sweep began (CityHealthSweep); the sweep end attaches them.
 * The soldiers aboard a transport ship of a loaded city stay off their tiles too.
 * The chain lives on the grids (grids.tileChain) so the tile step can reach it.
 * @param {{walkers?: Array<Object>, grids?: {terrain?: ArrayLike<number>, walkerIds?: Int16Array, tileChain?: TileChain}}} state city state
 * @returns {TileChain|null} the chain, or null when the city has no grids or walkers yet
 */
export function ensureTileChain(state) {
  const grids = state.grids;
  if (!grids || !state.walkers) return null;
  if (grids.tileChain && grids.tileChain.walkers === state.walkers) return grids.tileChain;
  const cells = grids.terrain?.length ?? GRID_CELLS;
  const chain = { walkers: state.walkers, gridHeads: new Int16Array(Math.max(cells, GRID_CELLS)) };
  grids.walkerIds = chain.gridHeads;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const walker = state.walkers[id];
    if (walker && walker.state !== WalkerState.Unused) {
      walker.id ??= id;
      walker.nextWalkerIdOnSameTile = 0;
      walker.tileChainOrdinal = 0;
    }
  }
  grids.tileChain = chain;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state === WalkerState.Unused) continue;
    if (walker.type === FISH_SHOAL_TYPE && (state.sweepCountdown ?? 0) > 0) continue;
    if (isAboardShip(walker)) continue;
    attachToTile(chain, walker);
  }
  return chain;
}
