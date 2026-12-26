/**
 * Work checks of the library, the Caesareum and the lighthouse for the native walker machines (native
 * game/monuments/MonumentMaterialChecks.c: LibraryCheckWorkForWalker, CaesareumCheckWorkForWalker and
 * LighthouseCheckWorkForWalker, game/monuments/BaseProgress.c: the three MonumentWorkerActive wrappers, and the
 * building finders of game/monuments/Stages.c). There is no web-only walker or delivery: the carpenters, stone masons and
 * laborers of their guilds and camps (monumentBuilders.js, laborerWalkers.js) call these functions where the native
 * walkers call their monument hooks.
 *
 * Flow: a carpenter or stone mason is sent to the work site of the monument (the part holding the monument's worker
 * claim). A stone mason waits there for a laborer, who fetches a load from a storage yard for it (counted haul: every
 * mode-th load restarts the waiting mason, see monumentStageWork.js). The library first needs every part raised by a laborer.
 *
 * The native check object of the three kinds reads two virtual hooks of the monument object: the part kind table (the
 * kind of each part row) and slot 24 (the monument's worker-active function, called with the building id). Both are the
 * table rows and the worker-active function of the same kind here.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { SledWalkerType } from "./sledWalkers.js";
import { LIBRARY_PARTS, LIGHTHOUSE_PARTS } from "./monumentPlacement.js";
import { monumentPartTable } from "./projectionRecords.js";
import { findStoneSource } from "./pyramidStoneSleds.js";
import { buildingIdsOf, typeGroup } from "./recordIndex.js";

/** Parts of the monuments whose job finders share one search, by building type. */
const WORK_PARTS = Object.freeze({
  [BuildingType.AlexandriaLibrary]: typeGroup((type) => type === BuildingType.AlexandriaLibrary),
  [BuildingType.Caesareum]: typeGroup((type) => type === BuildingType.Caesareum),
  [BuildingType.Lighthouse]: typeGroup((type) => type === BuildingType.Lighthouse),
});

/** Walker type ids (walker/WalkerTypeIds.h: Carpenter, StoneMason, Laborer). */
const CARPENTER_TYPE = 79;
const STONEMASON_TYPE = 81;
const LABORER_TYPE = SledWalkerType.laborer;

/** Action states the checks read or write (walker/WalkerActionIds.h). */
const Action = Object.freeze({
  onFerry: 6,
  waitingForFerry: 7,
  /* Carpenter and stone mason: going to the site, and the carpenter's working state. */
  goingToSite: 9,
  carpenterWorking: 10,
  /* Stone mason: waiting for a load, working. */
  stonemasonWaiting: 10,
  stonemasonWorking: 11,
  laborerGoingToStorage: 15,
  laborerAtStorage: 16,
  haulingToLibrary: 31,
  returningToLibrary: 32,
  workingLibrary: 33,
  haulingToCaesareum: 34,
  haulingToLighthouse: 35,
});

/** Library stage values: raised (every part prepared) and building (the part is worked by masons and carpenters). */
const LIBRARY_PREPARED_STAGE = 2;
const LIBRARY_BUILDING_STAGE = 3;
/** Highest part kind of a library part row (native LibraryKindLimit). */
const LIBRARY_KIND_LIMIT = 24;
/** Offset added to the library target id for the destination building a library worker stores (native 15). */
const LIBRARY_DESTINATION_OFFSET = 15;
/** Library stages whose material is copper (native 16 to 19); all other stages take marble. */
const LIBRARY_COPPER_FIRST = 16;
const LIBRARY_COPPER_LAST = 19;
/** Caesareum root stage whose material is granite (native 18); all other stages take marble. */
const CAESAREUM_GRANITE_STAGE = 18;

/** Part kind of each part row of the three monuments (native part descriptor kind field). */
const LIBRARY_KINDS = Object.freeze(LIBRARY_PARTS.map((part) => part.kind));
const CAESAREUM_KINDS = Object.freeze(monumentPartTable("caesareum").map((part) => part.kind));
const LIGHTHOUSE_KINDS = Object.freeze(LIGHTHOUSE_PARTS.map((part) => part.kind));

/**
 * The shared worker-active test of the library, the Caesareum and the lighthouse (native MonumentWorkerActive in BaseProgress.c):
 * the worker that holds the monument's claim must still do the work of its type. A claim of a missing walker or of another
 * walker type is released. A laborer counts while it fetches or hauls (the monument's own actions).
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId part id
 * @param {number[]} laborerActions laborer actions of this monument besides going to and being at the storage
 * @param {boolean} adjustToMain true to ask the main part once the stage is above two (library only)
 * @returns {boolean} true while an active worker holds the claim
 */
