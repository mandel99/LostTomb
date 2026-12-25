// Tests for the pixels the original repeats in a diamond cropped by the left edge of the view (js/render/croppedDiamond.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { croppedDiamondRepeats } from "../js/render/croppedDiamond.js";

/** Size of one terrain diamond and the columns the left edge crops from it. */
const DIAMOND = { width: 58, height: 30 };
const CROPPED = 30;

test("a diamond that starts the cropped columns left of the view repeats two pixels on row 15 and one on row 25", () => {
  assert.deepEqual(croppedDiamondRepeats(DIAMOND.width, DIAMOND.height, -CROPPED), [
    { fromX: 36, toX: 38, y: 15, width: 2 },
    { fromX: 35, toX: 37, y: 25, width: 1 },
  ]);
});

test("a diamond inside the view, at its right edge or at a place the original never crops repeats nothing", () => {
  for (const left of [0, 30, 780, 810, -17, -29, -31, -58]) {
    assert.deepEqual(croppedDiamondRepeats(DIAMOND.width, DIAMOND.height, left), [], `left ${left}`);
  }
});

test("a picture taller than its footprint counts the rows from the footprint at its bottom", () => {
  assert.deepEqual(croppedDiamondRepeats(DIAMOND.width, 75, -CROPPED), [
    { fromX: 36, toX: 38, y: 45 + 15, width: 2 },
    { fromX: 35, toX: 37, y: 45 + 25, width: 1 },
  ]);
});

test("every diamond of a larger footprint that the edge crops is repeated", () => {
  // Two tiles a side, 20 rows above the footprint: the middle row holds two diamonds, at columns 0 and 60.
  assert.deepEqual(croppedDiamondRepeats(118, 80, -CROPPED), [
    { fromX: 36, toX: 38, y: 20 + 15 + 15, width: 2 },
    { fromX: 35, toX: 37, y: 20 + 15 + 25, width: 1 },
  ]);
  // One step further left the top and the bottom diamond (column 30 of the picture) are the cropped ones.
  assert.deepEqual(croppedDiamondRepeats(118, 80, -60), [
    { fromX: 66, toX: 68, y: 20 + 15, width: 2 },
    { fromX: 65, toX: 67, y: 20 + 25, width: 1 },
    { fromX: 66, toX: 68, y: 20 + 30 + 15, width: 2 },
    { fromX: 65, toX: 67, y: 20 + 30 + 25, width: 1 },
  ]);
  assert.deepEqual(croppedDiamondRepeats(118, 80, 0), []);
});

test("a picture that is no footprint picture repeats nothing", () => {
  assert.deepEqual(croppedDiamondRepeats(40, 30, -CROPPED), []);
  assert.deepEqual(croppedDiamondRepeats(DIAMOND.width, 20, -CROPPED), []);
});
