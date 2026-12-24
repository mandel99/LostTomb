// Tests for the city ratings (js/sim/ratings.js): prosperity, kingdom and milestones, monument, senate unemployment.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame } from "../js/assets/saveFile.js";
import { createCityState } from "../js/sim/cityState.js";
import {
  updatePeaceExplanation,
  clampRating, truncateToLowWord, updateMonumentRating, updateProsperityRating, updateKingdomRating,
  smoothSenateUnemployment, updateRatings, updateProsperityExplanation,
} from "../js/sim/ratings.js";

/**
 * Builds a city record with every rating field at zero, then applies the overrides.
 * @param {Object} values field overrides
 * @returns {Object} city record
 */
function makeCity(values = {}) {
  return {
    cultureRating: 0, prosperityRating: 0, monumentRating: 0, kingdomRating: 0, monumentRatingReset: 0,
    population: 0, populationInPoorHousing: 0, populationInFineHousing: 0, prosperityCap: 100,
    goldIncomePreviousYear: 0, carriedIncomePreviousYear: 0, taxesPreviousYear: 0, tradeIncomePreviousYear: 0,
    salaryPreviousYear: 0, interestPreviousYear: 0, wagesPreviousYear: 0, tradeExpensePreviousYear: 0,
    constructionPreviousYear: 0, laborUnfilled: 0, unemploymentRate: 0, unemploymentPercentageForSenate: 0,
    prosperitySupplyLevel: 0, wageUnitsPreviousYear: 0, wageRateKingdom: 0, tributeUnpaid: 0, tributeUnpaidYears: 0,
    venueShows: [0, 0, 0, 0, 0, 0, 0, 0], giftSent: 0, giftCount: 0, salaryPenalty: 0, milestonePenalty: 0,
    ignoredRequestPenalty: 0, kingdomRatingLast: 0, kingdomChange: 0, rankClamped: 0, initialRank: 0,
    incomePreviousYear: 0, expensesPreviousYear: 0,
    ...values,
  };
}

/** Scenario with every goal disabled, a 1600 start year and milestones at 10, 20 and 30 years. */
const SCENARIO = Object.freeze({
  startYear: 1600,
  kingdomFixed: 0,
  robberWarning: 0,
  scenarioPenalty: 0,
  milestoneYears: [10, 20, 30],
  ratingGoals: [{ enabled: false, value: 0 }, { enabled: false, value: 0 }, { enabled: false, value: 0 }, { enabled: false, value: 0 }],
  populationGoal: { enabled: false, value: 0 },
});

test("ratings are clamped to 0..100", () => {
  assert.equal(clampRating(-4), 0);
  assert.equal(clampRating(140), 100);
  assert.equal(clampRating(42), 42);
});

test("the monument value is truncated to its low word and clamped", () => {
  assert.equal(truncateToLowWord(42.9), 42);
  assert.equal(truncateToLowWord(-7.5), -7);
  assert.equal(truncateToLowWord(Number.NaN), 0);
  const city = makeCity({ monumentRatingReset: 1 });
  updateMonumentRating(city, 250);
  assert.equal(city.monumentRating, 100);
  assert.equal(city.monumentRatingReset, 0);
  updateMonumentRating(city, -3);
  assert.equal(city.monumentRating, 0);
});

test("prosperity rises with a surplus and low unemployment, and is capped", () => {
  // Income 100 above expenses 0: +5. Unfilled labour 0, unemployment 0: +2. Supply level 0: -1. Total +6.
  const city = makeCity({ goldIncomePreviousYear: 100 });
  updateProsperityRating(city);
  assert.equal(city.prosperityRating, 6);

  const capped = makeCity({ goldIncomePreviousYear: 100, prosperityCap: 3 });
  updateProsperityRating(capped);
  assert.equal(capped.prosperityRating, 3);
});

test("prosperity falls with unfilled labour and a large expense gap, and a completed monument adds one", () => {
  const city = makeCity({ laborUnfilled: 2, salaryPreviousYear: 50, population: 100, populationInPoorHousing: 96 });
  // Income 0, expenses 50: net -50 -> -8. Labour unfilled: -1. Poor housing 96 percent: -1. Supply level 0: -1.
  updateProsperityRating(city);
  assert.equal(city.prosperityRating, 0);
  const withMonument = makeCity({ laborUnfilled: 2, prosperityRating: 20 });
  updateProsperityRating(withMonument, { hasCompletedMonument: true });
  // Net 0 and no construction: salaries - expenses + income = 0, no change; labour -1; supply -1; monument +1 -> -1 + 20.
  assert.equal(withMonument.prosperityRating, 19);
});

test("the kingdom rating is fixed in a fixed-kingdom scenario", () => {
  const city = makeCity({ kingdomRating: 80 });
  updateKingdomRating(city, { yearly: true, year: 1610, scenario: { ...SCENARIO, kingdomFixed: 1 } });
  assert.equal(city.kingdomRating, 50);
});

test("a yearly kingdom update rewards income and records the change", () => {
  const city = makeCity({ kingdomRating: 50, incomePreviousYear: 100, expensesPreviousYear: 10, kingdomRatingLast: 50 });
  updateKingdomRating(city, { yearly: true, year: 1601, scenario: SCENARIO });
  assert.equal(city.kingdomRating, 51);
  assert.equal(city.kingdomChange, 2);
  assert.equal(city.kingdomRatingLast, 51);
});

