/**
 * Health rating: the population-weighted house health score, the plague and malaria spread, the rating move
 * toward its target and the disease countdowns of the houses.
 * Original owner: game/city/HealthRatingLive.c (CityHealthUpdateRatingLive), run by DayStepHealthRating in the
 * monthly block before the month increment.
 * House health updates, disease spread, the temple and population bonus tables, the random disease roll and the
 * message posters come from `state.healthConfig`, supplied by the host. Without it the step is skipped.
 */
import { BuildingState } from "./cityState.js";
import { adjustByPercentage, scaleValueToPercent, PERCENTAGE_SCALE_OK } from "./percentage.js";

/** Health rating of the shortcut case (no robber warning and no scenario penalty). */
const SHORTCUT_HEALTH = 75;
/** Robber warning level below which the shortcut applies. */
const ROBBER_WARNING_LIMIT = 2;
/** Health move per month toward the target. */
const HEALTH_STEP = 2;
/** Population above which messages are posted. */
const MESSAGE_POPULATION = 300;
/** Health range of the rating. */
const HEALTH_MIN = 0;
const HEALTH_MAX = 100;
/** Health below which the decrease message is posted. */
const LOW_HEALTH = 20;
/** Health range in which the messages are posted. */
const MESSAGE_HEALTH_LIMIT = 40;
/** Health from which the increase message ids start. */
const MIN_INCREASE_MESSAGE_HEALTH = 10;
/** Message id base of the health increase messages. */
const INCREASE_MESSAGE_BASE = 98;
/** Message id base of the health decrease messages. */
const DECREASE_MESSAGE_BASE = 95;
/** Malaria and plague risk value that marks a house as infected. */
const FULL_RISK = 1000;
/** Health percent of the Bast temple upgrade. */
const BAST_HEALTH_PERCENT = 105;
/** Temple upgrade level of the Bast health bonus. */
const BAST_UPGRADE_LEVEL = 1;
/** Number of houses scanned (native loop bound, id < 4000). */
const HOUSE_SCAN_LIMIT = 4000;
/** Score points per service (mortuary, physician, food variety). */
const MORTUARY_POINTS = 25;
const PHYSICIAN_POINTS = 15;
const VARIETY_ONE_POINTS = 10;
const VARIETY_TWO_POINTS = 5;
const VARIETY_THREE_POINTS = 5;
const VARIETY_PHYSICIAN_POINTS = 40;
/** Single-precision 0.01 as the native float constant. */
const HEALTH_FACTOR = Math.fround(0.01);
/** Index of the bonus pair values in the population bonus table. */
const BONUS_TABLE_SIZE = 10;

/**
 * Wraps a value to a signed 32-bit integer.
 * @param {number} value integer value
 * @returns {number} the int32 value
 */
function int32(value) { return value | 0; }

/**
 * Reports whether a building record is an occupied house with population.
 * @param {Object|undefined} building building record
 * @returns {boolean} true for an in-use house with a size and people
 */
function isPopulatedHouse(building) {
  return building !== undefined && building.state === BuildingState.InUse &&
    (building.houseSize ?? 0) !== 0 && (building.housePopulation ?? 0) !== 0;
}

/**
 * Computes the service score of one house (score of HealthRatingLive.c).
 * @param {Object} building house record with the access flags and food variety
 * @returns {number} the score
 */
function houseScore(building) {
  const variety = building.houseFoodVariety ?? 0;
  return (building.houseMortuaryAccess ? MORTUARY_POINTS : 0) +
    (building.housePhysicianAccess ? PHYSICIAN_POINTS : 0) +
    (variety ? VARIETY_ONE_POINTS : 0) +
    (variety > 1 ? VARIETY_TWO_POINTS : 0) +
    (variety > 2 ? VARIETY_THREE_POINTS : 0) +
    (variety && building.housePhysicianAccess ? VARIETY_PHYSICIAN_POINTS : 0);
}

/**
 * Computes the target health of the population-weighted house score (ScaleValueToPercent of the weighted sum).
 * Calls config.updateHouse for every populated house and spreads the plague and malaria. state.healthRecalculate asks the
 * houses to search their water and marsh distances again: it is set when a city starts (native SavedGameInitialize, here
 * an unset value) and while a flood rises or recedes.
 * @param {Object} state city state with healthConfig
 * @returns {{ok:boolean, value:number, plagueHouses:number}} the percent, ok=false on a divide fault
 */
