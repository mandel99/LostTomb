// Tests for the health port (js/sim/health.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateHealthRating } from "../js/sim/health.js";

/**
 * Builds a health state with one populated house and no-op disease hooks.
 * @param {Object} overrides state overrides
 * @returns {Object} state
 */
function makeState(overrides = {}) {
  return {
    city: { population: 500, healthRating: 0, targetHealth: 0, templeComplexPlaced: 0 },
    buildings: [undefined, { state: 1, houseSize: 1, housePopulation: 100, houseMortuaryAccess: 1 }],
    scenario: { robberWarning: 2, scenarioPenalty: 0 },
    healthConfig: {
      populationBonus: Array.from({ length: 10 }, () => [0, 0]),
      updateHouse: () => {},
      spreadPlague: () => {},
      spreadMalaria: () => {},
      templeIsBast: () => false,
      ...overrides.config,
    },
    ...overrides.state,
  };
}

test("the shortcut sets health to 75 when there is no robber warning and no penalty", () => {
  const state = makeState({ state: { scenario: { robberWarning: 0, scenarioPenalty: 0 } } });
  updateHealthRating(state);
  assert.equal(state.city.healthRating, 75);
  assert.equal(state.city.targetHealth, 75);
  assert.equal(state.city.plagueHouseCount, 0);
});

test("the rating moves at most two points toward the target and stays in range", () => {
  const state = makeState();
  updateHealthRating(state);
  const target = state.city.targetHealth;
  assert.equal(typeof target, "number");
  assert.equal(state.city.healthRating, Math.min(target, 2));
  assert.ok(state.city.healthRating >= 0 && state.city.healthRating <= 100);
});

test("a house disease countdown ends the disease when it reaches zero", () => {
  const state = makeState({ state: { scenario: { robberWarning: 0, scenarioPenalty: 0 } } });
  state.buildings.push({ state: 1, houseSize: 1, housePopulation: 0, houseDiseaseState: 1, houseDiseaseCountdown: 1 });
  updateHealthRating(state);
  assert.equal(state.buildings[2].houseDiseaseCountdown, 0);
  assert.equal(state.buildings[2].houseDiseaseState, 0);
});

test("health is skipped without a health config", () => {
  const state = makeState();
  delete state.healthConfig;
  updateHealthRating(state);
  assert.equal(state.city.healthRating, 0);
});
