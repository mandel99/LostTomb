// Tests for the game speed to tick interval mapping (js/sim/speed.js), following GameTickGatePoll.
import { test } from "node:test";
import assert from "node:assert/strict";
import { msPerTick, speedIndex, GAME_SPEED_DELAYS_MS, GAME_TICK_THRESHOLD_PADDING } from "../js/sim/speed.js";

test("speed index is (100 - gameSpeed) / 10 truncated toward zero", () => {
  assert.equal(speedIndex(100), 0);
  assert.equal(speedIndex(90), 1);
  assert.equal(speedIndex(55), 4);
  assert.equal(speedIndex(0), 10);
  assert.equal(speedIndex(120), -2);
});

test("each speed level maps to its delay plus the threshold padding", () => {
  assert.equal(msPerTick(90), GAME_SPEED_DELAYS_MS[1] + GAME_TICK_THRESHOLD_PADDING);
  assert.equal(msPerTick(10), GAME_SPEED_DELAYS_MS[9] + GAME_TICK_THRESHOLD_PADDING);
  assert.equal(msPerTick(120), msPerTick(100), "speeds above 100 use level 0");
});

test("the lowest speed level pauses the simulation", () => {
  assert.equal(msPerTick(0), Infinity);
});
