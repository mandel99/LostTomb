import { test } from "node:test";
import assert from "node:assert/strict";
import { SquareRepeat } from "../js/ui/holdRepeat.js";

/** Holds one button for a number of 30 millisecond frames and lists the frames that act. */
function hold(repeat, frames, from = 0, key = "a") {
  const acting = [];
  for (let frame = from; frame < from + frames; frame += 1) if (repeat.frame(frame * 30, key, false)) acting.push(frame);
  return acting;
}

test("a held arrow acts on the press and then on the steps of the schedule", () => {
  const repeat = new SquareRepeat();
  assert.equal(repeat.frame(0, "a", true), true);
  assert.deepEqual(hold(repeat, 47, 1), [8, 14, 19, 23, 26, 29, 32, 34, 36, 39, 40, 41, 42, 43, 44, 45, 46]);
  // From the last step on every tick acts.
  assert.deepEqual(hold(repeat, 3, 48), [48, 49, 50]);
});

test("frames between two ticks of 30 milliseconds do not count", () => {
  const repeat = new SquareRepeat();
  repeat.frame(0, "a", true);
  let acted = 0;
  for (let now = 10; now <= 230; now += 10) if (repeat.frame(now, "a", false)) acted += 1;
  assert.equal(acted, 0);
  assert.equal(repeat.frame(240, "a", false), true);
});

test("the count starts again when the pointer was away for three frames", () => {
  const repeat = new SquareRepeat();
  repeat.frame(0, "a", true);
  hold(repeat, 7, 1);
  repeat.frame(8 * 30, null, false);
  assert.equal(repeat.frame(9 * 30, "a", false), true);
  for (let frame = 10; frame < 13; frame += 1) repeat.frame(frame * 30, null, false);
  assert.deepEqual(hold(repeat, 8, 13), [20]);
});
