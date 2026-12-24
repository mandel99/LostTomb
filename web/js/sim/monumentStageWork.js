/**
 * Stage progression and work steps of the library, the Caesareum and the lighthouse (native game/monuments/Stages.c:
 * LibraryAdvanceStage, CaesareumAdvanceStage, LighthouseAdvanceStage, LibraryWalkerWorkTick, CaesareumWalkerWorkTick,
 * LighthouseWalkerWorkTick; game/monuments/MonumentWorkSpots.c: the three WalkerWorkTickSpot wrappers; game/walker/
 * LaborerLive.c: HandCountedBlock; game/rendering/MonumentSpotAnimation.c: the work spot resets).
 *
 * A library is first raised part by part by laborers (25 parts, stage 1 to 2, a hundred work ticks each); then all parts
 * advance together through the stages of the spot table. The Caesareum and the lighthouse work only their part of kind 0.
 * Not modelled here: the map redraw after a stage change (native UpdateImage), which the renderer derives from the stage.
 */
import { SledWalkerType } from "./sledWalkers.js";
import { MonumentSpotMode, monumentSpotStart } from "./monumentAnimation.js";
import { spotWorkTick } from "./monumentSpotWork.js";
import { createCrtRandom } from "./random.js";
import { CAESAREUM_PARTS, caesareumAdvanceStage } from "./seededMonumentWork.js";
import { libraryWorkTile } from "./buildingAccess.js";
import { redrawMonumentParts } from "./monumentImages.js";
import { LIBRARY_PARTS, LIBRARY_PART_WIDTHS, LIGHTHOUSE_PARTS } from "./monumentPlacement.js";
import { monumentPartTable } from "./projectionRecords.js";

/** Library part count, raised stage and completed stage (native LibraryParts, LibraryPrepared, LibraryComplete). */
export const LIBRARY_PART_COUNT = LIBRARY_PARTS.length;
const LIBRARY_PREPARED_STAGE = 2;
export const LIBRARY_COMPLETE_STAGE = 21;
/** Completed stage of the lighthouse (native LighthouseComplete). */
export const LIGHTHOUSE_COMPLETE_STAGE = 9;
/** Flag of a finished monument in complexProgressFlags (native WorkComplete). */
const WORK_COMPLETE = 1;
/** Work ticks a laborer raises one library part before its stage advances (native LibraryWorkTicks). */
const LIBRARY_WORK_TICKS = 100;
/** Laborer action when idle, resting after a delivered load, and stone mason waiting and working (walker/WalkerActionIds.h). */
const LABORER_IDLE = 8;
const LABORER_RESTING = 29;
const STONEMASON_WAITING = 10;
const STONEMASON_WORKING = 11;
const STONEMASON_TYPE = 81;
const LABORER_TYPE = SledWalkerType.laborer;

/** Part kinds of the Caesareum and the lighthouse part tables; kind 0 is the worked part. */
const CAESAREUM_KINDS = Object.freeze(monumentPartTable("caesareum").map((part) => part.kind));
const LIGHTHOUSE_KINDS = Object.freeze(LIGHTHOUSE_PARTS.map((part) => part.kind));
const WORKED_PART_KIND = 0;

/** Loads per mason restart (native header mode of the library and the Caesareum, the lighthouse constant mode). */
const HAUL_MODE = Object.freeze({ library: 2, caesareum: 2, lighthouse: 0 });

/**
 * Advances the library one stage (native LibraryAdvanceStage): every part takes the next stage of the main part. Nothing
 * happens at the last stage.
 * @param {Array<Object>} buildings building records
 * @param {number} buildingId any library part id
 * @returns {boolean} true when the library advanced
 */
export function libraryAdvanceStage(buildings, buildingId) {
  const main = buildingId - buildings[buildingId].subtype;
  const stage = buildings[main].monumentStage;
  if (stage >= LIBRARY_COMPLETE_STAGE) return false;
  for (let id = main; id < main + LIBRARY_PART_COUNT; id++) buildings[id].monumentStage = stage + 1;
  return true;
}

