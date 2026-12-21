/**
 * Kingdom debt and tribute steps: the bailout of a city in debt (CityDebtBailoutTick, phase 4), the monthly kingdom
 * penalty of a city in debt (CityDebtMonthTick, DayStepDebt) and the yearly tribute (FinancePayTribute,
 * DayStepTribute). Original owners: game/simulation/DebtBailout.c, game/simulation/DebtPenalty.c,
 * game/simulation/FinanceCalendar.c (FinanceCalculateTribute, FinancePayTribute) and game/platform/WindowsSimulation.c
 * (BailoutStep, DayStep, TributeStep).
 *
 * Inputs: state.city (treasury, population, income and expense totals of the year, kingdomRating, prosperityRating),
 * state.difficulty, state.scenario.bailoutAmount, state.scenarioEvents, state.eventPopup, state.cityMessages and the
 * optional state.eventHooks.scheduleFollowup(state, event, id, followup) and calledOff(state, event).
 * Not ported: the bailout totals refresh (BailoutTotals, CityFinanceCalculateTotals in game/city/AdvisorFinance.c). It sums
 * the expense copy fields, which only CityFinanceEstimateWages, CityFinanceEstimateInterest and CityFinanceEstimateSalary
 * write (called from AdvisorInitialize.c when an advisor opens, so a UI event); the web keeps no such copy fields and the
 * finance page computes its own totals.
 */
import { EventFlag, EventType } from "./events.js";
import { publish } from "./cityMessages.js";
import { adjustByPercentage } from "./percentage.js";

/** Bailout percentage by difficulty (the difficultyPercentages table of the mission program). */
export const DIFFICULTY_BAILOUT_PERCENT = Object.freeze([200, 100, 100, 100, 75]);
/**
 * Kingdom rating change per year in debt: index is the year count (1 to 10) plus ten times the difficulty
 * (debtPenalties in game/platform/WindowsSimulation.c). Index 0 is unused.
 */
export const DEBT_PENALTIES = Object.freeze([
  684, -2, -5, -7, -10, -15, -20, -27, -35, -47, -50,
  -3, -7, -12, -20, -30, -35, -40, -45, -50, -50,
  -5, -10, -20, -35, -50, -50, -50, -50, -50, -50,
  -10, -25, -40, -50, -50, -50, -50, -50, -50, -50,
  -15, -35, -50, -50, -50, -50, -50, -50, -50, -50,
]);
/** Message ids (MessageIds.h). */
const MESSAGE_ADDITIONAL_FUNDS = 115;
const MESSAGE_DEBT = 116;
const MESSAGE_OUT_OF_MONEY = 117;
const MESSAGE_DEBT_ANNIVERSARY = 121;
/** Rank of the scenario that never pays tribute and never goes bankrupt (the top rank). */
const RANK_EXEMPT = 10;
/** Prosperity lost by a bailout and its explanation id (CityRatingsReduceProsperityAfterBailout). */
const BAILOUT_PROSPERITY_LOSS = 3;
const BAILOUT_EXPLANATION = 8;
/** Follow-up ids scheduled for a called-off invasion (kind 3 has the other follow-up). */
const FOLLOWUP_INVASION = 181;
const FOLLOWUP_INVASION_KIND_THREE = 171;
/** Kind of invasion that uses the second follow-up. */
const INVASION_KIND_THREE = 3;
/** Month that the called-off invasion is moved to. */
const CALLED_OFF_MONTH = 12;
/** Tax on the net income of the year that forms the tribute floor (AdjustByPercentage with 25). */
const TRIBUTE_NET_PERCENT = 25;
/** Kingdom rating bounds (CityRatingsChangeKingdom). */
const KINGDOM_MIN = 0;
const KINGDOM_MAX = 100;

/**
 * Posts a message when the city has a message queue.
 * @param {Object} state city state
 * @param {number} messageId message id (MessageIds.h)
 * @returns {void}
 */
