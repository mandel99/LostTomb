import test from "node:test";
import assert from "node:assert/strict";
import { MAX_TICKS_PER_FRAME, ticksDue } from "../js/sim/speed.js";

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

test("full speed runs 60 ticks a second on displays of 60 Hz and more", () => {
  for (const hertz of [60, 75, 90, 120, 144, 240]) {
    const got = ticksInSpan(100, 1000 / hertz, 10000);
    assert.ok(Math.abs(got - 600) <= 2, `${hertz} Hz: ${got}`);
  }
});

test("jitter of the frame clock skips no tick at full speed", () => {
  let last = 0;
  let total = 0;
  for (let frame = 1; frame <= 600; frame += 1) {
    const due = ticksDue({ lastTickMs: last, nowMs: frame * (1000 / 60) + (frame % 2 ? 0.9 : -0.9), gameSpeed: 100 });
    total += due.count;
    last = due.lastTickMs;
  }
  assert.equal(total, 600);
});

test("the slower speeds drop the time beyond the interval like the original gate", () => {
  assert.deepEqual(ticksDue({ lastTickMs: 1000, nowMs: 1033, gameSpeed: 90 }), { count: 1, lastTickMs: 1033 });
  // At 60 frames a second an interval lasts until the next frame: 2, 4 and 7 frames.
  for (const [gameSpeed, ticksPerMinute] of [[90, 1800], [70, 900], [50, 514]]) {
    const got = ticksInSpan(gameSpeed, 1000 / 60, 60000);
    assert.ok(Math.abs(got - ticksPerMinute) <= 2, `speed ${gameSpeed}: ${got}`);
  }
});

test("a paused speed and a short elapsed time give no tick", () => {
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 5000, gameSpeed: 0 }).count, 0);
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 10, gameSpeed: 50 }).count, 0);
});

test("a long stall runs at most the frame cap", () => {
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 100000, gameSpeed: 100 }).count, MAX_TICKS_PER_FRAME);
});
