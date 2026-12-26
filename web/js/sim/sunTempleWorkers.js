/**
 * Sun temple work for the native walker machines: the job finder shared by the laborer, the stone mason and the carpenter,
 * the worker claim test and the work step. There is no web-only walker or delivery: the carpenters, stone masons and
 * laborers of their camps and guilds (laborerWalkers.js, monumentBuilders.js) call these functions where the native
 * walkers call their sun temple hooks, and the stone is fetched by a laborer and handed to the waiting stone mason.
 * Original owners: game/monuments/MonumentLaborerChecks.c (SunTempleCheckWorkForWalker, SunTempleFindWorkForLaborer),
 * game/monuments/Stages.c (SunTempleFindWorkForWalker, SunTempleAdvanceStage), game/monuments/ComplexProgress.c
 * (SunTempleMonumentWorkerActive), game/monuments/PyramidWorkers.c (SunTempleWalkerWorkTick) and
 * game/monuments/MonumentWorkSpots.c (SunTempleWalkerWorkTickSpot, spotWorkTick in monumentSpotWork.js).
 *
 * Flow: a walker's finder asks each in-use sun temple part in building order. The main part (kind 0) has work spots for
 * carpenters and stone masons that work from the part's tile. Every other part is first raised by a laborer, then a laborer
 * fetches sandstone for the stone mason waiting at the part, hands it over and the mason finishes the part.
 *
 * A part that changes its stage is drawn again on the map (SunTempleUpdateMap, redrawMonumentParts in monumentImages.js).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { SledWalkerType } from "./sledWalkers.js";
import { SUN_TEMPLE_PARTS } from "./monumentPlacement.js";
import { findStoneSource } from "./pyramidStoneSleds.js";
import { spotWorkTick } from "./monumentSpotWork.js";
import { redrawMonumentParts } from "./monumentImages.js";
import { MonumentSpotMode, monumentSpotStart } from "./monumentAnimation.js";
import { createCrtRandom } from "./random.js";
import { buildingIdsOf, typeGroup } from "./recordIndex.js";

/** Parts of the sun temples. */
const SUN_TEMPLE_SITES = typeGroup((type) => type === BuildingType.SunTemple);

/** Walker type ids (walker/WalkerTypeIds.h: Carpenter, StoneMason, Laborer). */
const LABORER_TYPE = SledWalkerType.laborer;
const CARPENTER_TYPE = 79;
const STONEMASON_TYPE = 81;

/** Action states of the walkers that the sun temple checks read (walker/WalkerActionIds.h). */
const Action = Object.freeze({
  onFerry: 6,
  waitingForFerry: 7,
  carpenterWorking: 10,
  /* Carpenter and stone mason: going to the site. */
  goingToSite: 9,
  stonemasonWaiting: 10,
  stonemasonWorking: 11,
  laborerGoingToStorage: 15,
  laborerAtStorage: 16,
  laborerHaulingToSunTemple: 23,
  laborerReturningToSunTemple: 24,
  laborerWorkingSunTemple: 25,
});

/** Laborer actions of a laborer paired with a stone mason (native SunFetch partner test: 6, 7, 15, 16 and 23). */
const PARTNER_ACTIONS = Object.freeze(new Set([
  Action.onFerry, Action.waitingForFerry, Action.laborerGoingToStorage, Action.laborerAtStorage,
  Action.laborerHaulingToSunTemple,
]));

/** Part kinds of the part table (SUN_TEMPLE_PARTS): main part, cornerstones, wall parts, column parts and special part. */
const Kind = Object.freeze({
  main: 0, cornerstone: 1, wallFirst: 2, wallLast: 7, columnFirst: 8, columnLast: 11, special: 12,
});

/** Flag bits of the root's complexProgressFlags that gate the build phases (native bits 0 to 5 of the root word). */
export const SunTempleFlag = Object.freeze({
  complete: 1, columnsStarted: 2, cornerstonesDone: 4, wallsDone: 8, columnsDone: 16, specialDone: 32,
});

/** Last stage of the main part: reaching it completes the temple and sets the complete flag (native 13). */
export const SUN_TEMPLE_COMPLETE_STAGE = 13;
/** Ticks a walker works on a part before its stage advances (native WorkTicks, the step runs on the 50th tick). */
const WORK_TICKS = 49;
/** Stage a part reaches when it is finished (native stage 2 of the cornerstone, wall and column parts). */
const PART_DONE_STAGE = 2;
/** Stage of the special part that sets the last flag. */
const SPECIAL_DONE_STAGE = 4;
/** Part count of the temple, and the number of table parts a flag scan covers. */
const PART_COUNT = SUN_TEMPLE_PARTS.length;

