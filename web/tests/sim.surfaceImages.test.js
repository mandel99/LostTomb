// Tests for the empty-ground surface pass (js/sim/surfaceImages.js) and its use by rotation and cleared land.
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import {
  refreshDuneImages, refreshEmptyGround, refreshRockImages, emptyGroundImage,
  DUNE_GROUP, EMPTY_GROUND_GROUP, EMPTY_GROUND_GROUP_FLAGGED, MONUMENT_ROCK_GROUP, ORE_ROCK_GROUP, ROCK_GROUP,
} from "../js/sim/surfaceImages.js";
import { refreshRotatedImages } from "../js/sim/rotationImages.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;
const TERRAIN_TREE = 1;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_ROCK = 2;
const TERRAIN_ORE_ROCK = 1048576;
const TERRAIN_DUNE = 33554432;
const TERRAIN_MONUMENT_ROCK = 536870912;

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
 * @param {number} random the random byte of every tile
 * @returns {Object} an empty map grid object
 */
function emptyGrids(random = 5) {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    random: new Uint8Array(CELLS).fill(random),
    buildings: [],
    orientation: 0,
  };
}

test("the empty map takes single images of the empty-ground group, by the random low bits", () => {
  const grids = emptyGrids(5);
  refreshEmptyGround(grids, syntheticContext());
  assert.equal(grids.images[gridIndex(10, 10)], base(EMPTY_GROUND_GROUP) + 5);
  assert.equal(grids.images[gridIndex(200, 2)], base(EMPTY_GROUND_GROUP) + 5);
});

test("footprint bit 32 selects the flagged empty-ground group", () => {
  const grids = emptyGrids(5);
  grids.footprints[gridIndex(10, 10)] = 32;
  refreshEmptyGround(grids, syntheticContext());
  assert.equal(grids.images[gridIndex(10, 10)], base(EMPTY_GROUND_GROUP_FLAGGED) + 5);
  assert.equal(grids.edges[gridIndex(10, 10)] & 64, 64);
});

test("tiles with content and floodplain tiles keep their images", () => {
  const grids = emptyGrids(5);
  grids.terrain[gridIndex(20, 20)] = TERRAIN_TREE;
  grids.images[gridIndex(20, 20)] = 77;
  grids.terrain[gridIndex(21, 20)] = TERRAIN_FLOODPLAIN;
  grids.images[gridIndex(21, 20)] = 88;
  refreshEmptyGround(grids, syntheticContext());
  assert.equal(grids.images[gridIndex(20, 20)], 77);
  assert.equal(grids.images[gridIndex(21, 20)], 88);
});

test("a floodplain tile whose image is 0 takes an empty-ground image and keeps its floodplain bits", () => {
  // Native MapRefreshEmptyRegion places every tile without content whose image is 0; floodplain and groundwater are no
  // content. In the game this is a floodplain tile past the diamond edge that no floodplain pass reaches.
  const TERRAIN_GROUNDWATER = 128;
  const grids = emptyGrids(5);
  const tile = gridIndex(21, 20);
  grids.terrain[tile] = TERRAIN_FLOODPLAIN | TERRAIN_GROUNDWATER;
  grids.footprints[tile] = 15;
  refreshEmptyGround(grids, syntheticContext());
  assert.equal(grids.images[tile], base(EMPTY_GROUND_GROUP) + 5);
  assert.equal(grids.terrain[tile], TERRAIN_FLOODPLAIN | TERRAIN_GROUNDWATER);
  assert.equal(grids.footprints[tile], 0);
  assert.equal(grids.edges[tile] & 64, 64);
});

test("four floodplain tiles without an image take a 2x2 block of their own, apart from the dry ground", () => {
  const grids = emptyGrids(21);
  for (let y = 29; y <= 32; y++) {
    for (let x = 29; x <= 32; x++) {
      grids.terrain[gridIndex(x, y)] = TERRAIN_FLOODPLAIN;
      grids.images[gridIndex(x, y)] = x >= 30 && x <= 31 && y >= 30 && y <= 31 ? 0 : 88;
    }
  }
  refreshEmptyGround(grids, syntheticContext());
  // Random byte 21: the high bit leaves the tile to the block phase, the low two bits pick the second 2x2 image.
  const block = base(EMPTY_GROUND_GROUP) + 8 + 4;
  assert.deepEqual([[30, 30], [31, 30], [30, 31], [31, 31]].map(([x, y]) => grids.images[gridIndex(x, y)]),
    [block, block + 1, block + 2, block + 3]);
  assert.equal(grids.images[gridIndex(29, 29)], 88, "a floodplain tile with an image keeps it");
  assert.equal(grids.images[gridIndex(32, 30)], 88);
});

