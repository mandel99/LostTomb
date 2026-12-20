/** Tests of building placement (sim/construction.js) and the construction ghost (render/constructionGhost.js) on synthetic grids. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  buildingSize, canPlace, constructionTiles, placeBuilding, placeRoadLine, PlacementReason,
} from "../js/sim/construction.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { drawGhost, GHOST_VALID_COLOUR, GHOST_INVALID_COLOUR } from "../js/render/constructionGhost.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TREE = 0x1;
const ROAD = 0x40;
const SIZE_TWO_TYPE = 20;

/** @returns {Object} empty grids of the city size */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
  };
}

/** @returns {Object} a city state with a few free building records and a treasury */
function emptyState(treasury = 1000) {
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, player: 0, size: 0 }));
  const city = { treasury };
  return { buildings, city, currentCity: 0, onEvent: null };
}

const MODELS = { [BuildingType.HouseCrudeHut]: { cost: 5, image: 77 }, [BuildingType.Road]: { cost: 2 } };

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
  assert.equal(state.buildings[1].state, 1);
  assert.equal(state.buildings[1].buildingType, BuildingType.HouseCrudeHut);
  const index = gridIndex(40, 41);
  assert.equal(grids.buildingIds[index], 1);
  assert.equal(grids.images[index], 77);
  assert.equal(grids.edges[index], 64);
  assert.ok((grids.terrain[index] & 0x8) !== 0);
});

test("placeBuilding puts the draw flag on the corner tile of a two-tile footprint", () => {
  const grids = emptyGrids();
  const state = emptyState(1000);
  placeBuilding(grids, state, SIZE_TWO_TYPE, 50, 50, { [SIZE_TWO_TYPE]: { cost: 0, image: 9 } });
  assert.equal(grids.edges[gridIndex(50, 51)], 64);
  assert.equal(grids.edges[gridIndex(51, 51)], 0);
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
  full.buildings = [{ id: 0, state: 0 }];
  assert.equal(placeBuilding(emptyGrids(), full, BuildingType.HouseCrudeHut, 40, 41, MODELS).reason, PlacementReason.noFreeRecord);
});

test("placeRoadLine lays an L route, skips blocked tiles and charges per laid tile", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(12, 20)] = TREE;
  const state = emptyState(100);
  const result = placeRoadLine(grids, state, 10, 20, 13, 22, MODELS);
  assert.deepEqual(result, { laid: 5, skipped: 1, cost: 10 });
  assert.equal(state.city.treasury, 90);
  assert.ok((grids.terrain[gridIndex(10, 20)] & ROAD) !== 0);
  assert.ok((grids.terrain[gridIndex(13, 22)] & ROAD) !== 0);
  assert.equal(grids.terrain[gridIndex(12, 20)] & ROAD, 0);
});

test("drawGhost fills each tile diamond green when valid and red when not", () => {
  const calls = [];
  const ctx = {
    fillStyle: "",
    beginPath() {}, moveTo() {}, lineTo() {}, closePath() {},
    fill() { calls.push(this.fillStyle); },
  };
  const renderer = { tileCentre: (x, y) => ({ sx: x * 10, sy: y * 10 }) };
  const tiles = [{ x: 1, y: 1 }, { x: 2, y: 1 }];
  drawGhost(ctx, renderer, { tiles, valid: true });
  drawGhost(ctx, renderer, { tiles, valid: false });
  assert.deepEqual(calls, [GHOST_VALID_COLOUR, GHOST_VALID_COLOUR, GHOST_INVALID_COLOUR, GHOST_INVALID_COLOUR]);
  drawGhost(ctx, renderer, { tiles: [], valid: true });
  assert.equal(calls.length, 4);
});
