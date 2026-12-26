// Tests for the match state the program keeps for the surface pictures (js/sim/imageContextMatch.js and
// js/sim/surfaceMatchTables.js): one selection that every pass publishes to and reads from, and one set of records per
// match table. A tile that matches no record of its table takes what the match before it left, of whichever pass.
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { roadImage } from "../js/sim/buildingImages.js";
import { CanalRefresh, matchChannel, refreshCanalImage } from "../js/sim/canalRouting.js";
import { FLOODPLAIN_EDGE_GROUP, refreshFloodplainImages } from "../js/sim/floodplainImages.js";
import { createSelection, mapImageSelection, matchRecords } from "../js/sim/imageContextMatch.js";
import { refreshSurroundingEmpty, refreshWaterShoreImages } from "../js/sim/surfaceImages.js";
import { BANK_MATCH, FAULT_MATCH, FLOODPLAIN_EDGE_MATCH, resetMatchTables } from "../js/sim/surfaceMatchTables.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TERRAIN_WATER = 4;
const TERRAIN_ROAD = 64;
const TERRAIN_GROUNDWATER = 128;
const TERRAIN_CANAL = 256;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_DEEP_WATER = 67108864;
const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;
/** Offset of the floodplain edge group where the groundwater pictures beside floodplain start. */
const GROUNDWATER_EDGE_FIRST = 48;
/** Orientation offset of the dirt road record that accepts every tile, the record an isolated road matches. */
const LONE_ROAD_OFFSET = 12;
/** First image of the canal group on the synthetic grids. */
const CANAL_BASE = 3000;
/** Sprites the variant of the flood object tile adds (one variant step of the floodplain edge group). */
const VARIANT_SPRITES = 6;
/** What a bridge on ground that is not buildable adds to the orientation offset of its canal. */
const BRIDGE_DIRT_SHIFT = 15;

/** @returns {object} a synthetic context whose group g is runtime id LIBRARY_FIRST + g - 1 */
function syntheticContext() {
  const imageTags = Array.from({ length: LIBRARY_COUNT }, (_, index) => ({ library: "lib", imageIndex: index }));
  const runtimeImages = [{ name: "lib", first: LIBRARY_FIRST, count: LIBRARY_COUNT, last: LIBRARY_FIRST + LIBRARY_COUNT - 1, skip: 0 }];
  return { imageTags, runtimeImages };
}

/** @returns {object} empty city grids of the surface passes */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS),
    terrain: new Uint32Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    buildingIds: new Uint16Array(CELLS),
    random: new Uint8Array(CELLS).fill(5),
    meadow: new Uint8Array(CELLS),
    fertility: new Uint8Array(CELLS),
    canalWater: new Uint8Array(CELLS),
    imageBases: { canal: CANAL_BASE },
    orientation: 0,
  };
}

/**
 * Puts a groundwater tile on the grids whose only floodplain neighbours are the two western diagonal tiles, with water
 * on its west side: the neighbour pattern that no record of the floodplain edge table accepts.
 * @param {object} grids the city grids
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {number} grid index of the tile
 */
function placeUnmatchedGroundwater(grids, x, y) {
  grids.terrain[gridIndex(x, y)] = TERRAIN_GROUNDWATER;
  grids.terrain[gridIndex(x - 1, y)] = TERRAIN_WATER;
  grids.terrain[gridIndex(x - 1, y - 1)] = TERRAIN_FLOODPLAIN;
  grids.terrain[gridIndex(x - 1, y + 1)] = TERRAIN_FLOODPLAIN;
  return gridIndex(x, y);
}

test("the floodplain edge table has no record for a tile with floodplain on two diagonal sides only", () => {
  const selection = createSelection();
  selection.orientationOffset = 9;
  const adjacent = [0, 0, 0, 0, 0, 1, 0, 1];
  assert.equal(matchRecords(adjacent, 0, FLOODPLAIN_EDGE_MATCH, -1, false, selection), 0);
  assert.equal(selection.orientationOffset, 9, "a failed match leaves the selection as it was");
});

test("a groundwater tile without a record takes the offset the road match before it left", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const tile = placeUnmatchedGroundwater(grids, 50, 50);
  grids.terrain[gridIndex(80, 80)] = TERRAIN_ROAD;
  assert.notEqual(roadImage(context, grids, 80, 80), 0);
  assert.equal(mapImageSelection.orientationOffset, LONE_ROAD_OFFSET);
  refreshSurroundingEmpty(grids, 50, 50, 1, context, 0, undefined);
  const edgeBase = LIBRARY_FIRST + FLOODPLAIN_EDGE_GROUP - 1;
  assert.equal(grids.images[tile], edgeBase + GROUNDWATER_EDGE_FIRST + LONE_ROAD_OFFSET);
});

test("the pass around a second block reads what the pass around the first block left", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const tile = placeUnmatchedGroundwater(grids, 50, 50);
  // A groundwater tile with floodplain on its four sides matches the first record of the table, whose offset is 14.
  for (const [dx, dy] of [[0, -1], [1, 0], [0, 1], [-1, 0]]) grids.terrain[gridIndex(60 + dx, 60 + dy)] = TERRAIN_FLOODPLAIN;
  grids.terrain[gridIndex(60, 60)] = TERRAIN_GROUNDWATER;
  mapImageSelection.orientationOffset = 0;
  // The first pass reaches the tile without a record first and the surrounded tile after it.
  refreshSurroundingEmpty(grids, 55, 55, 1, context, 0, undefined);
  const edgeBase = LIBRARY_FIRST + FLOODPLAIN_EDGE_GROUP - 1;
  assert.equal(grids.images[tile], edgeBase + GROUNDWATER_EDGE_FIRST);
  assert.equal(mapImageSelection.orientationOffset, 14);
  // The second pass starts with the offset the first one ended with.
  refreshSurroundingEmpty(grids, 50, 50, 1, context, 0, undefined);
  assert.equal(grids.images[tile], edgeBase + GROUNDWATER_EDGE_FIRST + 14);
});