test("a flooded tile of a flood object loses its image, and keeps it in a pass that preserves the clear tiles", () => {
  const TERRAIN_WATER = 4;
  const tile = gridIndex(40, 40);
  const lists = [{ tiles: [{ gridOffset: tile, isFloodplain: false }] }];
  const flooded = () => {
    const grids = emptyGrids(5);
    grids.terrain[tile] = TERRAIN_WATER;
    grids.images[tile] = 99;
    grids.footprints[tile] = 255;
    return grids;
  };
  const grids = flooded();
  refreshEmptyGround(grids, syntheticContext(), 0, lists);
  assert.equal(grids.images[tile], 0, "the first loop clears it and the water keeps it out of the placement");
  assert.equal(grids.footprints[tile], 240);
  assert.equal(grids.terrain[tile], TERRAIN_WATER);
  const kept = flooded();
  refreshEmptyGround(kept, syntheticContext(), 0, lists, null, null, true);
  assert.equal(kept.images[tile], 99);
  const plainWater = flooded();
  refreshEmptyGround(plainWater, syntheticContext());
  assert.equal(plainWater.images[tile], 99, "a water tile outside the flood lists is content");
});

test("a fully empty area takes a 4x4 block whose frames run row by row", () => {
  const grids = emptyGrids(16);
  refreshEmptyGround(grids, syntheticContext());
  const first = base(EMPTY_GROUND_GROUP) + 42;
  assert.equal(grids.images[gridIndex(3, 3)], first);
  assert.equal(grids.images[gridIndex(4, 3)], first + 1);
  assert.equal(grids.images[gridIndex(3, 4)], first + 4);
  assert.equal(grids.images[gridIndex(6, 6)], first + 15);
});

test("refreshing a rotated view twice gives the same ground as once", () => {
  const grids = emptyGrids(16);
  const context = syntheticContext();
  const state = { buildings: [] };
  refreshRotatedImages(context, state, grids, 1);
  const once = grids.images.slice();
  refreshRotatedImages(context, state, grids, 2);
  assert.deepEqual(grids.images, once);
});

test("without loaded images the empty-ground image is 0", () => {
  const grids = emptyGrids(5);
  assert.equal(emptyGroundImage(grids, 1, 1, null), 0);
  refreshEmptyGround(grids, null);
  assert.equal(grids.images[gridIndex(1, 1)], 0);
});

/**
 * @param {Object} grids grid object of emptyGrids
 * @param {number} x column
 * @param {number} y row
 * @param {number} size block side in tiles
 * @param {number} flags terrain flags to set on the block
 * @returns {void}
 */
function setBlock(grids, x, y, size, flags) {
  for (let row = 0; row < size; row++) for (let col = 0; col < size; col++) grids.terrain[gridIndex(x + col, y + row)] = flags;
}

test("a lone rock tile takes a single rock image by the random low bits", () => {
  const grids = emptyGrids(6);
  grids.terrain[gridIndex(30, 30)] = TERRAIN_ROCK;
  refreshRockImages(grids, syntheticContext(), 0);
  assert.equal(grids.images[gridIndex(30, 30)], base(ROCK_GROUP) + 6);
});

test("a free 3x3 rock block takes one block image on every tile", () => {
  const grids = emptyGrids(1);
  setBlock(grids, 40, 40, 3, TERRAIN_ROCK);
  refreshRockImages(grids, syntheticContext(), 0);
  assert.equal(grids.images[gridIndex(40, 40)], base(ROCK_GROUP) + 13);
  assert.equal(grids.images[gridIndex(42, 42)], base(ROCK_GROUP) + 13);
  assert.equal(grids.footprints[gridIndex(41, 41)] & 7, 2);
});

test("the corner flag of a block follows the orientation", () => {
  const north = emptyGrids(0);
  setBlock(north, 50, 50, 2, TERRAIN_ROCK);
  refreshRockImages(north, syntheticContext(), 0);
  assert.equal(north.edges[gridIndex(50, 51)] & 64, 64);
  const east = emptyGrids(0);
  setBlock(east, 50, 50, 2, TERRAIN_ROCK);
  refreshRockImages(east, syntheticContext(), 4);
  assert.equal(east.edges[gridIndex(51, 50)] & 64, 64);
});

