// Tests for the industry port (js/sim/industry.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  industryHasProducedResource, startNewProduction, nativeCropsAdvance, updateMonthSchedule, updateIndustry,
} from "../js/sim/industry.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/**
 * Builds an industry building record with defaults.
 * @param {Object} fields overriding fields
 * @returns {Object} building record
 */
function workshop(fields = {}) {
  return {
    state: 1, buildingType: BuildingType.Weaver, x: 0, y: 0, gridOffset: 0, subtype: 0, housesCovered: 1,
    farmProgress: 0, industryCurseDays: 0, industryPauseDays: 0, numWorkers: 5, resourceId: 1,
    storedAmount: 0, secondaryResourceModel: 0, secondaryInputStock: 0, assignedWalkerCount: 0, ...fields,
  };
}

/**
 * Builds a state with a single workshop at id 1.
 * @param {Object} fields building overrides
 * @returns {Object} city state
 */
function makeState(fields = {}) {
  return {
    buildings: [undefined, workshop(fields)],
    city: { templeComplexPlaced: 0, templeComplexBuildingId: 0 },
    buildingModels: [],
    grids: { images: [0] },
  };
}

test("a cycle is ready when the progress covers one input, or two for an input building", () => {
  assert.equal(industryHasProducedResource([undefined, workshop({ subtype: 0, farmProgress: 200 })], 1), true);
  assert.equal(industryHasProducedResource([undefined, workshop({ subtype: 1, farmProgress: 200 })], 1), false);
  assert.equal(industryHasProducedResource([undefined, workshop({ subtype: 1, farmProgress: 400 })], 1), true);
});

test("a new cycle resets the progress and takes the input load from the stock", () => {
  const state = makeState({ subtype: 1, storedAmount: 150, farmProgress: 300 });
  startNewProduction(state, 1);
  assert.equal(state.buildings[1].farmProgress, 0);
  assert.equal(state.buildings[1].storedAmount, 50);
});

test("brickworks take the straw load from the second stock", () => {
  const state = makeState({ buildingType: BuildingType.Brickworks, secondaryResourceModel: 1, secondaryInputStock: 60 });
  startNewProduction(state, 1);
  assert.equal(state.buildings[1].secondaryInputStock, 35);
});

test("native crops advance one stage and wrap after five", () => {
  const state = makeState({ farmProgress: 4, gridOffset: 0 });
  nativeCropsAdvance(state, 1, 900);
  assert.equal(state.buildings[1].farmProgress, 0);
  assert.equal(state.grids.images[0], 900);
});

test("the month schedule is on in its month and off in the month after", () => {
  const months = Array.from({ length: 10 }, () => [-1, -1, -1, -1]);
  months[0] = [5, -1, -1, -1];
  const schedule = new Array(10).fill(0);
  updateMonthSchedule(schedule, months, 5, 0);
  assert.equal(schedule[0], 1);
  updateMonthSchedule(schedule, months, 6, 0);
  assert.equal(schedule[0], 0);
  updateMonthSchedule(schedule, months, 6, 1);
  assert.equal(schedule[0], 0, "alternate mode leaves the schedule as it is");
});

test("a workshop adds its workers to the progress and is capped at 200 without an input", () => {
  const state = makeState({ farmProgress: 198, numWorkers: 5 });
  updateIndustry(state);
  assert.equal(state.buildings[1].farmProgress, 200);
});

test("a workshop without workers makes no progress", () => {
  const state = makeState({ numWorkers: 0, farmProgress: 10 });
  updateIndustry(state);
  assert.equal(state.buildings[1].farmProgress, 10);
});

test("an industry curse blocks the progress and counts down", () => {
  const state = makeState({ industryCurseDays: 2, farmProgress: 10 });
  updateIndustry(state);
  assert.equal(state.buildings[1].farmProgress, 10);
  assert.equal(state.buildings[1].industryCurseDays, 1);
});

test("the farm harvest schedule switches a crop on in its month on day 0 only", async () => {
  const { updateIndustry } = await import("../js/sim/industry.js");
  const state = { buildings: [null], month: 1, day: 3 };
  updateIndustry(state);
  assert.equal(state.cropHarvestEnabled[0], 0);
  state.day = 0;
  updateIndustry(state);
  assert.equal(state.cropHarvestEnabled[0], 1);
  state.month = 2;
  updateIndustry(state);
  assert.equal(state.cropHarvestEnabled[0], 0);
  assert.equal(state.cropHarvestEnabled[8], 1);
});