function monumentWorkerActive(state, buildingId, laborerActions, adjustToMain) {
  const buildings = state.buildings;
  let id = buildingId;
  if (adjustToMain && buildings[id].monumentStage > 2) id -= buildings[id].subtype;
  const holder = buildings[id];
  const walkerId = holder.monumentWorkerId;
  if (!walkerId) return false;
  const walker = state.walkers[walkerId];
  if (!walker || walker.state === WalkerState.Unused) {
    holder.monumentWorkerId = 0;
    return false;
  }
  let action = walker.actionState;
  if (action === Action.onFerry || action === Action.waitingForFerry) action = walker.actionStateBeforeWait;
  if (walker.type === CARPENTER_TYPE) return action === Action.goingToSite || action === Action.carpenterWorking;
  if (walker.type === STONEMASON_TYPE) {
    return action === Action.goingToSite || action === Action.stonemasonWorking || action === Action.stonemasonWaiting;
  }
  if (walker.type === LABORER_TYPE) {
    return action === Action.laborerGoingToStorage || action === Action.laborerAtStorage || laborerActions.includes(action);
  }
  holder.monumentWorkerId = 0;
  return false;
}

/**
 * Library worker-active test (native LibraryMonumentWorkerActive).
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId library part id
 * @returns {boolean} true while an active worker holds the claim
 */
export function libraryWorkerActive(state, buildingId) {
  return monumentWorkerActive(state, buildingId, [Action.haulingToLibrary, Action.returningToLibrary, Action.workingLibrary], true);
}

/**
 * Caesareum worker-active test (native CaesareumMonumentWorkerActive).
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId Caesareum part id
 * @returns {boolean} true while an active worker holds the claim
 */
export function caesareumWorkerActive(state, buildingId) {
  return monumentWorkerActive(state, buildingId, [Action.haulingToCaesareum], false);
}

/**
 * Lighthouse worker-active test (native LighthouseMonumentWorkerActive).
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId lighthouse part id
 * @returns {boolean} true while an active worker holds the claim
 */
export function lighthouseWorkerActive(state, buildingId) {
  return monumentWorkerActive(state, buildingId, [Action.haulingToLighthouse], false);
}

/**
 * Tells whether a free work spot of the monument's phase is bound to the walker type (native MonumentFindWorkForWalker):
 * the phase is the stage of the asked part, a spot must be unheld with work left.
 * @param {Array<{spot: Object, tag: number, aux: number}> | undefined} bindings spot bindings of the monument group
 * @param {number} phase monument stage of the asked part
 * @param {number} walkerType walker type id
 * @returns {boolean} true when such a spot exists
 */
export function monumentHasFreeSpot(bindings, phase, walkerType) {
  return (bindings ?? []).some((entry) => entry.spot.walkerId === 0 && entry.tag === phase && entry.aux === walkerType
    && entry.spot.workRemaining > 0);
}

/**
 * The carrier test of the laborer's material fetch (native CarrierReady): the partner must be a stone mason that waits.
 * A partner that already leads an active laborer needs none; a stale lead link is cleared.
 * @param {Object} state city state with walkers
 * @param {number} partnerId walker id of the monument's worker claim
 * @param {number} busyAction laborer action of the monument's haul that also counts as busy
 * @returns {boolean} true when the partner waits for a laborer
 */
function carrierReady(state, partnerId, busyAction) {
  const partner = state.walkers[partnerId];
  if (!partner || partner.type !== STONEMASON_TYPE || partner.actionState !== Action.stonemasonWaiting) return false;
  const leadId = partner.leadingWalkerId;
  if (leadId !== 0) {
    const lead = state.walkers[leadId];
    const action = lead?.actionState;
    if (lead && lead.state !== WalkerState.Unused && lead.type === LABORER_TYPE
      && (action === Action.onFerry || action === Action.waitingForFerry || action === Action.laborerGoingToStorage
        || action === Action.laborerAtStorage || action === busyAction) && lead.leadingWalkerId === partnerId) return false;
    partner.leadingWalkerId = 0;
  }
  return true;
}

/**
 * Sends a laborer to the nearest yard that holds a load of the resource, for the waiting carrier (native FetchMaterial);
 * without a source the laborer is removed. Both outcomes report success. Only the destination tile is written; the
 * destination offset of the laborer keeps its old value.
 * @param {Object} state city state with buildings, walkers, storages and gridStart
 * @param {number} buildingId part id the load is for
 * @param {Object} walker laborer record
 * @param {number} partnerId walker id of the waiting carrier
 * @param {number} resource ResourceId value to fetch
 * @returns {boolean} always true
 */
