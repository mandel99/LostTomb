// Tests for the neighbour-match surface passes: the marsh, water shore and fault images (js/sim/surfaceImages.js)
// and the match helpers (js/sim/imageContextMatch.js). The save test compares the recomputed images with the
// images stored in a saved city and is skipped when the local game folder is not present.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { parseSaveGame } from "../js/assets/saveFile.js";
import { parseSg3 } from "../js/assets/sg3.js";
import { SPRITE_LIBRARIES, appendImageTags, appendRuntimeImage } from "../js/core/startup.js";
import {
  createMatchRecords, createSelection, matchRecords,
} from "../js/sim/imageContextMatch.js";
import {
  FAULT_GROUP, MARSH_GROUP, MARSH_VEGETATION_GROUP, refreshFaultImages, refreshMarshImages, refreshWaterShoreImages,
} from "../js/sim/surfaceImages.js";
import { FAULT_MATCH, resetMatchTables } from "../js/sim/surfaceMatchTables.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TERRAIN_TREE = 1;
const TERRAIN_WATER = 4;
const TERRAIN_ROCK = 2;
const TERRAIN_BUILDING = 8;
const TERRAIN_CANAL = 256;
const TERRAIN_MARSHLAND = 262144;
const TERRAIN_OUTSIDE_MAP = 524288;
const TERRAIN_DEEP_WATER = 67108864;
const PROPERTY_FIXED_IMAGE = 128;
const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;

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
    random: new Uint8Array(CELLS).fill(5),
    variation: new Uint8Array(CELLS).fill(255),
  };
}

test("record match publishes the first agreeing record and its orientation offset", () => {
  const records = createMatchRecords([
    [[1, 2, 2, 2, 2, 2, 2, 2], [10, 11, 12, 13], 7, 2],
    [[0, 0, 0, 0, 0, 0, 0, 0], [20, 21, 22, 23], 8, 3],
  ]);
  const selection = createSelection();
  const north = [1, 0, 0, 0, 0, 0, 0, 0];
  assert.equal(matchRecords(north, 4, records, 1, false, selection), 1);
  assert.equal(selection.orientationOffset, 12);
  assert.equal(selection.recordValue, 7);
  assert.equal(selection.frame, 1 % 2);
  const empty = [0, 0, 0, 0, 0, 0, 0, 0];
  assert.equal(matchRecords(empty, 2, records, 4, false, selection), 2);
  assert.equal(selection.orientationOffset, 21);
  assert.equal(selection.frame, 4 % 3);
});

test("cycled match advances the record frame and keeps it between calls", () => {
  const records = createMatchRecords([[[2, 2, 2, 2, 2, 2, 2, 2], [0, 0, 0, 0], 1, 3]]);
  const selection = createSelection();
  const adjacent = [0, 0, 0, 0, 0, 0, 0, 0];
  const frames = [];
  for (let call = 0; call < 4; call++) {
    matchRecords(adjacent, 0, records, -1, false, selection);
    frames.push(selection.frame);
  }
  assert.deepEqual(frames, [1, 2, 0, 1]);
});

test("marsh tiles take the marsh group, and a fully surrounded tile takes the vegetation group", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const centre = gridIndex(50, 50);
  for (let dy = -1; dy <= 1; dy++) {
    for (let dx = -1; dx <= 1; dx++) grids.terrain[gridIndex(50 + dx, 50 + dy)] = TERRAIN_MARSHLAND;
  }
  refreshMarshImages(grids, context, 0);
  const vegetation = LIBRARY_FIRST + MARSH_VEGETATION_GROUP - 1;
  assert.equal(grids.images[centre], vegetation + 5);
  const lone = gridIndex(10, 10);
  grids.terrain[lone] = TERRAIN_MARSHLAND;
  refreshMarshImages(grids, context, 0);
  const marsh = LIBRARY_FIRST + MARSH_GROUP - 1;
  assert.ok(grids.images[lone] >= marsh);
  assert.equal(grids.footprints[lone] & PROPERTY_FIXED_IMAGE, 0);
  assert.notEqual(grids.edges[lone] & 64, 0);
});

