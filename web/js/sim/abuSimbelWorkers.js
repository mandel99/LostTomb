/**
 * Abu Simbel work for the native walker machines (native game/monuments/MonumentLaborerChecks.c:
 * AbuSimbelCheckWorkerAssignment, AbuSimbelFindBuildingForWalker, AbuSimbelFindWorkForLaborer; BaseProgress.c:
 * AbuSimbelMonumentWorkerActive; AbuSimbelWork.c: AbuSimbelWalkerWorkTickSpot). Only carpenters and stone masons work
 * Abu Simbel; they work its spots from the root part, one stage at a time (stage table in seededMonumentWork.js).
 *
 * Open point of the native source: the shared spot finder (native MonumentFindWorkForWalker, Stages.c) takes the phase from
 * monumentStage of the asked part, while the Abu Simbel stage counter and its spot tags live in abuSimbelStage of the root
 * (the part stages only run 0 to 9, the spot tags 0 to 55). The Abu Simbel finder here uses the root's abuSimbelStage; the
 * native function could not be re-checked against the executable in this session. C source to check against the executable:
 * game/monuments/Stages.c, static MonumentFindWorkForWalker, line 905 (const int32_t phase = buildings[buildingId].monumentStage),
 * reached for Abu Simbel through AbuSimbelFindWorkForWalker.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { monumentPartTable } from "./projectionRecords.js";
import { monumentHasFreeSpot } from "./monumentMaterialChecks.js";
import { MonumentSpotMode, monumentSpotStart } from "./monumentAnimation.js";
import { createCrtRandom } from "./random.js";
import { ABU_SIMBEL_PARTS, checkSeededStageDone } from "./seededMonumentWork.js";
import { redrawMonumentParts } from "./monumentImages.js";
import { buildingIdsOf, typeGroup } from "./recordIndex.js";

/** Parts of Abu Simbel. */
const ABU_SIMBEL_SITE = typeGroup((type) => type === BuildingType.AbuSimbel);

const CARPENTER_TYPE = 79;
const STONEMASON_TYPE = 81;
/** Action states (walker/WalkerActionIds.h): both builders going to the site, the carpenter working, the mason working. */
const Action = Object.freeze({ onFerry: 6, waitingForFerry: 7, goingToSite: 9, carpenterWorking: 10, stonemasonWorking: 11 });
/** Highest part kind the assignment check accepts (native 11). */
const KIND_LIMIT = 11;
/** Kind of each Abu Simbel part row. */
const ABU_KINDS = Object.freeze(monumentPartTable("abuSimbel").map((part) => part.kind));

/**
 * Abu Simbel worker-active test (native AbuSimbelMonumentWorkerActive): always asks the root part; only a carpenter or a
 * stone mason counts, and a claim of any other walker type, or of a missing walker, is released.
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId any Abu Simbel part id
 * @returns {boolean} true while an active builder holds the claim
 */
export function abuSimbelWorkerActive(state, buildingId) {
  const rootId = buildingId - state.buildings[buildingId].subtype;
  const root = state.buildings[rootId];
  const walkerId = root.monumentWorkerId;
  if (!walkerId) return false;
  const walker = state.walkers[walkerId];
  if (!walker || walker.state === WalkerState.Unused) {
    root.monumentWorkerId = 0;
    return false;
  }
  let action = walker.actionState;
  if (action === Action.onFerry || action === Action.waitingForFerry) action = walker.actionStateBeforeWait;
  if (walker.type === CARPENTER_TYPE) return action === Action.goingToSite || action === Action.carpenterWorking;
  if (walker.type === STONEMASON_TYPE) return action === Action.goingToSite || action === Action.stonemasonWorking;
  root.monumentWorkerId = 0;
  return false;
}

/**
 * Checks, and with assign claims, Abu Simbel work for a walker at one part (native AbuSimbelCheckWorkerAssignment). Mode 0
 * sends the walker to the root; a carpenter of mode 1 (the carpenter's search for more work at the site) keeps working in
 * place.
 * @param {Object} state city state with buildings, walkers and the abuSimbel spot group in monumentAnimation
 * @param {number} buildingId Abu Simbel part id
 * @param {Object} walker carpenter or stone mason record
 * @param {boolean} assign true to claim the work and start the walker
 * @param {number} mode 0 for a new job, 1 for the carpenter's repeat search
 * @returns {boolean} true when the walker can work at the part
 */
