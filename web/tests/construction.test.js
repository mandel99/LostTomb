/** Tests of building placement (sim/construction.js) and the construction ghost (render/constructionGhost.js) on synthetic grids. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  buildingSize, canPlace, clearLand, clearLandArea, constructionTiles, placeBuilding, PlacementReason,
} from "../js/sim/construction.js";
import { commitRoad } from "../js/sim/roadPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { roadImage } from "../js/sim/buildingImages.js";
import { BuildingState } from "../js/sim/cityState.js";
import { stepLifecycle } from "../js/sim/lifecycle.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { drawGhost, GHOST_VALID_COLOUR, GHOST_INVALID_COLOUR } from "../js/render/constructionGhost.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TREE = 1;
const ROAD = 64;
const SIZE_TWO_TYPE = 20;

/** @returns {Object} empty grids of the city size */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    random: new Uint8Array(CELLS),
    meadow: new Uint8Array(CELLS),
  };
}

/** @returns {Object} a city state with a few free building records and a treasury */
function emptyState(treasury = 1000) {
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, player: 0, size: 0 }));
  const city = { treasury };
  return { buildings, city, currentCity: 0, onEvent: null };
}

const MODELS = { [BuildingType.HouseCrudeHut]: { cost: 5, image: 77 }, [BuildingType.Road]: { cost: 2 }, [BuildingType.ClearLand]: { cost: 3 } };

test("buildingSize reads the native footprint table", () => {
  assert.equal(buildingSize(BuildingType.HouseCrudeHut), 1);
  assert.equal(buildingSize(SIZE_TWO_TYPE), 2);
  assert.equal(buildingSize(BuildingType.BuildingNone), 0);
  assert.equal(buildingSize(10000), 0);
});

test("constructionTiles covers a square footprint in row-major order", () => {
  const tiles = constructionTiles(SIZE_TWO_TYPE, 10, 12);
  assert.deepEqual(tiles, [{ x: 10, y: 12 }, { x: 11, y: 12 }, { x: 10, y: 13 }, { x: 11, y: 13 }]);
  assert.deepEqual(constructionTiles(BuildingType.BuildingNone, 10, 12), []);
});

test("canPlace refuses tiles inside the map margin", () => {
  const grids = emptyGrids();
  assert.equal(canPlace(grids, BuildingType.HouseCrudeHut, 2, 50).reason, PlacementReason.outsideMap);
  assert.equal(canPlace(grids, BuildingType.HouseCrudeHut, 50, MAP_SIDE - 3).reason, PlacementReason.outsideMap);
  assert.equal(canPlace(grids, BuildingType.HouseCrudeHut, 3, 3).ok, true);
});

test("canPlace refuses blocking terrain and occupied tiles", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(20, 20)] = TREE;
  assert.equal(canPlace(grids, BuildingType.HouseCrudeHut, 20, 20).reason, PlacementReason.terrain);
  grids.buildingIds[gridIndex(21, 21)] = 4;
  assert.equal(canPlace(grids, SIZE_TWO_TYPE, 20, 21).reason, PlacementReason.occupied);
  assert.equal(canPlace(grids, BuildingType.BuildingNone, 30, 30).reason, PlacementReason.unsupported);
});

test("placeBuilding writes the record, grids and charges the treasury", () => {
  const grids = emptyGrids();
  const state = emptyState(1000);
  const result = placeBuilding(grids, state, BuildingType.HouseCrudeHut, 40, 41, MODELS);
  assert.deepEqual(result, { ok: true, reason: null, id: 1, cost: 5 });
  assert.equal(state.city.treasury, 995);
  assert.equal(state.buildings[1].state, BuildingState.Created, "a new record keeps the created state until the lifecycle step");
  assert.equal(state.buildings[1].buildingType, BuildingType.HouseCrudeHut);
  const index = gridIndex(40, 41);
  assert.equal(grids.buildingIds[index], 1);
  assert.equal(grids.images[index], 77);
  assert.equal(grids.edges[index], 64);
  assert.ok((grids.terrain[index] & 8) !== 0);
});

