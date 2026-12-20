/**
 * City simulation tick: the per-tick dispatcher, the tick phases, the day step and the monthly and yearly finance.
 * Original owners: game/runtime/SimulationTick.c (SimulationTickRun), game/simulation/TickPhases.c
 * (CityTickPhase, RunPhase), game/simulation/DayTick.c (GameDayTick), game/simulation/FinanceCalendar.c
 * (FinancePayMonthlyWages, FinancePayMonthlySalary, FinanceRollover*) and game/platform/WindowsSimulation.c
 * (FinanceLoad/FinanceStore, which map the CityRecord fields to the ledger).
 * Steps not yet ported are named no-ops; each TODO names the native step it stands for.
 */
import { advanceTickCounter, advanceDay, advanceMonth, advanceYear, emitCalendarEvent } from "./gameTime.js";
import { AGE_BUCKET_COUNT } from "./cityState.js";

/** Treasury floor below which the monthly salary is not paid (FinancePayMonthlySalary). */
export const SALARY_TREASURY_FLOOR = -5000;
/** Months that set the city state word (DayTick: months 0 and 6). */
const CITY_STATE_WORD_MONTHS = Object.freeze([0, 6]);
/** Value written to the city state word at those months. */
const CITY_STATE_WORD_VALUE = 2;

/* ---- Per-tick dispatcher (SimulationTickRun order) ---- */

/** TODO: port RandomGeneratorAdvance (SimulationTick.c, random generator in the save's randomFirst/randomSecond). */
function advanceRandomGenerator(state) { void state; }
/** TODO: port AnimationTickCountersAdvance (game/runtime/AnimationTickCounters.c). */
function advanceAnimationCounters(state) { void state; }
/** TODO: port reduceUndoTime (game/building/TickCounters.c, undo timer). */
function reduceUndoTime(state) { void state; }
/** TODO: port CityPlayerOneCountdownAdvance (SimulationTick.c countdown of player one). */
function advancePlayerOneCountdown(state) { void state; }
/** TODO: port updateFloods (game/simulation/FloodSimulation.c). */
function updateFloods(state) { void state; }
/** TODO: port updateWalkers (walker tick, game/platform/WindowsSimulation.c). */
function updateWalkers(state) { void state; }
/** TODO: port animateMonuments (game/rendering/MonumentSpotAnimation.c). */
function animateMonuments(state) { void state; }
/** TODO: port processEarthquakes (earthquake step, game/platform/WindowsSimulation.c). */
function processEarthquakes(state) { void state; }
/** TODO: port checkCityVictory (victory check, game/platform/WindowsSimulation.c). */
function checkCityVictory(state) { void state; }

/* ---- Tick phase steps (TickStep enum, game/simulation/TickPhases.h) ---- */

/** TODO: port TickStepGodsMood / GodsMoodStep (game/religion, phase 1). */
function stepGodsMood(state) { void state; }
/** TODO: port TickStepExportKeep (phase 2). */
function stepExportKeep(state) { void state; }
/** TODO: port TickStepDebtBailout (game/city/DebtBailout.c, phase 4). */
function stepDebtBailout(state) { void state; }
/** TODO: port TickStepArmies / armies(0) (phase 5). */
function stepArmies(state, second) { void state; void second; }
/** TODO: port TickStepRoadNetworks (phase 7). */
function stepRoadNetworks(state) { void state; }
/** TODO: port TickStepGranarySupply (phase 8). */
function stepGranarySupply(state) { void state; }
/** TODO: port TickStepFlagReset (phase 9). */
function stepFlagReset(state) { void state; }
/** TODO: port TickStepHighestIds (phase 10). */
function stepHighestIds(state) { void state; }

/**
 * Phase 11: population is the sum of the age buckets and the highest population is kept.
 * Port of the inline case in game/simulation/TickPhases.c (RunPhase).
 * @param {Object} state city state
 */
function stepPopulationCensus(state) {
  const city = state.city;
  let total = 0;
  for (let i = 0; i < AGE_BUCKET_COUNT; i += 1) total = (total + city.peopleAtAge[i]) | 0;
  city.population = total;
  if (city.highestPopulation < total) city.highestPopulation = total;
}

