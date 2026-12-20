/**
 * Yearly population update of the current city: ageing and deaths per decade, births into the newborn age bucket
 * and the yearly totals. Original owners: game/population/Migration.c (PopulationManagerPopulationAgeing,
 * PopulationManagerPopulationBirths, called from PopulationManagerMonthlyUpdate when yearlyUpdateRequested is set),
 * game/population/DemographyTables.c (birth and death rates), game/runtime/NativeLeafQueries.c
 * (PopulationRemoveFromDecade), game/building/TypeQueries.c (HousePopulationAdd, HousePopulationRemove) and
 * game/population/CultureMetrics.c (PopulationRebuildYearlyTotals).
 */
import { AGE_BUCKET_COUNT, BuildingState } from "./cityState.js";
import { adjustByPercentage } from "./percentage.js";

/** Birth rate in percent per decade of age (populationBirthRates). */
export const POPULATION_BIRTH_RATES = Object.freeze([0, 3, 16, 9, 2, 0, 0, 0, 0, 0]);
/** Death rate in percent per decade of age, one row per health decade (populationDeathRates). */
export const POPULATION_DEATH_RATES = Object.freeze([
  [20, 10, 5, 10, 20, 30, 50, 85, 100, 100],
  [15, 8, 4, 8, 16, 25, 45, 70, 90, 100],
  [10, 6, 2, 6, 12, 20, 30, 55, 80, 90],
  [5, 4, 0, 4, 8, 15, 25, 40, 65, 80],
  [3, 2, 0, 2, 6, 12, 20, 30, 50, 70],
  [2, 0, 0, 0, 4, 8, 15, 25, 40, 60],
  [1, 0, 0, 0, 2, 6, 12, 20, 30, 50],
  [0, 0, 0, 0, 0, 4, 8, 15, 20, 40],
  [0, 0, 0, 0, 0, 2, 6, 10, 15, 30],
  [0, 0, 0, 0, 0, 0, 4, 5, 10, 20],
  [0, 0, 0, 0, 0, 0, 0, 2, 5, 10],
]);
/** Age buckets per decade of age. */
const DECADE_SIZE = 10;
/** Number of decades that carry birth and death rates. */
const DECADE_COUNT = 10;
/** Highest health rating row index of the death table (health rating 100 gives row 10). */
const DEATH_ROW_MAX = 10;
/** Building ids scanned by the house cursors wrap after this id (HousePopulationAdd/Remove). */
const HOUSE_ID_LAST = 3999;
/** Attempt limits of the house cursors (native loop bounds). */
const ADD_ATTEMPTS = 4000;
const REMOVE_ATTEMPTS = 16000;
/** Consecutive empty buckets after which the decade removal gives up (PopulationRemoveFromDecade). */
const DECADE_MISS_LIMIT = 10;
/** Multiplier of a merged house in the capacity of the add step. */
const MERGED_HOUSE_FACTOR = 4;

/**
 * Sum of the age buckets of one decade (PopulationAgeGroup).
 * @param {number[]} ages age buckets of a city
 * @param {number} decade decade index 0..9
 * @returns {number} people in the decade
 */
export function decadeTotal(ages, decade) {
  let count = 0;
  for (let age = 0; age < DECADE_SIZE; age += 1) count = (count + ages[decade * DECADE_SIZE + age]) | 0;
  return count;
}

/**
 * Removes people from one decade, cycling its buckets from the first one (PopulationRemoveFromDecade).
 * @param {number[]} ages age buckets of a city (updated)
 * @param {number} decade decade index 0..9
 * @param {number} count people to remove
 * @returns {void}
 */
export function removeFromDecade(ages, decade, count) {
  let remaining = count | 0;
  let cursor = 0;
  let misses = 0;
  const start = decade * DECADE_SIZE;
  while (remaining !== 0 && misses < DECADE_MISS_LIMIT) {
    const index = start + cursor;
    if (ages[index] > 0) {
      ages[index] -= 1;
      remaining -= 1;
      misses = 0;
    } else {
      misses += 1;
    }
    cursor += 1;
    if (cursor >= DECADE_SIZE) cursor = 0;
  }
}

/**
 * Next house id of a cursor, wrapping from the last id to 1 (HousePopulationAdd/Remove).
 * @param {number} id current id
 * @returns {number} next id
 */
function nextHouseId(id) {
  return id + 1 > HOUSE_ID_LAST ? 1 : id + 1;
}

/**
 * Adds people to houses with room, cycling the house ids from the city cursor (HousePopulationAdd).
 * @param {Object} state city state with buildings and houseModels
 * @param {Object} city city record (lastUsedHouseAdd cursor updated)
 * @param {number} requested people to add
 * @returns {number} people added
 */
