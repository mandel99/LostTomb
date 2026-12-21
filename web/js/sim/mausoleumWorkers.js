/**
 * Mausoleum workers: the laborers of work camps, the stonemasons of stonemason guilds and the carpenters of carpenter
 * guilds that raise the parts of a placed mausoleum (native MausoleumCheckWorkForWalker in
 * game/monuments/MonumentLaborerChecks.c, the work steps of MausoleumWalkerWorkTick in game/monuments/MausoleumImages.c,
 * and the guild spawns of game/monuments/GuildSpawners.c).
 *
 * Flow: a home building with no mausoleum walker spawns one walker at its road access while a mausoleum still needs
 * that kind of work. The walker claims a part it can work, travels to the mausoleum's road access and runs one work
 * step there. A stonemason first takes one load of sandstone from the storage yards and waits while none is stored.
 * The walker ends after its step, and its home may spawn the next one.
 *
 * Simplified:
 * - The walker works from the mausoleum's road access, not from the part it claimed.
 * - One step per walker; the walker then ends instead of returning home.
 * - Carpenters take no material (as native). The stonemason's load is one block-sized sandstone amount, and the
 *   native per-step stone amount is not modelled.
 * - Brick delivery is not modelled.
 *
 * Record fields: a walker holds its mausoleum root in mausoleumRoot, its claimed part in targetBuildingId and whether
 * it is still travelling in travelling; a home building holds its walker in mausoleumWalkerId.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { spawnAtRoad } from "./walkerSpawn.js";
import { registerWalkerUpdate, routeTick, WalkerDirection } from "./walkers.js";
import { withdrawFromYards, yardStockOf } from "./storage.js";
import { SledWalkerType } from "./sledWalkers.js";
import { MAUSOLEUM_PART_ROWS, MAUSOLEUM_PART_COUNT } from "./mausoleumParts.js";
import {
  MausoleumStage, MausoleumWorker, mausoleumPartKind, mausoleumBlockOffset,
  mausoleumNextSubtile, mausoleumWorkTick,
} from "./mausoleumProgress.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";

/** Walker type ids (walker/WalkerTypeIds.h: Laborer through SledWalkerType, Carpenter, StoneMason). */
const LABORER_TYPE = SledWalkerType.laborer;
const CARPENTER_TYPE = 79;
const STONEMASON_TYPE = 81;

/** Walker type to the mausoleum work kind that mausoleumWorkTick reads. */
const WORKER_OF_TYPE = new Map([
  [LABORER_TYPE, MausoleumWorker.laborer],
  [STONEMASON_TYPE, MausoleumWorker.stoneMason],
  [CARPENTER_TYPE, MausoleumWorker.carpenter],
]);

/** Home building type to the walker type it spawns. */
const HOME_WALKERS = new Map([
  [BuildingType.WorkCamp, LABORER_TYPE],
  [BuildingType.StonemasonsGuild, STONEMASON_TYPE],
  [BuildingType.CarpentersGuild, CARPENTER_TYPE],
]);

/** Sandstone a stonemason takes from the yards for one step (the native sandstone unit of 400). */
const STONE_LOAD = 400;

/** Action state a new mausoleum walker starts with (no image set by the walker's own action). */
const SPAWN_ACTION = 0;

/** Block flags of the root's complexProgressFlags: one carpenter bit per block, from bit 4 (native MausoleumFlag). */
const CARPENTER_BIT_SHIFT = 4;

/** Number of block parts that carry the carpenter bits. */
const BLOCK_COUNT = 4;

/**
 * Block work of a part that carries block bits in its kind (native blockStep): the block it belongs to, and the next
 * subtile bit the block still needs. The block's mask is read from the block's own record (parts 0 to 3 of the root).
 * @param {Array<Object>} buildings building records
 * @param {number} rootId record id of part 0
 * @param {number} part part index
 * @returns {{block: number, next: number} | null} block index and next subtile bit (0 when the block is full), or null
 *   when the part has no block
 */
function blockWorkOf(buildings, rootId, part) {
  const fullKind = MAUSOLEUM_PART_ROWS[part][3];
  const block = mausoleumBlockOffset(fullKind);
  if (block < 0) return null;
  const mask = buildings[rootId + block]?.monumentStage ?? 0;
  return { block, next: mausoleumNextSubtile(fullKind, mask) };
}

