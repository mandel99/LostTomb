// Tests for the death frames of the walkers (js/sim/corpseFrames.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { corpseFrame } from "../js/sim/corpseFrames.js";

test("a corpse steps through its frames and keeps the last one until it is gone", () => {
  assert.deepEqual([0, 1, 2, 4, 6, 8, 31, 32, 71, 72].map(corpseFrame), [0, 0, 1, 2, 3, 4, 4, 5, 5, 6]);
  for (let ticks = 72; ticks < 128; ticks += 1) assert.equal(corpseFrame(ticks), 6, `wait ${ticks}`);
});

test("a counter before the first step shows the first frame", () => {
  assert.equal(corpseFrame(-1), 0);
  assert.equal(corpseFrame(undefined), 0);
});