export function housePopulationAdd(state, city, requested) {
  let added = 0;
  let id = city.lastUsedHouseAdd | 0;
  for (let attempt = 1; attempt < ADD_ATTEMPTS; attempt += 1) {
    if (requested <= added) return added;
    id = nextHouseId(id);
    const house = state.buildings[id];
    if (!house) continue;
    const population = house.housePopulation | 0;
    if (house.state !== BuildingState.InUse || !house.houseSize || (house.distanceFromEntry | 0) <= 0 || population <= 0) {
      continue;
    }
    city.lastUsedHouseAdd = id;
    let capacity = state.houseModels[house.subtype | 0]?.maxPeople | 0;
    if (house.houseIsMerged) capacity *= MERGED_HOUSE_FACTOR;
    if (capacity > population) {
      added += 1;
      house.housePopulation = population + 1;
      house.housePopulationRoom = capacity - (population + 1);
    }
  }
  return added;
}

/**
 * Removes people from occupied houses, cycling the house ids from the city cursor (HousePopulationRemove).
 * @param {Object} state city state with buildings
 * @param {Object} city city record (lastUsedHouseRemove cursor updated)
 * @param {number} requested people to remove
 * @returns {number} people removed
 */
export function housePopulationRemove(state, city, requested) {
  let removed = 0;
  let id = city.lastUsedHouseRemove | 0;
  for (let attempt = 1; attempt < REMOVE_ATTEMPTS; attempt += 1) {
    if (requested <= removed) return removed;
    id = nextHouseId(id);
    const house = state.buildings[id];
    if (!house || house.state !== BuildingState.InUse || !house.houseSize) continue;
    city.lastUsedHouseRemove = id;
    if (house.housePopulation > 0) {
      removed += 1;
      house.housePopulation -= 1;
    }
  }
  return removed;
}

/**
 * Ages the city one year: shifts every age bucket up, then removes the deaths per decade from the oldest decade
 * down, carrying the people of age 99 into the first decade (PopulationManagerPopulationAgeing).
 * @param {Object} state city state with buildings, cities and currentCity
 * @param {Object} city city record of the current player
 * @returns {void}
 */
export function populationAgeing(state, city) {
  const ages = city.peopleAtAge;
  let carry = ages[AGE_BUCKET_COUNT - 1] | 0;
  for (let age = AGE_BUCKET_COUNT - 1; age > 0; age -= 1) ages[age] = ages[age - 1];
  ages[0] = 0;
  city.deathsThisYear = 0;
  const row = Math.min(DEATH_ROW_MAX, Math.trunc((city.healthRating | 0) / DECADE_SIZE));
  for (let decade = DECADE_COUNT - 1; decade >= 0; decade -= 1) {
    const rate = POPULATION_DEATH_RATES[row][decade];
    let amount = adjustByPercentage(decadeTotal(ages, decade), rate);
    amount = housePopulationRemove(state, city, amount + carry);
    removeFromDecade(ages, decade, amount);
    carry = 0;
    city.deathsThisYear = (city.deathsThisYear + amount) | 0;
  }
}

/**
 * Adds births per decade of the parents into the newborn bucket, the houses take the newcomers first
 * (PopulationManagerPopulationBirths).
 * @param {Object} state city state with buildings and houseModels
 * @param {Object} city city record of the current player
 * @returns {void}
 */
export function populationBirths(state, city) {
  city.birthsThisYear = 0;
  for (let group = DECADE_COUNT - 1; group >= 0; group -= 1) {
    const requested = adjustByPercentage(decadeTotal(city.peopleAtAge, group), POPULATION_BIRTH_RATES[group]);
    const added = housePopulationAdd(state, city, requested);
    city.peopleAtAge[0] = (city.peopleAtAge[0] + added) | 0;
    city.birthsThisYear = (city.birthsThisYear + added) | 0;
  }
}

/**
 * Rebuilds the yearly totals after ageing and births and clears the request (PopulationRebuildYearlyTotals).
 * @param {Object} city city record of the current player
 * @returns {void}
 */
export function rebuildYearlyTotals(city) {
  city.yearlyUpdateRequested = 0;
  city.previousPopulation = city.population | 0;
  let total = 0;
  for (let age = 0; age < AGE_BUCKET_COUNT; age += 1) total = (total + city.peopleAtAge[age]) | 0;
  city.population = total;
  if (city.highestPopulation < total) city.highestPopulation = total;
  city.homelessRemovedThisYear = 0;
  city.cumulativePopulation = ((city.cumulativePopulation | 0) + total) | 0;
  city.yearsCounted = ((city.yearsCounted | 0) + 1) | 0;
  city.averagePopulation = Math.trunc(city.cumulativePopulation / city.yearsCounted) | 0;
}

/**
 * Runs the yearly update when the year's house population step requested it (PopulationManagerMonthlyUpdate).
 * @param {Object} state city state with buildings, houseModels and cities
 * @param {number} playerId index of the current city
 * @returns {void}
 */
export function runYearlyPopulationUpdate(state, playerId) {
  const city = state.cities[playerId];
  if (!city?.yearlyUpdateRequested) return;
  populationAgeing(state, city);
  populationBirths(state, city);
  rebuildYearlyTotals(city);
}
