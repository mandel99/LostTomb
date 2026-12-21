import test from "node:test";
import assert from "node:assert/strict";
import { MAX_TICKS_PER_FRAME, msPerTick, ticksDue } from "../js/sim/speed.js";

/** Totals the ticks over a span of browser frames. */
function ticksInSpan(gameSpeed, frameMs, spanMs) {
  let last = 0;
  let total = 0;
  for (let now = frameMs; now <= spanMs; now += frameMs) {
    const due = ticksDue({ lastTickMs: last, nowMs: now, gameSpeed });
    total += due.count;
    last = due.lastTickMs;
  }
  return total;
}

test("tick rate follows the speed table, not the browser frame length", () => {
  for (const gameSpeed of [100, 90, 80, 70, 60, 50, 40, 30, 20]) {
    const expected = 10000 / msPerTick(gameSpeed);
    const got = ticksInSpan(gameSpeed, 16, 10000);
    const cap = MAX_TICKS_PER_FRAME * (10000 / 16);
    assert.ok(Math.abs(got - Math.min(expected, cap)) <= 12, `speed ${gameSpeed}: ${got} vs ${expected}`);
  }
});

test("a paused speed and a short elapsed time give no tick", () => {
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 5000, gameSpeed: 0 }).count, 0);
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 10, gameSpeed: 50 }).count, 0);
});

test("a long stall runs at most the frame cap", () => {
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 100000, gameSpeed: 100 }).count, MAX_TICKS_PER_FRAME);
});
