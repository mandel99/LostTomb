/** Tests of the granary removal of the native dispatch (warehouseSearch.js granaryRemoveResource, withdrawFromGranary). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { granaryRemoveResource, withdrawFromGranary } from "../js/sim/warehouseSearch.js";
import { ResourceId } from "../js/sim/buildMenu.js";

/** Builds a granary with a stock table and a city with food totals. */
function makeGranary(grain) {
  const stored = new Array(37).fill(0);
  stored[ResourceId.Grain] = grain;
  return { granary: { granaryResourceStored: stored }, state: { city: { granaryFoodTotals: [0, 500, 0, 0, 0, 0, 0, 0, 0] } } };
}

test("a granary removal takes the amount, lowers the city food total and credits slot 0", () => {
  const { granary, state } = makeGranary(150);
  assert.equal(granaryRemoveResource(state, granary, ResourceId.Grain, 100), 0);
  assert.equal(granary.granaryResourceStored[ResourceId.Grain], 50);
  assert.equal(state.city.granaryFoodTotals[ResourceId.Grain], 400);
  assert.equal(granary.granaryResourceStored[0], 100);
});

test("a short granary empties the kind and returns the amount it could not give", () => {
  const { granary, state } = makeGranary(30);
  assert.equal(granaryRemoveResource(state, granary, ResourceId.Grain, 100), 70);
  assert.equal(granary.granaryResourceStored[ResourceId.Grain], 0);
  assert.equal(state.city.granaryFoodTotals[ResourceId.Grain], 470);
  assert.equal(granary.granaryResourceStored[0], 30);
});

test("the warehouseman pick-up without a city state leaves the food totals alone", () => {
  const { granary, state } = makeGranary(150);
  assert.equal(withdrawFromGranary(granary, ResourceId.Grain, 100), 0);
  assert.equal(granary.granaryResourceStored[ResourceId.Grain], 50);
  assert.equal(state.city.granaryFoodTotals[ResourceId.Grain], 500);
});