/**
 * Part kind of a sun temple part record.
 * @param {{subtype?: number}} part building record of a part
 * @returns {number} the kind of its row in the part table, or -1 when the row is missing
 */
function partKind(part) {
  return SUN_TEMPLE_PARTS[part.subtype ?? 0]?.kind ?? -1;
}

/**
 * Tells whether the walker that holds a sun temple part still does the work (native SunTempleMonumentWorkerActive): a
 * carpenter or stone mason on its way, waiting or working, a laborer fetching, hauling or working. A held part whose walker
 * is gone or does something else is released.
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId sun temple part id
 * @returns {boolean} true while an active walker holds the part
 */
export function sunTempleWorkerActive(state, buildingId) {
  const part = state.buildings[buildingId];
  if (!part.monumentWorkerId) return false;
  const walker = state.walkers[part.monumentWorkerId];
  if (walker && walker.state !== WalkerState.Unused) {
    let action = walker.actionState;
    if (action === Action.onFerry || action === Action.waitingForFerry) action = walker.actionStateBeforeWait;
    if (walker.type === CARPENTER_TYPE && (action === Action.goingToSite || action === Action.carpenterWorking)) return true;
    if (walker.type === STONEMASON_TYPE
      && (action === Action.goingToSite || action === Action.stonemasonWaiting || action === Action.stonemasonWorking)) return true;
    if (walker.type === LABORER_TYPE
      && (action === Action.laborerGoingToStorage || action === Action.laborerAtStorage
        || (action >= Action.laborerHaulingToSunTemple && action <= Action.laborerWorkingSunTemple))) return true;
  }
  part.monumentWorkerId = 0;
  return false;
}

/** Records of a sun temple that the progress pass walks (native SunTempleProgress loop of 100). */
const PROGRESS_RECORDS = 100;
/** Spot rows of the sun temple work spots (native SunTempleCountSpotWalkers 13). */
const SPOT_ROWS = 13;

/**
 * Counts the walkers on a sun temple (native SunTempleProgress worker pass with CountWorker and
 * SunTempleCountSpotWalkers): each part whose worker is still active adds its carpenter, stone mason (and a waiting one)
 * or laborer; the claimed work spots add their carpenters and stone masons. Parts whose worker stopped are released.
 * @param {Object} state city state with buildings, walkers and monumentAnimation.sunTemple
 * @param {number} buildingId id of any part record of the temple
 * @returns {{stonemasons: number, stonemasonsWaiting: number, laborers: number, carpenters: number}} report cells 7 to 10
 */
export function sunTempleWorkerCounts(state, buildingId) {
  const root = buildingId - (state.buildings[buildingId]?.subtype ?? 0);
  const counts = { stonemasons: 0, stonemasonsWaiting: 0, laborers: 0, carpenters: 0 };
  for (let part = 0; part < PROGRESS_RECORDS; part++) {
    const id = root + part;
    if (!state.buildings[id] || !sunTempleWorkerActive(state, id)) continue;
    const walker = state.walkers[state.buildings[id].monumentWorkerId];
    if (walker.type === CARPENTER_TYPE) counts.carpenters++;
    else if (walker.type === STONEMASON_TYPE) {
      if (walker.actionState === Action.stonemasonWaiting) counts.stonemasonsWaiting++;
      counts.stonemasons++;
    } else if (walker.type === LABORER_TYPE) counts.laborers++;
  }
  for (const entry of (state.monumentAnimation?.sunTemple ?? []).slice(0, SPOT_ROWS)) {
    if (entry.spot.walkerId === 0) continue;
    if (entry.aux === CARPENTER_TYPE) counts.carpenters++;
    else if (entry.aux === STONEMASON_TYPE) counts.stonemasons++;
  }
  return counts;
}

/**
 * Whether a work spot of a stage is free for a worker type (native SunTempleHasFreeSpotForType).
 * @param {Object} state city state with monumentAnimation.sunTemple
 * @param {number} workerType walker type
 * @param {number} stage stage of the main part
 * @returns {boolean} true when a free spot with work left exists
 */
export function sunTempleHasFreeSpot(state, workerType, stage) {
  return (state.monumentAnimation?.sunTemple ?? []).slice(0, SPOT_ROWS).some((entry) => entry.spot.walkerId === 0
    && entry.tag === stage && entry.aux === workerType && entry.spot.workRemaining > 0);
}

