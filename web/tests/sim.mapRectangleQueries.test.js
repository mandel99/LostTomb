// Tests of the map queries that work inside the scenario rectangle and diamond of a map smaller than the grid: the area
// tests of a building site, the construction margin, the nearest free tile and the vegetation images of the map passes.
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { attachSurfaceBounds, ensureSurfaceBounds, keepsEdgeMargin } from "../js/sim/surfaceBounds.js";
import { areaAll, areaExists } from "../js/sim/constructionRequirements.js";
import { findFreeTile } from "../js/sim/freeTileSearch.js";
import {
  FLOODPLAIN_BLOOD_GROUP, MARSH_VEGETATION_BLOOD_GROUP, MARSH_VEGETATION_GROUP, placeSurfaceSquare, refreshTreeImages,
  setVegetationImage,
} from "../js/sim/surfaceImages.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TERRAIN_TREE = 1;
const TERRAIN_WATER = 4;
const TERRAIN_BUILDING = 8;
const TERRAIN_MARSHLAND = 262144;
/** Side of the test map and the first grid tile of its rectangle. */
const SIDE = 60;
const FIRST = (MAP_SIDE - SIDE) / 2;
const LIBRARY_FIRST = 5000;

/** @returns {object} a context whose image group g is runtime id LIBRARY_FIRST + g - 1 */
function syntheticContext() {
  const imageTags = Array.from({ length: 1000 }, (_, index) => ({ library: "lib", imageIndex: index }));
  return { imageTags, runtimeImages: [{ name: "lib", first: LIBRARY_FIRST, count: 1000, last: LIBRARY_FIRST + 999, skip: 0 }] };
}

/** @returns {{grids: object, state: object}} empty grids of a small map with attached bounds */
function smallMap() {
  const grids = {
    images: new Uint32Array(CELLS), terrain: new Uint32Array(CELLS), footprints: new Uint8Array(CELLS), edges: new Uint8Array(CELLS),
    random: new Uint8Array(CELLS), variation: new Uint8Array(CELLS).fill(255), canalWater: new Uint8Array(CELLS),
    buildingIds: new Uint16Array(CELLS),
  };
  const state = { mapWidth: SIDE, mapHeight: SIDE, gridStart: gridIndex(FIRST, FIRST), walkers: [null], grids };
  attachSurfaceBounds(grids, state);
  return { grids, state };
}

test("area tests stop at the map rectangle, not at the grid", () => {
  const { grids } = smallMap();
  const middle = FIRST + SIDE / 2;
  grids.terrain[gridIndex(FIRST - 1, middle)] = TERRAIN_WATER;
  assert.equal(areaExists(grids, FIRST, middle, 1, 2, TERRAIN_WATER), false);
  grids.terrain[gridIndex(FIRST, middle)] = TERRAIN_WATER;
  assert.equal(areaExists(grids, FIRST, middle, 1, 2, TERRAIN_WATER), true);
  assert.equal(areaAll(grids, FIRST - 1, middle, 2, 0, TERRAIN_WATER), false);
  grids.terrain[gridIndex(FIRST, middle + 1)] = TERRAIN_WATER;
  assert.equal(areaAll(grids, FIRST - 1, middle, 2, 0, TERRAIN_WATER), true);
});

test("the construction margin follows the diamond edge", () => {
  const { grids } = smallMap();
  const middle = FIRST + SIDE / 2;
  assert.equal(keepsEdgeMargin(grids, middle, middle, 3), true);
  assert.equal(keepsEdgeMargin(grids, FIRST + 2, FIRST + 2, 3), false);
  assert.equal(keepsEdgeMargin({}, 3, 3, 3), true);
  assert.equal(keepsEdgeMargin({}, 2, 3, 3), false);
});

test("the nearest free tile of a small map comes back in map coordinates", () => {
  const { state } = smallMap();
  state.walkers.push({ x: 10, y: 10, state: 1 }, { x: 9, y: 9, state: 0 });
  assert.deepEqual(findFreeTile(state, 10, 10, () => true), { x: 9, y: 9 });
  assert.deepEqual(findFreeTile(state, 0, 0, (x, y) => x === SIDE - 1 && y === SIDE - 1), { x: SIDE - 1, y: SIDE - 1 });
});