/**
 * Advances the lighthouse one stage (native LighthouseAdvanceStage): reaching the last stage sets the complete flag.
 * @param {Array<Object>} buildings building records
 * @param {number} buildingId lighthouse part id of the worked part
 * @returns {boolean} true when the lighthouse advanced
 */
export function lighthouseAdvanceStage(buildings, buildingId) {
  const part = buildings[buildingId];
  if (part.monumentStage >= LIGHTHOUSE_COMPLETE_STAGE) return false;
  part.monumentStage += 1;
  if (part.monumentStage === LIGHTHOUSE_COMPLETE_STAGE) part.complexProgressFlags = (part.complexProgressFlags ?? 0) | WORK_COMPLETE;
  return true;
}

/**
 * Tells whether every part of the library has been raised (native AllPartsPrepared).
 * @param {Array<Object>} buildings building records
 * @param {number} main main part id
 * @returns {boolean} true when no part is below the raised stage
 */
function libraryAllPrepared(buildings, main) {
  for (let id = main; id < main + LIBRARY_PART_COUNT; id++) if (buildings[id].monumentStage < LIBRARY_PREPARED_STAGE) return false;
  return true;
}

/**
 * Work step of a walker at a library part (native LibraryWalkerWorkTick). With every part raised the walker works a spot of
 * the stage. Otherwise only a laborer at an unraised part works: after a hundred ticks the part is raised, and when that was
 * the last part the library advances and every part takes its work tile as road access.
 * @param {Object} state city state with buildings, walkers and monumentAnimation
 * @param {number} buildingId library part id
 * @param {Object} walker laborer, carpenter or stone mason record
 * @param {number} doneAction action the walker takes when its work ends
 * @returns {void}
 */
export function libraryWork(state, buildingId, walker, doneAction) {
  const buildings = state.buildings;
  const part = buildings[buildingId];
  let main = buildingId - part.subtype;
  if (libraryAllPrepared(buildings, main)) {
    spotWorkTick(state, walker, {
      bindings: state.monumentAnimation?.library ?? [], stage: buildings[main].monumentStage, doneAction,
      advance: () => {
        if (libraryAdvanceStage(buildings, buildingId)) redrawMonumentParts(state, buildingId - part.subtype, LIBRARY_PART_COUNT);
      },
    });
    return;
  }
  if (walker.type !== LABORER_TYPE || part.monumentStage >= LIBRARY_PREPARED_STAGE) {
    walker.actionState = doneAction;
    return;
  }
  walker.waitTicks += 1;
  if (walker.waitTicks <= LIBRARY_WORK_TICKS) return;
  walker.waitTicks = 0;
  walker.actionState = LABORER_IDLE;
  part.monumentStage += 1;
  redrawMonumentParts(state, buildingId);
  main = buildingId - part.subtype;
  if (!libraryAllPrepared(buildings, main)) return;
  libraryAdvanceStage(buildings, main);
  for (let id = main; id < main + LIBRARY_PART_COUNT; id++) {
    const tile = libraryWorkTile(buildings, LIBRARY_PART_WIDTHS, id);
    buildings[id].roadAccessX = tile.x;
    buildings[id].roadAccessY = tile.y;
    redrawMonumentParts(state, id);
  }
}

/**
 * Work step of a walker at a Caesareum part (native CaesareumWalkerWorkTick and CaesareumWalkerWorkTickSpot): only the part
 * of kind 0 is worked. The walker's held spot is searched from the binding of the current stage on; the last step of a
 * spot may advance the stage and always releases the part's worker claim.
 * @param {Object} state city state with buildings, walkers and monumentAnimation
 * @param {number} buildingId Caesareum part id
 * @param {Object} walker carpenter or stone mason record
 * @param {number} doneAction action the walker takes when its work ends
 * @returns {void}
 */