test("fault tiles keep their frame state in the table of the program across refreshes and across grids", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const index = gridIndex(30, 30);
  grids.terrain[index] = TERRAIN_ROCK;
  grids.footprints[index] = PROPERTY_FIXED_IMAGE;
  resetMatchTables();
  refreshFaultImages(grids, context, 0);
  const first = grids.images[index];
  const frames = FAULT_MATCH.map((record) => record.currentFrame);
  refreshFaultImages(grids, context, 0);
  assert.equal(FAULT_MATCH.length, 17);
  assert.equal(grids.faultRecords, undefined, "the grids hold no table of their own");
  assert.notEqual(first, 0);
  assert.ok(grids.images[index] >= LIBRARY_FIRST + FAULT_GROUP - 1);
  // The same tile on other grids goes on from the frames the first grids left; the grid reset starts them again.
  const other = emptyGrids();
  other.terrain[index] = TERRAIN_ROCK;
  other.footprints[index] = PROPERTY_FIXED_IMAGE;
  resetMatchTables();
  refreshFaultImages(other, context, 0);
  assert.equal(other.images[index], first);
  assert.deepEqual(FAULT_MATCH.map((record) => record.currentFrame), frames);
});

test("water shore: a lone shallow tile takes the riverbank or water group and keeps its flags", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const index = gridIndex(70, 70);
  grids.terrain[index] = TERRAIN_WATER;
  refreshWaterShoreImages(grids, context, 0, []);
  const image = grids.images[index];
  assert.ok(image >= LIBRARY_FIRST, "a loaded group gives a runtime id");
  assert.notEqual(grids.edges[index] & 64, 0);
});

test("water shore skips building tiles and draws a canal on water, which the channel pass leaves alone", () => {
  const context = syntheticContext();
  const grids = emptyGrids();
  const canal = gridIndex(80, 80);
  grids.terrain[canal] = TERRAIN_WATER | TERRAIN_CANAL;
  grids.images[canal] = 1234;
  const building = gridIndex(81, 80);
  grids.terrain[building] = TERRAIN_WATER | TERRAIN_BUILDING;
  grids.images[building] = 4321;
  refreshWaterShoreImages(grids, context, 0, []);
  assert.notEqual(grids.images[canal], 1234);
  assert.equal(grids.images[building], 4321);
});

/**
 * Loads the sprite tag table of the local game folder, as startup does.
 * @returns {{imageTags: object[], runtimeImages: object[]} | null} the context, or null without the game folder
 */
function gameSpriteContext() {
  if (!gameFile("Data/Pharaoh_Terrain.sg3")) return null;
  const context = { imageTags: [], runtimeImages: [] };
  for (const name of SPRITE_LIBRARIES) {
    const bytes = gameFile(`Data/${name}.sg3`);
    const sg3 = bytes ? parseSg3(bytes) : null;
    appendRuntimeImage(context.runtimeImages, name, sg3);
    appendImageTags(context.imageTags, name, sg3, context.runtimeImages.at(-1).skip);
  }
  return context;
}

test("saved city: recomputed marsh and deep-water images equal the saved images", (t) => {
  const context = gameSpriteContext();
  const bytes = gameFile("Save/Khensthoth/autosave.sav");
  if (!context || !bytes) {
    t.skip("local game folder not present");
    return;
  }
  const parsed = parseSaveGame(bytes);
  const section = (name, Type) => {
    const d = parsed.sections[name].data;
    return new Type(d.buffer.slice(d.byteOffset, d.byteOffset + d.byteLength));
  };
  const saved = {
    terrain: section("terrain", Uint32Array),
    images: section("images", Uint32Array),
    footprints: section("footprints", Uint8Array),
    edges: section("edges", Uint8Array),
    random: section("random", Uint8Array),
    variation: section("variation", Uint8Array),
  };
  const grids = {};
  for (const [key, value] of Object.entries(saved)) grids[key] = value.slice();
  refreshMarshImages(grids, context, 0);
  let marsh = 0;
  for (let i = 0; i < CELLS; i++) {
    if ((saved.terrain[i] & TERRAIN_MARSHLAND) === 0 || (saved.terrain[i] & (TERRAIN_BUILDING | TERRAIN_OUTSIDE_MAP)) !== 0) continue;
    marsh++;
    assert.equal(grids.images[i], saved.images[i], `marsh tile ${i}`);
  }
  assert.ok(marsh > 0);
  const deepGrids = {};
  for (const [key, value] of Object.entries(saved)) deepGrids[key] = value.slice();
  refreshWaterShoreImages(deepGrids, context, 0, []);
  let deepCount = 0;
  for (let i = 0; i < CELLS; i++) {
    if ((saved.terrain[i] & TERRAIN_DEEP_WATER) === 0 || (saved.terrain[i] & (TERRAIN_BUILDING | TERRAIN_CANAL | TERRAIN_OUTSIDE_MAP)) !== 0) continue;
    deepCount++;
    assert.equal(deepGrids.images[i], saved.images[i], `deep water tile ${i}`);
  }
  assert.ok(deepCount > 0);
});
