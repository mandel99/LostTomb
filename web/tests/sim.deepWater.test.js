// Tests for the deep water update (updateDeepWater in js/sim/deepWater.js), translated from MapUpdateDeepwater.
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateDeepWater } from "../js/sim/deepWater.js";

const WATER = 4;
const FLOODPLAIN = 65536;
const DEEP = 67108864;
const bounds = { origin: 0, width: 10, height: 10 };

/** Terrain grid with water on the given square of map tiles. */
function lake(left, top, right, bottom) {
  const terrain = new Uint32Array(228 * 228);
  for (let y = top; y <= bottom; y++) for (let x = left; x <= right; x++) terrain[y * 228 + x] = WATER;
  return terrain;
}
const isDeep = (terrain, x, y) => (terrain[y * 228 + x] & DEEP) !== 0;

test("the inner tiles of a large lake become deep, its shore stays shallow", () => {
  const terrain = lake(1, 1, 7, 7);
  updateDeepWater(terrain, bounds, 0, 0, 9, 9);
  assert.equal(isDeep(terrain, 4, 4), true);
  assert.equal(isDeep(terrain, 2, 2), true);
  assert.equal(isDeep(terrain, 1, 4), false);
});

test("a single deep tile without deep neighbours is removed", () => {
  const terrain = lake(1, 1, 3, 3);
  updateDeepWater(terrain, bounds, 0, 0, 9, 9);
  assert.equal(isDeep(terrain, 2, 2), false);
});

test("floodplain next to the water keeps it shallow", () => {
  const terrain = lake(1, 1, 7, 7);
  terrain[4 * 228 + 5] |= FLOODPLAIN;
  updateDeepWater(terrain, bounds, 0, 0, 9, 9);
  assert.equal(isDeep(terrain, 4, 4), false);
  assert.equal(isDeep(terrain, 2, 2), true);
});