function post(state, messageId) {
  if (state.cityMessages) publish(state, messageId);
}

/**
 * Kingdom rating change with the clamp of CityRatingsChangeKingdom.
 * @param {Object} city city record
 * @param {number} delta change of the rating
 * @returns {void}
 */
export function changeKingdomRating(city, delta) {
  city.kingdomRating = Math.min(KINGDOM_MAX, Math.max(KINGDOM_MIN, ((city.kingdomRating | 0) + delta) | 0));
}

/**
 * Provisional tribute of the year (FinanceCalculateTribute). The native code publishes the intermediate amount
 * through a volatile store and clears it on every path, so the value left is zero.
 * @param {Object} city city record with treasury, population and netCurrentYear
 * @returns {void}
 */
export function calculateProvisionalTribute(city) {
  city.provisionalTribute = 0;
}

/**
 * Yearly tribute (DayStepTribute, FinancePayTribute): the carried and gold incomes roll over, the tribute due is set from
 * the population and the year's balance, the tribute is taken from the treasury and the closing figures are stored.
 * @param {Object} state city state with city
 * @returns {void}
 */
export function payYearlyTribute(state) {
  const city = state.city;
  city.carriedIncomePreviousYear = city.carriedIncomeCurrentYear >>> 0;
  city.carriedIncomeCurrentYear = 0;
  city.goldIncomePreviousYear = city.goldIncomeCurrentYear >>> 0;
  city.goldIncomeCurrentYear = 0;
  city.tributeUnpaid = 0;
  const population = city.population >>> 0;
  const income = (((city.taxesPreviousYear >>> 0) + (city.tradeIncomePreviousYear >>> 0)
    + city.goldIncomePreviousYear + city.carriedIncomePreviousYear) >>> 0);
  let expense = ((city.salaryPreviousYear >>> 0) + (city.interestPreviousYear >>> 0)
    + (city.constructionPreviousYear >>> 0) + (city.wagesPreviousYear >>> 0) + (city.tradeExpensePreviousYear >>> 0)) >>> 0;

  if (city.initialRank === RANK_EXEMPT) {
    city.tributeUnpaid = 0;
    city.tributeUnpaidYears = 0;
    city.tributeDue = 0;
  } else if (city.treasury <= 0) {
    city.tributeUnpaid = 1;
    city.tributeUnpaidYears = (city.tributeUnpaidYears ?? 0) + 1;
    city.tributeDue = 0;
  } else {
    city.tributeUnpaidYears = 0;
    if ((income | 0) <= (expense | 0)) {
      city.tributeDue = population >= 2001 ? 200 : population >= 1001 ? 100 : 0;
    } else {
      city.tributeDue = population >= 5001 ? 500 : population >= 3001 ? 400 : population >= 2001 ? 300
        : population >= 1001 ? 225 : population >= 501 ? 150 : 50;
      const share = adjustByPercentage((income - expense) | 0, TRIBUTE_NET_PERCENT);
      if (share > city.tributeDue) city.tributeDue = share;
    }
  }
  const due = city.tributeDue >>> 0;
  city.treasury = (city.treasury - due) | 0;
  expense = (expense + due) >>> 0;
  calculateProvisionalTribute(city);
  city.treasuryCopy = city.treasury;
  city.incomePreviousYear = income;
  city.expensesPreviousYear = expense;
}

/**
 * Monthly kingdom penalty of a city in debt (CityDebtMonthTick): every twelfth month in debt lowers the kingdom
 * rating by the penalty of that year and posts the debt anniversary message.
 * @param {Object} state city state with city, difficulty, eventPopup and cityMessages
 * @returns {void}
 */
