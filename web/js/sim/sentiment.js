/**
 * Daily sentiment: the mood of every house from the labour, wage, tax, housing and food effects, the city
 * happiness average and the mood warnings.
 * Original owner: game/city/SentimentUpdateLive.c (CitySentimentUpdateLive), run by DayStepSentiment on days 0 and 8.
 * The mood tables, the house models, the difficulty, the wage and housing callbacks, the temple checks and the
 * warning poster come from `state.sentimentConfig`, supplied by the host. Without it the step is skipped.
 */
import { BuildingState } from "./cityState.js";
import { calculateHousePopulationTypes, highestBuildingIdOf } from "./calendarSteps.js";

/** Mood cause value that means no cause (game/city/MoodCauseIds.h: LowMoodCauseNone). */
const LOW_MOOD_CAUSE_NONE = 0;
/** Number of tax-mood steps the tax index is clamped to. */
const TAX_INDEX_CLAMP = 10;
/** Population below which the house moods are reset to the base value without effects. */
const MIN_POPULATION_EFFECTS = 300;
/** Population below which the reset base mood gets a bonus. */
const MIN_POPULATION_BASE_BONUS = 200;
/** Base mood bonus of a house below the bonus population. */
const BASE_MOOD_BONUS = 10;
/** Default city happiness when no house is occupied. */
const DEFAULT_HAPPINESS = 60;
/** Happiness added by the Bast temple upgrade. */
const BAST_TEMPLE_BONUS = 10;
/** Temple upgrade level that gives the happiness bonus. */
const BAST_TEMPLE_UPGRADE_LEVEL = 2;
/** Happiness cap. */
const HAPPINESS_MAX = 100;
/** Number of houses scanned by the step (native loop bound, id < 4000). */
const HOUSE_SCAN_LIMIT = 4000;
/** Food effect of a house with full variety. */
const FOOD_FULL_VARIETY = 2;
/** Food effect of a house with one food type. */
const FOOD_PARTIAL_VARIETY = 1;
/** Hunger months at which the food effect becomes worst. */
const HUNGER_LIMIT = 3;
/** Message ids of the mood warnings (native message ids). */
const MOOD_MESSAGE_ZERO = 105;
const MOOD_MESSAGE_FULL = 116;
const MOOD_MESSAGE_STEP_BASE = 106;
/** Mood warnings fire only below this happiness (detail message). */
const MOOD_DETAIL_LIMIT = 50;
/** Warning mode at which mood warnings are posted. */
const WARNING_MODE_MOOD = 2;

/**
 * Wraps a value to a signed 8-bit field (the native int8 house sentiment).
 * @param {number} value integer value
 * @returns {number} the int8 value
 */
function int8(value) { return (value << 24) >> 24; }

/**
 * Reports whether a building record is an occupied house.
 * @param {Object|undefined} building building record
 * @returns {boolean} true for an in-use house with a size
 */
function isHouse(building) {
  return building !== undefined && building.state === BuildingState.InUse && (building.houseSize ?? 0) !== 0;
}

/**
 * The population of the houses, counted as the native census callback counts it (HousePopulationCalculateTypes): the
 * count also renews the city totals of the people in huts, poor housing, residences and fine housing.
 * @param {Object} state city state with city and buildings
 * @returns {number} the house population
 */
function housePopulationOf(state) {
  return calculateHousePopulationTypes(state, highestBuildingIdOf(state));
}

/**
 * Computes the wage mood effect from the wage gap (wageEffect of CitySentimentUpdateLive).
 * @param {number} gap wage rate minus kingdom wage rate minus the wage bonus
 * @returns {number} the wage effect
 */
function wageEffectOf(gap) {
  if (gap < 0) {
    const half = Math.trunc(gap / 2);
    return half !== 0 ? half : -1;
  }
  if (gap >= 8) return 4;
  if (gap >= 5) return 3;
  if (gap >= 2) return 2;
  return gap > 0 ? 1 : 0;
}

/**
 * Computes the unemployment mood effect (laborEffect of CitySentimentUpdateLive).
 * @param {number} rate unemployment percentage
 * @returns {number} the labour effect
 */
function laborEffectOf(rate) {
  if (rate >= 26) return -3;
  if (rate >= 18) return -2;
  if (rate >= 11) return -1;
  return rate < 5 ? 1 : 0;
}

/**
 * Runs the daily sentiment update (CitySentimentUpdateLive): house moods, the happiness average and the warnings.
 * Does nothing without state.sentimentConfig or state.city.
 * @param {Object} state city state with sentimentConfig
 */
