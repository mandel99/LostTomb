/**
 * Mausoleum work for the native walker machines: the job finder shared by the laborer, the stonemason and the carpenter, the
 * worker claim test and the work step. There is no web-only walker: laborers, stonemasons and carpenters are the ordinary
 * walkers of their camps and guilds (laborerWalkers.js, monumentBuilders.js) and call these functions where the native
 * walkers call their mausoleum hooks.
 * Original owners: game/monuments/MonumentLaborerChecks.c (MausoleumCheckWorkForWalker, MausoleumFindWorkForWalker),
 * game/monuments/ComplexProgress.c (MausoleumMonumentWorkerActive) and game/monuments/MausoleumImages.c
 * (MausoleumWalkerWorkTick, MausoleumSend).
 *
 * Flow: a walker's finder asks each in-use mausoleum part in building order. A stonemason or carpenter is sent to the part
 * (action GoingToSite); a laborer either fetches a sandstone load for a waiting stonemason (the load is hauled to the
 * stonemason, which then works) or raises a single part itself.
 *
 * Map redraw of a part after a step: every stage change runs MausoleumUpdateMap (monumentImages.js) on the part, which
 * writes its picture, the monument-site and floor terrain bits and the building ids of its tiles.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { SledWalkerType } from "./sledWalkers.js";
import { MAUSOLEUM_PART_ROWS, MAUSOLEUM_PART_COUNT } from "./mausoleumParts.js";
import { MausoleumFlag, MausoleumStage, MAUSOLEUM_DONE, MausoleumWorker, mausoleumWorkTick } from "./mausoleumProgress.js";
import { findStoneSource } from "./pyramidStoneSleds.js";
import { mausoleumWorkTile } from "./buildingAccess.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { mausoleumUpdateMap } from "./monumentImages.js";

/** Walker type ids (walker/WalkerTypeIds.h: Laborer, Carpenter, StoneMason). */
const LABORER_TYPE = SledWalkerType.laborer;
const CARPENTER_TYPE = 79;
const STONEMASON_TYPE = 81;

/** Walker type to the work kind that mausoleumWorkTick reads. */
const WORKER_OF_TYPE = new Map([
  [LABORER_TYPE, MausoleumWorker.laborer],
  [STONEMASON_TYPE, MausoleumWorker.stoneMason],
  [CARPENTER_TYPE, MausoleumWorker.carpenter],
]);

/** Action states of the walkers that the mausoleum checks read (walker/WalkerActionIds.h). */
const Action = Object.freeze({
  onFerry: 6,
  waitingForFerry: 7,
  /* Carpenter and stonemason: going to the site, working; stonemason: waiting. */
  goingToSite: 9,
  carpenterWorking: 10,
  stonemasonWaiting: 10,
  stonemasonWorking: 11,
  laborerGoingToStorage: 15,
  laborerAtStorage: 16,
  laborerHaulingToMausoleum: 26,
  laborerReturningToMausoleum: 27,
  laborerWorkingMausoleum: 28,
});

/** Laborer actions of a laborer paired with a stonemason (native MausoleumCheckWorkForWalker partner test). */
const PARTNER_ACTIONS = Object.freeze(new Set([
  Action.onFerry, Action.waitingForFerry, Action.laborerGoingToStorage, Action.laborerAtStorage,
  Action.laborerHaulingToMausoleum,
]));

/** Kind classes (low byte of the part kind) that no walker works: the sprite-library blocks and two single parts. */
const IDLE_KINDS = Object.freeze(new Set([0, 1, 2, 3, 11, 13]));