test("marsh vegetation behind the sweep front takes the blood groups", () => {
  const { grids } = smallMap();
  const context = syntheticContext();
  const middle = FIRST + SIDE / 2;
  for (let y = -1; y <= 1; y++) for (let x = -1; x <= 1; x++) grids.terrain[gridIndex(middle + x, middle + y)] = TERRAIN_MARSHLAND;
  const index = gridIndex(middle, middle);
  setVegetationImage(grids, context, index);
  const plain = grids.images[index];
  setVegetationImage(grids, context, index, { countdown: 1, start: 1000 });
  assert.equal(grids.images[index] - plain, MARSH_VEGETATION_BLOOD_GROUP - MARSH_VEGETATION_GROUP);
  grids.variation[index] = 0;
  setVegetationImage(grids, context, index, { countdown: 1, start: 1000 });
  assert.equal(grids.images[index] - plain, FLOODPLAIN_BLOOD_GROUP - MARSH_VEGETATION_GROUP);
});

test("a redrawn tree tile loses its canal water", () => {
  const { grids } = smallMap();
  const index = gridIndex(FIRST + SIDE / 2, FIRST + SIDE / 2);
  grids.terrain[index] = TERRAIN_TREE;
  grids.canalWater[index] = 7;
  refreshTreeImages(grids, syntheticContext());
  assert.equal(grids.canalWater[index], 0);
});

test("the bounds of a map are attached once and again only when the map rectangle changes", () => {
  const grids = {};
  const state = { mapWidth: 60, mapHeight: 40, gridStart: 20 * 228 + 30 };
  const bounds = ensureSurfaceBounds(grids, state);
  assert.deepEqual([bounds.left, bounds.top, bounds.right, bounds.bottom, bounds.whole], [30, 20, 89, 59, false]);
  assert.equal(ensureSurfaceBounds(grids, state), bounds, "the same rectangle keeps its bounds");
  assert.equal(grids.surfaceBounds, bounds);
  const wider = ensureSurfaceBounds(grids, { ...state, mapWidth: 80 });
  assert.notEqual(wider, bounds);
  assert.equal(wider.right, 109);
  assert.notEqual(ensureSurfaceBounds(grids, { ...state, mapWidth: 80, gridStart: 20 * 228 + 31 }), wider, "another first tile");
  // A state without a map size takes the whole grid, as attachSurfaceBounds does.
  assert.equal(ensureSurfaceBounds(grids, {}).whole, true);
});

test("a block that leaves the map rectangle is not placed at all", () => {
  const { grids } = smallMap();
  const last = FIRST + SIDE - 1;
  const image = LIBRARY_FIRST + 40;
  // Native MapPlaceSurfaceSquare: one tile past the right or bottom edge, or before the first tile, writes nothing.
  for (const [x, y] of [[last - 1, FIRST + 5], [FIRST + 5, last - 1], [FIRST - 1, FIRST + 5], [FIRST + 5, FIRST - 1]]) {
    placeSurfaceSquare(grids, x, y, 3, 3, image, TERRAIN_BUILDING, 0, 7);
  }
  assert.equal(grids.buildingIds.some((id) => id !== 0), false);
  assert.equal(grids.images.some((id) => id !== 0), false);
  assert.equal(grids.terrain.some((flags) => flags !== 0), false);
  // The block that ends on the last column and row is inside.
  placeSurfaceSquare(grids, last - 2, last - 2, 3, 3, image, TERRAIN_BUILDING, 0, 7);
  assert.equal(grids.buildingIds[gridIndex(last, last)], 7);
  assert.equal(grids.images[gridIndex(last - 2, last - 2)], image);
  assert.equal(grids.buildingIds.reduce((count, id) => count + (id === 7 ? 1 : 0), 0), 9);
});
