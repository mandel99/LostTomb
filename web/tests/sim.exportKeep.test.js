// Tests for the export keep table (js/sim/exportKeep.js, native EmpireUpdateExportKeep).
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateExportKeep, capResourceAmount, plannedCost, countWorkshopsUsingResource } from "../js/sim/exportKeep.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** Population rows of trade_recommends.txt: food, pottery, beer, linen, papyrus, luxury goods. */
const ROWS = [[600, 400, 400, 400, 300, 200], [1200, 800, 800, 800, 600, 400], [2400, 1600, 1600, 1600, 1200, 800], [4000, 3000, 3000, 3000, 2000, 1500]];

/**
 * Builds a minimal city state for the keep.
 * @param {number} population city population
 * @param {Object[]} events scenario events
 * @returns {Object} city state
 */
function makeState(population, events = []) {
  return { city: { population, monumentBuildingIds: [0, 0, 0] }, buildings: [null], highestBuildingId: 0,
    scenarioEvents: events, tradeRecommendations: ROWS, pyramidStyle: 4 };
}

test("a category resource takes the row of the population band", () => {
  assert.equal(updateExportKeep(makeState(500))[ResourceId.Grain], 600);
  assert.equal(updateExportKeep(makeState(1500))[ResourceId.Pottery], 800);
  assert.equal(updateExportKeep(makeState(3000))[ResourceId.Beer], 1600);
  assert.equal(updateExportKeep(makeState(9000))[ResourceId.LuxuryGoods], 1500);
  assert.equal(updateExportKeep(makeState(500))[ResourceId.GameMeat], 600);
});

test("a resource without a rule keeps the default and resource zero stays zero", () => {
  const keep = updateExportKeep(makeState(500));
  assert.equal(keep[ResourceId.Gold], 1000);
  assert.equal(keep[0], 0);
  assert.equal(keep.length, 36);
});

test("a pending request adds its amount in stock units, an answered one does not", () => {
  const request = { type: 1, isActive: 1, state: 0, itemRuntimeValue: ResourceId.Gold, amountRuntimeValue: 5 };
  assert.equal(updateExportKeep(makeState(500, [request]))[ResourceId.Gold], 1500);
  assert.equal(updateExportKeep(makeState(500, [{ ...request, state: 3 }]))[ResourceId.Gold], 1000);
});

test("the provisions a monument needs and has not got yet raise the keep", () => {
  const data = new Uint8Array(2000);
  const view = new DataView(data.buffer);
  view.setInt32(1296 + ResourceId.Gold * 4, 10, true);
  view.setInt32(1440 + ResourceId.Gold * 4, 4, true);
  const state = makeState(500);
  state.scenarioMetadata = { data };
  assert.equal(updateExportKeep(state)[ResourceId.Gold], 1600);
});

test("a raw material keeps 200 per working workshop plus 200", () => {
  const state = makeState(500);
  state.buildings = [null, { state: BuildingState.InUse, numWorkers: 3, buildingType: BuildingType.Potter, subtype: 5, secondaryResourceModel: 0 }];
  state.highestBuildingId = 1;
  assert.equal(countWorkshopsUsingResource(state, ResourceId.Clay), 1);
  assert.equal(updateExportKeep(state)[ResourceId.Clay], 400);
  assert.equal(updateExportKeep(state)[ResourceId.Straw], 200);
});

test("a building stone keeps 500 plus the planned monument stone, capped at the stone limit", () => {
  const data = new Uint8Array(2000);
  new DataView(data.buffer).setInt16(1288, 4, true);
  const state = makeState(500);
  state.scenarioMetadata = { data };
  assert.equal(updateExportKeep(state)[ResourceId.Bricks], 22100);
  assert.equal(updateExportKeep(state)[ResourceId.Limestone], 30000);
  assert.equal(capResourceAmount(ResourceId.Weapons, 20000), 10000);
  assert.equal(capResourceAmount(ResourceId.Gold, -5), 0);
  assert.equal(plannedCost(4, ResourceId.Bricks), 21600);
});
