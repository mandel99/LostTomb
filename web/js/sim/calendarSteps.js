/**
 * Calendar steps of the day, month and year tick: the house crime risk (DayStepHousePopulation, native
 * PopulationUpdateHouseCrimeRisk), the monthly population history (DayStepPopulationHistory, AgeCounts.c) and the
 * yearly house population request (DayStepYearHousePopulation, CultureMetrics.c with HousePopulationCalculateTypes).
 * Native owners: game/population/PlayerCensusLive.c, game/population/AgeCounts.c, game/population/CultureMetrics.c,
 * game/building/TypeQueries.c, game/platform/WindowsSimulation.c (DayStep dispatch).
 * The Ra group comes from state.raTempleComplex (hostConfig.js, BuildingGroupIndex); its altar upgrade is read from the
 * templeUpgrade field of the complex building (TempleUpgradePresent).
 */
import { BuildingState, BUILDING_CAPACITY } from "./cityState.js";
import { createCrtRandom, crtRandomNext } from "./random.js";

/** Crime risk bounds of a house (PopulationUpdateHouseCrimeRisk clamp). */
const CRIME_RISK_MIN = 0;
const CRIME_RISK_MAX = 1000;
/** Happiness that leaves the crime risk unchanged (80 minus happiness, divided by 5). */
const CRIME_HAPPINESS_BASE = 80;
const CRIME_HAPPINESS_DIVISOR = 5;
/** Crime risk change of an Ra temple complex with its upgrade. */
const RA_TEMPLE_CRIME_BONUS = -2;
/** Temple upgrade value of the altar (TempleUpgradePresent upgrade 1) and the value that holds every upgrade. */
const RA_ALTAR_UPGRADE = 1;
const ALL_TEMPLE_UPGRADES = 3;
/** Number of monthly population history values (PopulationHistoryCount). */
const POPULATION_HISTORY_COUNT = 2400;
/** Building states that never count as houses in the house population totals (HousePopulationCalculateTypes). */
const EXCLUDED_HOUSE_STATES = Object.freeze([
  BuildingState.Unused, BuildingState.Undo, BuildingState.DeletedByGame, BuildingState.DeletedByPlayer,
]);
/** Subtype thresholds of the house population classes (huts, poor, residences, fine). */
const HUT_LEVEL_LIMIT = 2;
const POOR_LEVEL_LIMIT = 4;
const RESIDENCE_LEVEL_MIN = 9;
const FINE_LEVEL_MIN = 13;

/**
 * Highest building id scanned by the house totals: the state value when set, otherwise the table end.
 * @param {Object} state city state
 * @returns {number} highest building id
 */
export function highestBuildingIdOf(state) {
  return state.highestBuildingId ?? BUILDING_CAPACITY - 1;
}

/**
 * Crime risk of every house in use with people, moved by the happiness of the city (DayStepHousePopulation, daily).
 * The risk is clamped to its bounds and an Ra temple upgrade lowers it further.
 * @param {Object} state city state with city, buildings and raTempleComplex
 * @returns {void}
 */
export function updateHouseCrimeRisk(state) {
  const city = state.city;
  const adjustment = Math.trunc((CRIME_HAPPINESS_BASE - (city.happiness | 0)) / CRIME_HAPPINESS_DIVISOR);
  const upgrade = state.buildings[city.templeComplexBuildingId]?.templeUpgrade ?? 0;
  const raBonus = city.templeComplexPlaced !== 0 && state.raTempleComplex === true && (upgrade === ALL_TEMPLE_UPGRADES || upgrade === RA_ALTAR_UPGRADE)
    ? RA_TEMPLE_CRIME_BONUS : 0;
  const buildings = state.buildings;
  for (let id = 1; id < buildings.length; id += 1) {
    const house = buildings[id];
    if (!house || house.state !== BuildingState.InUse || !house.houseSize || !house.housePopulation) continue;
    const risk = (house.houseCrimeRisk + raBonus + adjustment) | 0;
    house.houseCrimeRisk = Math.min(CRIME_RISK_MAX, Math.max(CRIME_RISK_MIN, risk));
  }
}