function weightedHealth(state) {
  const config = state.healthConfig;
  let total = 0;
  let weighted = 0;
  let plagueHouses = 0;
  for (let id = 1; id < HOUSE_SCAN_LIMIT; id += 1) {
    const building = state.buildings[id];
    if (!isPopulatedHouse(building)) continue;
    total = int32(total + building.housePopulation);
    config.updateHouse(state, id, state.healthRecalculate ?? 1);
    if (building.houseMalariaRisk === FULL_RISK) {
      config.spreadPlague(state, id);
      plagueHouses = int32(plagueHouses + 1);
    } else if (building.housePlagueRisk === FULL_RISK) {
      config.spreadMalaria(state, id);
    }
    const score = houseScore(building);
    weighted = int32(weighted + Math.trunc(score * HEALTH_FACTOR * building.housePopulation));
  }
  state.healthRecalculate = 0;
  const percent = scaleValueToPercent(weighted, total);
  return { ok: percent.status === PERCENTAGE_SCALE_OK, value: percent.value, plagueHouses };
}

/**
 * Runs the health rating update (CityHealthUpdateRatingLive). Does nothing without state.healthConfig or state.city.
 * @param {Object} state city state with healthConfig and scenario
 */
export function updateHealthRating(state) {
  const config = state.healthConfig;
  if (!config || !state.city) return;
  const city = state.city;
  city.plagueHouseCount = 0;
  const shortcut = (state.scenario?.robberWarning ?? 0) < ROBBER_WARNING_LIMIT &&
    (state.scenario?.scenarioPenalty ?? 0) === 0;
  if (shortcut) {
    city.healthRating = SHORTCUT_HEALTH;
    city.targetHealth = SHORTCUT_HEALTH;
  } else {
    const result = weightedHealth(state);
    if (!result.ok) {
      config.divideFault?.(state);
      return;
    }
    city.plagueHouseCount = result.plagueHouses;
    city.targetHealth = result.value;
    let bonus = 0;
    for (let i = 0; i < BONUS_TABLE_SIZE; i += 1) {
      const [limit, value] = config.populationBonus[i];
      if (city.population < limit) {
        bonus = value;
        break;
      }
    }
    city.targetHealth = int32(result.value + bonus);
    if (city.templeComplexPlaced && config.templeIsBast?.(state) &&
        config.templeUpgradePresent?.(state, BAST_UPGRADE_LEVEL)) {
      city.targetHealth = adjustByPercentage(city.targetHealth, BAST_HEALTH_PERCENT);
    }
    if (config.rollDisease?.(state, city.healthRating ?? 0)) config.startPlague?.(state);
    const old = city.healthRating ?? 0;
    const target = city.targetHealth;
    let message = 0;
    if (old < target) {
      city.healthRating = Math.min(target, old + HEALTH_STEP);
      const n = city.healthRating;
      if (Math.trunc(old / 10) !== Math.trunc(n / 10) && city.population > MESSAGE_POPULATION &&
          n >= MIN_INCREASE_MESSAGE_HEALTH && n < MESSAGE_HEALTH_LIMIT) {
        message = INCREASE_MESSAGE_BASE + Math.trunc(n / 10);
      }
    } else if (old > target) {
      city.healthRating = Math.max(target, old - HEALTH_STEP);
      const n = city.healthRating;
      if (((Math.trunc(old / 10) !== Math.trunc(n / 10) && city.population > MESSAGE_POPULATION) || n < LOW_HEALTH) &&
          n < MESSAGE_HEALTH_LIMIT) {
        message = DECREASE_MESSAGE_BASE + (n < 10 ? 0 : Math.trunc(n / 10));
      }
    }
    if (message) config.postMessage?.(state, message);
    city.healthRating = Math.min(HEALTH_MAX, Math.max(HEALTH_MIN, city.healthRating));
  }
  for (let id = 1; id < HOUSE_SCAN_LIMIT; id += 1) {
    const building = state.buildings[id];
    if (building && building.state === BuildingState.InUse && (building.houseSize ?? 0) &&
        building.houseDiseaseState && building.houseDiseaseCountdown) {
      building.houseDiseaseCountdown = int32(building.houseDiseaseCountdown - 1);
      if (!building.houseDiseaseCountdown) building.houseDiseaseState = 0;
    }
  }
  if (!shortcut) {
    config.decreasePlagueDistance?.(state);
    config.postDiseaseMessages?.(state);
  }
}

/**
 * Runs the health step of the monthly block (DayStepHealthRating).
 * @param {Object} state city state
 */
export function runHealthStep(state) {
  updateHealthRating(state);
}
