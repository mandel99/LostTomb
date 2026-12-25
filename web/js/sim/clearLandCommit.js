/**
 * Commit of a clear land drag (native ConstructionCommit, the ClearLand branch, with ConstructionRequestDemolition and its
 * DemolitionConfirm responses: game/building/ConstructionCommit.c and game/building/Demolition.c). The demolition itself
 * is construction.js demolishLand.
 */
import { BuildingType } from "./buildMenu.js";
import { demolishLand } from "./construction.js";
import { commitHasCredit } from "./commitOpening.js";
import { DemolitionPopup, demolitionQuestion } from "./demolitionParts.js";
import { processConstruction } from "./finance.js";

/** Answer of each demolition question, by the popup that asks it (native demolition state members). */
const ANSWER_FIELDS = Object.freeze({
  [DemolitionPopup.monument]: "sensitive", [DemolitionPopup.templeComplex]: "classes",
  [DemolitionPopup.fort]: "pair", [DemolitionPopup.bridge]: "line",
});
/** Stored answers of a demolition question (native Confirm: 1 for yes, else minus one). */
const ANSWER_YES = 1;
const ANSWER_NO = -1;

/**
 * Starts the commit of a clear land drag. A city at its credit limit is refused with its warning. A rectangle that needs
 * no question is demolished at once; one that needs a question is left alone, and the commit goes on with the placed
 * count of the last preview. Either way the count times the ClearLand cost is charged.
 * @param {Object} grids city grids
 * @param {Object} state city state with city, buildings and the undo record
 * @param {object | null} context game context for the images
 * @param {{x: number, y: number}} pressed pressed cell in grid tiles
 * @param {{x: number, y: number}} pointer cell under the pointer in grid tiles
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @param {number} previewCount placed count of the last preview of this drag
 * @returns {{question: number, cost: number} | null} the popup to ask (0 for none) and the cost charged, or null when the
 *   commit was refused before its finish label
 */
export function commitClearLand(grids, state, context, pressed, pointer, models, previewCount) {
  if (!commitHasCredit(state)) return null;
  const question = demolitionQuestion(grids, state, pressed.x, pressed.y, pointer.x, pointer.y);
  const count = question !== 0 ? previewCount
    : demolishLand(grids, state, false, pressed.x, pressed.y, pointer.x, pointer.y, { roadContext: context });
  const cost = count * (models?.[BuildingType.ClearLand]?.cost ?? 0);
  state.placementCost = cost;
  processConstruction(state, cost);
  return { question, cost };
}

/**
 * Runs the demolition after its question was answered (native DemolitionConfirmMonument, Class, Pair and Bridge): the
 * answer is stored and the rectangle is demolished. Nothing is charged and the finish label of the commit does not run
 * again; a no still clears everything in the rectangle that needs no yes.
 * @param {Object} grids city grids
 * @param {Object} state city state
 * @param {object | null} context game context for the images
 * @param {{x: number, y: number}} pressed pressed cell in grid tiles
 * @param {{x: number, y: number}} pointer cell under the pointer in grid tiles
 * @param {number} question DemolitionPopup id that was asked
 * @param {boolean} yes the answer
 * @returns {number} the native placed count of the demolition
 */
export function answerDemolition(grids, state, context, pressed, pointer, question, yes) {
  const answers = { [ANSWER_FIELDS[question]]: yes ? ANSWER_YES : ANSWER_NO };
  return demolishLand(grids, state, false, pressed.x, pressed.y, pointer.x, pointer.y, { roadContext: context, answers });
}