/** TODO: port TickStepHousesCovered (phase 12). */
function stepHousesCovered(state) { void state; }
/** TODO: port TickStepWarehouseStock (phase 16). */
function stepWarehouseStock(state) { void state; }
/** TODO: port TickStepFood (phase 17). */
function stepFood(state) { void state; }
/** TODO: port TickStepWorkshopStock (phase 18). */
function stepWorkshopStock(state) { void state; }
/** TODO: port TickStepDockWater (phase 19). */
function stepDockWater(state) { void state; }
/** TODO: port TickStepProduction (phase 20). */
function stepProduction(state) { void state; }
/** TODO: port TickStepVegetation (phase 20). */
function stepVegetation(state) { void state; }
/** TODO: port TickStepKingdomAccess (phase 21). */
function stepKingdomAccess(state) { void state; }
/** TODO: port TickStepHousingCapacity (phase 22). */
function stepHousingCapacity(state) { void state; }
/** TODO: port TickStepMigration (phase 23). */
function stepMigration(state) { void state; }
/** TODO: port TickStepOvercrowding (phase 24). */
function stepOvercrowding(state) { void state; }
/** TODO: port TickStepLaborDemand (phase 25). */
function stepLaborDemand(state) { void state; }
/** TODO: port TickStepUnemployment (phase 25). */
function stepUnemployment(state) { void state; }
/** TODO: port TickStepLaborShares (phase 25). */
function stepLaborShares(state) { void state; }
/** TODO: port TickStepLaborAssign (phase 25). */
function stepLaborAssign(state) { void state; }
/** TODO: port TickStepWaterLifts (phase 27). */
function stepWaterLifts(state) { void state; }
/** TODO: port TickStepWaterAccess (phase 28). */
function stepWaterAccess(state) { void state; }
/** TODO: port TickStepWalkerGeneration (phase 31). */
function stepWalkerGeneration(state) { void state; }
/** TODO: port TickStepTraders (phase 32). */
function stepTraders(state) { void state; }
/** TODO: port TickStepMonuments (phase 32). */
function stepMonuments(state) { void state; }
/** TODO: port TickStepBuildingCounts (phase 33). */
function stepBuildingCounts(state) { void state; }
/** TODO: port TickStepServiceCoverage (phase 33). */
function stepServiceCoverage(state) { void state; }
/** TODO: port TickStepMoneyValues (phase 34). */
function stepMoneyValues(state) { void state; }
/** TODO: port TickStepCultureDecay, including the temple god bonus branch of phase 35. */
function stepCultureDecay(state) { void state; }
/** TODO: port TickStepHouseCulture (phase 36). */
function stepHouseCulture(state) { void state; }
/** TODO: port TickStepDesirabilityBuildings and TickStepDesirabilityTerrain (phase 37). */
function stepDesirability(state) { void state; }
/** TODO: port TickStepBuildingDesirability (phase 38). */
function stepBuildingDesirability(state) { void state; }
/** TODO: port TickStepHouseEvolve (phase 39). */
function stepHouseEvolve(state) { void state; }
/** TODO: port TickStepLifecycle (phase 40). */
function stepLifecycle(state) { void state; }
/** TODO: port TickStepBurningRuins (phase 43). */
function stepBurningRuins(state) { void state; }
/** TODO: port TickStepFireDamage (phase 44). */
function stepFireDamage(state) { void state; }
/** TODO: port TickStepCriminals (phase 45). */
function stepCriminals(state) { void state; }
/** TODO: port TickStepServiceDecay (phase 45). */
function stepServiceDecay(state) { void state; }
/** TODO: port TickStepResetCounters (phase 47). */
function stepResetCounters(state) { void state; }
/** TODO: port TickStepTaxCollectorDecay (phase 48). */
function stepTaxCollectorDecay(state) { void state; }
/** TODO: port TickStepEntertainment (phase 49). */
function stepEntertainment(state) { void state; }
/** TODO: port TickStepPyramids (game/monuments, runs while the pyramid is active). */
function stepPyramids(state) { void state; }

/**
 * Runs the update of the current tick phase (RunPhase in TickPhases.c).
 * @param {Object} state city state
 */
