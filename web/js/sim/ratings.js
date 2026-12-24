/**
 * City rating updates: kingdom (with the milestone checks), monument, prosperity, and the labour unemployment
 * figure that the senate sees.
 * Original owners: game/city/RatingUpdates.c (CityRatingsUpdate, CityRatingsUpdateProsperity,
 * CityRatingsUpdateKingdom, CityRatingsUpdateMonument, Milestone), game/city/Prosperity.c (completed monument) and
 * game/city/LaborUnemployment.c (CityLaborUpdateUnemployment, senate smoothing only).
 * Culture, the prosperity cap, the monument value, the temple wage bonus and the monument check are computed by
 * other ports; the caller passes them through `hooks` (see updateRatings).
 */
import { adjustByPercentage, scaleValueToPercent, PERCENTAGE_SCALE_OK } from "./percentage.js";
import { estimateSalary } from "./advisorFinance.js";

/** Lowest and highest value of every rating. */
const RATING_MIN = 0;
const RATING_MAX = 100;
/** Kingdom rating of a fixed-kingdom scenario (RatingUpdates.c). */
const FIXED_KINGDOM_RATING = 50;
/** Months after which the gift counter restarts (RatingUpdates.c: months > 11). */
const GIFT_RESET_MONTHS = 11;
/** Milestone percentages checked in the first, second and third milestone years (25, 50 and 75). */
const MILESTONE_PERCENTS = Object.freeze([25, 50, 75]);
/** Kingdom rating change for a met and a missed milestone. */
const MILESTONE_MET_CHANGE = 5;
const MILESTONE_MISSED_CHANGE = -2;
/** Penalty months set by a missed milestone. */
const MILESTONE_PENALTY_MONTHS = 2;
/** Share of poor housing (percent) above which prosperity falls; and of fine housing above which it rises. */
const POOR_HOUSING_SHARE_LIMIT = 95;
const FINE_HOUSING_SHARE_LIMIT = 10;
/** Months of the year in which prosperity is recalculated (RatingUpdates.c: months 0, 3, 6 and 9). */
const PROSPERITY_MONTHS = Object.freeze([0, 3, 6, 9]);
/** Largest yearly rise of the senate unemployment figure (LaborUnemployment.c). */
const SENATE_INCREASE_LIMIT = 5;
const PERCENT_SCALE = 100;

/** Counters the kingdom rating clears each year (native CityRatingsKingdomClearYearly). */
const KINGDOM_YEAR_COUNTERS = Object.freeze(["kingdomYearCounterA", "kingdomYearCounterB", "collapseCount",
  "kingdomYearCounterC", "kingdomYearCounterD", "kingdomYearCounterE", "kingdomYearCounterF"]);
/** Trend arrow of the prosperity rating: rising, falling and level. */
const ProsperityTrend = Object.freeze({ up: 0, down: 1, level: 2 });
/** Entries of the prosperity explanation (native CityRatingsProsperityExplanation). */
const ProsperityReason = Object.freeze({ none: 0, atCap: 3, money: 4, unemployment: 5, wages: 6, poorHousing: 7, tribute: 8,
  unfilledJobs: 10, trade: 11 });

/** Indices of the rating goals in scenario.ratingGoals (MapSelection order). */
const GOAL = Object.freeze({ culture: 0, prosperity: 1, monument: 2, kingdom: 3 });

/**
 * Clamps a rating into the 0..100 range.
 * @param {number} rating rating value
 * @returns {number} clamped value
 */
export function clampRating(rating) {
  return Math.min(RATING_MAX, Math.max(RATING_MIN, rating | 0));
}

/**
 * Truncates a double to the low 32 bits of a 64-bit integer (the native __ftol result).
 * Values outside the 64-bit range give 0.
 * @param {number} value the double
 * @returns {number} the int32 low word
 */
export function truncateToLowWord(value) {
  if (!(value > -9223372036854775808 && value < 9223372036854775808)) return 0;
  return Number(BigInt.asIntN(32, BigInt(Math.trunc(value))));
}

/**
 * Monument rating from its value: truncated, clamped, and the reset flag cleared (CityRatingsUpdateMonument).
 * @param {Object} city the active city record
 * @param {number} value monument value from the monument hook
 */
export function updateMonumentRating(city, value) {
  city.monumentRating = clampRating(truncateToLowWord(value));
  city.monumentRatingReset = 0;
}

