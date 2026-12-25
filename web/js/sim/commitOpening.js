/**
 * Opening checks of a construction commit that lays tiles instead of a building record (native ConstructionCommit,
 * game/building/ConstructionCommit.c): out of credit, an enemy near the site, and for some tools a scenario entry point
 * inside the dragged rectangle.
 */
import { mapTileOfGrid } from "../render/cityGeometry.js";
import { CREDIT_LIMIT } from "./construction.js";
import { postCityWarning } from "./cityWarnings.js";
import { enemyNearBuildingSite } from "./enemyNearSite.js";
import { areaHasEntryPoint } from "./entryPoints.js";

/** Warning ids of the opening (WarningIds.h): out of credit, too close to enemy troops, protected breeding grounds. */
const WARNING_OUT_OF_CREDIT = 3;
const WARNING_TOO_CLOSE_ENEMY = 50;
const WARNING_BREEDING_GROUNDS_PROTECTED = 61;

/**
 * Tells whether the city may still spend (the first check of native ConstructionCommit): a city at its credit limit gets
 * the out of credit warning. Clear land runs this check alone.
 * @param {Object} state city state with city
 * @returns {boolean} true when the commit may go on
 */
export function commitHasCredit(state) {
  if (state.city.treasury > CREDIT_LIMIT) return true;
  postCityWarning(state, WARNING_OUT_OF_CREDIT);
  return false;
}

/**
 * Runs the opening checks and posts the warning of the first one that refuses the commit.
 * @param {Object} state city state with city, walkers, scenarioEntries and gridStart
 * @param {{x: number, y: number}} pressed pressed cell in grid tiles
 * @param {{x: number, y: number}} pointer cell under the pointer in grid tiles
 * @param {boolean} entryGuard true when the tool refuses a rectangle with a scenario entry point
 * @returns {boolean} true when the commit may go on
 */
export function commitMayStart(state, pressed, pointer, entryGuard) {
  if (!commitHasCredit(state)) return false;
  const first = mapTileOfGrid(pressed.x, pressed.y, state.gridStart);
  const last = mapTileOfGrid(pointer.x, pointer.y, state.gridStart);
  if (enemyNearBuildingSite(state, first.x, first.y, last.x, last.y)) {
    postCityWarning(state, WARNING_TOO_CLOSE_ENEMY);
    return false;
  }
  if (entryGuard && areaHasEntryPoint(state.scenarioEntries, first.x, first.y, last.x, last.y)) {
    postCityWarning(state, WARNING_BREEDING_GROUNDS_PROTECTED);
    return false;
  }
  return true;
}
