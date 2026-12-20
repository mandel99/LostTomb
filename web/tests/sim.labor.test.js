// Tests for the labour port (js/sim/labor.js) on synthetic states: demand, allocation, unemployment and assignment.
import { test } from "node:test";
import assert from "node:assert/strict";
import { runLaborDemandStep, runLaborUnemploymentStep, runLaborSharesStep, runLaborAssignStep } from "../js/sim/labor.js";

/**
 * Builds a one-building labour state: building 1 is an in-use category-2 building with ten laborers and ten houses.
 * @param {Object} overrides config and city overrides
 * @returns {Object} state
 */
function makeState(overrides = {}) {
  const config = {
    categoryOf: () => 2,
    laborersOf: () => 10,
    isFloodplainFarm: () => false,
    resourcePermitted: () => false,
    availableWorkers: () => 100,
    priorities: [0, 0, 1, 0, 0, 0, 0, 0, 0],
    weights: Array.from({ length: 9 }, (_, i) => ({ category: i, weight: 5 })),
    ...overrides.config,
  };
  const building = { id: 1, state: 1, buildingType: 1, housesCovered: 10, numWorkers: 0, laborShare: 0 };
  return {
    city: { population: 500, unemploymentRate: 0, unemploymentPercentageForSenate: 0, laborUnfilled: 0 },
    buildings: [undefined, building],
    highestBuildingId: 1,
    year: 10,
    laborConfig: config,
    ...overrides.state,
  };
}

test("labour steps run the demand, allocation, shares and assignment for a fully staffed building", () => {
  const state = makeState();
  runLaborDemandStep(state);
  runLaborUnemploymentStep(state);
  runLaborSharesStep(state);
  runLaborAssignStep(state);
  assert.equal(state.laborCategories[2].demand, 10);
  assert.equal(state.laborCategories[2].covered, 10);
  assert.equal(state.city.laborEmployed, 10);
  assert.equal(state.city.laborUnfilled, 0);
  assert.equal(state.city.unemploymentRate, 90);
  assert.equal(state.buildings[1].laborShare, 10000);
  assert.equal(state.buildings[1].numWorkers, 10);
});

test("a worker shortage leaves unfilled demand and no unemployment", () => {
  const state = makeState({ config: { availableWorkers: () => 4 } });
  runLaborDemandStep(state);
  runLaborUnemploymentStep(state);
  assert.equal(state.city.laborEmployed, 4);
  assert.equal(state.city.laborUnfilled, 6);
  assert.equal(state.city.unemploymentRate, 0);
});

test("the senate unemployment figure rises by at most five points per update", () => {
  const state = makeState({ config: { availableWorkers: () => 100 } });
  state.city.unemploymentPercentageForSenate = 10;
  runLaborDemandStep(state);
  runLaborUnemploymentStep(state);
  assert.equal(state.city.unemploymentRate, 90);
  assert.equal(state.city.unemploymentPercentageForSenate, 15);
});

test("the labour steps are skipped without a labour config", () => {
  const state = makeState();
  delete state.laborConfig;
  runLaborDemandStep(state);
  runLaborUnemploymentStep(state);
  assert.equal(state.laborCategories, undefined);
  assert.equal(state.city.unemploymentRate, 0);
});
