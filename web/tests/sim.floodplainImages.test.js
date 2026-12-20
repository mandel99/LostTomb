// Tests for the floodplain surface pass (refreshFloodplainImages in js/sim/floodplainImages.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { refreshFloodplainImages, FLOODPLAIN_EDGE_GROUP } from "../js/sim/floodplainImages.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_BUILDING = 8;
const TERRAIN_ROAD = 64;
const TERRAIN_CANAL = 256;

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
 * @returns {Object} a map grid object with the fields the floodplain pass reads and writes
 */
function grids(random = 4) {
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

/**
 * @param {number} gridOffset grid index of the tile
 * @param {number} recedePasses receded passes of the list
 * @returns {Object} a flood list holding one floodplain tile
 */
function listWithTile(gridOffset, recedePasses) {
  return { recedePasses, tiles: [{ gridOffset, x: 0, y: 0, depth: 0, isFloodplain: true }] };
}

test("a floodplain tile outside any flood list takes the first image of the floodplain edge group", () => {
  const g = grids();
  const index = gridIndex(20, 20);
  g.terrain[index] = TERRAIN_FLOODPLAIN;
  refreshFloodplainImages(g, syntheticContext(), []);
  assert.equal(g.images[index], base(FLOODPLAIN_EDGE_GROUP));
});

test("a flood list tile adds the receded passes and a variant of the meadow value with the random parity", () => {
  const g = grids(3);
  const index = gridIndex(20, 20);
  g.terrain[index] = TERRAIN_FLOODPLAIN;
  g.meadow[index] = 100;
  // 100 * 0.01 * 8 = 8; the low bit becomes the random parity (3 & 1 = 1), so the variant is 9.
  refreshFloodplainImages(g, syntheticContext(), [listWithTile(index, 2)]);
  assert.equal(g.images[index], base(FLOODPLAIN_EDGE_GROUP) + 2 + 9 * 6);
});

test("the meadow value is truncated after the scaling, so a value of 12 gives a variant of 0 with parity 0", () => {
  const g = grids(4);
  const index = gridIndex(20, 20);
  g.terrain[index] = TERRAIN_FLOODPLAIN;
  g.meadow[index] = 12;
  refreshFloodplainImages(g, syntheticContext(), [listWithTile(index, 0)]);
  // 12 * 0.01 * 8 = 0.96, truncated to 0; parity of 4 is 0.
  assert.equal(g.images[index], base(FLOODPLAIN_EDGE_GROUP));
});

test("a floodplain tile with a road, a canal or a building gets no floodplain image", () => {
  const g = grids();
  for (const extra of [TERRAIN_ROAD, TERRAIN_CANAL, TERRAIN_BUILDING]) {
    const index = gridIndex(30, 30 + extra % 7);
    g.terrain[index] = TERRAIN_FLOODPLAIN | extra;
    g.images[index] = 77;
    refreshFloodplainImages(g, syntheticContext(), []);
    assert.equal(g.images[index], 77);
  }
});

test("a tile without the floodplain bit keeps its image and flags", () => {
  const g = grids();
  const index = gridIndex(40, 40);
  g.images[index] = 99;
  g.footprints[index] = 255;
  refreshFloodplainImages(g, syntheticContext(), []);
  assert.equal(g.images[index], 99);
  assert.equal(g.footprints[index], 255);
  assert.equal(g.edges[index], 0);
});

test("a redrawn floodplain tile is marked as drawn and keeps only the high footprint bits", () => {
  const g = grids();
  const index = gridIndex(50, 50);
  g.terrain[index] = TERRAIN_FLOODPLAIN;
  refreshFloodplainImages(g, syntheticContext(), []);
  assert.equal(g.edges[index], 64);
  assert.equal(g.footprints[index], 240);
});

test("without a loaded library the floodplain tile image is zero", () => {
  const g = grids();
  const index = gridIndex(60, 60);
  g.terrain[index] = TERRAIN_FLOODPLAIN;
  g.images[index] = 12;
  refreshFloodplainImages(g, null, []);
  assert.equal(g.images[index], 0);
});