/** Part kind bits: the block a part belongs to (mask) and the subtile group (mask) of a part, as native descriptor fields. */
const BLOCK_BITS = Object.freeze([
  { mask: 256, flag: MausoleumFlag.carpenterFirst, offset: 0 },
  { mask: 512, flag: MausoleumFlag.carpenterSecond, offset: 1 },
  { mask: 1024, flag: MausoleumFlag.carpenterThird, offset: 2 },
  { mask: 2048, flag: MausoleumFlag.carpenterFourth, offset: 3 },
]);
const BLOCK_MASK = 3840;
/** Subtile group of a part kind to the stage bits of its four subtiles and the bits of the group above (stonemason test). */
const SUBTILE_GROUPS = Object.freeze({
  4096: { low: 3, high: 768 },
  8192: { low: 12, high: 3072 },
  16384: { low: 48, high: 12288 },
  32768: { low: 192, high: 49152 },
});
const SUBTILE_MASK = 61440;
/** The four carpenter flags together (native test of 240 on the root flags). */
const ALL_CARPENTER_FLAGS = MausoleumFlag.carpenterFirst | MausoleumFlag.carpenterSecond
  | MausoleumFlag.carpenterThird | MausoleumFlag.carpenterFourth;
/** Block parts at the start of the mausoleum that are set done together when the root is fully done. */
const BLOCK_PART_COUNT = 4;

/**
 * Tells whether the walker that holds a mausoleum part still does the work (native MausoleumMonumentWorkerActive): a
 * carpenter or stonemason on its way, waiting or working, a laborer fetching, hauling or working. A held part whose walker is
 * gone or does something else is released.
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId mausoleum part id
 * @returns {boolean} true while an active walker holds the part
 */
export function mausoleumWorkerActive(state, buildingId) {
  const part = state.buildings[buildingId];
  if (part.buildingType !== BuildingType.Mausoleum || !part.monumentWorkerId) return false;
  const walker = state.walkers[part.monumentWorkerId];
  if (walker && walker.state !== WalkerState.Unused) {
    let action = walker.actionState;
    if (action === Action.onFerry || action === Action.waitingForFerry) action = walker.actionStateBeforeWait;
    if (walker.type === CARPENTER_TYPE && (action === Action.goingToSite || action === Action.carpenterWorking)) return true;
    if (walker.type === STONEMASON_TYPE
      && (action === Action.goingToSite || action === Action.stonemasonWaiting || action === Action.stonemasonWorking)) return true;
    if (walker.type === LABORER_TYPE
      && (action === Action.laborerGoingToStorage || action === Action.laborerAtStorage
        || (action >= Action.laborerHaulingToMausoleum && action <= Action.laborerWorkingMausoleum))) return true;
  }
  part.monumentWorkerId = 0;
  return false;
}

/**
 * Counts the walkers that work on the parts of a mausoleum (native MausoleumProgress worker pass with CountWorker): each
 * part whose worker is still active adds its carpenter, stonemason (and a waiting stonemason) or laborer. Parts whose
 * worker stopped are released, as in the native pass.
 * @param {Object} state city state with buildings and walkers
 * @param {number} rootId record id of part 0
 * @returns {{stonemasons: number, stonemasonsWaiting: number, laborers: number, carpenters: number}} the counts
 */
export function mausoleumWorkerCounts(state, rootId) {
  const counts = { stonemasons: 0, stonemasonsWaiting: 0, laborers: 0, carpenters: 0 };
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    const id = rootId + part;
    if (!state.buildings[id] || !mausoleumWorkerActive(state, id)) continue;
    const walker = state.walkers[state.buildings[id].monumentWorkerId];
    if (walker.type === CARPENTER_TYPE) counts.carpenters++;
    else if (walker.type === STONEMASON_TYPE) {
      if (walker.actionState === Action.stonemasonWaiting) counts.stonemasonsWaiting++;
      counts.stonemasons++;
    } else if (walker.type === LABORER_TYPE) counts.laborers++;
  }
  return counts;
}

/**
 * Road access tile of a mausoleum part: the part's own position (native MausoleumGetWorkTile), with the grid index of the
 * part's tile as the destination offset.
 * @param {Object} state city state with buildings and gridStart
 * @param {number} buildingId mausoleum part id
 * @returns {{x: number, y: number, gridOffset: number}} the tile
 */
export function mausoleumAccessTile(state, buildingId) {
  const tile = mausoleumWorkTile(state.buildings, buildingId);
  return { x: tile.x, y: tile.y, gridOffset: state.buildings[buildingId].gridOffset ?? mapTileGridIndex(tile.x, tile.y, state.gridStart ?? 0) };
}

