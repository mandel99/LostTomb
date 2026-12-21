/**
 * Go-to-problem button of the city sidebar (native CitySidebarProblem, CityProblemLocate, CityProblemGroupTile and
 * ProblemEligible in game/ui/CityPendingActions.c): each click moves the view to the next disaster or invasion message
 * of this or the last year. Clicks more than three seconds apart start again at the first problem.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { MessageSubtype, sortMessages } from "./cityMessages.js";
import { isEnemyCompany } from "./military/formations.js";

/** Records the problem search reads (the native loops stop before record 999). */
const SEARCHED_RECORDS = 999;
/** Formation ids the group search reads (1 to 49). */
const SEARCHED_FORMATIONS = 50;
/** Milliseconds after which a click starts the problem cycle again. */
const RESTART_MS = 3000;

/**
 * Grid tile of the enemy company that belongs to an invasion (native CityProblemGroupTile).
 * @param {Object} state city state with formations and gridStart
 * @param {number} key invasion sequence of the message (its first parameter)
 * @returns {number} the grid tile, 0 when no company of the invasion stands on the map
 */
export function problemGroupTile(state, key) {
  const formations = state.formations ?? [];
  for (let id = 1; id < SEARCHED_FORMATIONS; id++) {
    const f = formations[id];
    if (f && isEnemyCompany(f) && f.invasionSequence === key) {
      return f.x > 0 || f.y > 0 ? (state.gridStart ?? 0) + f.x + f.y * MAP_SIDE : 0;
    }
  }
  return 0;
}

/**
 * Category of a message when it is a problem (native ProblemEligible): a disaster, or an invasion whose company or
 * whose saved tile is known, of this or the last year.
 * @param {Object} state city state with cityMessages and year
 * @param {Object} record message record
 * @returns {number} the layout subtype, -1 when the message is no problem
 */
function problemCategory(state, record) {
  if (record.type === 0 || record.year < (state.year ?? 0) - 1) return -1;
  const category = state.cityMessages.subtypeOf(record.type);
  if (category === MessageSubtype.Disaster) return category;
  if (category !== MessageSubtype.Invasion) return -1;
  if (problemGroupTile(state, record.parameter1) > 0) return category;
  return record.parameter2 > 0 ? category : -1;
}

/**
 * Finds the grid tile of the next problem (native CityProblemLocate): sorts the messages, counts the problems and
 * takes the one after the last shown, wrapping to the first.
 * @param {Object} state city state with cityMessages
 * @returns {number} the grid tile to focus, -1 when there is none
 */
export function locateProblem(state) {
  const queue = state.cityMessages;
  sortMessages(queue);
  let count = 0;
  for (let index = 0; index < SEARCHED_RECORDS; index++) if (problemCategory(state, queue.records[index]) >= 0) count++;
  queue.problemCount = count;
  if (count <= 0) {
    queue.problemIndex = 0;
    return -1;
  }
  if ((queue.problemIndex ?? 0) >= count) queue.problemIndex = 0;
  let seen = 0;
  for (let index = 0; index < SEARCHED_RECORDS; index++) {
    const record = queue.records[index];
    const category = problemCategory(state, record);
    if (category < 0) continue;
    const problem = queue.problemIndex ?? 0;
    seen++;
    if (problem >= seen) continue;
    let tile = record.parameter2;
    queue.problemIndex = problem + 1;
    if (category === MessageSubtype.Invasion) {
      tile = problemGroupTile(state, record.parameter1);
      if (tile <= 0) {
        tile = record.parameter2;
        if (tile <= 0) continue;
      }
    }
    return tile;
  }
  return -1;
}

/**
 * Click on the go-to-problem button (native CitySidebarProblem): restarts the cycle after three seconds, then locates
 * the next problem.
 * @param {Object} state city state with cityMessages
 * @param {number} now click time in milliseconds
 * @returns {number} the grid tile to focus, -1 when there is none
 */
export function sidebarProblem(state, now) {
  const queue = state.cityMessages;
  if (now - (queue.lastProblemClock ?? 0) > RESTART_MS) queue.problemIndex = 0;
  queue.lastProblemClock = now;
  return locateProblem(state);
}