/**
 * Prosperity rating for the month (CityRatingsUpdateProsperity). Income and expenses come from the previous year.
 * @param {Object} city the active city record
 * @param {{templeWageBonus?:number, hasCompletedMonument?:boolean}} context temple wage bonus and monument flag
 */
export function updateProsperityRating(city, { templeWageBonus = 0, hasCompletedMonument = false } = {}) {
  const salaries = city.constructionPreviousYear | 0;
  const income = (city.goldIncomePreviousYear + city.carriedIncomePreviousYear + city.taxesPreviousYear + city.tradeIncomePreviousYear) | 0;
  const expenses = (city.salaryPreviousYear + city.interestPreviousYear + city.wagesPreviousYear + city.tradeExpensePreviousYear + salaries) | 0;
  let change = 0;
  if (income - expenses > 0) change = 5;
  else if (Math.trunc(salaries / 2) - expenses + income > 0) change = 3;
  else if (income - expenses < 0) change = -8;
  else if (salaries - expenses + income < 0) change = -5;

  const tradeIncome = city.tradeIncomePreviousYear | 0;
  const tradeExpense = city.tradeExpensePreviousYear | 0;
  if (tradeIncome > tradeExpense) change += 1;
  else if (tradeIncome < tradeExpense) change -= 1;

  if (city.laborUnfilled < 1) {
    const unemployment = city.unemploymentRate;
    if (unemployment < 5) change += 2;
    else if (unemployment > 9) change -= unemployment < 15 ? 1 : unemployment < 20 ? 2 : 3;
  } else {
    change -= 1;
  }
  if (city.prosperitySupplyLevel >= 0 && city.prosperitySupplyLevel < 2) change -= 1;

  const wageGap = (Math.trunc(city.wageUnitsPreviousYear / 12) - city.wageRateKingdom - templeWageBonus) | 0;
  if (wageGap >= 6) change += 2;
  else if (wageGap >= 1) change += 1;
  else if (wageGap < -10) change -= 3;
  else if (wageGap < -5) change -= 2;
  else if (wageGap < 0) change -= 1;

  const poorShare = scaleValueToPercent(city.populationInPoorHousing, city.population).value;
  const fineShare = scaleValueToPercent(city.populationInFineHousing, city.population).value;
  if (poorShare > POOR_HOUSING_SHARE_LIMIT) change -= 1;
  if (fineShare > FINE_HOUSING_SHARE_LIMIT) change += 2;
  if (city.tributeUnpaid !== 0) change -= 1;
  if (city.venueShows[3 * 2] > 0) change += 1;
  if (hasCompletedMonument) change += 1;

  change += city.prosperityRating;
  city.prosperityRating = change;
  if (city.prosperityCap < change) city.prosperityRating = city.prosperityCap;
  city.prosperityRating = clampRating(city.prosperityRating);
}

/**
 * Reason and trend shown by the prosperity rating advisor (CityRatingsProsperityExplanation). It scores the same causes as
 * the rating and keeps the reason of the highest priority. The building outlay of the money score is the one of the
 * running year. Nothing is stored when a housing share cannot be computed.
 * @param {Object} city the active city record
 * @param {{templeWageBonus?:number, hasCompletedMonument?:boolean, year?:number, startYear?:number}} context temple wage
 *   bonus, monument flag, running year and first year of the scenario
 * @returns {void}
 */