function runTickPhase(state) {
  switch (state.tick) {
    case 1: stepGodsMood(state); break;
    case 2: stepExportKeep(state); break;
    case 3: state.phaseFlag = 1; break;
    case 4: stepDebtBailout(state); break;
    case 5: stepArmies(state, 0); break;
    case 7: stepRoadNetworks(state); break;
    case 8: stepGranarySupply(state); break;
    case 9: stepFlagReset(state); break;
    case 10: stepHighestIds(state); break;
    case 11: stepPopulationCensus(state); break;
    case 12: stepHousesCovered(state); break;
    case 16: stepWarehouseStock(state); break;
    case 17: stepFood(state); break;
    case 18: stepWorkshopStock(state); break;
    case 19: stepDockWater(state); break;
    case 20: stepProduction(state); stepVegetation(state); break;
    case 21: stepKingdomAccess(state); break;
    case 22: stepHousingCapacity(state); break;
    case 23: stepMigration(state); break;
    case 24: stepOvercrowding(state); break;
    case 25:
      stepLaborDemand(state);
      stepUnemployment(state);
      stepLaborShares(state);
      stepLaborAssign(state);
      break;
    case 27: stepWaterLifts(state); break;
    case 28: stepWaterAccess(state); break;
    case 29: stepArmies(state, 1); break;
    case 30: state.phaseFlag = 1; break;
    case 31: stepWalkerGeneration(state); break;
    case 32: stepTraders(state); stepMonuments(state); break;
    case 33: stepBuildingCounts(state); stepServiceCoverage(state); break;
    case 34: stepMoneyValues(state); break;
    case 35: stepCultureDecay(state); break;
    case 36: stepHouseCulture(state); break;
    case 37: stepDesirability(state); break;
    case 38: stepBuildingDesirability(state); break;
    case 39: stepHouseEvolve(state); break;
    case 40: stepLifecycle(state); break;
    case 43: stepBurningRuins(state); break;
    case 44: stepFireDamage(state); break;
    case 45: stepCriminals(state); stepServiceDecay(state); break;
    case 47: stepResetCounters(state); break;
    case 48: stepTaxCollectorDecay(state); break;
    case 49: stepEntertainment(state); break;
    default: break;
  }
}

/* ---- Finance (FinanceCalendar.c with the CityRecord mapping of WindowsSimulation.c) ---- */

/**
 * Stores a treasury change and emits treasuryChanged when the value differs.
 * @param {Object} state city state
 * @param {number} next new treasury value (int32)
 */
function setTreasury(state, next) {
  const city = state.city;
  const value = next | 0;
  if (value === city.treasury) return;
  const delta = (value - city.treasury) | 0;
  city.treasury = value;
  emitCalendarEvent(state, "treasuryChanged", { treasury: value, delta });
}

/**
 * Monthly wages: cost = (workers * wageRate / 10) / 12 in 32-bit arithmetic (FinancePayMonthlyWages).
 * @param {Object} state city state
 */
export function payMonthlyWages(state) {
  const city = state.city;
  const product = Math.imul(city.laborEmployed, city.wageRate) >>> 0;
  const cost = Math.trunc(Math.trunc((product | 0) / 10) / 12) >>> 0;
  setTreasury(state, city.treasury - cost);
  city.wagesCurrentYear = (city.wagesCurrentYear + cost) >>> 0;
  city.wageUnitsCurrentYear = (city.wageUnitsCurrentYear + city.wageRate) >>> 0;
}

/**
 * Monthly salary of the personal mansion, paid unless the treasury is in debt beyond the floor (FinancePayMonthlySalary).
 * @param {Object} state city state
 */
export function payMonthlySalary(state) {
  const city = state.city;
  if (city.treasury <= SALARY_TREASURY_FLOOR || city.mansionPlaced === 0) return;
  const salary = city.salary;
  city.salaryCurrentYear = (city.salaryCurrentYear + salary) >>> 0;
  city.personalSavings = (city.personalSavings + salary) | 0;
  setTreasury(state, city.treasury - salary);
}

/**
 * Yearly rollover of the wage totals (FinanceRolloverWages).
 * @param {Object} state city state
 */
export function rolloverYearlyWages(state) {
  const city = state.city;
  city.wagesPreviousYear = city.wagesCurrentYear;
  city.wagesCurrentYear = 0;
  city.wageUnitsPreviousYear = city.wageUnitsCurrentYear;
  city.wageUnitsCurrentYear = 0;
}

/**
 * Yearly rollover of the salary totals (FinanceRolloverSalary).
 * @param {Object} state city state
 */