export function updateSentiment(state) {
  const config = state.sentimentConfig;
  if (!config || !state.city) return;
  const city = state.city;
  const difficulty = config.difficulty ?? state.difficulty ?? 0;
  const wage = config.wageBonus(state);
  const population = config.housePopulation ? config.housePopulation(state) : housePopulationOf(state);
  if (population < city.population) config.removeCensus?.(state, city.population - population);
  let tax = city.taxCoverage?.[2] ?? 0;
  tax = tax !== 0 ? Math.trunc((tax + 10) / 10) : 0;
  if (tax > TAX_INDEX_CLAMP) tax = TAX_INDEX_CLAMP;
  const taxEffect = config.taxMood[((city.taxRate ?? 0) * 11 + tax) | 0] ?? 0;
  const wageEffect = wageEffectOf(((city.wageRate ?? 0) - (city.wageRateKingdom ?? 0) - wage) | 0);
  city.sentimentWageRate = city.wageRate ?? 0;
  const unemployment = city.unemploymentRate ?? 0;
  const laborEffect = laborEffectOf(unemployment);
  city.sentimentUnemployment = unemployment;
  let housing = 0;
  if (city.sentimentHousingDue) {
    housing = config.housingMood(state);
    city.sentimentHousingDue = 0;
  } else {
    city.sentimentHousingDue = 1;
  }
  let foodCount = 0;
  let houseCount = 0;
  let foodSum = 0;
  let housingSum = 0;
  let foodEffect = 0;
  let housingEffect = 0;
  let labor = laborEffect;
  let wages = wageEffect;
  let taxes = taxEffect;
  for (let id = 1; id < HOUSE_SCAN_LIMIT; id += 1) {
    const building = state.buildings[id];
    if (!isHouse(building)) continue;
    const baseMood = config.baseMood[difficulty] ?? 0;
    if (!building.housePopulation) {
      building.houseSentiment = int8(baseMood + BASE_MOOD_BONUS);
      continue;
    }
    if (city.population < MIN_POPULATION_EFFECTS) {
      foodEffect = 0;
      labor = 0;
      taxes = 0;
      wages = 0;
      housingEffect = 0;
      building.houseSentiment = int8(baseMood + (city.population < MIN_POPULATION_BASE_BONUS ? BASE_MOOD_BONUS : 0));
      building.houseCrimeRisk = 0;
      continue;
    }
    const model = config.houseModels[building.subtype] ?? { foodTypes: 0, crimeGrowth: 0 };
    building.houseCrimeRisk = ((building.houseCrimeRisk ?? 0) + model.crimeGrowth) | 0;
    building.houseSentiment = int8((building.houseSentiment ?? 0) + labor + wages + taxes);
    houseCount += 1;
    foodEffect = 0;
    housingEffect = 0;
    if (model.foodTypes === 0) {
      housingSum = (housingSum + housing) | 0;
      building.houseHungerMonths = 0;
      housingEffect = housing;
    } else {
      foodCount += 1;
      const variety = building.houseFoodVariety ?? 0;
      if (variety >= 2) {
        foodEffect = FOOD_FULL_VARIETY;
        building.houseHungerMonths = 0;
      } else if (variety === 1) {
        foodEffect = FOOD_PARTIAL_VARIETY;
        building.houseHungerMonths = 0;
      } else {
        building.houseHungerMonths = Math.min((building.houseHungerMonths ?? 0) + 1, HUNGER_LIMIT);
        const hunger = building.houseHungerMonths;
        foodEffect = hunger >= 3 ? -3 : hunger >= 2 ? -2 : -1;
      }
      foodSum = (foodSum + foodEffect) | 0;
    }
    building.houseSentiment = int8((building.houseSentiment ?? 0) + housingEffect + foodEffect);
    if (building.houseSentiment < 0) building.houseSentiment = 0;
    if (building.houseSentiment > HAPPINESS_MAX) building.houseSentiment = HAPPINESS_MAX;
  }
  if (foodCount) foodEffect = Math.trunc(foodSum / foodCount);
  if (houseCount) housingEffect = Math.trunc(housingSum / houseCount);
  let count = 0;
  let sum = 0;
  for (let id = 1; id < HOUSE_SCAN_LIMIT; id += 1) {
    const building = state.buildings[id];
    if (isHouse(building) && building.housePopulation) {
      count += 1;
      sum = (sum + (building.houseSentiment ?? 0)) | 0;
    }
  }
  if (count === 0) {
    city.happiness = DEFAULT_HAPPINESS;
  } else {
    city.happiness = Math.trunc(sum / count);
    if (city.templeComplexPlaced && config.templeIsBast?.(state) &&
        config.templeUpgradePresent?.(state, BAST_TEMPLE_UPGRADE_LEVEL)) {
      city.happiness = Math.min(HAPPINESS_MAX, (city.happiness + BAST_TEMPLE_BONUS) | 0);
    }
  }
  let worst = 0;
  const effects = [foodEffect, labor, taxes, wages, housingEffect];
  city.sentimentLowMoodCause = city.sentimentLowMoodCause ?? LOW_MOOD_CAUSE_NONE;
  effects.forEach((effect, i) => {
    if (effect < worst) {
      worst = effect;
      city.sentimentLowMoodCause = i + 1;
    }
  });
  const previous = city.previousHappiness ?? 0;
  if ((state.warningMode >= WARNING_MODE_MOOD || state.scenarioMode) &&
      Math.trunc(previous / 10) !== Math.trunc(city.happiness / 10) && city.population > MIN_POPULATION_EFFECTS) {
    const mood = city.happiness;
    const reason = city.sentimentLowMoodCause;
    let message;
    if (mood <= 0) message = MOOD_MESSAGE_ZERO;
    else if (mood >= HAPPINESS_MAX) message = MOOD_MESSAGE_FULL;
    else message = Math.trunc(mood / 10) + MOOD_MESSAGE_STEP_BASE;
    const detail = mood < MOOD_DETAIL_LIMIT && reason !== LOW_MOOD_CAUSE_NONE ? reason + MOOD_MESSAGE_FULL : 0;
    if (message) config.postWarning?.(state, message);
    if (detail) config.postWarning?.(state, detail);
  }
  city.previousHappiness = city.happiness;
}

/**
 * Runs the sentiment step of the day step: days 0 and 8 of each month.
 * @param {Object} state city state with the day
 */
export function runSentimentStep(state) {
  if (state.day === 0 || state.day === 8) updateSentiment(state);
}