function fetchMaterial(state, buildingId, walker, partnerId, resource) {
  const source = findStoneSource(state, buildingId, resource);
  if (!source) {
    walker.state = WalkerState.Dead;
    return true;
  }
  walker.carrierStockIndex = resource;
  walker.carriedAmount = 0;
  walker.entertainmentBuildingId = source.id;
  walker.leadingWalkerId = partnerId;
  walker.actionState = Action.laborerGoingToStorage;
  walker.waitTicks = 0;
  walker.destinationX = source.x;
  walker.destinationY = source.y;
  state.walkers[partnerId].leadingWalkerId = walker.id;
  return true;
}

/**
 * Sends a carpenter or stone mason to the work site (native SendWorker): a carpenter or mason starts to go to the site, the
 * site holds the walker's claim and the destination is the site's road access with the site's tile as destination offset.
 * @param {Object} walker walker record
 * @param {Object} site site part record
 * @returns {void}
 */
function sendWorker(walker, site) {
  if (walker.type === CARPENTER_TYPE || walker.type === STONEMASON_TYPE) walker.actionState = Action.goingToSite;
  site.monumentWorkerId = walker.id;
  walker.destinationX = site.roadAccessX;
  walker.destinationY = site.roadAccessY;
  walker.destinationGridOffset = site.gridOffset;
  walker.roamLength = 0;
  walker.waitTicks = 0;
}

/**
 * Checks, and with assign claims, library work for a walker at one part (native LibraryCheckWorkForWalker). Before the
 * building stage a laborer raises each part; afterwards a laborer fetches material for the stone mason that waits at the
 * main part, and masons and carpenters work the spots of the stage.
 * @param {Object} state city state with buildings, walkers, storages and the library spot group in monumentAnimation
 * @param {number} buildingId library part id
 * @param {Object} walker laborer, carpenter or stone mason record
 * @param {boolean} assign true to claim the work and start the walker
 * @returns {boolean} true when the walker can work at the part
 */
export function libraryCheckWork(state, buildingId, walker, assign) {
  const buildings = state.buildings;
  const part = buildings[buildingId];
  const targetId = part.monumentStage >= LIBRARY_BUILDING_STAGE ? buildingId - part.subtype : buildingId;
  const target = buildings[targetId];
  const kind = LIBRARY_KINDS[target.subtype] ?? -1;
  if (kind < 0 || kind > LIBRARY_KIND_LIMIT) return false;
  if (walker.type === LABORER_TYPE) {
    if (target.monumentStage < LIBRARY_PREPARED_STAGE) {
      if (target.monumentWorkerId !== 0) return false;
      if (assign) {
        target.monumentWorkerId = walker.id;
        walker.actionState = Action.returningToLibrary;
        walker.entertainmentBuildingId = targetId;
        walker.destinationX = part.roadAccessX;
        walker.destinationY = part.roadAccessY;
        walker.destinationGridOffset = part.gridOffset;
        walker.waitTicks = 0;
        walker.roamLength = 0;
      }
      return true;
    }
    if (target.monumentStage < LIBRARY_BUILDING_STAGE || !libraryWorkerActive(state, buildingId)) return false;
    const partnerId = target.monumentWorkerId;
    const stage = target.monumentStage;
    if (!carrierReady(state, partnerId, Action.haulingToLibrary)) return false;
    if (!assign) return true;
    const copper = stage >= LIBRARY_COPPER_FIRST && stage <= LIBRARY_COPPER_LAST;
    return fetchMaterial(state, buildingId, walker, partnerId, copper ? ResourceId.Copper : ResourceId.Marble);
  }
  if (libraryWorkerActive(state, buildingId) || target.monumentStage < LIBRARY_BUILDING_STAGE
    || !monumentHasFreeSpot(state.monumentAnimation?.library, part.monumentStage, walker.type)) return false;
  if (assign) {
    walker.entertainmentBuildingId = targetId + LIBRARY_DESTINATION_OFFSET;
    sendWorker(walker, target);
  }
  return true;
}

/**
 * Shared body of the Caesareum and lighthouse checks (native CheckPartWork): only the part of kind 0 is worked. A laborer
 * fetches material for the waiting stone mason of the part; every other walker takes the monument's free spot.
 * @param {Object} state city state
 * @param {number} buildingId part id
 * @param {Object} walker laborer, carpenter or stone mason record
 * @param {boolean} assign true to claim the work and start the walker
 * @param {{kinds: ReadonlyArray<number>, active: Function, busyAction: number, group: string, rootStageGranite: boolean}} kind
 *   the monument's part kinds, worker-active test, busy haul action, spot group and whether its root stage picks granite
 * @returns {boolean} true when the walker can work at the part
 */
