import test from "node:test";
import assert from "node:assert/strict";
import { MAX_TICKS_PER_FRAME, holdTicks, tickRhythm, ticksDue } from "../js/sim/speed.js";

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

test("the slower speeds tick in whole frames of a sixtieth of a second, as the original gate does at 60 frames", () => {
  // An interval lasts until the next frame: 2, 4 and 7 frames.
  for (const [gameSpeed, ticksPerMinute] of [[90, 1800], [70, 900], [50, 514]]) {
    for (const hertz of [60, 75, 144]) {
      const got = ticksInSpan(gameSpeed, 1000 / hertz, 60000);
      assert.ok(Math.abs(got - ticksPerMinute) <= 2, `speed ${gameSpeed} at ${hertz} Hz: ${got}`);
    }
  }
});

test("a view that takes long to draw does not slow the simulation", () => {
  for (const gameSpeed of [100, 90, 70, 50, 10]) {
    const wanted = 60000 / tickRhythm(gameSpeed);
    for (const frameMs of [20, 36, 50, 70, 100, 125]) {
      const got = ticksInSpan(gameSpeed, frameMs, 60000);
      assert.ok(Math.abs(got - wanted) <= MAX_TICKS_PER_FRAME, `speed ${gameSpeed}, frame ${frameMs} ms: ${got} of ${wanted}`);
    }
  }
});

test("after a scroll that held the city at most one tick is due", () => {
  for (const gameSpeed of [100, 70, 10]) {
    const lastTickMs = holdTicks({ lastTickMs: 0, nowMs: 5000, gameSpeed });
    assert.equal(ticksDue({ lastTickMs, nowMs: 5000, gameSpeed }).count, 1);
  }
  assert.equal(holdTicks({ lastTickMs: 4990, nowMs: 5000, gameSpeed: 70 }), 4990);
});

test("a clock that went back gives one tick and starts again from now", () => {
  assert.deepEqual(ticksDue({ lastTickMs: 5000, nowMs: 100, gameSpeed: 90 }), { count: 1, lastTickMs: 100 });
});

test("a paused speed and a short elapsed time give no tick", () => {
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 5000, gameSpeed: 0 }).count, 0);
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 10, gameSpeed: 50 }).count, 0);
});

test("a long stall runs at most the frame cap", () => {
  assert.equal(ticksDue({ lastTickMs: 0, nowMs: 100000, gameSpeed: 100 }).count, MAX_TICKS_PER_FRAME);
  assert.deepEqual(ticksDue({ lastTickMs: 0, nowMs: 100000, gameSpeed: 10 }), { count: 1, lastTickMs: 100000 });
});
