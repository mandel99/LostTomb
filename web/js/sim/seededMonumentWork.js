/**
 * Abu Simbel and Caesareum work: the stage progression of the two seeded monuments, their work spots and the carpenters
 * and stonemasons that work them (native game/monuments/Stages.c: AbuSimbelAdvanceStage, CaesareumAdvanceStage,
 * AbuSimbelFindWorkForWalker, CaesareumFindWorkForWalker, CaesareumWalkerWorkTick, and game/monuments/AbuSimbelWork.c:
 * AbuSimbelCheckStageDone, AbuSimbelWalkerWorkTickSpot).
 *
 * A stage owns the spot bindings whose tag equals the stage (monumentSceneData.js). A spot counts its work down one
 * step per tick of the walker that works it. When no spot of the stage has work left, the monument advances one
 * stage. Abu Simbel has 56 stages and its stage table (ABU_SIMBEL_STAGE_TABLE, native abuSimbelStageTable) sets the
 * stage of its parts; Caesareum has 19 stages and only counts them.
 *
 * The walkers of these monuments are the native carpenters and stone masons (monumentBuilders.js with abuSimbelWorkers.js
 * and monumentStageWork.js); this module keeps the stage tables, the stage advance and the progress percentage. The progress
 * percentage is seededProgressPercent; its scaled stage follows the native double arithmetic of X87ScaledProgress (the
 * extended-precision rounding of the x87 control word of the native process is not verified).
 *
 * Record fields: the main part holds abuSimbelStage (Abu Simbel) or monumentStage (Caesareum) and complexProgressFlags;
 * a spot-tick walker (seededSpotTick, kept for its tests and the Abu Simbel stage check) holds its monument root in seededRoot.
 */
import { BuildingType } from "./buildMenu.js";
import { monumentSpotStart, MonumentSpotMode } from "./monumentAnimation.js";

/** Walker type ids of the spot workers (walker/WalkerTypeIds.h: Carpenter, StoneMason). */
export const SeededWalkerType = Object.freeze({ carpenter: 79, stoneMason: 81 });

/** Parts of each seeded monument and its completed stage (native AbuSimbelParts 16 and 56, Caesareum 9 and 19). */
export const ABU_SIMBEL_PARTS = 16;
export const ABU_SIMBEL_COMPLETE = 56;
export const CAESAREUM_PARTS = 9;
export const CAESAREUM_COMPLETE = 19;

/** Complex-progress flag of a completed Caesareum (native WorkComplete). */
const WORK_COMPLETE = 1;

/** Stage-table row kind that records a built part flag instead of a part stage (native kind 3). */
const BUILT_KIND = 3;

/** Part index to the offset of that part from the main part (native AbuSimbel part offsets). */
const PART_OFFSETS = Object.freeze([0, 14, 11, 13, 15, 12]);

/** Stage-table row fields: kind, select (0 sets a built flag, 1 sets a part stage), part index and value. */
export const StageRow = Object.freeze({ kind: 0, select: 1, part: 2, value: 3 });

/** Abu Simbel stage table, one row per stage (native abuSimbelStageTable, 56 rows of four fields). */
export const ABU_SIMBEL_STAGE_TABLE = Object.freeze([
  [3, 0, 0, 1],
  [3, 0, 0, 4],
  [3, 0, 0, 7],
  [3, 0, 0, 10],
  [3, 0, 0, 2],
  [3, 0, 0, 5],
  [3, 0, 0, 8],
  [3, 0, 0, 11],
  [3, 0, 0, 3],
  [3, 0, 0, 6],
  [3, 0, 0, 9],
  [3, 0, 0, 12],
  [4, 1, 1, 1],
  [4, 1, 5, 1],
  [4, 1, 2, 1],
  [4, 1, 4, 1],
  [4, 0, 0, 10],
  [4, 1, 1, 2],
  [4, 0, 0, 11],
  [4, 1, 5, 2],
  [4, 0, 0, 8],
  [4, 1, 2, 2],
  [4, 0, 0, 12],
  [4, 1, 4, 2],
  [4, 0, 0, 7],
  [4, 1, 1, 3],
  [4, 1, 5, 3],
  [4, 0, 0, 9],
  [4, 1, 4, 3],
  [4, 1, 1, 4],
  [4, 1, 2, 3],
  [4, 1, 4, 4],
  [4, 0, 0, 4],
  [4, 1, 1, 5],
  [4, 0, 0, 5],
  [4, 1, 5, 4],
  [4, 0, 0, 6],
  [4, 1, 4, 5],
  [4, 0, 0, 1],
  [4, 1, 1, 6],
  [4, 0, 0, 2],
  [4, 1, 2, 4],
  [4, 1, 5, 5],
  [4, 1, 3, 1],
  [4, 1, 2, 5],
  [4, 0, 0, 3],
  [4, 1, 4, 6],
  [4, 1, 1, 7],
  [4, 1, 5, 6],
  [4, 1, 2, 6],
  [4, 1, 4, 7],
  [4, 1, 1, 8],
  [4, 1, 4, 8],
  [4, 1, 1, 9],
  [4, 1, 4, 9],
  [4, 1, 3, 2]
].map((row) => Object.freeze(row)));