/**
 * Redraws a part on the map after a stage change (native MausoleumUpdateMap), when the city has grids.
 * @param {Object} state city state with grids and the sprite slot context
 * @param {number} id part record id
 * @returns {void}
 */
function updatePartMap(state, id) {
  if (!state.grids?.images) return;
  mausoleumUpdateMap(state, state.grids, state.spriteSlotContext ?? state.lifecycleContext ?? null, id, state.cityOrientation ?? 0);
}

/**
 * Sends a walker to a part (native MausoleumSend): the action, the part's worker claim and the destination.
 * @param {Object} state city state
 * @param {number} buildingId mausoleum part id
 * @param {Object} walker walker record
 * @param {number} action action state to take
 * @returns {void}
 */
function sendToPart(state, buildingId, walker, action) {
  const tile = mausoleumAccessTile(state, buildingId);
  walker.actionState = action;
  state.buildings[buildingId].monumentWorkerId = walker.id;
  walker.destinationX = tile.x;
  walker.destinationY = tile.y;
  walker.destinationGridOffset = tile.gridOffset;
  walker.roamLength = 0;
}

/**
 * Checks, and with assign set claims, mausoleum work for a walker at one part (native MausoleumCheckWorkForWalker). Work on
 * a block part needs the first stage: a carpenter marks the block's flag, a stonemason lays a subtile after a laborer
 * brings a sandstone load, and a laborer raises single parts. When the root is fully done every block part is set done.
 * @param {Object} state city state with buildings, walkers, storages and grids
 * @param {number} buildingId mausoleum part id
 * @param {Object} walker laborer, carpenter or stonemason record
 * @param {boolean} assign true to claim the work and start the walker
 * @returns {boolean} true when the walker can work at the part
 */
export function mausoleumCheckWork(state, buildingId, walker, assign) {
  const buildings = state.buildings;
  const part = buildings[buildingId];
  const isLaborer = walker.type === LABORER_TYPE;
  const isCarpenter = walker.type === CARPENTER_TYPE;
  const isMason = walker.type === STONEMASON_TYPE;
  const rootId = buildingId - part.subtype;
  const flags = buildings[rootId].complexProgressFlags ?? 0;
  const lowDone = (flags & MausoleumFlag.lowDone) !== 0;
  const fullDone = (flags & MausoleumFlag.fullDone) !== 0;
  if (part.subtype === 0 && fullDone) {
    for (let k = 0; k < BLOCK_PART_COUNT; k++) {
      if (buildings[buildingId + k].monumentStage < MAUSOLEUM_DONE) {
        buildings[buildingId + k].monumentStage = MAUSOLEUM_DONE;
        updatePartMap(state, buildingId + k);
      }
    }
  }
  if (isCarpenter && ((flags & ALL_CARPENTER_FLAGS) === ALL_CARPENTER_FLAGS || !lowDone)) return false;
  const kind = MAUSOLEUM_PART_ROWS[part.subtype][3];
  if (IDLE_KINDS.has(kind & 255)) return false;
  const blockMask = kind & BLOCK_MASK;
  if (blockMask === 0 || (part.monumentStage ?? 0) < MausoleumStage.ground || fullDone) return singlePartCheck(state, buildingId, walker, assign, flags);
  const block = BLOCK_BITS.find((entry) => entry.mask === blockMask);
  if (!block) return false;
  if ((flags & block.flag) !== 0) {
    if (isCarpenter) return false;
  } else if (isMason && lowDone) {
    return false;
  }
  const targetId = rootId + block.offset;
  if (isLaborer) {
    if (!mausoleumWorkerActive(state, buildingId)) return false;
    const carrier = state.walkers[part.monumentWorkerId];
    if (carrier.type !== STONEMASON_TYPE || carrier.actionState !== Action.stonemasonWaiting) return false;
    const leadId = carrier.leadingWalkerId;
    if (leadId !== 0) {
      const lead = state.walkers[leadId];
      if (lead.state !== WalkerState.Unused && lead.type === LABORER_TYPE && PARTNER_ACTIONS.has(lead.actionState)
        && lead.leadingWalkerId === carrier.id) {
        return singlePartCheck(state, buildingId, walker, assign, flags);
      }
      carrier.leadingWalkerId = 0;
    }
    if (assign) {
      const source = findStoneSource(state, buildingId, ResourceId.Sandstone);
      if (!source) {
        walker.state = WalkerState.Dead;
        return true;
      }
      walker.carrierStockIndex = ResourceId.Sandstone;
      walker.carriedAmount = 0;
      walker.entertainmentBuildingId = source.id;
      walker.leadingWalkerId = carrier.id;
      walker.actionState = Action.laborerGoingToStorage;
      walker.waitTicks = 0;
      walker.destinationX = source.x;
      walker.destinationY = source.y;
      walker.destinationGridOffset = mapTileGridIndex(source.x, source.y, state.gridStart ?? 0);
      carrier.leadingWalkerId = walker.id;
    }
    return true;
  }
  if (isMason) {
    const group = SUBTILE_GROUPS[kind & SUBTILE_MASK];
    if (!group) return false;
    const stage = buildings[targetId].monumentStage ?? 0;
    if ((stage & group.low) === group.low && ((stage & group.high) === group.high || !lowDone)) return false;
  } else if (!isCarpenter) {
    return false;
  }
  if (mausoleumWorkerActive(state, buildingId)) return false;
  if (assign) sendToPart(state, buildingId, walker, Action.goingToSite);
  return true;
}

