// Tests for the view-dependent building images (js/sim/rotatedBuildings.js), translated from RotatedBuildings.c.
import { test } from "node:test";
import assert from "node:assert/strict";
import { addWaterBuildingTiles, sphinxImage, statueImage } from "../js/sim/rotatedBuildings.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Context whose native group g starts at runtime image g * 100. */
const context = {
  imageTags: Array.from({ length: 800 }, (_, index) => ({ library: "lib", imageIndex: index * 100 })),
  runtimeImages: [{ name: "lib", first: 0, count: 80000, last: 79999, skip: 0 }],
};
const base = (group) => (group - 1) * 100;

test("a statue turns its facing by the view and keeps its variant block", () => {
  const statue = { buildingType: BuildingType.SmallStatue, size: 1, orientation: (1 << 4) | 2 };
  assert.equal(statueImage(context, statue, 0), base(330) + 4 + 1);
  assert.equal(statueImage(context, statue, 6), base(330) + 4 + 2);
  const variant = { buildingType: BuildingType.LargeStatue, size: 3, orientation: (2 << 4) | 1 };
  assert.equal(statueImage(context, variant, 0), base(745) + 0);
});

test("the sphinx parts swap their end groups with the view", () => {
  assert.equal(sphinxImage(context, 0, 0), base(564) + 1);
  assert.equal(sphinxImage(context, 0, 2), base(566));
  assert.equal(sphinxImage(context, 4, 4), base(565) + 1);
});

test("a waterfront footprint flags the view corner and keeps the water bit", () => {
  const cells = 228 * 228;
  const grids = { terrain: new Uint32Array(cells), buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells), images: new Uint32Array(cells), edges: new Uint8Array(cells) };
  grids.terrain[10 * 228 + 10] = 4;
  addWaterBuildingTiles({ gridStart: 0, mapWidth: 228, mapHeight: 228 }, grids, 2, 7, 10, 10, 555, 0);
  assert.equal(grids.terrain[10 * 228 + 10], 4 | 8);
  assert.equal(grids.buildingIds[11 * 228 + 11], 7);
  assert.equal(grids.edges[11 * 228 + 10] & 64, 64);
  assert.equal(grids.edges[10 * 228 + 10] & 64, 0);
  assert.equal(grids.images[11 * 228 + 11], 555);
});