/** Walker action a spot worker reports when it has no spot left (native doneAction; the walker then ends). */
const DONE_ACTION = 0;
/**
 * Current stage of a seeded monument's main part (abuSimbelStage for Abu Simbel, monumentStage for Caesareum).
 * @param {{buildingType: number, abuSimbelStage?: number, monumentStage?: number}} root main part record
 * @returns {number} the stage
 */
export function seededStageOf(root) {
  return (root.buildingType === BuildingType.AbuSimbel ? root.abuSimbelStage : root.monumentStage) ?? 0;
}

/**
 * Advances an Abu Simbel one stage (native AbuSimbelAdvanceStage): the stage table row either records a built part or
 * sets one part's stage, then every part moves on to the next stage. Nothing happens at the last stage.
 * @param {Array<Object>} buildings building records
 * @param {number} mainId record id of part 0
 * @returns {boolean} true when the monument advanced
 */
export function abuSimbelAdvanceStage(buildings, mainId) {
  const root = buildings[mainId];
  const stage = root.abuSimbelStage ?? 0;
  if (stage >= ABU_SIMBEL_COMPLETE) return false;
  const row = ABU_SIMBEL_STAGE_TABLE[stage];
  if (row[StageRow.select] === 0) {
    root.abuSimbelBuiltParts ??= [];
    root.abuSimbelBuiltParts[row[StageRow.value] - 1] = row[StageRow.kind] === BUILT_KIND;
  } else {
    const part = row[StageRow.part] <= 5 ? mainId + PART_OFFSETS[row[StageRow.part]] : mainId;
    buildings[part].monumentStage = row[StageRow.value];
  }
  for (let id = mainId; id < mainId + ABU_SIMBEL_PARTS; id++) buildings[id].abuSimbelStage = stage + 1;
  return true;
}

/**
 * Advances a Caesareum one stage (native CaesareumAdvanceStage). The stage that reaches the completed value sets the
 * work-complete flag of the main part.
 * @param {Array<Object>} buildings building records
 * @param {number} mainId record id of part 0
 * @returns {boolean} true when the monument advanced
 */
export function caesareumAdvanceStage(buildings, mainId) {
  const root = buildings[mainId];
  const stage = root.monumentStage ?? 0;
  if (stage >= CAESAREUM_COMPLETE) return false;
  root.monumentStage = stage + 1;
  if (root.monumentStage === CAESAREUM_COMPLETE) root.complexProgressFlags = (root.complexProgressFlags ?? 0) | WORK_COMPLETE;
  return true;
}

/**
 * Advances a seeded monument by one stage, whichever kind it is.
 * @param {Array<Object>} buildings building records
 * @param {number} mainId record id of part 0
 * @returns {boolean} true when the monument advanced
 */
function advanceSeeded(buildings, mainId) {
  const root = buildings[mainId];
  return root.buildingType === BuildingType.AbuSimbel
    ? abuSimbelAdvanceStage(buildings, mainId)
    : caesareumAdvanceStage(buildings, mainId);
}

/** Percent that a finished stage fraction is scaled to (native percentScale 100). */
const PERCENT_SCALE = 100;