/**
 * The single-part check of the checker (native MausoleumCheckWorkForWalker, final check): only a laborer, on a part that is
 * not yet at the foundation stage and, at the ground stage, only once the whole run of single parts has started and the
 * block work is done. A claimed part is skipped. A laborer is sent to return to the mausoleum.
 * @param {Object} state city state
 * @param {number} buildingId mausoleum part id
 * @param {Object} walker walker record
 * @param {boolean} assign true to claim the work
 * @param {number} flags the root's complexProgressFlags
 * @returns {boolean} true when the laborer can raise the part
 */
function singlePartCheck(state, buildingId, walker, assign, flags) {
  if (walker.type !== LABORER_TYPE) return false;
  const stage = state.buildings[buildingId].monumentStage ?? 0;
  const startedFlag = (flags & MausoleumFlag.started) !== 0;
  const fullDone = (flags & MausoleumFlag.fullDone) !== 0;
  if (stage === MausoleumStage.foundation || (stage === MausoleumStage.ground && (!startedFlag || !fullDone))) return false;
  if (mausoleumWorkerActive(state, buildingId)) return false;
  if (assign) sendToPart(state, buildingId, walker, Action.laborerReturningToMausoleum);
  return true;
}

/**
 * First mausoleum part, in building order, that the walker can work (native MausoleumFindWorkForWalker): the part is claimed
 * and the walker started.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} walker laborer, carpenter or stonemason record
 * @returns {number} the part id, or 0 when there is no work
 */
export function mausoleumFindWork(state, walker) {
  const buildings = state.buildings ?? [];
  for (let id = 1; id < buildings.length; id++) {
    const part = buildings[id];
    if (part && part.state === BuildingState.InUse && part.buildingType === BuildingType.Mausoleum
      && mausoleumCheckWork(state, id, walker, true)) return id;
  }
  return 0;
}

/**
 * Work step of a walker at a mausoleum part (native BuilderMausoleumWork, MausoleumWalkerWorkTick): the walker takes the
 * done action when the step is finished.
 * @param {Object} state city state with buildings
 * @param {number} buildingId mausoleum part id
 * @param {Object} walker laborer, carpenter or stonemason record
 * @param {number} doneAction action state the walker takes when it is released
 * @returns {void}
 */
export function mausoleumWork(state, buildingId, walker, doneAction) {
  const kind = WORKER_OF_TYPE.get(walker.type);
  if (kind === undefined) {
    walker.actionState = doneAction;
    return;
  }
  const work = { type: kind, waitTicks: walker.waitTicks ?? 0 };
  const done = mausoleumWorkTick(state.buildings, buildingId, work, (id) => updatePartMap(state, id));
  walker.waitTicks = work.waitTicks;
  if (done) walker.actionState = doneAction;
}