/**
 * Work kinds a mausoleum still needs, from its parts and the carpenter flags of its root.
 * @param {Array<Object>} buildings building records
 * @param {number} rootId record id of part 0
 * @returns {{laborer: boolean, stoneMason: boolean, carpenter: boolean}} the needed kinds
 */
export function mausoleumWorkNeeds(buildings, rootId) {
  const needs = { laborer: false, stoneMason: false, carpenter: false };
  const flags = buildings[rootId]?.complexProgressFlags ?? 0;
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    const stage = buildings[rootId + part]?.monumentStage ?? 0;
    if (mausoleumPartKind(part) > 3 && stage < MausoleumStage.foundation) needs.laborer = true;
    const work = blockWorkOf(buildings, rootId, part);
    if (work && work.next !== 0) needs.stoneMason = true;
  }
  for (let block = 0; block < BLOCK_COUNT; block++) {
    if ((flags & (1 << (CARPENTER_BIT_SHIFT + block))) === 0) needs.carpenter = true;
  }
  return needs;
}

/**
 * Finds a part a walker of the given kind can work now (the first free part of the mausoleum that the kind's step
 * applies to).
 * @param {Array<Object>} buildings building records
 * @param {number} rootId record id of part 0
 * @param {string} kind a MausoleumWorker value
 * @returns {number} the part's record id, or 0 when no part is free for the kind
 */
function claimablePart(buildings, rootId, kind) {
  const flags = buildings[rootId]?.complexProgressFlags ?? 0;
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    const record = buildings[rootId + part];
    if (!record || record.state !== BuildingState.InUse || record.monumentWorkerId) continue;
    const stage = record.monumentStage ?? 0;
    if (kind === MausoleumWorker.laborer) {
      if ((MAUSOLEUM_PART_ROWS[part][3] & 255) > 3 && stage < MausoleumStage.foundation) return rootId + part;
      continue;
    }
    const work = blockWorkOf(buildings, rootId, part);
    if (!work) continue;
    if (kind === MausoleumWorker.stoneMason && work.next !== 0) return rootId + part;
    if (kind === MausoleumWorker.carpenter && (flags & (1 << (CARPENTER_BIT_SHIFT + work.block))) === 0) return rootId + part;
  }
  return 0;
}

/**
 * Road access tile of a mausoleum root, where its walkers arrive (the building's road access, or its own tile).
 * @param {{x: number, y: number, roadAccessX?: number, roadAccessY?: number}} root mausoleum root record
 * @param {{gridStart?: number}} state city state with the grid start
 * @returns {{x: number, y: number, gridOffset: number}} the tile
 */
function accessTileOf(root, state) {
  const x = root.roadAccessX ?? root.x;
  const y = root.roadAccessY ?? root.y;
  return { x, y, gridOffset: mapTileGridIndex(x, y, state.gridStart ?? 0) };
}

/**
 * Sets the walker's route to a tile (the same destination fields the laborers use).
 * @param {Object} walker mausoleum walker record
 * @param {{x: number, y: number, gridOffset: number}} tile destination tile
 * @returns {void}
 */
function setRoute(walker, tile) {
  walker.destinationX = tile.x;
  walker.destinationY = tile.y;
  walker.destinationGridOffset = tile.gridOffset;
}

/**
 * Ends a mausoleum walker: frees the part it claimed and its home's walker slot, and marks the walker dead.
 * @param {{buildings: Array<Object>}} state city state with buildings
 * @param {Object} walker mausoleum walker record
 * @returns {void}
 */
function endWalker(state, walker) {
  const buildings = state.buildings ?? [];
  const part = buildings[walker.targetBuildingId];
  if (part && part.monumentWorkerId === walker.id) part.monumentWorkerId = 0;
  const home = buildings[walker.buildingId];
  if (home && home.mausoleumWalkerId === walker.id) home.mausoleumWalkerId = 0;
  walker.targetBuildingId = 0;
  walker.state = WalkerState.Dead;
}

/**
 * Tells whether the storage yards hold enough sandstone for one stonemason load.
 * @param {Object} state city state with buildings and storages
 * @returns {boolean} true when a full load is stored
 */
function sandstoneLoadStored(state) {
  return yardStockOf(state, ResourceId.Sandstone) >= STONE_LOAD;
}