function checkPartWork(state, buildingId, walker, assign, kind) {
  const buildings = state.buildings;
  const part = buildings[buildingId];
  if (kind.kinds[part.subtype] !== 0) return false;
  if (walker.type === LABORER_TYPE) {
    const partnerId = part.monumentWorkerId;
    if (!kind.active(state, buildingId) || !carrierReady(state, partnerId, kind.busyAction)) return false;
    if (!assign) return true;
    const granite = kind.rootStageGranite && buildings[buildingId - part.subtype].monumentStage === CAESAREUM_GRANITE_STAGE;
    return fetchMaterial(state, buildingId, walker, partnerId, granite ? ResourceId.Granite : ResourceId.Marble);
  }
  if (kind.active(state, buildingId)) return false;
  if (!monumentHasFreeSpot(state.monumentAnimation?.[kind.group], part.monumentStage, walker.type)) return false;
  if (assign) sendWorker(walker, part);
  return true;
}

/** Caesareum description of the shared check (the busy laborer action is the Caesareum haul). */
const CAESAREUM_CHECK = Object.freeze({
  kinds: CAESAREUM_KINDS, active: caesareumWorkerActive, busyAction: Action.haulingToCaesareum, group: "caesareum",
  rootStageGranite: true,
});
/** Lighthouse description of the shared check (the busy laborer action is the lighthouse haul). */
const LIGHTHOUSE_CHECK = Object.freeze({
  kinds: LIGHTHOUSE_KINDS, active: lighthouseWorkerActive, busyAction: Action.haulingToLighthouse, group: "lighthouse",
  rootStageGranite: false,
});

/**
 * Checks, and with assign claims, Caesareum work for a walker at one part (native CaesareumCheckWorkForWalker): the root
 * stage 18 fetches granite, every other stage marble.
 * @param {Object} state city state
 * @param {number} buildingId Caesareum part id
 * @param {Object} walker laborer, carpenter or stone mason record
 * @param {boolean} assign true to claim the work and start the walker
 * @returns {boolean} true when the walker can work at the part
 */
export function caesareumCheckWork(state, buildingId, walker, assign) {
  return checkPartWork(state, buildingId, walker, assign, CAESAREUM_CHECK);
}

/**
 * Checks, and with assign claims, lighthouse work for a walker at one part (native LighthouseCheckWorkForWalker): the
 * laborer always fetches marble.
 * @param {Object} state city state
 * @param {number} buildingId lighthouse part id
 * @param {Object} walker laborer, carpenter or stone mason record
 * @param {boolean} assign true to claim the work and start the walker
 * @returns {boolean} true when the walker can work at the part
 */
export function lighthouseCheckWork(state, buildingId, walker, assign) {
  return checkPartWork(state, buildingId, walker, assign, LIGHTHOUSE_CHECK);
}

/**
 * The first in-use building of a type, in building order, that the check accepts and claims for the walker (native
 * MonumentFindBuildingForWalker with the monument's check).
 * @param {Object} state city state with buildings
 * @param {number} buildingType BuildingType value of the monument
 * @param {Object} walker laborer, carpenter or stone mason record
 * @param {(state: Object, id: number, walker: Object, assign: boolean) => boolean} check the monument check
 * @returns {number} the building id, or 0 when no part has work
 */
function findBuildingForWalker(state, buildingType, walker, check) {
  const buildings = state.buildings;
  for (const id of buildingIdsOf(state, WORK_PARTS[buildingType])) {
    const part = buildings[id];
    if (part && part.state === BuildingState.InUse && part.buildingType === buildingType && check(state, id, walker, true)) return id;
  }
  return 0;
}

/**
 * Library job finder (native LibraryFindBuildingForWalker).
 * @param {Object} state city state
 * @param {Object} walker laborer, carpenter or stone mason record
 * @returns {number} the claimed part id, or 0
 */
export function libraryFindWork(state, walker) {
  return findBuildingForWalker(state, BuildingType.AlexandriaLibrary, walker, libraryCheckWork);
}

/**
 * Caesareum job finder (native CaesareumFindBuildingForWalker).
 * @param {Object} state city state
 * @param {Object} walker laborer, carpenter or stone mason record
 * @returns {number} the claimed part id, or 0
 */
export function caesareumFindWork(state, walker) {
  return findBuildingForWalker(state, BuildingType.Caesareum, walker, caesareumCheckWork);
}

/**
 * Lighthouse job finder (native LighthouseFindBuildingForWalker).
 * @param {Object} state city state
 * @param {Object} walker laborer, carpenter or stone mason record
 * @returns {number} the claimed part id, or 0
 */
export function lighthouseFindWork(state, walker) {
  return findBuildingForWalker(state, BuildingType.Lighthouse, walker, lighthouseCheckWork);
}
