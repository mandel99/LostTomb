// Tests of the granary getter source search and the take-food pick-up (warehouseSearch.js, native
// GranaryGettingSourceLive and GranaryTakeFoodLive).
import { test } from "node:test";
import assert from "node:assert/strict";
import { granaryGettingSource, granaryTakeFood } from "../js/sim/warehouseSearch.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Storage policy values (native StorageOrder: 0 accept, 2 get). */
const GET = 2;

/**
 * Builds two granaries on one road network: a getter that gets food kind 1, and a source that holds 300 of it.
 * @returns {Object} city state
 */
function makeState() {
  const granary = (x, stock, storageId) => ({
    state: BuildingState.InUse, buildingType: BuildingType.Granary, x, y: 5, roadNetworkId: 1, distanceFromEntry: 4,
    roadAccessX: x + 1, roadAccessY: 6, storageId, granaryResourceStored: [stock.free, stock.food],
  });
  const policy = (kind) => ({ resourceState: [0, kind] });
  return {
    buildings: [null, granary(5, { free: 1200, food: 0 }, 1), granary(20, { free: 0, food: 300 }, 2)],
    storages: [null, policy(GET), policy(0)],
    granarySupply: { candidateIds: [2, 0], candidateCount: 1, resourceTotals: [] },
  };
}

test("a getter granary finds the source granary that holds its food and gets the road tile", () => {
  const state = makeState();
  const result = { x: 0, y: 0 };
  assert.equal(granaryGettingSource(state, 1, result), 2);
  assert.deepEqual(result, { x: 21, y: 6 });
});

test("a granary that does not get any food has no source, and one on another network is skipped", () => {
  const state = makeState();
  state.storages[1] = { resourceState: [0, 0] };
  assert.equal(granaryGettingSource(state, 1, { x: 0, y: 0 }), 0);
  state.storages[1] = { resourceState: [0, GET] };
  state.buildings[2].roadNetworkId = 2;
  assert.equal(granaryGettingSource(state, 1, { x: 0, y: 0 }), 0);
});

test("the take-food pick-up is limited by the getter's free space and leaves the rest in the source", () => {
  const state = makeState();
  state.buildings[1].granaryResourceStored[0] = 100;
  assert.deepEqual(granaryTakeFood(state, 1, 2), { amount: 100, food: 1 });
  assert.equal(state.buildings[2].granaryResourceStored[1], 200);
});