export function abuSimbelCheckAssignment(state, buildingId, walker, assign, mode) {
  const buildings = state.buildings;
  const rootId = buildingId - buildings[buildingId].subtype;
  const root = buildings[rootId];
  const kind = ABU_KINDS[root.subtype] ?? -1;
  if (kind < 0 || kind > KIND_LIMIT || abuSimbelWorkerActive(state, buildingId)) return false;
  if (!monumentHasFreeSpot(state.monumentAnimation?.abuSimbel, root.abuSimbelStage ?? 0, walker.type)) return false;
  if (!assign) return true;
  const sendToRoot = () => {
    walker.destinationX = root.roadAccessX;
    walker.destinationY = root.roadAccessY;
    walker.destinationGridOffset = root.gridOffset;
    walker.roamLength = 0;
    walker.waitTicks = 0;
  };
  if (walker.type === CARPENTER_TYPE) {
    if (mode !== 0) {
      walker.actionState = Action.carpenterWorking;
    } else {
      walker.actionState = Action.goingToSite;
      sendToRoot();
    }
    walker.entertainmentBuildingId = rootId;
    root.monumentWorkerId = walker.id;
    walker.waitTicks = 0;
  } else if (walker.type === STONEMASON_TYPE) {
    root.monumentWorkerId = walker.id;
    walker.actionState = Action.goingToSite;
    walker.entertainmentBuildingId = rootId;
    sendToRoot();
  }
  return true;
}

/**
 * First Abu Simbel part, in building order, that the walker can work (native AbuSimbelFindBuildingForWalker, and
 * AbuSimbelFindWorkForLaborer for mode 0): the part is claimed and the walker started.
 * @param {Object} state city state
 * @param {Object} walker carpenter or stone mason record
 * @param {number} [mode] 0 for a new job, 1 for the carpenter's repeat search
 * @returns {number} the part id, or 0
 */
export function abuSimbelFindWork(state, walker, mode = 0) {
  const buildings = state.buildings;
  for (const id of buildingIdsOf(state, ABU_SIMBEL_SITE)) {
    const part = buildings[id];
    if (part && part.state === BuildingState.InUse && part.buildingType === BuildingType.AbuSimbel
      && abuSimbelCheckAssignment(state, id, walker, true, mode)) return id;
  }
  return 0;
}

/**
 * Work step of a walker at an Abu Simbel part (native AbuSimbelWalkerWorkTick and AbuSimbelWalkerWorkTickSpot): the walker
 * keeps the spot it holds for the stage, else takes a free spot bound to its type; with none its work ends. The last step of
 * a spot ends the work, may advance the stage and idles the spot.
 * @param {Object} state city state with buildings, walkers, monumentAnimation and crtRandom
 * @param {number} buildingId Abu Simbel part id
 * @param {Object} walker carpenter or stone mason record
 * @param {number} doneAction action the walker takes when its work ends
 * @returns {void}
 */
export function abuSimbelWork(state, buildingId, walker, doneAction) {
  const buildings = state.buildings;
  const mainId = buildingId - buildings[buildingId].subtype;
  const stage = buildings[mainId].abuSimbelStage ?? 0;
  const bindings = state.monumentAnimation?.abuSimbel ?? [];
  walker.isGhost = 1;
  let entry = bindings.find((item) => item.spot.walkerId === walker.id && item.tag === stage && item.spot.workRemaining > 0);
  if (!entry) {
    entry = bindings.find((item) => item.spot.walkerId === 0 && item.tag === stage && item.aux === walker.type
      && item.spot.workRemaining > 0);
    if (!entry) {
      walker.actionState = doneAction;
      return;
    }
  }
  const spot = entry.spot;
  if (spot.walkerId === 0) {
    spot.walkerId = walker.id;
    spot.walkerAction = walker.actionState;
    state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
    monumentSpotStart(spot, 0, state.monumentAnimation?.scripts ?? [], state.crtRandom);
  }
  spot.workRemaining -= 1;
  if (spot.workRemaining < 1) {
    if (checkSeededStageDone(buildings, mainId, bindings)) redrawMonumentParts(state, mainId, ABU_SIMBEL_PARTS);
    walker.actionState = doneAction;
    spot.mode = MonumentSpotMode.idle;
  }
}
