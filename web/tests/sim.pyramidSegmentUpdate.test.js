import test from "node:test";
import assert from "node:assert/strict";
import { segmentUpdate, SegmentUpdateMode } from "../js/sim/pyramidPlacement.js";

const SIDE = 228;
const WATER = 4;
const SITE = 268435456;
const FLOOR = 777;

/** Grids with a water pair that ends a segment three blocks east of the start tile. */
function segmentGrids() {
  const grids = { terrain: new Uint32Array(SIDE * SIDE), images: new Uint32Array(SIDE * SIDE), buildingIds: new Uint16Array(SIDE * SIDE) };
  const end = 100 * SIDE + 106;
  grids.terrain[end + 1] = WATER;
  grids.terrain[end + SIDE + 1] = WATER;
  return { grids, end };
}

test("placement mode floors the first block, flags the walked blocks and floors the terminal", () => {
  const { grids, end } = segmentGrids();
  const terminal = segmentUpdate(grids, 100, 100, SegmentUpdateMode.place, FLOOR);
  assert.equal(terminal, end);
  const start = 100 * SIDE + 100;
  for (const tile of [start, start + 1, start + SIDE, start + SIDE + 1]) assert.equal(grids.images[tile], FLOOR);
  assert.equal(grids.images[start + 2], 0);
  assert.ok(grids.terrain[start + 2] & SITE);
  assert.ok(grids.terrain[start + 4] & SITE);
  assert.equal(grids.images[end], FLOOR);
  assert.equal(grids.images[end + SIDE], FLOOR);
  assert.equal(grids.images[end + 1], 0);
});

test("refresh mode leaves a block with a building alone", () => {
  const { grids, end } = segmentGrids();
  grids.buildingIds[100 * SIDE + 102] = 5;
  assert.equal(segmentUpdate(grids, 100, 100, SegmentUpdateMode.refresh, FLOOR), end);
  assert.equal(grids.terrain[100 * SIDE + 102] & SITE, 0);
  assert.ok(grids.terrain[100 * SIDE + 104] & SITE);
});