export function updateProsperityExplanation(city, { templeWageBonus = 0, hasCompletedMonument = false, year, startYear } = {}) {
  const income = (city.goldIncomePreviousYear + city.carriedIncomePreviousYear + city.taxesPreviousYear + city.tradeIncomePreviousYear) | 0;
  const expense = (city.constructionPreviousYear + city.salaryPreviousYear + city.interestPreviousYear + city.wagesPreviousYear + city.tradeExpensePreviousYear) | 0;
  const net = (income - expense) | 0;
  const outlay = city.constructionCurrentYear | 0;
  let score = 0;
  let priority = 0;
  let reason = ProsperityReason.money;
  /** Takes a reason when its priority beats the one held. */
  const blame = (level, cause) => {
    if (priority < level) {
      priority = level;
      reason = cause;
    }
  };
  if (net > 0) score = 5;
  else if (((Math.trunc(outlay / 2) - expense + income) | 0) > 0) score = 3;
  else if (net < 0) {
    priority = 8;
    score = -8;
  } else if (((outlay - expense + income) | 0) < 0) {
    priority = 5;
    score = -5;
  }
  if (city.prosperitySupplyLevel >= 0 && city.prosperitySupplyLevel <= 1) score -= 1;
  const tradeIncome = city.tradeIncomePreviousYear | 0;
  const tradeExpense = city.tradeExpensePreviousYear | 0;
  if (tradeIncome > tradeExpense) score += 1;
  else {
    blame(1, ProsperityReason.trade);
    if (tradeIncome < tradeExpense) score -= 1;
  }
  if (city.laborUnfilled > 0) {
    blame(1, ProsperityReason.unfilledJobs);
    score -= 1;
  } else if (city.unemploymentRate < 5) {
    score += 2;
  } else {
    const level = city.unemploymentRate < 10 ? 0 : city.unemploymentRate < 15 ? 1 : city.unemploymentRate < 20 ? 2 : 3;
    score -= level;
    blame(Math.max(1, level), ProsperityReason.unemployment);
  }
  const wageGap = (Math.trunc((city.wageUnitsPreviousYear | 0) / 12) - city.wageRateKingdom - templeWageBonus) | 0;
  if (wageGap > 5) score += 2;
  else if (wageGap > 0) score += 1;
  else if (wageGap < 0) {
    const level = wageGap < -10 ? 3 : wageGap < -5 ? 2 : 1;
    score -= level;
    blame(level, ProsperityReason.wages);
  }
  const poor = scaleValueToPercent(city.populationInPoorHousing, city.population);
  const fine = scaleValueToPercent(city.populationInFineHousing, city.population);
  if (poor.status !== PERCENTAGE_SCALE_OK || fine.status !== PERCENTAGE_SCALE_OK) return;
  if (poor.value > POOR_HOUSING_SHARE_LIMIT) {
    blame(1, ProsperityReason.poorHousing);
    score -= 1;
  }
  if (fine.value > FINE_HOUSING_SHARE_LIMIT) score += 2;
  if (city.tributeUnpaid !== 0) {
    score -= 1;
    blame(1, ProsperityReason.tribute);
  }
  if (city.venueShows[3 * 2] > 0) score += 1;
  if (hasCompletedMonument) score += 1;
  const rating = city.prosperityRating;
  if (score === 0 || (rating <= 0 && year === startYear)) {
    city.prosperityExplanation = ProsperityReason.none;
    city.prosperityTrend = ProsperityTrend.level;
  } else if (score < 0) {
    city.prosperityTrend = ProsperityTrend.down;
    city.prosperityExplanation = reason;
  } else if (((rating + score) | 0) <= city.prosperityCap) {
    city.prosperityTrend = ProsperityTrend.up;
    city.prosperityExplanation = priority > 0 ? reason : ProsperityReason.none;
  } else {
    city.prosperityTrend = rating > city.prosperityCap ? ProsperityTrend.down
      : rating === city.prosperityCap ? ProsperityTrend.level : ProsperityTrend.up;
    city.prosperityExplanation = ProsperityReason.atCap;
  }
}

/**
 * Recomputes the prosperity explanation from the city state (the rating advisor and the rating update share it).
 * @param {Object} state city state with city, year, scenario and ratingHooks
 * @param {{templeWageBonus?:number, hasCompletedMonument?:boolean}} hooks the rating hooks
 * @returns {void}
 */
export function refreshProsperityExplanation(state, hooks = state.ratingHooks ?? {}) {
  updateProsperityExplanation(state.city, {
    templeWageBonus: hooks.templeWageBonus ?? 0,
    hasCompletedMonument: hooks.hasCompletedMonument ?? false,
    year: state.year,
    startYear: state.scenario?.startYear,
  });
}

/**
 * Milestone check of the kingdom rating (Milestone in RatingUpdates.c). Every enabled goal must be reached at the
 * given percentage of its target; the population goal counts too.
 * @param {Object} city the active city record
 * @param {number} percent milestone percentage (25, 50 or 75)
 * @param {Object} scenario scenario goals: ratingGoals, populationGoal, and the enabled flags
 */