/**
 * Recomputes the house population totals of the city by class: huts, poor housing, residences and fine housing
 * (HousePopulationCalculateTypes). Houses are the buildings with a house size in a state that counts.
 * @param {Object} state city state with city and buildings
 * @param {number} highestId highest building id to scan
 * @returns {number} total population of the houses
 */
export function calculateHousePopulationTypes(state, highestId) {
  const city = state.city;
  let total = 0;
  city.populationInPoorHousing = 0;
  city.populationInFineHousing = 0;
  city.populationInHuts = 0;
  city.populationInResidences = 0;
  for (let id = 1; id <= highestId; id += 1) {
    const house = state.buildings[id];
    if (!house || EXCLUDED_HOUSE_STATES.includes(house.state) || house.houseSize === 0) continue;
    const population = house.housePopulation | 0;
    const level = house.subtype | 0;
    total = (total + population) | 0;
    if (level < HUT_LEVEL_LIMIT) city.populationInHuts = (city.populationInHuts + population) | 0;
    if (level < POOR_LEVEL_LIMIT) city.populationInPoorHousing = (city.populationInPoorHousing + population) | 0;
    if (level > RESIDENCE_LEVEL_MIN) city.populationInResidences = (city.populationInResidences + population) | 0;
    if (level > FINE_LEVEL_MIN) city.populationInFineHousing = (city.populationInFineHousing + population) | 0;
  }
  return total;
}

/**
 * Appends the city population to the monthly history ring (DayStepPopulationHistory, PopulationHistoryRecordMonth).
 * @param {Object} state city state with city.populationHistory, populationHistoryWriteIndex and recorded count
 * @returns {void}
 */
export function recordPopulationHistory(state) {
  const city = state.city;
  const index = city.populationHistoryWriteIndex | 0;
  city.populationHistory[index] = city.population | 0;
  const next = index + 1 >= POPULATION_HISTORY_COUNT ? 0 : index + 1;
  city.populationHistoryWriteIndex = next;
  city.populationHistoryRecordedCount = (city.populationHistoryRecordedCount + 1) | 0;
}

/**
 * Yearly house population step (DayStepYearHousePopulation): marks the yearly census update as requested for the
 * current city and recomputes the house population classes. The yearly ageing and births consume the flag (yearlyPopulation.js).
 * @param {Object} state city state with city and buildings
 * @returns {void}
 */
export function requestYearlyPopulationUpdate(state) {
  state.city.yearlyUpdateRequested = 1;
  calculateHousePopulationTypes(state, highestBuildingIdOf(state));
}

/** Mask of the fire spread direction: eight neighbours (BuildingMaintenanceUpdateFireDirection). */
const FIRE_DIRECTION_MASK = 7;

/**
 * Fire spread direction of the year (DayStepFireDirection, BuildingMaintenanceUpdateFireDirection): one CRT roll
 * masked to eight directions. The fire step reads it as state.spreadDirection.
 * @param {Object} state city state; state.crtRandom holds the CRT rand state (created from state.crtSeed when absent)
 * @returns {void}
 */
export function updateFireDirection(state) {
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  state.spreadDirection = crtRandomNext(state.crtRandom) & FIRE_DIRECTION_MASK;
}

/** Slots of the active-service counts that hold the yearly import and export totals (resource ids of game meat and fish). */
const IMPORT_TOTAL_SLOT = 8;
const EXPORT_TOTAL_SLOT = 7;

/**
 * Monthly trade statistics (DayStepTradeStats, EmpireUpdateYearlyTradeStats): the current-year values take the
 * running totals of the active-service counts, the previous-year values take the accumulators, and the accumulators
 * restart at zero.
 * @param {Object} state city state with city and serviceActives
 * @returns {void}
 */
export function updateYearlyTradeStats(state) {
  const city = state.city;
  if (!city) return;
  const actives = state.serviceActives ?? [];
  city.importsCurrentYear = (actives[IMPORT_TOTAL_SLOT] ?? 0) >>> 0;
  city.importsPreviousYear = (city.importsAccumulator ?? 0) >>> 0;
  city.importsAccumulator = 0;
  city.exportsCurrentYear = (actives[EXPORT_TOTAL_SLOT] ?? 0) >>> 0;
  city.exportsPreviousYear = (city.exportsAccumulator ?? 0) >>> 0;
  city.exportsAccumulator = 0;
}