export function rolloverYearlySalary(state) {
  const city = state.city;
  city.salaryPreviousYear = city.salaryCurrentYear;
  city.salaryCurrentYear = 0;
}

/** TODO: port DayStepTaxes (CityTaxesCollectMonth, game/city/Taxes.c; needs the house model tax table). */
function monthlyTaxes(state) { void state; }
/** TODO: port DayStepInterest (FinancePayMonthlyInterest, needs the interest rate and the Ra group check). */
function monthlyInterest(state) { void state; }
/** TODO: port the daily steps: DayStepSentiment (days 0 and 8), DayStepFloodPrediction (day 8) and DayStepHousePopulation (every day). */
function dailyPopulationAndSentiment(state) { void state; }
/** TODO: port DayStepHealthRating, DayStepHouseFood through DayStepRoads (monthly block before the month increment). */
function monthlyBlockBeforeMonth(state) { void state; }
/** TODO: port DayStepLocusts through DayStepTombMaterials (monthly block after the month increment). */
function monthlyBlockAfterMonth(state) { void state; }
/** TODO: port updateRatings(yearly = false) (GameDayTick, game/city/RatingUpdates.c). */
function updateRatingsMonthly(state) { void state; }
/** TODO: port updateRatings(yearly = true) and the yearly steps YearHousePopulation, YearFinance, RollTrade, RollConstruction, RollInterest, RollSalary, RollSundries, RollRequests, Tribute, YearlyTrade, FireDirection, KingdomGroup. */
function updateRatingsYearly(state) { void state; }
/** TODO: port DayStepPopulationHistory and DayStepFestivals (monthly block tail) and the autosave hook. */
function monthlyTail(state) { void state; }

/**
 * Yearly block of GameDayTick run after the year wraps (ported parts: wage and salary rollovers).
 * @param {Object} state city state
 */
function yearlyFinance(state) {
  rolloverYearlyWages(state);
  rolloverYearlySalary(state);
}

/**
 * Runs the day step (GameDayTick order): day and month finance, the rating and calendar updates, the events.
 * Emits newMonth at every month end and newYear at the year end, then newDay.
 * @param {Object} state city state
 */
export function runDayStep(state) {
  const monthEnded = advanceDay(state);
  if (monthEnded) {
    monthlyBlockBeforeMonth(state);
    monthlyTaxes(state);
    payMonthlyWages(state);
    monthlyInterest(state);
    payMonthlySalary(state);
    monthlyBlockAfterMonth(state);
    const yearEnded = advanceMonth(state);
    if (!yearEnded) {
      updateRatingsMonthly(state);
    } else {
      advanceYear(state);
      yearlyFinance(state);
      updateRatingsYearly(state);
    }
    if (CITY_STATE_WORD_MONTHS.includes(state.month)) {
      state.city.cityStateWord = CITY_STATE_WORD_VALUE;
    }
    monthlyTail(state);
    emitCalendarEvent(state, "newMonth", { month: state.month, year: state.year });
    if (yearEnded) emitCalendarEvent(state, "newYear", { year: state.year });
  }
  dailyPopulationAndSentiment(state);
  emitCalendarEvent(state, "newDay", { day: state.day, month: state.month, year: state.year, totalDays: state.totalDays });
}

/**
 * City tick dispatcher: runs the current phase, the sound and sweep countdowns, advances the tick counter and
 * runs the day step after the last phase, then the pyramid step while it is active (CityTickPhase).
 * @param {Object} state city state
 */
export function cityTickPhase(state) {
  runTickPhase(state);
  /* TODO: port the sound countdowns and the map sweep (CityTickPhase, TickPhaseContext). */
  if (advanceTickCounter(state)) runDayStep(state);
  if (state.pyramidActive) stepPyramids(state);
}

/**
 * Advances the simulation by one tick in the native order of SimulationTickRun.
 * The city phases run unless the flood event suppresses them (state.suppressFloodEvent).
 * @param {Object} state city state created by createCityState
 */
export function advanceTick(state) {
  advanceRandomGenerator(state);
  advanceAnimationCounters(state);
  reduceUndoTime(state);
  if ((state.suppressFloodEvent ?? 0) === 0) {
    cityTickPhase(state);
    advancePlayerOneCountdown(state);
    updateFloods(state);
  }
  updateWalkers(state);
  animateMonuments(state);
  processEarthquakes(state);
  checkCityVictory(state);
}
