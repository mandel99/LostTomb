import test from "node:test";
import assert from "node:assert/strict";
import { ANIMATION_SLOT_COUNT, ANIMATION_STAGGER_TICKS } from "../js/render/cityRenderer.js";
import { countSlotDue, passesFor } from "../js/render/animationClock.js";

/** Fresh slot state with every slot last updated at tick zero. */
function freshState() {
  return { lastUpdateTick: new Uint32Array(ANIMATION_SLOT_COUNT), updateDue: new Uint8Array(ANIMATION_SLOT_COUNT) };
}

/** Runs browser frames of the given length for a span and totals the due counts of one slot. */
function dueInSpan(slot, frameMs, spanMs) {
  const state = freshState();
  let previous = null;
  let total = 0;
  for (let now = 0; now <= spanMs; now += frameMs) {
    total += countSlotDue(state, previous, now)[slot];
    previous = now;
  }
  return total;
}

test("slot n becomes due every 20 * n milliseconds, whatever the browser frame length", () => {
  for (const slot of [1, 2, 3, 6]) {
    const expected = Math.floor(10000 / (ANIMATION_STAGGER_TICKS * slot));
    assert.ok(Math.abs(dueInSpan(slot, 16, 10000) - expected) <= 1, `slot ${slot} at 62.5 Hz`);
    assert.ok(Math.abs(dueInSpan(slot, 7, 10000) - expected) <= 1, `slot ${slot} at 143 Hz`);
  }
});

test("slot zero counts once per frame and passes ignore it", () => {
  const state = freshState();
  const counts = countSlotDue(state, 0, 16);
  assert.equal(counts[0], 1);
  assert.equal(passesFor(new Uint8Array([5, 0, 0])), 0);
  assert.equal(passesFor(new Uint8Array([0, 2, 1])), 2);
  assert.equal(passesFor(new Uint8Array([0, 200])), 4);
});

test("a stalled frame replays at most a quarter second", () => {
  const state = freshState();
  const counts = countSlotDue(state, 0, 100000);
  assert.ok(counts[1] <= 13);
});
