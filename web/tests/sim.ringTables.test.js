// Tests for the ring tables (js/sim/ringTables.js): the sizes, the zero termination and the agreement of each tile
// offset with its [dx, dy] step on the 228-wide grid.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  ROAD_RING_OFFSETS, ROAD_RING_XY, RING_SLOTS, RING_SIZES, roadRingOffset, roadRingStep,
} from "../js/sim/ringTables.js";

const GRID_STRIDE = 228;

test("ring tables hold 24 slots for each of the 7 sizes", () => {
  assert.equal(RING_SLOTS, 24);
  assert.equal(RING_SIZES, 7);
  assert.equal(ROAD_RING_OFFSETS.length, RING_SLOTS * RING_SIZES);
  assert.equal(ROAD_RING_XY.length, RING_SLOTS * RING_SIZES * 2);
});

test("every ring offset equals its step on the 228-wide grid, and empty slots are zero", () => {
  for (let size = 0; size < RING_SIZES; size += 1) {
    for (let slot = 0; slot < RING_SLOTS; slot += 1) {
      const [dx, dy] = roadRingStep(size, slot);
      const offset = roadRingOffset(size, slot);
      if (offset === 0) assert.deepEqual([dx, dy], [0, 0]);
      else assert.equal(offset, dy * GRID_STRIDE + dx, `size ${size} slot ${slot}`);
    }
  }
});

test("the size 0 ring is empty and the size 1 ring is the four side neighbours", () => {
  assert.equal(roadRingOffset(0, 0), 0);
  assert.deepEqual(roadRingStep(1, 0), [0, -1]);
  assert.deepEqual(roadRingStep(1, 1), [1, 0]);
  assert.deepEqual(roadRingStep(1, 2), [0, 1]);
  assert.deepEqual(roadRingStep(1, 3), [-1, 0]);
  assert.equal(roadRingOffset(1, 4), 0);
});

test("the size 2 ring starts at the tile above the footprint and wraps the 2x2 block", () => {
  assert.equal(roadRingOffset(2, 0), -228);
  assert.equal(roadRingOffset(2, 1), -227);
  assert.deepEqual(roadRingStep(2, 2), [2, 0]);
  assert.deepEqual(roadRingStep(2, 4), [1, 2]);
  assert.deepEqual(roadRingStep(2, 7), [-1, 0]);
  assert.equal(roadRingOffset(2, 8), 0);
});