function checkMilestone(city, percent, scenario) {
  const rating = [city.cultureRating, city.prosperityRating, city.monumentRating, city.kingdomRating];
  let met = true;
  for (let i = 0; i < 3; i += 1) {
    const goal = scenario.ratingGoals[i];
    if (goal.enabled && rating[i] < adjustByPercentage(goal.value, percent)) met = false;
    if (i === GOAL.prosperity && scenario.populationGoal.enabled &&
      city.population < adjustByPercentage(scenario.populationGoal.value, percent)) met = false;
  }
  const kingdomGoal = scenario.ratingGoals[GOAL.kingdom];
  if (kingdomGoal.enabled && city.kingdomRating < adjustByPercentage(kingdomGoal.value, percent)) met = false;
  if (met) {
    city.kingdomRating += MILESTONE_MET_CHANGE;
  } else {
    city.kingdomRating += MILESTONE_MISSED_CHANGE;
    city.milestonePenalty = MILESTONE_PENALTY_MONTHS;
  }
}

/**
 * Reason of the peace rating (CityRatingsPeaceExplanation): enemies in the city, kingdom soldiers, rioters, else the
 * band of the rating. It is stored in the saved city record.
 * @param {Object} city the active city record
 * @returns {number} the explanation entry, also stored in city.peaceExplanation
 */
export function updatePeaceExplanation(city) {
  let reason = 5;
  if (city.enemiesInCity !== 0) reason = 8;
  else if (city.kingdomSoldiersPresent !== 0) reason = 7;
  else if (city.rioters !== 0) reason = 6;
  else if (city.peaceRating < 10) reason = 0;
  else if (city.peaceRating < 30) reason = 1;
  else if (city.peaceRating < 60) reason = 2;
  else if (city.peaceRating < 90) reason = 3;
  else if (city.peaceRating < 100) reason = 4;
  city.peaceExplanation = reason;
  return reason;
}

/**
 * Reason shown by the kingdom rating advisor (CityRatingsKingdomExplanation): the salary penalty of the rank above the
 * starting rank, the peace explanation, then the first matching cause of the rating change.
 * @param {Object} city the active city record
 * @returns {number} the explanation entry, also stored in city.kingdomExplanation
 */
export function updateKingdomExplanation(city) {
  city.salaryPenalty = 0;
  let difference = (city.rankClamped - city.initialRank) | 0;
  if (difference > 0) {
    if (city.initialRank !== 0) difference += 1;
    city.salaryPenalty = difference;
  }
  updatePeaceExplanation(city);
  difference = city.salaryPenalty;
  let reason;
  if (difference >= 8) reason = 1;
  else if (city.tributeUnpaidYears >= 3) reason = 2;
  else if (city.ignoredRequestPenalty >= 5) reason = 3;
  else if (difference >= 5) reason = 4;
  else if (city.tributeUnpaidYears >= 2) reason = 5;
  else if (city.ignoredRequestPenalty >= 3) reason = 6;
  else if (difference >= 3) reason = 7;
  else if (city.tributeUnpaid !== 0) reason = 8;
  else if (difference >= 2) reason = 9;
  else if (city.milestonePenalty !== 0) reason = 10;
  else if (difference !== 0) reason = 11;
  else reason = city.kingdomChange === 2 ? 12 : city.kingdomChange === 1 ? 13 : 0;
  city.kingdomExplanation = reason;
  return reason;
}

/** Salary by clamped rank (salaryRates,. */
export const SALARY_BY_RANK = Object.freeze([0, 2, 5, 8, 12, 20, 30, 40, 60, 80, 100]);

/**
 * Sets the salary rank (RequestSetSalary): nothing changes while the countdown runs; otherwise the rank and its salary
 * are stored and the kingdom explanation is recomputed.
 * @param {Object} city the active city record
 * @param {number} rank salary rank row, 0 to 10
 * @returns {boolean} true when the salary was set
 */
export function setSalaryRank(city, rank) {
  if ((city.countdownValue ?? 0) > 0) return false;
  city.rankClamped = rank;
  city.salary = SALARY_BY_RANK[rank];
  estimateSalary({ city });
  updateKingdomExplanation(city);
  return true;
}

/**
 * Kingdom rating (CityRatingsUpdateKingdom). Monthly it counts the gift months; yearly it applies the tribute,
 * the income, the rank and the milestone rules, then records the change for the advisor.
 * @param {Object} city the active city record
 * @param {{yearly:boolean, year:number, scenario:Object}} context year, yearly flag and scenario inputs
 */
