// Tests for the plague hooks of the scenario events (js/sim/scenarioHooks.js createEventHooks).
import { test } from "node:test";
import assert from "node:assert/strict";
import { createEventHooks } from "../js/sim/scenarioHooks.js";

test("the frog plague hook sets the frog countdown from the strength", () => {
  const state = { buildings: [null], highestBuildingId: 0 };
  createEventHooks().frogPlague(state, 2);
  assert.ok(state.frogPlagueScratch > 0);
});

test("the plague hooks of the native locust, frog and hailstorm events are defined", () => {
  const hooks = createEventHooks();
  for (const name of ["locusts", "frogPlague", "hailstorm"]) assert.equal(typeof hooks[name], "function");
});