test("placeBuilding puts the draw flag on the corner tile of a two-tile footprint", () => {
  const grids = emptyGrids();
  const state = emptyState(1000);
  placeBuilding(grids, state, SIZE_TWO_TYPE, 50, 50, { [SIZE_TWO_TYPE]: { cost: 0, image: 9 } });
  // The low bits hold the column and the row (times eight) of the tile in the footprint.
  assert.equal(grids.edges[gridIndex(50, 51)], 64 + 8);
  assert.equal(grids.edges[gridIndex(51, 51)], 9);
  assert.equal(grids.edges[gridIndex(50, 50)], 0);
  assert.equal(grids.footprints[gridIndex(50, 50)] & 15, 1);
  assert.equal(grids.buildingIds[gridIndex(51, 50)], 1);
});

test("placeBuilding refuses a second building on the same tile without charging", () => {
  const grids = emptyGrids();
  const state = emptyState(1000);
  placeBuilding(grids, state, BuildingType.HouseCrudeHut, 40, 41, MODELS);
  const again = placeBuilding(grids, state, BuildingType.HouseCrudeHut, 40, 41, MODELS);
  assert.equal(again.ok, false);
  assert.equal(again.reason, PlacementReason.terrain); // the placed building sets the building terrain flag first
  assert.equal(state.city.treasury, 995);
});

test("placeBuilding stops at the credit limit and when no record is free", () => {
  const grids = emptyGrids();
  const broke = placeBuilding(grids, emptyState(-5000), BuildingType.HouseCrudeHut, 40, 41, MODELS);
  assert.equal(broke.reason, PlacementReason.outOfCredit);
  const full = emptyState(1000);
  full.buildings = Array.from({ length: 4000 }, (_, id) => ({ id, state: id === 0 ? 0 : 1 }));
  assert.equal(placeBuilding(emptyGrids(), full, BuildingType.HouseCrudeHut, 40, 41, MODELS).reason, PlacementReason.noFreeRecord);
});

test("commitRoad walks the route around a blocked tile and charges per laid tile", () => {
  const grids = { ...emptyGrids(), citizenRouting: new Int8Array(CELLS).fill(4) };
  grids.terrain[gridIndex(12, 20)] = TREE;
  const state = emptyState(100);
  const result = commitRoad(grids, state, null, { x: 10, y: 20 }, { x: 14, y: 20 }, MODELS);
  assert.deepEqual(result, { laid: 7, cost: 14 });
  assert.equal(state.city.treasury, 86);
  assert.ok((grids.terrain[gridIndex(10, 20)] & ROAD) !== 0);
  assert.ok((grids.terrain[gridIndex(14, 20)] & ROAD) !== 0);
  assert.equal(grids.terrain[gridIndex(12, 20)] & ROAD, 0);
});

test("drawGhost fills each drag cell green when valid and red when not", () => {
  const calls = [];
  const ctx = {
    fillStyle: "",
    beginPath() {}, moveTo() {}, lineTo() {}, closePath() {},
    fill() { calls.push(this.fillStyle); },
  };
  const renderer = { tileCentre: (x, y) => ({ sx: x * 10, sy: y * 10 }) };
  drawGhost(ctx, renderer, { cells: [{ x: 1, y: 1, valid: true }, { x: 2, y: 1, valid: false }] });
  assert.deepEqual(calls, [GHOST_VALID_COLOUR, GHOST_INVALID_COLOUR]);
  drawGhost(ctx, renderer, { tiles: [], valid: true });
  assert.equal(calls.length, 2);
});

/** @returns {Object} a game context whose road groups resolve to runtime ids 1529 (paved) and 1539 (dirt) */
function roadContext() {
  return {
    imageTags: Array.from({ length: 600 }, (_, i) => ({ library: "L", imageIndex: i })),
    runtimeImages: [{ name: "L", count: 100000, skip: 0, first: 1000 }],
  };
}

test("roadImage gives an isolated dirt road the wildcard row of the dirt table", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(30, 30)] = ROAD;
  assert.equal(roadImage(roadContext(), grids, 30, 30), 1551);
});

test("roadImage picks the dirt row that matches a single west neighbour", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(30, 30)] = ROAD;
  grids.terrain[gridIndex(29, 30)] = ROAD;
  assert.equal(roadImage(roadContext(), grids, 30, 30), 1550);
});

test("roadImage returns 0 on a tile with a building", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(30, 30)] = ROAD;
  grids.buildingIds[gridIndex(30, 30)] = 3;
  assert.equal(roadImage(roadContext(), grids, 30, 30), 0);
});