/**
 * Spawns the mausoleum walkers of this tick: each work camp, stonemason guild and carpenter guild without a walker
 * spawns one when a mausoleum still needs its kind of work (native GuildSpawners one walker at a time). Nothing spawns
 * without road grids, since the walker needs a road tile.
 * @param {Object} state city state with buildings and grids
 * @returns {number} the number of walkers spawned this tick
 */
export function stepMausoleumWork(state) {
  if (!state.grids?.terrain) return 0;
  const buildings = state.buildings ?? [];
  const roots = [];
  for (let id = 1; id < buildings.length; id++) {
    const b = buildings[id];
    if (b && b.state === BuildingState.InUse && b.buildingType === BuildingType.Mausoleum && (b.subtype ?? 0) === 0) {
      roots.push({ id, needs: mausoleumWorkNeeds(buildings, id) });
    }
  }
  if (roots.length === 0) return 0;
  let spawned = 0;
  for (let id = 1; id < buildings.length; id++) {
    const home = buildings[id];
    if (!home || home.state !== BuildingState.InUse || (home.mausoleumWalkerId ?? 0) !== 0) continue;
    const type = HOME_WALKERS.get(home.buildingType);
    if (type === undefined) continue;
    const kind = WORKER_OF_TYPE.get(type);
    const root = roots.find((r) => (kind === MausoleumWorker.laborer && r.needs.laborer)
      || (kind === MausoleumWorker.stoneMason && r.needs.stoneMason)
      || (kind === MausoleumWorker.carpenter && r.needs.carpenter));
    if (!root) continue;
    const walkerId = spawnAtRoad(state, home, type, SPAWN_ACTION);
    if (walkerId === 0) continue;
    const walker = state.walkers[walkerId];
    walker.mausoleumRoot = root.id;
    walker.targetBuildingId = 0;
    walker.travelling = false;
    walker.waitTicks = 0;
    walker.stoneLoaded = false;
    home.mausoleumWalkerId = walkerId;
    spawned += 1;
  }
  return spawned;
}

/**
 * Walker tick of a mausoleum walker of any of the three kinds. A walker without a part claims the first free part its
 * kind can work and travels to the mausoleum's road access. On arrival it runs one work step (the stonemason first
 * takes a sandstone load). A walker whose root, home or route is gone ends.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {Object} walker mausoleum walker record (mausoleumRoot names the root)
 * @returns {void}
 */
export function updateMausoleumWalker(state, walker) {
  if (walker.state !== WalkerState.Alive || walker.seededRoot) return;
  const buildings = state.buildings ?? [];
  const home = buildings[walker.buildingId];
  const root = buildings[walker.mausoleumRoot];
  if (!home || home.state !== BuildingState.InUse || !root || root.state !== BuildingState.InUse) {
    endWalker(state, walker);
    return;
  }
  const kind = WORKER_OF_TYPE.get(walker.type);
  if (walker.targetBuildingId === 0) {
    const partId = claimablePart(buildings, walker.mausoleumRoot, kind);
    if (partId === 0) {
      endWalker(state, walker);
      return;
    }
    buildings[partId].monumentWorkerId = walker.id;
    walker.targetBuildingId = partId;
    walker.waitTicks = 0;
    walker.stoneLoaded = false;
    walker.travelling = true;
    setRoute(walker, accessTileOf(root, state));
    return;
  }
  if (walker.travelling) {
    if (!state.grids?.terrain) return;
    routeTick(walker, state.grids);
    if (walker.direction === WalkerDirection.arrived) walker.travelling = false;
    else if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) endWalker(state, walker);
    return;
  }
  if (kind === MausoleumWorker.stoneMason && !walker.stoneLoaded) {
    if (!sandstoneLoadStored(state)) return;
    withdrawFromYards(state, ResourceId.Sandstone, STONE_LOAD);
    walker.stoneLoaded = true;
  }
  const work = { type: kind, waitTicks: walker.waitTicks ?? 0 };
  const done = mausoleumWorkTick(buildings, walker.targetBuildingId, work);
  walker.waitTicks = work.waitTicks;
  if (done) endWalker(state, walker);
}

registerWalkerUpdate(CARPENTER_TYPE, updateMausoleumWalker);