export function caesareumWork(state, buildingId, walker, doneAction) {
  const buildings = state.buildings;
  const part = buildings[buildingId];
  if (CAESAREUM_KINDS[part.subtype] !== WORKED_PART_KIND) return;
  const stage = part.monumentStage;
  spotWorkTick(state, walker, {
    bindings: state.monumentAnimation?.caesareum ?? [], stage, doneAction, heldFrom: stage,
    advance: () => {
      const main = buildingId - part.subtype;
      if (caesareumAdvanceStage(buildings, main)) redrawMonumentParts(state, main, CAESAREUM_PARTS);
    },
    afterStageDone: () => { part.monumentWorkerId = 0; },
  });
}

/**
 * Work step of a walker at a lighthouse part (native LighthouseWalkerWorkTick and LighthouseWalkerWorkTickSpot): only the
 * part of kind 0, the tower, is worked.
 * @param {Object} state city state with buildings, walkers and monumentAnimation
 * @param {number} buildingId lighthouse part id
 * @param {Object} walker carpenter or stone mason record
 * @param {number} doneAction action the walker takes when its work ends
 * @returns {void}
 */
export function lighthouseWork(state, buildingId, walker, doneAction) {
  const buildings = state.buildings;
  const part = buildings[buildingId];
  if (LIGHTHOUSE_KINDS[part.subtype] !== WORKED_PART_KIND) return;
  spotWorkTick(state, walker, {
    bindings: state.monumentAnimation?.lighthouse ?? [], stage: part.monumentStage, doneAction,
    advance: () => {
      if (lighthouseAdvanceStage(buildings, buildingId)) redrawMonumentParts(state, buildingId);
    },
  });
}

/**
 * Hands a hauled load to the waiting stone mason of a library, Caesareum or lighthouse and rests the laborer (native
 * HandCountedBlock): every mode-th load restarts a waiting mason; the load count is shared by all sites of the kind.
 * @param {Object} state city state with walkers and monumentHaulPending
 * @param {Object} walker laborer record (leadingWalkerId names the mason)
 * @param {string} kind "library", "caesareum" or "lighthouse"
 * @returns {void}
 */
export function handCountedBlock(state, walker, kind) {
  const mason = state.walkers[walker.leadingWalkerId];
  if (mason && mason.type === STONEMASON_TYPE && mason.actionState === STONEMASON_WAITING) {
    state.monumentHaulPending ??= { library: 0, caesareum: 0, lighthouse: 0 };
    state.monumentHaulPending[kind] += 1;
    if (state.monumentHaulPending[kind] >= HAUL_MODE[kind]) {
      state.monumentHaulPending[kind] = 0;
      mason.actionState = STONEMASON_WORKING;
      mason.waitTicks = 0;
    }
  }
  walker.actionState = LABORER_RESTING;
  walker.waitTicks = 0;
}

/**
 * Starts the work spots of a monument group from the scene table values (native LibraryResetWorkSpots and the three
 * sibling resets): each spot is released, started idle and gets its initial work. The load count of the kind restarts.
 * @param {Object} state city state with monumentAnimation and crtRandom
 * @param {"library" | "caesareum" | "lighthouse" | "abuSimbel" | "royalTombBindings"} group the monument group of the registry
 * @returns {void}
 */
export function resetMonumentSpots(state, group) {
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  const registry = state.monumentAnimation;
  // The royal tomb spots are started group by group, which is not their table order (native RoyalTombResetWorkSpots).
  const bindings = group === "royalTombBindings" && registry?.royalTomb ? registry.royalTomb.flat() : registry?.[group];
  for (const entry of bindings ?? []) {
    entry.spot.walkerId = 0;
    monumentSpotStart(entry.spot, MonumentSpotMode.idle, registry.scripts ?? [], state.crtRandom);
    entry.spot.workRemaining = entry.initialWorkRemaining;
  }
  if (group !== "abuSimbel" && group !== "royalTombBindings") {
    state.monumentHaulPending ??= { library: 0, caesareum: 0, lighthouse: 0 };
    state.monumentHaulPending[group] = 0;
  }
}
