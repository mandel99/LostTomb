// Tests for the meadow surface pass (refreshMeadowImages in js/sim/surfaceImages.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { refreshMeadowImages, MEADOW_BARE_GROUP, MEADOW_CORNER_GROUP, MEADOW_EDGE_GROUP, MEADOW_GROUP } from "../js/sim/surfaceImages.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;
const TERRAIN_MEADOW = 2048;
const TERRAIN_BUILDING = 8;
const TERRAIN_GARDEN = 32;
const TERRAIN_ROAD = 64;
const TERRAIN_MONUMENT_SITE = 268435456;
const DRAW_FLAG = 64;

/** @returns {Object} context whose group g (1-based tag) is runtime id LIBRARY_FIRST + g - 1 */
function syntheticContext() {
  const imageTags = Array.from({ length: LIBRARY_COUNT }, (_, index) => ({ library: "lib", imageIndex: index }));
  const runtimeImages = [{ name: "lib", first: LIBRARY_FIRST, count: LIBRARY_COUNT, last: LIBRARY_FIRST + LIBRARY_COUNT - 1, skip: 0 }];
  return { imageTags, runtimeImages };
}

/** @param {number} group native group number @returns {number} runtime id of the group's first image */
function base(group) {
  return LIBRARY_FIRST + group - 1;
}

/**
 * @param {number} random random byte of every tile
 * @returns {Object} a map grid object with meadow and fertility grids
 */
function grids(random = 5) {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS).fill(255),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    random: new Uint8Array(CELLS).fill(random),
    meadow: new Uint8Array(CELLS),
    fertility: new Uint8Array(CELLS),
  };
}

test("a meadow tile of value one and fertility zero takes the bare meadow group by the random low bits", () => {
  const g = grids(5);
  const index = gridIndex(20, 20);
  g.terrain[index] = TERRAIN_MEADOW;
  g.meadow[index] = 1;
  refreshMeadowImages(g, syntheticContext());
  assert.equal(g.images[index], base(MEADOW_BARE_GROUP) + 5);
});

test("the first step counts in thirty-thirds of the meadow value and the second in eighths of the fertility", () => {
  const g = grids(5);
  const index = gridIndex(20, 20);
  g.terrain[index] = TERRAIN_MEADOW;
  g.meadow[index] = 34;
  g.fertility[index] = 50;
  refreshMeadowImages(g, syntheticContext());
  assert.equal(g.images[index], base(MEADOW_GROUP) + 12 + 6);
});

test("a meadow value of three steps selects the edge group with the random variant when fertility is zero", () => {
  const g = grids(6);
  const index = gridIndex(20, 20);
  g.terrain[index] = TERRAIN_MEADOW;
  g.meadow[index] = 67;
  g.fertility[index] = 1;
  refreshMeadowImages(g, syntheticContext());
  assert.equal(g.images[index], base(MEADOW_EDGE_GROUP) + 6);
});

test("the corner group takes the random variant when the second step is eleven", () => {
  const g = grids(2);
  const index = gridIndex(20, 20);
  g.terrain[index] = TERRAIN_MEADOW;
  g.meadow[index] = 67;
  g.fertility[index] = 90;
  refreshMeadowImages(g, syntheticContext());
  assert.equal(g.images[index], base(MEADOW_CORNER_GROUP) + 2);
});

test("fertility above one hundred is clamped before the second step", () => {
  const g = grids(0);
  const index = gridIndex(20, 20);
  g.terrain[index] = TERRAIN_MEADOW;
  g.meadow[index] = 34;
  g.fertility[index] = 255;
  refreshMeadowImages(g, syntheticContext());
  assert.equal(g.images[index], base(MEADOW_GROUP) + 12 + 12);
});

test("roads, gardens and plain buildings keep their images, while a monument site building is redrawn", () => {
  const g = grids(0);
  const road = gridIndex(30, 30);
  const garden = gridIndex(31, 30);
  const building = gridIndex(32, 30);
  const monument = gridIndex(33, 30);
  for (const index of [road, garden, building, monument]) {
    g.terrain[index] = TERRAIN_MEADOW;
    g.meadow[index] = 1;
    g.images[index] = 77;
  }
  g.terrain[road] |= TERRAIN_ROAD;
  g.terrain[garden] |= TERRAIN_GARDEN;
  g.terrain[building] |= TERRAIN_BUILDING;
  g.terrain[monument] |= TERRAIN_BUILDING | TERRAIN_MONUMENT_SITE;
  refreshMeadowImages(g, syntheticContext());
  assert.equal(g.images[road], 77);
  assert.equal(g.images[garden], 77);
  assert.equal(g.images[building], 77);
  assert.equal(g.images[monument], base(MEADOW_BARE_GROUP));
});

test("a redrawn meadow tile keeps its high property nibble and gets the draw flag", () => {
  const g = grids(0);
  const index = gridIndex(40, 40);
  g.terrain[index] = TERRAIN_MEADOW;
  g.meadow[index] = 1;
  g.footprints[index] = 255;
  refreshMeadowImages(g, syntheticContext());
  assert.equal(g.footprints[index], 240);
  assert.equal((g.edges[index] & DRAW_FLAG) !== 0, true);
});

test("non-meadow tiles are left alone", () => {
  const g = grids(0);
  const index = gridIndex(50, 50);
  g.images[index] = 9;
  refreshMeadowImages(g, syntheticContext());
  assert.equal(g.images[index], 9);
});