test("commitRoad writes road images with the draw flag and refreshes the neighbour road", () => {
  const grids = { ...emptyGrids(), citizenRouting: new Int8Array(CELLS).fill(4) };
  const state = emptyState(100);
  commitRoad(grids, state, roadContext(), { x: 10, y: 20 }, { x: 12, y: 20 }, MODELS);
  for (const x of [10, 11, 12]) {
    assert.equal(grids.edges[gridIndex(x, 20)], 64);
    assert.ok(grids.images[gridIndex(x, 20)] > 0);
  }
  assert.equal(grids.images[gridIndex(11, 20)], roadImage(roadContext(), grids, 11, 20));
});

test("clearLand removes a tree, skips rock and charges the ClearLand cost per tile", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(30, 30)] = TREE;
  grids.terrain[gridIndex(31, 30)] = 2;
  grids.images[gridIndex(30, 30)] = 9;
  const state = emptyState(100);
  const cost = clearLand(grids, state, 30, 30, 31, 30, MODELS);
  assert.equal(cost, 3);
  assert.equal(state.city.treasury, 97);
  assert.equal(grids.terrain[gridIndex(30, 30)] & TREE, 0);
  assert.equal(grids.terrain[gridIndex(31, 30)], 2);
  assert.equal(grids.images[gridIndex(30, 30)], 0);
  assert.equal(grids.edges[gridIndex(30, 30)], 64);
});

test("clearLand demolishes a whole building, marks its record and charges one unit", () => {
  const grids = emptyGrids();
  const state = emptyState(100);
  const placed = placeBuilding(grids, state, BuildingType.HouseCrudeHut, 40, 40, MODELS);
  assert.ok(placed.ok);
  const tiles = constructionTiles(BuildingType.HouseCrudeHut, 40, 40);
  const first = tiles[0];
  const cost = clearLand(grids, state, first.x, first.y, first.x, first.y, MODELS);
  assert.equal(cost, 3);
  assert.equal(state.buildings[placed.id].state, BuildingState.DeletedByPlayer);
  // The tiles stay until the lifecycle tick frees the record (native ConstructionDemolish only marks it).
  assert.equal(grids.buildingIds[gridIndex(first.x, first.y)], placed.id);
  state.grids = grids;
  stepLifecycle(state, { groundImage: () => 0 });
  for (const tile of tiles) {
    assert.equal(grids.buildingIds[gridIndex(tile.x, tile.y)], 0);
    assert.equal(grids.terrain[gridIndex(tile.x, tile.y)] & 8, 0);
  }
});

test("clearLandArea demolishes a placed house and the lifecycle gives the cleared tile the land image", () => {
  const grids = emptyGrids();
  const state = emptyState(1000);
  const placed = placeBuilding(grids, state, BuildingType.HouseCrudeHut, 30, 30, MODELS);
  assert.equal(placed.ok, true);
  const cost = clearLandArea(grids, state, 30, 30, 30, 30, { models: MODELS });
  assert.equal(cost, MODELS[BuildingType.ClearLand].cost);
  assert.equal(state.buildings[placed.id].state, BuildingState.DeletedByPlayer);
  state.grids = grids;
  stepLifecycle(state, null);
  assert.equal(grids.buildingIds[gridIndex(30, 30)], 0);
  // Without loaded images the land group base is 0; the image is the random byte's low three bits (native MapClearBuildingTiles).
  assert.equal(grids.images[gridIndex(30, 30)], (grids.random?.[gridIndex(30, 30)] ?? 0) & 7);
});

test("clearLandArea sends the people of a demolished house away as a displaced group", () => {
  const grids = emptyGrids();
  const state = emptyState(1000);
  state.walkers = Array.from({ length: 8 }, (_, id) => ({ id, state: 0 }));
  state.cities = [{ peopleAtAge: new Array(100).fill(1), displacedPopulation: 0 }];
  state.rng = createRandomGenerator(1, 2);
  const placed = placeBuilding(grids, state, BuildingType.HouseCrudeHut, 30, 30, MODELS);
  const house = state.buildings[placed.id];
  house.houseSize = 1;
  house.housePopulation = 5;
  clearLandArea(grids, state, 30, 30, 30, 30, { models: MODELS });
  assert.equal(house.housePopulation, 0);
  const homeless = state.walkers.filter((walker) => walker && walker.displacedPeople === 5);
  assert.equal(homeless.length, 1);
});

