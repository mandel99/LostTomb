/**
 * The monument rating value of the city (native MonumentGoalScoreLive of game/monuments/GoalScoreLive.c, bound by
 * RatingsMonumentValue of the host simulation). The score adds the goal weight of each monument slot scaled by its
 * progress and a share of the burial provisions, then takes the square root times 6.32 plus one half; one point is taken
 * off while a monument is unfinished. With the maximum flag the full weights and the required provisions are used.
 * The native square root rounds to 53 bits, the precision control of the process (see x87Product.js), as Math.sqrt does.
 */
import { BuildingType } from "./buildMenu.js";
import { adjustByPercentage } from "./percentage.js";
import { METADATA_DELIVERED, METADATA_REQUIRED, metadataValue } from "./exportKeep.js";
import { pyramidBuildProgressReport } from "./pyramidProgress.js";
import { COMPLEX_ROWS } from "./monumentCompletion.js";
import { collectWorkPieces } from "./pyramidWorkerSelection.js";
import { pyramidHasComplexTemple } from "./pyramidPlacement.js";
import { pyramidMissingTemplePiece } from "./pyramidTempleWork.js";

/** Goal weight of each of the 38 monument definitions (native monumentDefinitions, the 16-bit weight of each row). */
const DEFINITION_WEIGHTS = Object.freeze([
  0, 4, 10, 4, 12, 26, 48, 80, 3, 9, 20, 36, 60, 4, 12, 26, 48, 80, 2, 3, 11, 10, 1, 3, 4, 5, 5, 5, 8, 12, 10, 5, 5, 4,
  12, 26, 48, 48,
]);

/** Divisor of each provision resource (resource id minus one); zero for a resource that does not count. */
const RESOURCE_DIVISORS = Object.freeze([
  32, 0, 0, 0, 0, 0, 0, 32, 0, 16, 0, 0, 16, 0, 16, 0, 16, 32, 16, 32, 0, 0, 16, 32, 32, 32, 0, 16, 0, 32,
]);

/** Number of monument goal slots. */
const GOAL_SLOTS = 3;
/** Full progress percent. */
const FINISHED_PERCENT = 100;
/** Sphinx stages of a finished sphinx. */
const SPHINX_STAGES = 16;
/** Last pyramid work phase in which a pyramid can still be complete (native pyramidWorkPhase above one fails). */
const LAST_READY_WORK_PHASE = 1;
/** Scale and rounding of the score (native binary64 constants). */
const SCORE_SCALE = 6.32;
const SCORE_ROUNDING = 0.5;

/**
 * Whether a pyramid is ready to be finished (native PyramidReadyForCompletion): its work phase is at most one, no work
 * piece is left on its frontier, and a complex temple of its style and size has no missing piece.
 * @param {Object} state city state with buildings, grids and pyramidStyle
 * @param {number} id pyramid root id
 * @returns {boolean} true when ready
 */
export function pyramidReadyForCompletion(state, id) {
  const root = state.buildings[id];
  if (root.pyramidWorkPhase > LAST_READY_WORK_PHASE) return false;
  if (collectWorkPieces(state, id).length !== 0) return false;
  if (pyramidHasComplexTemple(state.pyramidStyle ?? 0, root.pyramidSizeVariant)
    && pyramidMissingTemplePiece(state, root).tile !== 0) return false;
  return true;
}

/**
 * Progress of the monument of one goal slot and whether it is unfinished (the cases of the native progress switch).
 * @param {Object} state city state with buildings and city
 * @param {number} id monument building id
 * @returns {{percent: number, incomplete: boolean} | null} the progress, or null when the slot is skipped
 */
function slotProgress(state, id) {
  const record = state.buildings[id];
  const type = record?.buildingType;
  if (type === BuildingType.Pyramid) {
    if (record.prevPartBuildingId) return null;
    const percent = pyramidBuildProgressReport(state, id).percent;
    return { percent, incomplete: !pyramidReadyForCompletion(state, id) };
  }
  if (type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) {
    const percent = record.pyramidWorkPhase;
    return { percent, incomplete: percent < FINISHED_PERCENT };
  }
  if (type === BuildingType.Sphinx) {
    const stage = state.city.sphinxStage;
    return { percent: Math.trunc((stage * 100) / SPHINX_STAGES), incomplete: stage < SPHINX_STAGES };
  }
  const row = COMPLEX_ROWS[type];
  if (!row) return null;
  const percent = row.progress(state.buildings, id, state);
  return { percent, incomplete: percent < FINISHED_PERCENT };
}

/**
 * Monument rating value (native MonumentGoalScoreLive).
 * @param {Object} state city state with goalDefinitionIds, scenarioMetadata, buildings and city (monumentBuildingIds,
 *   monumentDefinitionIds, sphinxStage)
 * @param {boolean} [maximum] true for the highest reachable score
 * @returns {number} the score before truncation
 */
export function monumentGoalScore(state, maximum = false) {
  const goals = state.goalDefinitionIds ?? [0, 0, 0];
  let sum = 0;
  let incomplete = false;
  if (goals.some((id) => id !== 0)) {
    if (maximum) {
      for (let i = 0; i < GOAL_SLOTS; i += 1) if (goals[i]) sum += DEFINITION_WEIGHTS[goals[i]] ?? 0;
    } else {
      const city = state.city;
      for (let i = 0; i < GOAL_SLOTS; i += 1) {
        const id = city.monumentBuildingIds[i];
        if (!id) continue;
        const progress = slotProgress(state, id);
        if (!progress) continue;
        if (progress.incomplete) incomplete = true;
        sum += adjustByPercentage(DEFINITION_WEIGHTS[city.monumentDefinitionIds[i]] ?? 0, progress.percent);
      }
    }
    for (let i = 0; i < RESOURCE_DIVISORS.length; i += 1) {
      const divisor = RESOURCE_DIVISORS[i];
      if (!divisor || !metadataValue(state.scenarioMetadata, METADATA_REQUIRED, i + 1, true)) continue;
      const amount = metadataValue(state.scenarioMetadata, maximum ? METADATA_REQUIRED : METADATA_DELIVERED, i + 1, true);
      sum += Math.trunc(amount / divisor);
    }
  }
  sum = Math.sqrt(sum) * SCORE_SCALE + SCORE_ROUNDING;
  if (incomplete) {
    sum -= 1;
    if (sum < 0) sum = 0;
  }
  return sum;
}
