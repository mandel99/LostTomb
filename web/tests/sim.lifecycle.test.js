/** Tests of the building lifecycle step (sim/lifecycle.js) and the ground images (sim/groundImages.js) on synthetic state. */
import { royalTombPartTable } from "../js/sim/projectionRecords.js";
import { test } from "node:test";
import assert from "node:assert/strict";
import { stepLifecycle } from "../js/sim/lifecycle.js";
import { groundImage, rubbleImage, RUBBLE_GROUP } from "../js/sim/groundImages.js";
import { EMPTY_GROUND_GROUP, EMPTY_GROUND_GROUP_FLAGGED } from "../js/sim/surfaceImages.js";
import { clearLandArea } from "../js/sim/construction.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TERRAIN_BUILDING = 8;
const LIBRARY_FIRST = 5000;
const LIBRARY_COUNT = 1000;

/** @returns {Object} context whose group g (1-based tag) is runtime id LIBRARY_FIRST + g - 1 */
function syntheticContext() {
  const imageTags = Array.from({ length: LIBRARY_COUNT }, (_, index) => ({ library: "lib", imageIndex: index }));
  const runtimeImages = [{ name: "lib", first: LIBRARY_FIRST, count: LIBRARY_COUNT, last: LIBRARY_FIRST + LIBRARY_COUNT - 1, skip: 0 }];
  return { imageTags, runtimeImages };
}

/** @param {number} group native group number @returns {number} runtime id of the group's first image */
function expectedGroup(group) {
  return LIBRARY_FIRST + group - 1;
}

/** @returns {Object} empty grids of the city size, with a random byte of 5 on every tile */
function emptyGrids() {
  const random = new Uint8Array(CELLS).fill(5);
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    random,
  };
}

/** @returns {Object} record with every field the lifecycle reads, zeroed */
function record(id, fields) {
  return {
    id, state: BuildingState.Unused, buildingType: 0, size: 1, houseSize: 0, housePopulation: 0,
    x: 0, y: 0, gridOffset: 0, prevPartBuildingId: 0, nextPartBuildingId: 0, demolitionMarked: false, subtype: 0,
    ...fields,
  };
}

/** Marks a footprint of a record on the grids as owned by the record id. */
function own(grids, id, x, y, size) {
  for (let row = 0; row < size; row++) {
    for (let col = 0; col < size; col++) {
      const index = gridIndex(x + col, y + row);
      grids.buildingIds[index] = id;
      grids.terrain[index] |= TERRAIN_BUILDING;
      grids.images[index] = 77;
      // Native stamping: the edge byte holds the row and column inside the square, the footprint byte the size.
      grids.edges[index] = row * 8 + col;
      grids.footprints[index] = 224 | (size >= 2 ? size - 1 : 0);
    }
  }
}

/** @returns {Object} city state with grids, a record list and a fire hook spy */
function stateWith(records) {
  const buildings = [record(0, {})];
  for (const r of records) buildings[r.id] = r;
  const removed = [];
  return { grids: emptyGrids(), buildings, city: { treasury: 1000 }, fireHooks: { removePeople: (s, n) => removed.push(n) }, removed };
}

test("a player-deleted building loses its tiles to empty ground and its record is freed", () => {
  const state = stateWith([record(1, { state: BuildingState.DeletedByPlayer, buildingType: BuildingType.Granary, size: 2, x: 10, y: 10 })]);
  own(state.grids, 1, 10, 10, 2);
  const freed = stepLifecycle(state, syntheticContext());
  assert.equal(freed, 1);
  assert.equal(state.buildings[1].state, BuildingState.Unused);
  assert.equal(state.buildings[1].buildingType, 0);
  assert.equal(state.buildings[1].id, 1, "the record index is kept");
  const index = gridIndex(11, 11);
  assert.equal(state.grids.buildingIds[index], 0);
  assert.equal(state.grids.terrain[index] & TERRAIN_BUILDING, 0);
  // Native MapClearBuildingTiles keeps the top edge bits and marks the tile as drawn from itself.
  assert.equal(state.grids.edges[index], 64);
  // Native MapClearBuildingTiles ends with its ground passes: the land image of a cleared tile gives way to the empty
  // ground image of the tile's group (the flagged one, as the footprint byte keeps its top bits) by its random byte.
  assert.equal(state.grids.images[index], expectedGroup(EMPTY_GROUND_GROUP_FLAGGED) + (5 & 7));
});

test("a record in the undo state (a displaced house) is removed like a player-deleted one", () => {
  const state = stateWith([record(1, { state: BuildingState.Undo, buildingType: BuildingType.HouseCrudeHut, size: 1, x: 12, y: 12 })]);
  own(state.grids, 1, 12, 12, 1);
  assert.equal(stepLifecycle(state, syntheticContext()), 1);
  assert.equal(state.buildings[1].state, BuildingState.Unused);
  assert.equal(state.grids.buildingIds[gridIndex(12, 12)], 0);
});

test("a tile now owned by another record is left alone when a record is removed", () => {
  const state = stateWith([record(1, { state: BuildingState.DeletedByPlayer, size: 1, x: 4, y: 4 })]);
  own(state.grids, 2, 4, 4, 1);
  stepLifecycle(state, syntheticContext());
  assert.equal(state.grids.buildingIds[gridIndex(4, 4)], 2);
  assert.equal(state.grids.images[gridIndex(4, 4)], 77);
});