test("ore rock uses the ore group and a rock with an image keeps it", () => {
  const grids = emptyGrids(3);
  grids.terrain[gridIndex(60, 60)] = TERRAIN_ROCK | TERRAIN_ORE_ROCK;
  refreshRockImages(grids, syntheticContext(), 0);
  assert.equal(grids.images[gridIndex(60, 60)], base(ORE_ROCK_GROUP) + 3);
});

test("a monument rock with no rock neighbours takes the one-tile rule of the monument group", () => {
  const grids = emptyGrids(0);
  grids.terrain[gridIndex(70, 70)] = TERRAIN_ROCK | TERRAIN_MONUMENT_ROCK;
  for (let i = 0; i < 8; i++) grids.terrain[gridIndex(70, 70) + [-228, -227, 1, 229, 228, 227, -1, -229][i]] = 0;
  refreshRockImages(grids, syntheticContext(), 0);
  assert.equal(grids.images[gridIndex(70, 70)], base(ROCK_GROUP) + 0);
  const surrounded = emptyGrids(5);
  for (let y = 79; y <= 81; y++) for (let x = 79; x <= 81; x++) surrounded.terrain[gridIndex(x, y)] = TERRAIN_ROCK | TERRAIN_MONUMENT_ROCK;
  refreshRockImages(surrounded, syntheticContext(), 0);
  assert.equal(surrounded.images[gridIndex(80, 80)], base(MONUMENT_ROCK_GROUP) + 48 + 5);
});

test("dunes take a 2x2 block image where free and clear the stale image of a dune tile", () => {
  const grids = emptyGrids(2);
  setBlock(grids, 90, 90, 2, TERRAIN_DUNE);
  grids.images[gridIndex(90, 90)] = 12345;
  refreshDuneImages(grids, syntheticContext(), 0);
  assert.equal(grids.images[gridIndex(90, 90)], base(DUNE_GROUP) + 2 + 8);
  assert.equal(grids.images[gridIndex(91, 91)], base(DUNE_GROUP) + 2 + 8);
});

test("a rotation redraws rock and dune tiles with the new orientation instead of keeping stale images", () => {
  const grids = emptyGrids(1);
  grids.terrain[gridIndex(100, 100)] = TERRAIN_DUNE;
  grids.images[gridIndex(100, 100)] = 999999;
  grids.terrain[gridIndex(101, 100)] = TERRAIN_ROCK;
  grids.images[gridIndex(101, 100)] = 888888;
  refreshRotatedImages(syntheticContext(), { buildings: [] }, grids, 2);
  assert.equal(grids.images[gridIndex(100, 100)], base(DUNE_GROUP) + 1);
  assert.equal(grids.images[gridIndex(101, 100)], base(ROCK_GROUP) + 1);
});

test("a monument site without a stage is redrawn as ground and keeps its building, a staged one keeps its picture", () => {
  const SITE = 268435456 | 8;
  const SUN_TEMPLE = 213;
  const grids = emptyGrids(5);
  const idle = gridIndex(20, 20);
  const staged = gridIndex(30, 30);
  grids.terrain[idle] = SITE;
  grids.terrain[staged] = SITE;
  grids.buildingIds[idle] = 1;
  grids.buildingIds[staged] = 2;
  grids.images[idle] = 77;
  grids.images[staged] = 88;
  const state = { grids, buildings: [null, { buildingType: SUN_TEMPLE, subtype: 0, monumentStage: 0 },
    { buildingType: SUN_TEMPLE, subtype: 0, monumentStage: 2 }] };
  refreshEmptyGround(grids, syntheticContext(), 0, undefined, state);
  assert.equal(grids.images[idle], base(EMPTY_GROUND_GROUP) + 5);
  assert.equal(grids.terrain[idle] & SITE, SITE);
  assert.equal(grids.buildingIds[idle], 1);
  assert.equal(grids.images[staged], 88);
});

test("without the city state a monument site keeps its picture", () => {
  const grids = emptyGrids(5);
  const tile = gridIndex(20, 20);
  grids.terrain[tile] = 268435456 | 8;
  grids.images[tile] = 77;
  refreshEmptyGround(grids, syntheticContext());
  assert.equal(grids.images[tile], 77);
});