/**
 * Advances the main part one stage (native SunTempleAdvanceStage): nothing happens at the last stage, and reaching it sets
 * the complete flag.
 * @param {Array<Object>} buildings building records
 * @param {number} buildingId main part id
 * @returns {void}
 */
export function sunTempleAdvanceStage(buildings, buildingId) {
  const part = buildings[buildingId];
  if (part.monumentStage >= SUN_TEMPLE_COMPLETE_STAGE) return;
  part.monumentStage += 1;
  if (part.monumentStage === SUN_TEMPLE_COMPLETE_STAGE) part.complexProgressFlags = (part.complexProgressFlags ?? 0) | SunTempleFlag.complete;
}

/**
 * Finds a free work spot of the part's stage bound to the walker type (native SunTempleFindWorkForWalker).
 * @param {Object} state city state with buildings and monumentAnimation
 * @param {number} buildingId sun temple main part id
 * @param {Object} walker walker record
 * @returns {number} the part id when a spot with work left is free, else 0
 */
export function sunTempleFindSpotWork(state, buildingId, walker) {
  const phase = state.buildings[buildingId].monumentStage;
  const bindings = state.monumentAnimation?.sunTemple ?? [];
  const free = bindings.some((entry) => entry.spot.walkerId === 0 && entry.tag === phase && entry.aux === walker.type
    && entry.spot.workRemaining > 0);
  return free ? buildingId : 0;
}

/**
 * Sends a walker to a part (native SunSend): the action, the part's worker claim and the destination at the part's road
 * access with the part's tile as the destination offset.
 * @param {Object} state city state
 * @param {number} buildingId sun temple part id
 * @param {Object} walker walker record
 * @param {number} action action state to take
 * @param {boolean} clearWait true to clear the wait ticks
 * @returns {void}
 */
function sendToPart(state, buildingId, walker, action, clearWait) {
  const part = state.buildings[buildingId];
  walker.actionState = action;
  part.monumentWorkerId = walker.id;
  walker.destinationX = part.roadAccessX;
  walker.destinationY = part.roadAccessY;
  walker.destinationGridOffset = part.gridOffset;
  walker.roamLength = 0;
  if (clearWait) walker.waitTicks = 0;
}

/**
 * The laborer's fetch of sandstone for the part's carrier (native SunFetch): the part must be held by an active walker; a
 * carrier that already has an active paired laborer needs none. With assign the laborer is paired with the carrier and sent
 * to the nearest yard holding a load, and dies when there is none.
 * @param {Object} state city state with buildings, walkers, storages and grids
 * @param {number} buildingId sun temple part id
 * @param {Object} walker laborer record
 * @param {boolean} assign true to claim the work and start the walker
 * @param {boolean} preferRoads true to walk on roads where possible (native special part terrain use)
 * @returns {boolean} true when the laborer has work at the part
 */
function laborerFetch(state, buildingId, walker, assign, preferRoads) {
  if (!sunTempleWorkerActive(state, buildingId)) return false;
  const carrier = state.walkers[state.buildings[buildingId].monumentWorkerId];
  if (carrier.leadingWalkerId !== 0) {
    const lead = state.walkers[carrier.leadingWalkerId];
    if (lead.state !== WalkerState.Unused && lead.type === LABORER_TYPE && PARTNER_ACTIONS.has(lead.actionState)
      && lead.leadingWalkerId === carrier.id) return false;
    carrier.leadingWalkerId = 0;
  }
  if (!assign) return true;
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
  if (preferRoads) walker.terrainUsage = ROAD_TERRAIN_USAGE;
  carrier.leadingWalkerId = walker.id;
  return true;
}

/** Terrain use "prefer roads" the special part sets on its fetching laborer (native TerrainUsagePreferRoads). */
const ROAD_TERRAIN_USAGE = 3;
/** Stage values of a part's work: not started, and the state in which the stone mason works. */
const STAGE_NONE = 0;
const STAGE_RAISED = 1;

/**
 * The start rule of a part that is not raised yet (native SunStart): a laborer raises the part from stage 0.
 * @param {Object} state city state
 * @param {number} buildingId sun temple part id
 * @param {Object} walker walker record
 * @param {boolean} assign true to claim the work and start the walker
 * @param {boolean} isLaborer whether the walker is a laborer
 * @returns {boolean} true when the laborer can raise the part
 */
