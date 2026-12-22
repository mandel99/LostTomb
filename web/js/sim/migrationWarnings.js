/**
 * The migration warning of the city (native HousingMigrationPostMessage, game/building/HousingWarnings.c): after the
 * migration percentage changes, or when huts are placed, the strip tells why people come or leave.
 */
import { postCityWarning } from "./cityWarnings.js";

/** Warning ids (WarningIds.h). */
const Warning = Object.freeze({
  peopleImmigrating: 122, lackOfHousingPreventsImmigration: 123, lackOfHousingDrivesPeopleAway: 130, enemiesPreventImmigration: 216,
});
/** First warning of the immigration reasons and of the emigration reasons (migrationReason plus 124 or 131). */
const IMMIGRATION_REASON_BASE = 124;
const EMIGRATION_REASON_BASE = 131;
/** The tool value of the migration step (BuildingNone): only then are the reason-free warnings posted. */
export const NO_TOOL = 0;
/** Population below which no migration warning is posted. */
const MINIMUM_POPULATION = 20;
/** Soldiers and enemies above which nobody immigrates. */
const SOLDIER_LIMIT = 3;
/** Newcomers from which people are said to be immigrating. */
const NEWCOMER_THRESHOLD = 5;
/** Migration percentage from which people are said to be immigrating. */
const HIGH_PERCENTAGE = 80;
/** Migration reasons that the first two campaign missions keep quiet. */
const QUIET_TUTORIAL_REASONS = new Set([0, 1, 3, 5]);

/**
 * Posts the migration warning (native HousingMigrationPostMessage). The editor gate of the migration step's binding is
 * the scenario's kingdom-supplies-grain cell, while the housing commit binds the real editor flag; the scenario mode
 * is the saved custom-scenario flag; the first two missions of the campaign keep the reasons 0, 1, 3 and 5 quiet.
 * @param {Object} state city state with city, kingdomSuppliesGrain, scenarioMode, missionId and hostSettings
 * @param {number} [tool] the building being placed, or NO_TOOL for the migration step
 * @param {number} [editorGate] the bound editor cell (default: the migration step's kingdom-supplies-grain cell)
 * @returns {void}
 */
export function postMigrationMessage(state, tool = NO_TOOL, editorGate = state.kingdomSuppliesGrain ?? 0) {
  if (editorGate === 1 || editorGate === true) return;
  const city = state.city;
  if (!city || (city.population ?? 0) < MINIMUM_POPULATION) return;
  const reason = (city.migrationReason ?? 0) >>> 0;
  const scenarioMode = state.scenarioMode ?? 0;
  const missionId = state.hostSettings?.missionId ?? state.missionId ?? 0;
  if (scenarioMode === 0 && missionId < 2 && QUIET_TUTORIAL_REASONS.has(reason)) return;
  const housingShort = (city.refusedImmigrantsToday ?? 0) !== 0 || (city.roomInHouses ?? 0) <= 0;
  let message;
  if ((city.migrationState ?? 0) === 0) {
    if ((city.kingdomSoldiersPresent ?? 0) + (city.enemiesInCity ?? 0) > SOLDIER_LIMIT) {
      postCityWarning(state, Warning.enemiesPreventImmigration);
      return;
    }
    if ((city.migrationNewcomers ?? 0) >= NEWCOMER_THRESHOLD) {
      if (tool === NO_TOOL) postCityWarning(state, Warning.peopleImmigrating);
      return;
    }
    if (housingShort) {
      if (tool === NO_TOOL) postCityWarning(state, Warning.lackOfHousingPreventsImmigration);
      return;
    }
    if ((city.migrationPercentage ?? 0) >= HIGH_PERCENTAGE) {
      if (tool === NO_TOOL) postCityWarning(state, Warning.peopleImmigrating);
      return;
    }
    message = (reason + IMMIGRATION_REASON_BASE) >>> 0;
  } else {
    if (city.migrationState !== 1) return;
    if (housingShort) {
      if (tool === NO_TOOL) postCityWarning(state, Warning.lackOfHousingDrivesPeopleAway);
      return;
    }
    message = (reason + EMIGRATION_REASON_BASE) >>> 0;
  }
  if (message !== 0) postCityWarning(state, message);
}