test("the floodplain pass clears the offset of the selection and gives a floodplain tile frame 0", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const index = gridIndex(40, 40);
  grids.terrain[index] = TERRAIN_FLOODPLAIN;
  Object.assign(mapImageSelection, { frame: 3, recordValue: 7, orientationOffset: 21 });
  refreshFloodplainImages(grids, context, undefined, null, { left: 40, top: 40, right: 40, bottom: 40 });
  assert.deepEqual({ ...mapImageSelection }, { frame: 0, recordValue: 0, orientationOffset: 0 });
  assert.equal(grids.images[index], LIBRARY_FIRST + FLOODPLAIN_EDGE_GROUP - 1);
});

test("the tile of a flood object without a bank record takes the frame of the selection", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const index = gridIndex(40, 40);
  // Floodplain on the tile and on its east and south sides only: no bank record accepts these neighbours.
  for (const [dx, dy] of [[0, 0], [1, 0], [0, 1]]) grids.terrain[gridIndex(40 + dx, 40 + dy)] = TERRAIN_FLOODPLAIN;
  assert.equal(matchRecords([1, 1, 0, 1, 0, 1, 1, 1], 0, BANK_MATCH, 0, true, createSelection()), 0);
  const lists = [{ recedePasses: 0, tiles: [{ gridOffset: index, isFloodplain: false }] }];
  const rect = { left: 40, top: 40, right: 40, bottom: 40 };
  const edgeBase = LIBRARY_FIRST + FLOODPLAIN_EDGE_GROUP - 1;
  for (const frame of [2, 5]) {
    Object.assign(mapImageSelection, { frame, recordValue: 0, orientationOffset: 0 });
    refreshFloodplainImages(grids, context, lists, null, rect);
    // The tile is the first floodplain tile of its block. Its variant adds six sprites: an odd random byte, no meadow.
    assert.equal(grids.images[index], edgeBase + frame + VARIANT_SPRITES);
    // The two floodplain tiles after it in the block match a record, which leaves frame 0.
    assert.equal(mapImageSelection.frame, 0);
  }
});

test("a canal under a road keeps its bridge offset in the selection, and the canal water byte takes the record value", () => {
  const grids = emptyGrids();
  const index = gridIndex(30, 30);
  grids.terrain[index] = TERRAIN_CANAL | TERRAIN_ROAD;
  grids.terrain[index - MAP_SIDE] = TERRAIN_CANAL;
  grids.terrain[index + MAP_SIDE] = TERRAIN_CANAL;
  grids.terrain[index - 1] = TERRAIN_ROAD;
  grids.terrain[index + 1] = TERRAIN_ROAD;
  const plain = { ...matchChannel(grids, null, index) };
  assert.equal(plain.frame, 0);
  assert.notEqual(plain.recordValue, 0);
  assert.equal(refreshCanalImage(grids, null, null, index, CanalRefresh.set), true);
  // The ground of the synthetic grids is not buildable, so the bridge adds 15 to the offset the selection keeps.
  assert.equal(mapImageSelection.orientationOffset - plain.orientationOffset, BRIDGE_DIRT_SHIFT);
  assert.equal(grids.canalWater[index], plain.recordValue);
  assert.equal(grids.images[index], CANAL_BASE + mapImageSelection.orientationOffset);
});

test("a deep water tile clears the frames of the floodplain edge table before it matches", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const index = gridIndex(70, 70);
  grids.terrain[index] = TERRAIN_WATER | TERRAIN_DEEP_WATER;
  for (const record of FLOODPLAIN_EDGE_MATCH) record.currentFrame = 3;
  refreshWaterShoreImages(grids, context, 0, [], { left: 70, top: 70, right: 70, bottom: 70 });
  assert.deepEqual(FLOODPLAIN_EDGE_MATCH.map((record) => record.currentFrame), new Array(FLOODPLAIN_EDGE_MATCH.length).fill(0));
});

test("the grid reset clears the fault records and the first 17 floodplain edge records, and leaves the selection", () => {
  for (const record of FAULT_MATCH) record.currentFrame = 1;
  for (const record of FLOODPLAIN_EDGE_MATCH) record.currentFrame = 4;
  Object.assign(mapImageSelection, { frame: 2, recordValue: 6, orientationOffset: 11 });
  resetMatchTables();
  assert.deepEqual(FAULT_MATCH.map((record) => record.currentFrame), new Array(17).fill(0));
  assert.deepEqual(FLOODPLAIN_EDGE_MATCH.map((record) => record.currentFrame), [...new Array(17).fill(0), ...new Array(9).fill(4)]);
  assert.deepEqual({ ...mapImageSelection }, { frame: 2, recordValue: 6, orientationOffset: 11 });
  for (const record of FLOODPLAIN_EDGE_MATCH) record.currentFrame = 0;
});
