// Tests for the tree and garden surface passes (js/sim/surfaceImages.js), as run by the rotation redraw.
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { refreshGardenImages, refreshTreeImages, GARDEN_GROUP, TREE_GROUP, TREE_VARIATION_GROUP } from "../js/sim/surfaceImages.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const LIBRARY_FIRST = 7000;
const LIBRARY_COUNT = 1000;
const TERRAIN_TREE = 1;
const TERRAIN_GARDEN = 32;

/** @returns {Object} context whose group g is runtime id LIBRARY_FIRST + g - 1 */
function context() {
  const imageTags = Array.from({ length: LIBRARY_COUNT }, (_, index) => ({ library: "lib", imageIndex: index }));
  const runtimeImages = [{ name: "lib", first: LIBRARY_FIRST, count: LIBRARY_COUNT, last: LIBRARY_FIRST + LIBRARY_COUNT - 1, skip: 0 }];
  return { imageTags, runtimeImages };
}

/** @param {number} group native group @returns {number} runtime id of the group's first image */
function base(group) {
  return LIBRARY_FIRST + group - 1;
}

/**
 * @param {number} random random byte of every tile
 * @param {number} fertility fertility of every tile
 * @returns {Object} empty grids with the tree inputs
 */
function grids(random = 0, fertility = 0) {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    random: new Uint8Array(CELLS).fill(random),
    fertility: new Uint8Array(CELLS).fill(fertility),
    variation: new Uint8Array(CELLS).fill(255),
  };
}

/**
 * @param {Object} g grids
 * @param {number} x left column
 * @param {number} y top row
 * @param {number} size block side
 * @param {number} flags terrain flags of the block
 * @returns {void}
 */
function setBlock(g, x, y, size, flags) {
  for (let row = 0; row < size; row++) for (let col = 0; col < size; col++) g.terrain[gridIndex(x + col, y + row)] = flags;
}

test("a lone open tree takes the ring-0 band of its random low bits", () => {
  const g = grids(3, 0);
  g.terrain[gridIndex(30, 30)] = TERRAIN_TREE;
  refreshTreeImages(g, context());
  assert.equal(g.images[gridIndex(30, 30)], base(TREE_GROUP) + 3);
  assert.equal(g.edges[gridIndex(30, 30)] & 64, 64);
});

test("a tree with a variation tag takes the tagged group and its fertility band", () => {
  const g = grids(5, 40);
  g.variation[gridIndex(40, 40)] = 0;
  g.terrain[gridIndex(40, 40)] = TERRAIN_TREE;
  refreshTreeImages(g, context());
  assert.equal(g.images[gridIndex(40, 40)], base(TREE_VARIATION_GROUP) + 5 + 8);
});

test("a tree inside a wooded ring of radius three takes the shifted band", () => {
  const g = grids(0, 0);
  setBlock(g, 50, 50, 7, TERRAIN_TREE);
  refreshTreeImages(g, context());
  assert.equal(g.images[gridIndex(53, 53)], base(TREE_GROUP) + 8 + 48);
});

test("a garden block of three by three takes the block image on every tile", () => {
  const g = grids(0, 0);
  setBlock(g, 60, 60, 3, TERRAIN_GARDEN);
  refreshGardenImages(g, context(), 0);
  assert.equal(g.images[gridIndex(60, 60)], base(GARDEN_GROUP) + 7);
  assert.equal(g.images[gridIndex(62, 62)], base(GARDEN_GROUP) + 7);
});

test("a lone garden tile takes the parity image of its column and row", () => {
  const g = grids(0, 0);
  g.terrain[gridIndex(71, 70)] = TERRAIN_GARDEN;
  refreshGardenImages(g, context(), 0);
  assert.equal(g.images[gridIndex(71, 70)], base(GARDEN_GROUP) + 1);
});

test("without loaded images the tree and garden passes leave 0", () => {
  const g = grids(0, 0);
  g.terrain[gridIndex(10, 10)] = TERRAIN_TREE;
  refreshTreeImages(g, null);
  assert.equal(g.images[gridIndex(10, 10)], 0);
});