/**
 * Completion percent of a seeded monument (native AbuSimbelProgress and CaesareumProgress). Abu Simbel scales its
 * stage over 56 stages, truncated; Caesareum gives five percent per stage plus five, and 100 when complete.
 * @param {{buildingType: number, abuSimbelStage?: number, monumentStage?: number}} root main part record
 * @returns {number} the percent from 0 to 100
 */
export function seededProgressPercent(root) {
  const stage = seededStageOf(root);
  if (root.buildingType === BuildingType.AbuSimbel) {
    return stage >= ABU_SIMBEL_COMPLETE ? 100 : Math.floor(stage * (1 / ABU_SIMBEL_COMPLETE) * PERCENT_SCALE);
  }
  return stage >= CAESAREUM_COMPLETE ? 100 : stage * 5 + 5;
}

/**
 * Advances the monument when none of its spots of the current stage has work left (native AbuSimbelCheckStageDone).
 * @param {Array<Object>} buildings building records
 * @param {number} mainId record id of part 0
 * @param {Array<Object>} bindings spot bindings of the monument's group
 * @returns {boolean} true when the monument advanced
 */
export function checkSeededStageDone(buildings, mainId, bindings) {
  const root = buildings[mainId];
  const stage = seededStageOf(root);
  if (bindings.some((b) => b.tag === stage && b.spot.workRemaining > 0)) return false;
  return advanceSeeded(buildings, mainId);
}

/**
 * Gives a spot walker one work step (native AbuSimbelWalkerWorkTickSpot). The walker takes the spot it already holds
 * for the current stage, or else the first free spot of its type. A spot's last step ends the walker's work and may
 * advance the stage.
 * @param {{buildings: Array<Object>, walkers: Array<Object>, random?: Object, scripts?: Array<Object>}} context
 *   city arrays and the animation scripts and random state
 * @param {number} mainId record id of the monument's part 0
 * @param {Array<Object>} bindings spot bindings of the monument's group
 * @param {Object} walker spot walker record
 * @returns {boolean} true when the walker worked a step, false when it has no spot left (the walker then ends)
 */
export function seededSpotTick(context, mainId, bindings, walker) {
  const root = context.buildings[mainId];
  const stage = seededStageOf(root);
  const caesareum = root.buildingType === BuildingType.Caesareum;
  walker.isGhost = 1;
  let entry;
  if (caesareum) {
    entry = bindings.find((b) => b.spot.walkerId === walker.id);
    if (entry && entry.tag !== stage) {
      walker.actionState = DONE_ACTION;
      return false;
    }
  } else {
    entry = bindings.find((b) => b.spot.walkerId === walker.id && b.tag === stage && b.spot.workRemaining > 0);
  }
  if (!entry) {
    entry = bindings.find((b) => b.spot.walkerId === 0 && b.tag === stage && b.aux === walker.type
      && b.spot.workRemaining > 0);
  }
  if (!entry) {
    walker.actionState = DONE_ACTION;
    return false;
  }
  const spot = entry.spot;
  if (spot.walkerId === 0) {
    spot.walkerId = walker.id;
    spot.walkerAction = walker.actionState;
    monumentSpotStart(spot, 0, context.scripts ?? [], context.random ?? { seed: 0 });
  }
  spot.workRemaining -= 1;
  if (spot.workRemaining < 1) {
    checkSeededStageDone(context.buildings, mainId, bindings);
    if (caesareum) root.monumentWorkerId = 0;
    walker.actionState = DONE_ACTION;
    spot.mode = MonumentSpotMode.idle;
  }
  return true;
}

/**
 * Finds a monument for a walker of the given type to work (native AbuSimbelFindWorkForWalker and
 * CaesareumFindWorkForWalker): a spot of the monument's current stage that no walker holds, bound to this walker type,
 * with work left.
 * @param {Array<Object>} buildings building records
 * @param {number} mainId record id of part 0
 * @param {Array<Object>} bindings spot bindings of the monument's group
 * @param {number} walkerType walker type id
 * @returns {boolean} true when the monument has a free spot for the walker type
 */
export function seededHasFreeSpot(buildings, mainId, bindings, walkerType) {
  const stage = seededStageOf(buildings[mainId]);
  return bindings.some((b) => b.spot.walkerId === 0 && b.tag === stage && b.aux === walkerType && b.spot.workRemaining > 0);
}
