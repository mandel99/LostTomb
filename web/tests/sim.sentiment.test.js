// Tests for the sentiment port (js/sim/sentiment.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateSentiment, runSentimentStep } from "../js/sim/sentiment.js";

/**
 * Builds a state with one occupied house of 500 people, matching the city population of 500.
 * @param {Object} overrides config overrides
 * @returns {Object} state
 */
function makeState(overrides = {}) {
  return {
    city: { population: 500, taxRate: 0, taxCoverage: [0, 0, 0], wageRate: 0, wageRateKingdom: 0, unemploymentRate: 0 },
    buildings: [undefined, { state: 1, houseSize: 1, housePopulation: 500, subtype: 0, houseSentiment: 10 }],
    sentimentConfig: {
      taxMood: Array.from({ length: 200 }, () => 0),
      baseMood: [0, 0, 0],
      houseModels: [{ foodTypes: 0, crimeGrowth: 0 }],
      difficulty: 0,
      wageBonus: () => 0,
      housingMood: () => 0,
      ...overrides.config,
    },
    ...overrides.state,
  };
}

test("the house mood gets the labour effect and the city happiness is the house average", () => {
  const state = makeState();
  updateSentiment(state);
  assert.equal(state.buildings[1].houseSentiment, 11);
  assert.equal(state.city.happiness, 11);
  assert.equal(state.city.sentimentUnemployment, 0);
});

test("sentiment runs only on days 0 and 8", () => {
  const state = makeState({ state: { day: 1 } });
  runSentimentStep(state);
  assert.equal(state.city.happiness, undefined);
  state.day = 8;
  runSentimentStep(state);
  assert.equal(state.city.happiness, 11);
});

test("sentiment is skipped without a sentiment config", () => {
  const state = makeState();
  delete state.sentimentConfig;
  updateSentiment(state);
  assert.equal(state.city.happiness, undefined);
});