test("a rubble house removes its people through the fire hook and frees the record", () => {
  const state = stateWith([record(3, { state: BuildingState.Rubble, houseSize: 2, housePopulation: 9, x: 20, y: 20 })]);
  stepLifecycle(state, null);
  assert.deepEqual(state.removed, [9]);
  assert.equal(state.buildings[3].state, BuildingState.Unused);
});

test("a game-deleted record is freed without changing the grids", () => {
  const state = stateWith([record(2, { state: BuildingState.DeletedByGame, x: 6, y: 6 })]);
  own(state.grids, 2, 6, 6, 1);
  stepLifecycle(state, null);
  assert.equal(state.buildings[2].state, BuildingState.Unused);
  assert.equal(state.grids.buildingIds[gridIndex(6, 6)], 2);
});

test("a created record becomes in use and a live record is kept", () => {
  const state = stateWith([record(1, { state: BuildingState.Created }), record(2, { state: BuildingState.InUse })]);
  assert.equal(stepLifecycle(state, null), 0);
  assert.equal(state.buildings[1].state, BuildingState.InUse);
  assert.equal(state.buildings[2].state, BuildingState.InUse);
});

test("freeing a record leaves the links of its other parts, as the native record fill does", () => {
  const state = stateWith([
    record(1, { state: BuildingState.DeletedByPlayer, nextPartBuildingId: 2 }),
    record(2, { state: BuildingState.InUse, prevPartBuildingId: 1 }),
  ]);
  stepLifecycle(state, null);
  assert.equal(state.buildings[2].prevPartBuildingId, 1);
});

test("ground images use the empty-ground group chosen by footprint bit 32, and the random byte", () => {
  const grids = emptyGrids();
  const context = syntheticContext();
  assert.equal(groundImage(grids, 3, 3, context), expectedGroup(EMPTY_GROUND_GROUP) + 5);
  grids.random[gridIndex(3, 3)] = 14;
  assert.equal(groundImage(grids, 3, 3, context), expectedGroup(EMPTY_GROUND_GROUP) + 6);
  grids.footprints[gridIndex(3, 3)] = 32;
  assert.equal(groundImage(grids, 3, 3, context), expectedGroup(EMPTY_GROUND_GROUP_FLAGGED) + 6);
});

test("without loaded images the ground and rubble images are 0", () => {
  const grids = emptyGrids();
  assert.equal(groundImage(grids, 1, 1, null), 0);
  assert.equal(rubbleImage(grids, 1, 1, { imageTags: [], runtimeImages: [] }), 0);
});

test("rubble images pick one of four variants from the random byte", () => {
  const grids = emptyGrids();
  const context = syntheticContext();
  const base = expectedGroup(RUBBLE_GROUP);
  assert.equal(rubbleImage(grids, 2, 2, context), base + 9, "random 5 gives variant 1");
  grids.random[gridIndex(2, 2)] = 0;
  assert.equal(rubbleImage(grids, 2, 2, context), base);
});

test("clearing land with the ground provider gives cleared tiles the grass image", () => {
  const grids = emptyGrids();
  const state = { grids, buildings: [record(0, {})], city: { treasury: 100 }, onEvent: null };
  const context = syntheticContext();
  const TREE = 1;
  grids.terrain[gridIndex(30, 30)] = TREE;
  clearLandArea(grids, state, 30, 30, 30, 30, {
    models: {}, roadContext: context, groundImage: (g, x, y) => groundImage(g, x, y, context),
  });
  assert.equal(grids.images[gridIndex(30, 30)], expectedGroup(EMPTY_GROUND_GROUP) + 5);
});

test("a lighthouse tower part leaves rock and a royal tomb part leaves monument rock", () => {
  const state = stateWith([
    record(1, { state: BuildingState.DeletedByPlayer, buildingType: BuildingType.Lighthouse, subtype: 0, size: 6, x: 20, y: 20 }),
    record(2, { state: BuildingState.DeletedByPlayer, buildingType: BuildingType.SmallRoyalTomb, subtype: 0, size: 1, x: 40, y: 40 }),
  ]);
  own(state.grids, 1, 20, 20, 6);
  const tombSize = royalTombPartTable("small")[0].size;
  own(state.grids, 2, 40, 40, tombSize);
  stepLifecycle(state, syntheticContext());
  const tower = gridIndex(25, 25);
  assert.equal(state.grids.buildingIds[tower], 0);
  assert.equal(state.grids.terrain[tower] & 2, 2, "the tower tile is rock again");
  const tomb = gridIndex(40 + tombSize - 1, 40 + tombSize - 1);
  assert.equal(state.grids.buildingIds[tomb], 0);
  assert.equal(state.grids.terrain[tomb], 536870914, "a tomb part other than the shaft leaves monument rock");
});

test("a rubble house without people still has the population counted again, and a rubble record keeps its tiles", () => {
  const state = stateWith([
    record(3, { state: BuildingState.Rubble, houseSize: 2, housePopulation: 0, x: 20, y: 20 }),
    record(4, { state: BuildingState.Rubble, size: 1, x: 30, y: 30 }),
  ]);
  own(state.grids, 4, 30, 30, 1);
  assert.equal(stepLifecycle(state, null), 2);
  assert.deepEqual(state.removed, [0], "the native call runs for an empty house too and the plain record removes nobody");
  assert.equal(state.grids.buildingIds[gridIndex(30, 30)], 4, "the native lifecycle only deletes a rubble record");
  assert.equal(state.grids.images[gridIndex(30, 30)], 77);
});