export function updateKingdomRating(city, { yearly, year, scenario }) {
  if (scenario.kingdomFixed) {
    city.kingdomRating = FIXED_KINGDOM_RATING;
    return;
  }
  const months = city.giftSent + 1;
  city.giftSent = months;
  if (months > GIFT_RESET_MONTHS) city.giftCount = 0;
  if (yearly) {
    city.salaryPenalty = 0;
    city.milestonePenalty = 0;
    city.ignoredRequestPenalty = 0;
    if (scenario.robberWarning > 1 || scenario.scenarioPenalty) city.kingdomRating -= 1;
    if (city.tributeUnpaid === 0) {
      if (city.expensesPreviousYear < city.incomePreviousYear) city.kingdomRating += 1;
    } else {
      const years = city.tributeUnpaidYears;
      city.kingdomRating += years < 2 ? -3 : years < 3 ? -5 : -8;
    }
    const missing = city.rankClamped - city.initialRank;
    if (city.initialRank === 0) {
      if (missing > 0) {
        city.kingdomRating -= missing;
        city.salaryPenalty = missing;
      }
    } else if (missing > 0) {
      city.kingdomRating -= missing;
      city.salaryPenalty = missing + 1;
    } else if (missing < 0) {
      city.kingdomRating += 1;
    }
    const milestones = scenario.milestoneYears.map((years) => scenario.startYear + years);
    const index = milestones.indexOf(year);
    if (index >= 0) checkMilestone(city, MILESTONE_PERCENTS[index], scenario);
    for (const counter of KINGDOM_YEAR_COUNTERS) city[counter] = 0;
    const last = city.kingdomRatingLast;
    const now = city.kingdomRating;
    city.kingdomChange = last < now ? 2 : last === now ? 1 : 0;
    city.kingdomRatingLast = city.kingdomRating;
  }
  city.kingdomRating = clampRating(city.kingdomRating);
  updateKingdomExplanation(city);
}

/**
 * Smooths the senate unemployment figure toward the current rate (CityLaborUpdateUnemployment). A rise is limited
 * to 5 points per update; the value is capped at 100.
 * @param {Object} city the active city record
 * @returns {boolean} true when a worker shortage has just started (no unfilled labour before, unfilled labour now)
 */
export function smoothSenateUnemployment(city, priorUnfilled = city.laborUnfilled) {
  const current = city.unemploymentRate;
  const previous = city.unemploymentPercentageForSenate;
  if (current < previous || current - SENATE_INCREASE_LIMIT < previous) {
    city.unemploymentPercentageForSenate = current;
  } else {
    city.unemploymentPercentageForSenate = previous + SENATE_INCREASE_LIMIT;
  }
  if (city.unemploymentPercentageForSenate > PERCENT_SCALE) city.unemploymentPercentageForSenate = PERCENT_SCALE;
  return priorUnfilled === 0 && city.laborUnfilled > 0;
}

/**
 * Runs the rating updates of one day step (CityRatingsUpdate). Culture and the prosperity cap are computed by other
 * ports and come in through hooks; a missing monument hook keeps the monument rating unchanged.
 * Order: culture, kingdom, monument, the prosperity cap, then prosperity in the months 0, 3, 6 and 9.
 * @param {Object} state city state with the month, the year and the city record
 * @param {{yearly?:boolean, hooks?:{updateCulture?:function(Object):void, monumentValue?:number,
 *   updateProsperityCap?:function(Object):void,
 *   templeWageBonus?:number, hasCompletedMonument?:boolean}}} options yearly flag and the external hooks
 */
export function updateRatings(state, { yearly = false, hooks = {} } = {}) {
  const city = state.city;
  const scenario = state.scenario;
  if (hooks.updateCulture) hooks.updateCulture(state);
  if (scenario) updateKingdomRating(city, { yearly, year: state.year, scenario });
  if (hooks.monumentValue !== undefined) updateMonumentRating(city, hooks.monumentValue);
  if (hooks.updateProsperityCap) hooks.updateProsperityCap(state);
  if (PROSPERITY_MONTHS.includes(state.month)) {
    updateProsperityRating(city, {
      templeWageBonus: hooks.templeWageBonus ?? 0,
      hasCompletedMonument: hooks.hasCompletedMonument ?? false,
    });
    refreshProsperityExplanation(state, hooks);
  }
}

