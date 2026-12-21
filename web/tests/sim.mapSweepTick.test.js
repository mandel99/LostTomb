import { test } from "node:test";
import assert from "node:assert/strict";
import { advanceMapSweep } from "../js/sim/simulationTick.js";

test("running sweep rewrites the two-column strip at its front", () => {
  const calls = [];
  const state = { sweepCountdown: 10, sweepTotal: 20, mapHeight: 100, walkers: [], sweepRefresh: (s, rect) => calls.push(rect) };
  advanceMapSweep(state);
  assert.equal(state.sweepCountdown, 9);
  assert.deepEqual(calls, [{ left: 224, top: 0, right: 225, bottom: 99 }]);
});

test("ending sweep rewrites the whole map", () => {
  const calls = [];
  const state = { sweepCountdown: 1, sweepTotal: 20, mapHeight: 100, walkers: [], sweepRefresh: (s, rect) => calls.push(rect) };
  advanceMapSweep(state);
  assert.equal(state.sweepCountdown, 0);
  assert.deepEqual(calls, [null]);
});

test("idle sweep does nothing", () => {
  const state = { sweepCountdown: 0, sweepRefresh: () => assert.fail("no refresh") };
  advanceMapSweep(state);
  assert.equal(state.sweepCountdown, 0);
});
