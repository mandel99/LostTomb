// Tests for the food port (js/sim/food.js) on synthetic states: granary totals, house consumption, granary candidates.
import { test } from "node:test";
import assert from "node:assert/strict";
import { rebuildFood, consumeHouseFood, calculateGranarySupply } from "../js/sim/food.js";
import { ResourceId, BuildingType } from "../js/sim/buildMenu.js";

/**
 * Builds a food state with the given buildings and a city of 100 people with a consumption rate of 100 percent.
 * @param {Object[]} buildings building records (index 0 is unused)
 * @param {Object} config config overrides
 * @returns {Object} state
 */
function makeState(buildings, config = {}) {
  return {
    city: { population: 100 },
    buildings: [undefined, ...buildings],
    highestBuildingId: buildings.length,
    foodConfig: {
      consumptionRate: () => 100,
      roadAccessGranary: () => true,
      laborersOf: () => 10,
      houseModels: [{ foodTypes: 1 }],
      foodResources: [ResourceId.Grain],
      ...config,
    },
  };
}

test("a fully staffed granary adds its stock to the city totals", () => {
  const granary = {
    state: 1, buildingType: BuildingType.Granary, x: 0, y: 0, numWorkers: 10,
    granaryFood: [5, 0, 0, 0, 0, 0, 0, 0, 0],
  };
  const state = makeState([granary]);
  rebuildFood(state);
  assert.equal(state.city.staffedGranaries, 1);
  assert.equal(state.city.granaryFoodTotals[0], 5);
  assert.equal(state.foodSupply.under100, 0);
  assert.equal(state.city.foodMonthlyNeed, 100);
});

test("an unstaffed granary counts as under-staffed and keeps its stock out of the totals", () => {
  const granary = { state: 1, buildingType: BuildingType.Granary, x: 0, y: 0, numWorkers: 0, granaryFood: [5, 1, 0, 0, 0, 0, 0, 0, 0] };
  const state = makeState([granary]);
  rebuildFood(state);
  assert.equal(state.foodSupply.under50, 1);
  assert.equal(state.foodSupply.under50WithFood, 1);
  // The native keeps the three counts in the city record.
  assert.deepEqual([state.city.granariesUnderFullStaff, state.city.granariesUnderHalfStaff, state.city.granariesUnderHalfStaffWithFood], [1, 1, 1]);
  assert.equal(state.city.staffedGranaries, 0);
});

test("a house consumes its food stock for the month", () => {
  const house = { state: 1, houseSize: 1, housePopulation: 100, subtype: 0, houseInventory: [150, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] };
  const state = makeState([house]);
  consumeHouseFood(state);
  assert.equal(state.city.foodConsumedLastMonth, 100);
  assert.equal(state.buildings[1].houseInventory[0], 50);
  assert.equal(state.buildings[1].houseFoodVariety, 1);
  assert.equal(state.city.prosperitySupplyLevel, 1);
});

test("a granary with more than 100 stored units becomes a distribution candidate", () => {
  const granary = {
    state: 1, buildingType: BuildingType.Granary, hasRoadAccess: 1, distanceFromEntry: 3, storageId: 0,
    granaryResourceStored: [0, 150, 0, 0, 0, 0, 0, 0, 0],
  };
  const state = makeState([granary]);
  state.storages = [{ resourceState: [] }];
  calculateGranarySupply(state);
  assert.equal(state.granarySupply.candidateCount, 1);
  assert.equal(state.granarySupply.candidateIds[0], 1);
  assert.equal(state.granarySupply.resourceTotals[1], 150);
});

test("a staffed granary with 800 figs sets the figs tutorial rule once", () => {
  const granary = { state: 1, buildingType: BuildingType.Granary, x: 0, y: 0, numWorkers: 10, granaryFood: [0, 0, 0, 0, 0, 0, 800, 0, 0] };
  const state = makeState([granary]);
  state.missionId = 2;
  state.tutorialFlags = [];
  rebuildFood(state);
  assert.equal(state.tutorialFlags[7], 1);
  const custom = makeState([{ ...granary }]);
  custom.missionId = 2;
  custom.scenarioMode = 1;
  custom.tutorialFlags = [];
  rebuildFood(custom);
  assert.equal(custom.tutorialFlags[7] ?? 0, 0);
});
