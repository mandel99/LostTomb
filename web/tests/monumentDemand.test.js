import test from "node:test";
import assert from "node:assert/strict";
import { monumentResourceRequired, workCampRequired } from "../js/sim/monumentDemand.js";

test("a slot without a definition uses the planned goal definition", () => {
  const state = { city: { monumentDefinitionIds: [0, 0, 0], monumentBuildingIds: [0, 0, 0] }, goalDefinitionIds: [1, 0, 0] };
  assert.equal(monumentResourceRequired(state, 24), true);
  assert.equal(monumentResourceRequired(state, 35), false);
});

test("a slot with a definition counts only when its monument building exists", () => {
  const city = { monumentDefinitionIds: [29, 0, 0], monumentBuildingIds: [0, 0, 0] };
  assert.equal(monumentResourceRequired({ city, goalDefinitionIds: [0, 0, 0] }, 35), false);
  city.monumentBuildingIds[0] = 7;
  assert.equal(monumentResourceRequired({ city, goalDefinitionIds: [0, 0, 0] }, 35), true);
});

test("the work camp flag follows the slot definition", () => {
  assert.equal(workCampRequired({ city: { monumentDefinitionIds: [0, 0, 0] }, goalDefinitionIds: [1, 0, 0] }), true);
  assert.equal(workCampRequired({ city: { monumentDefinitionIds: [21, 0, 0] }, goalDefinitionIds: [0, 0, 0] }), false);
});