function startPart(state, buildingId, walker, assign, isLaborer) {
  if (state.buildings[buildingId].monumentStage !== STAGE_NONE || !isLaborer || sunTempleWorkerActive(state, buildingId)) return false;
  if (assign) sendToPart(state, buildingId, walker, Action.laborerReturningToSunTemple, false);
  return true;
}

/**
 * The carrier-or-fetch rule once the phase flag is set (native SunCarrierOrFetch): a stone mason goes to a part nobody
 * holds; a laborer fetches stone for the mason that holds it.
 * @param {Object} state city state
 * @param {number} buildingId sun temple part id
 * @param {Object} walker walker record
 * @param {boolean} assign true to claim the work and start the walker
 * @param {boolean} isLaborer whether the walker is a laborer
 * @param {boolean} preferRoads true for the special part
 * @returns {boolean} true when the walker has work at the part
 */
function carrierOrFetch(state, buildingId, walker, assign, isLaborer, preferRoads) {
  if (!isLaborer) {
    if (sunTempleWorkerActive(state, buildingId) || walker.type !== STONEMASON_TYPE) return false;
    if (assign) sendToPart(state, buildingId, walker, Action.goingToSite, false);
    return true;
  }
  return laborerFetch(state, buildingId, walker, assign, preferRoads);
}

/**
 * Checks, and with assign claims, sun temple work for a walker at one part (native SunTempleCheckWorkForWalker). The main
 * part has spots for carpenters and stone masons. A cornerstone, wall or special part is raised by a laborer and then
 * finished by a stone mason with a fetched load, once the phase flags of the root allow it; a column part is raised by
 * a laborer alone.
 * @param {Object} state city state with buildings, walkers, storages, grids and monumentAnimation
 * @param {number} buildingId sun temple part id
 * @param {Object} walker laborer, carpenter or stone mason record
 * @param {boolean} assign true to claim the work and start the walker
 * @returns {boolean} true when the walker can work at the part
 */
export function sunTempleCheckWork(state, buildingId, walker, assign) {
  const part = state.buildings[buildingId];
  const isLaborer = walker.type === LABORER_TYPE;
  const bits = state.buildings[buildingId - part.subtype].complexProgressFlags ?? 0;
  const phase = part.monumentStage;
  const kind = partKind(part);
  if (kind === Kind.main) {
    if (sunTempleWorkerActive(state, buildingId) || sunTempleFindSpotWork(state, buildingId, walker) === 0) return false;
    if (!assign) return true;
    if (walker.type === CARPENTER_TYPE) walker.actionState = Action.carpenterWorking;
    else if (walker.type === STONEMASON_TYPE) walker.actionState = Action.stonemasonWorking;
    sendToPart(state, buildingId, walker, walker.actionState, true);
    return true;
  }
  if (kind >= Kind.cornerstone && kind <= Kind.wallLast) {
    const flag = kind === Kind.cornerstone ? (bits & SunTempleFlag.complete) : (bits & SunTempleFlag.cornerstonesDone);
    if (flag === 0 || phase === STAGE_NONE) return startPart(state, buildingId, walker, assign, isLaborer);
    if (phase !== STAGE_RAISED) return false;
    return carrierOrFetch(state, buildingId, walker, assign, isLaborer, false);
  }
  if (kind >= Kind.columnFirst && kind <= Kind.columnLast) {
    if (!isLaborer || sunTempleWorkerActive(state, buildingId)) return false;
    if ((bits & SunTempleFlag.columnsStarted) === 0) {
      if (phase !== STAGE_NONE) return false;
    } else if ((bits & SunTempleFlag.complete) === 0 || phase !== STAGE_RAISED) {
      return false;
    }
    if (assign) sendToPart(state, buildingId, walker, Action.laborerReturningToSunTemple, false);
    return true;
  }
  if (kind === Kind.special) {
    if ((bits & SunTempleFlag.columnsDone) === 0 || (bits & SunTempleFlag.wallsDone) === 0 || phase === STAGE_NONE) {
      return startPart(state, buildingId, walker, assign, isLaborer);
    }
    if (phase !== 1 && phase !== 2 && phase !== 3) return false;
    return carrierOrFetch(state, buildingId, walker, assign, isLaborer, true);
  }
  return false;
}

/**
 * First sun temple part, in building order, that the walker can work (native SunTempleFindWorkForLaborer, used by every
 * walker type): the part is claimed and the walker started.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} walker laborer, carpenter or stone mason record
 * @returns {number} the part id, or 0 when there is no work
 */