export function stepDebtPenalty(state) {
  const city = state.city;
  if (city.treasury >= 0) {
    city.debtMonths = 0;
    city.debtYears = 0;
    return;
  }
  const months = ((city.debtMonths ?? 0) + 1) | 0;
  city.debtMonths = months;
  if (months === 0 || months % 12 !== 0) return;
  const years = ((city.debtYears ?? 0) + 1) | 0;
  city.debtYears = years;
  const index = (years > 9 ? 10 : years) + (state.difficulty ?? 0) * 10;
  changeKingdomRating(city, DEBT_PENALTIES[index] ?? 0);
  state.eventPopup = 1;
  post(state, MESSAGE_DEBT_ANNIVERSARY);
}

/**
 * Bailout of a city in debt (CityDebtBailoutTick, tick phase 4). The first time the treasury is negative the bailout
 * is paid; afterwards the debt warning is shown once. A city with a zero kingdom rating then calls off the first
 * invasion that is granted by favour and is not fired yet.
 * @param {Object} state city state with city, scenario.bailoutAmount, difficulty, scenarioEvents and eventPopup
 * @returns {void}
 */
export function stepDebtBailout(state) {
  const city = state.city;
  let message = -1;
  if (city.treasury >= 0) {
    city.debtMonths = 0;
    city.debtYears = 0;
    city.debtWarningShown = 0;
  } else if ((city.bailoutReceived ?? 0) === 0) {
    const amount = state.scenario?.bailoutAmount ?? 0;
    const percent = DIFFICULTY_BAILOUT_PERCENT[state.difficulty ?? 0] ?? 0;
    const paid = adjustByPercentage(amount, percent);
    city.treasury = (city.treasury + paid) | 0;
    city.carriedIncomeCurrentYear = ((city.carriedIncomeCurrentYear ?? 0) + paid) >>> 0;
    calculateProvisionalTribute(city);
    city.bailoutReceived = 1;
    if (amount >= 1) {
      state.eventPopup = 1;
      if (city.initialRank !== RANK_EXEMPT) {
        post(state, MESSAGE_ADDITIONAL_FUNDS);
        reduceProsperityAfterBailout(city);
      } else {
        message = MESSAGE_OUT_OF_MONEY;
      }
    }
  } else if ((city.debtWarningShown ?? 0) === 0) {
    city.debtWarningShown = 1;
    message = MESSAGE_DEBT;
  }
  if (message >= 0) {
    state.eventPopup = 1;
    post(state, message);
  }
  if (city.kingdomRating !== 0) return;
  callOffFavourInvasion(state);
}

/**
 * Prosperity loss after a bailout (CityRatingsReduceProsperityAfterBailout): three points, never below zero.
 * @param {Object} city city record with prosperityRating and prosperityExplanation
 * @returns {void}
 */
function reduceProsperityAfterBailout(city) {
  city.prosperityRating = Math.max(0, (city.prosperityRating | 0) - BAILOUT_PROSPERITY_LOSS);
  city.prosperityExplanation = BAILOUT_EXPLANATION;
}

/**
 * Calls off the first invasion granted by favour that has not fired (DebtBailout.c loop). Its yearly values are
 * cleared, a follow-up is scheduled through the host hook, the invasion is called off and moved to month 12.
 * The yearMin and yearMax fields are kept as runtime properties because the web record layout does not name them.
 * @param {Object} state city state with scenarioEvents
 * @returns {void}
 */
function callOffFavourInvasion(state) {
  const events = state.scenarioEvents ?? [];
  for (let index = 0; index < events.length; index += 1) {
    const event = events[index];
    if (event.type !== EventType.invasion) continue;
    if ((event.flags & EventFlag.byFavour) === 0) continue;
    event.id = index;
    if ((event.flags & EventFlag.fired) === 0) {
      const kind = event.itemRuntimeValue;
      event.yearRuntimeValue = 0;
      event.yearMin = -1;
      event.yearMax = -1;
      state.eventHooks?.scheduleFollowup?.(state, event, event.id,
        kind !== INVASION_KIND_THREE ? FOLLOWUP_INVASION : FOLLOWUP_INVASION_KIND_THREE);
      state.eventHooks?.calledOff?.(state, event);
      event.month = CALLED_OFF_MONTH;
    }
    return;
  }
}
