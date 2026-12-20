/** Tests of the debt, bailout and tribute steps (sim/debtSteps.js) and the CRT rand state (sim/random.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  DEBT_PENALTIES, DIFFICULTY_BAILOUT_PERCENT, payYearlyTribute, stepDebtBailout, stepDebtPenalty,
} from "../js/sim/debtSteps.js";
import { createCrtRandom, crtRandomNext, crtRandomSeed } from "../js/sim/random.js";
import { updateFireDirection } from "../js/sim/calendarSteps.js";
import { EventFlag, EventType } from "../js/sim/events.js";
import { createMessageQueue } from "../js/sim/cityMessages.js";

/**
 * Builds a minimal city state for the debt steps.
 * @param {Object} [city] overrides of the city record
 * @returns {Object} state
 */
function debtState(city = {}) {
  return {
    city: {
      treasury: 0, population: 600, kingdomRating: 50, prosperityRating: 40, initialRank: 3,
      taxesPreviousYear: 0, tradeIncomePreviousYear: 0, goldIncomePreviousYear: 0, carriedIncomePreviousYear: 0,
      carriedIncomeCurrentYear: 0, goldIncomeCurrentYear: 0, salaryPreviousYear: 0, interestPreviousYear: 0,
      constructionPreviousYear: 0, wagesPreviousYear: 0, tradeExpensePreviousYear: 0, netCurrentYear: 0,
      ...city,
    },
    difficulty: 2,
    scenario: { bailoutAmount: 1000 },
    scenarioEvents: [],
    eventPopup: 0,
    cityMessages: createMessageQueue(),
  };
}

test("CRT rand sequence matches the C runtime rand from seed 1", () => {
  const random = createCrtRandom(1);
  assert.deepEqual([crtRandomNext(random), crtRandomNext(random), crtRandomNext(random)], [41, 18467, 6334]);
  crtRandomSeed(random, 1);
  assert.equal(crtRandomNext(random), 41);
});

test("fire direction is one CRT roll masked to eight directions", () => {
  const state = { crtSeed: 1 };
  updateFireDirection(state);
  assert.equal(state.spreadDirection, 41 & 7);
  updateFireDirection(state);
  assert.equal(state.spreadDirection, 18467 & 7);
});

test("debt penalty table has 51 entries and the bailout percent table has five", () => {
  assert.equal(DEBT_PENALTIES.length, 51);
  assert.equal(DEBT_PENALTIES[10], -50);
  assert.deepEqual([...DIFFICULTY_BAILOUT_PERCENT], [200, 100, 100, 100, 75]);
});

test("debt penalty applies on every twelfth month in debt with the year's index", () => {
  const state = debtState({ treasury: -10, kingdomRating: 50 });
  for (let month = 1; month <= 11; month += 1) stepDebtPenalty(state);
  assert.equal(state.city.kingdomRating, 50);
  stepDebtPenalty(state);
  // First year, difficulty 2: index 1 + 20 = 21 in the table is -5.
  assert.equal(state.city.kingdomRating, 45);
  assert.equal(state.city.debtYears, 1);
  assert.equal(state.eventPopup, 1);
});

test("debt penalty clears the counters while the treasury is positive", () => {
  const state = debtState({ treasury: 5, debtMonths: 7, debtYears: 2 });
  stepDebtPenalty(state);
  assert.equal(state.city.debtMonths, 0);
  assert.equal(state.city.debtYears, 0);
});

test("kingdom rating stays within 0 to 100 under penalties", () => {
  const state = debtState({ treasury: -1, kingdomRating: 2, debtMonths: 11, debtYears: 9 });
  state.difficulty = 4;
  stepDebtPenalty(state);
  assert.equal(state.city.kingdomRating, 0);
});

test("bailout pays the scenario amount at the difficulty percent once and reduces prosperity", () => {
  const state = debtState({ treasury: -300, prosperityRating: 40, initialRank: 3 });
  stepDebtBailout(state);
  // Difficulty 2 has 100 percent: the treasury gains 1000.
  assert.equal(state.city.treasury, 700);
  assert.equal(state.city.bailoutReceived, 1);
  assert.equal(state.city.prosperityRating, 37);
  assert.equal(state.city.prosperityExplanation, 8);
  assert.equal(state.city.carriedIncomeCurrentYear, 1000);
  stepDebtBailout(state);
  assert.equal(state.city.treasury, 700);
});

test("debt warning is shown once after the bailout is spent", () => {
  const state = debtState({ treasury: -50, bailoutReceived: 1 });
  stepDebtBailout(state);
  assert.equal(state.city.debtWarningShown, 1);
  stepDebtBailout(state);
  assert.equal(state.city.debtWarningShown, 1);
});

test("a city with zero kingdom rating calls off the first favour invasion once", () => {
  const followups = [];
  const calledOff = [];
  const events = [
    { id: 0, type: EventType.request, flags: 0, month: 3 },
    { id: 1, type: EventType.invasion, flags: 0, month: 4, itemRuntimeValue: 1, yearRuntimeValue: 2 },
    { id: 2, type: EventType.invasion, flags: EventFlag.byFavour, month: 5, itemRuntimeValue: 3, yearRuntimeValue: 2 },
  ];
  const state = debtState({ treasury: 10, kingdomRating: 0, bailoutReceived: 1 });
  state.scenarioEvents = events;
  state.eventHooks = {
    scheduleFollowup: (_s, event, id, followup) => followups.push([event.id, id, followup]),
    calledOff: (_s, event) => calledOff.push(event.id),
  };
  stepDebtBailout(state);
  assert.deepEqual(followups, [[2, 2, 171]]);
  assert.deepEqual(calledOff, [2]);
  assert.equal(events[2].month, 12);
  assert.equal(events[2].yearRuntimeValue, 0);
  assert.equal(events[1].month, 4);
});

test("yearly tribute takes the population floor when the year runs a deficit", () => {
  const state = debtState({ treasury: 1000, population: 1500, taxesPreviousYear: 100 });
  state.city.salaryPreviousYear = 300;
  payYearlyTribute(state);
  // Income 100 is below expense 300: tribute due is 100 for a population of 1500.
  assert.equal(state.city.tributeDue, 100);
  assert.equal(state.city.treasury, 900);
  assert.equal(state.city.tributeUnpaid, 0);
  assert.equal(state.city.expensesPreviousYear, 400);
});

test("tribute of an exempt rank is zero and unpaid debt is counted", () => {
  const state = debtState({ treasury: -5, initialRank: 10, tributeUnpaidYears: 1 });
  payYearlyTribute(state);
  assert.equal(state.city.tributeDue, 0);
  assert.equal(state.city.tributeUnpaidYears, 0);
  const indebted = debtState({ treasury: -5, initialRank: 3, tributeUnpaidYears: 1 });
  payYearlyTribute(indebted);
  assert.equal(indebted.city.tributeUnpaid, 1);
  assert.equal(indebted.city.tributeUnpaidYears, 2);
});