export function sunTempleFindWork(state, walker) {
  const buildings = state.buildings;
  for (const id of buildingIdsOf(state, SUN_TEMPLE_SITES)) {
    const part = buildings[id];
    if (part && part.state === BuildingState.InUse && part.buildingType === BuildingType.SunTemple
      && sunTempleCheckWork(state, id, walker, true)) return id;
  }
  return 0;
}

/**
 * Sets one flag bit on the root part of a sun temple.
 * @param {Array<Object>} buildings building records
 * @param {number} rootId root part id
 * @param {number} flag a SunTempleFlag value
 * @returns {void}
 */
function setRootFlag(buildings, rootId, flag) {
  buildings[rootId].complexProgressFlags = (buildings[rootId].complexProgressFlags ?? 0) | flag;
}

/**
 * Work step of a walker at a sun temple part (native SunTempleWalkerWorkTick). On the main part the walker works a spot. On
 * another part it works WORK_TICKS ticks and then the part's stage advances, which may set a flag of the root; the part's
 * worker claim is released and the walker takes the done action.
 * @param {Object} state city state with buildings, walkers and monumentAnimation
 * @param {number} buildingId sun temple part id
 * @param {Object} walker laborer, carpenter or stone mason record
 * @param {number} doneAction action state the walker takes when it is released
 * @returns {void}
 */
export function sunTempleWork(state, buildingId, walker, doneAction) {
  const buildings = state.buildings;
  const part = buildings[buildingId];
  const kind = partKind(part);
  const stage = part.monumentStage;
  if (kind < Kind.main || kind > Kind.special) return;
  if (kind === Kind.main) {
    spotWorkTick(state, walker, {
      bindings: state.monumentAnimation?.sunTemple ?? [], stage, doneAction,
      advance: () => {
        sunTempleAdvanceStage(buildings, buildingId);
        redrawMonumentParts(state, buildingId);
      },
    });
    return;
  }
  if (kind === Kind.cornerstone && walker.waitTicks < 0) walker.waitTicks = 0;
  walker.waitTicks += 1;
  if (walker.waitTicks <= WORK_TICKS) return;
  part.monumentStage = stage + 1;
  redrawMonumentParts(state, buildingId);
  const rootId = buildingId - part.subtype;
  if (kind === Kind.cornerstone) {
    if (part.monumentStage === PART_DONE_STAGE) setRootFlag(buildings, rootId, SunTempleFlag.cornerstonesDone);
  } else if (kind <= Kind.wallLast) {
    if (part.monumentStage === PART_DONE_STAGE) {
      let index = 0;
      for (; index < PART_COUNT; index++) {
        const other = SUN_TEMPLE_PARTS[index].kind;
        if (other >= Kind.wallFirst && other <= Kind.wallLast && buildings[rootId + index].monumentStage < PART_DONE_STAGE) break;
      }
      if (index === PART_COUNT) setRootFlag(buildings, rootId, SunTempleFlag.wallsDone);
    }
  } else if (kind <= Kind.columnLast) {
    let started = true;
    let finished = true;
    for (let index = 0; index < PART_COUNT; index++) {
      const other = SUN_TEMPLE_PARTS[index].kind;
      if (other >= Kind.columnFirst && other <= Kind.columnLast) {
        if (buildings[rootId + index].monumentStage === 0) started = false;
        if (buildings[rootId + index].monumentStage < PART_DONE_STAGE) finished = false;
      }
    }
    if (started) setRootFlag(buildings, rootId, SunTempleFlag.columnsStarted);
    if (finished) setRootFlag(buildings, rootId, SunTempleFlag.columnsDone);
  } else if (part.monumentStage === SPECIAL_DONE_STAGE) {
    setRootFlag(buildings, rootId, SunTempleFlag.specialDone);
  }
  part.monumentWorkerId = 0;
  walker.actionState = doneAction;
}

/**
 * Starts the work spots of a new sun temple from the scene table values (native SunTempleResetWorkSpots): every spot is
 * released, started idle with the CRT random (native MonumentSpotStart) and gets its initial work.
 * @param {{monumentAnimation?: {sunTemple?: Array<Object>}}} state city state
 * @returns {void}
 */
export function resetSunTempleSpots(state) {
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  for (const entry of state.monumentAnimation?.sunTemple ?? []) {
    entry.spot.walkerId = 0;
    entry.spot.walkerAction = 0;
    monumentSpotStart(entry.spot, MonumentSpotMode.idle, state.monumentAnimation.scripts ?? [], state.crtRandom);
    entry.spot.workRemaining = entry.initialWorkRemaining;
  }
}