test("a missed milestone lowers the kingdom rating by 2 and sets the penalty", () => {
  const scenario = { ...SCENARIO, ratingGoals: [SCENARIO.ratingGoals[0], SCENARIO.ratingGoals[1], SCENARIO.ratingGoals[2], { enabled: true, value: 60 }] };
  const city = makeCity({ kingdomRating: 50, kingdomRatingLast: 50, initialRank: 0 });
  updateKingdomRating(city, { yearly: true, year: 1610, scenario });
  // Milestone at 10 years is 25 percent of 60 = 15; kingdom 50 is above it, so this one is met (+5).
  assert.equal(city.kingdomRating, 55);
  const missed = makeCity({ kingdomRating: 10, kingdomRatingLast: 10 });
  updateKingdomRating(missed, { yearly: true, year: 1610, scenario });
  // Kingdom 10 is below 25 percent of 60 = 15: missed (-2), penalty 2.
  assert.equal(missed.kingdomRating, 8);
  assert.equal(missed.milestonePenalty, 2);
});

test("the gift counter restarts after more than eleven months", () => {
  const city = makeCity({ giftSent: 11, giftCount: 3 });
  updateKingdomRating(city, { yearly: false, year: 1601, scenario: SCENARIO });
  assert.equal(city.giftSent, 12);
  assert.equal(city.giftCount, 0);
});

test("senate unemployment rises at most 5 points per update and reports a new shortage", () => {
  const city = makeCity({ unemploymentRate: 30, unemploymentPercentageForSenate: 0, laborUnfilled: 4 });
  assert.equal(smoothSenateUnemployment(city, 0), true);
  assert.equal(city.unemploymentPercentageForSenate, 5);
  const falling = makeCity({ unemploymentRate: 2, unemploymentPercentageForSenate: 20 });
  assert.equal(smoothSenateUnemployment(falling, 0), false);
  assert.equal(falling.unemploymentPercentageForSenate, 2);
});

test("updateRatings runs prosperity only in the quarter months and passes hooks through", () => {
  const state = {
    city: makeCity({ goldIncomePreviousYear: 100, cultureRating: 0 }),
    scenario: SCENARIO,
    year: 1601,
    month: 1,
  };
  let cultureCalls = 0;
  updateRatings(state, { hooks: { updateCulture: () => { cultureCalls += 1; }, monumentValue: 12.7 } });
  assert.equal(cultureCalls, 1);
  assert.equal(state.city.monumentRating, 12);
  assert.equal(state.city.prosperityRating, 0);
  state.month = 3;
  updateRatings(state, { hooks: { templeWageBonus: 0 } });
  assert.equal(state.city.prosperityRating, 6);
});

test("a real saved game runs the rating updates without errors", (t) => {
  const buffer = gameFile("Save/00000000.sav");
  if (!buffer) return t.skip("game save not installed");
  const state = createCityState(parseSaveGame(buffer));
  state.scenario = SCENARIO;
  updateRatings(state, { yearly: true });
  const city = state.city;
  for (const name of ["prosperityRating", "kingdomRating", "monumentRating"]) {
    assert.equal(city[name] >= 0 && city[name] <= 100, true, name);
  }
});

test("the kingdom rating clears the yearly counters and spares the penalty outside custom scenarios", () => {
  const city = makeCity({ kingdomRating: 50, collapseCount: 4, kingdomYearCounterC: 2 });
  updateKingdomRating(city, { yearly: true, year: 1601, scenario: SCENARIO });
  assert.equal(city.kingdomRating, 50);
  assert.equal(city.collapseCount, 0);
  assert.equal(city.kingdomYearCounterC, 0);
});

test("the prosperity explanation names the cause of the highest priority", () => {
  const context = { year: 1605, startYear: 1600 };
  const city = makeCity({ prosperityRating: 40, population: 100, wagesPreviousYear: 500, constructionCurrentYear: 0 });
  updateProsperityExplanation(city, context);
  assert.deepEqual([city.prosperityTrend, city.prosperityExplanation], [1, 4]);
  Object.assign(city, { wagesPreviousYear: 0, taxesPreviousYear: 100, unemploymentRate: 7, prosperitySupplyLevel: 2 });
  updateProsperityExplanation(city, context);
  assert.deepEqual([city.prosperityTrend, city.prosperityExplanation], [0, 11]);
  city.prosperityCap = 40;
  updateProsperityExplanation(city, context);
  assert.deepEqual([city.prosperityTrend, city.prosperityExplanation], [2, 3]);
  city.prosperityRating = 0;
  updateProsperityExplanation(city, { year: 1600, startYear: 1600 });
  assert.deepEqual([city.prosperityTrend, city.prosperityExplanation], [2, 0]);
});

test("the peace explanation names enemies, soldiers and rioters before the band of the rating", () => {
  const city = { enemiesInCity: 1, kingdomSoldiersPresent: 1, rioters: 1, peaceRating: 50 };
  assert.equal(updatePeaceExplanation(city), 8);
  city.enemiesInCity = 0;
  assert.equal(updatePeaceExplanation(city), 7);
  city.kingdomSoldiersPresent = 0;
  assert.equal(updatePeaceExplanation(city), 6);
  city.rioters = 0;
  const bands = [[9, 0], [10, 1], [30, 2], [60, 3], [90, 4], [100, 5]];
  for (const [peaceRating, reason] of bands) assert.equal(updatePeaceExplanation({ ...city, peaceRating }), reason);
});
