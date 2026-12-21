/** Tests of the gatehouse strip placement (sim/gatehousePlacement.js, native GatehouseSiteFits and GatehouseUpdateMap) on synthetic grids. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { canPlace, placeBuilding, PlacementReason } from "../js/sim/construction.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { gatehousePreview, gatehouseSiteFits, gatehouseSiteTiles } from "../js/sim/gatehousePlacement.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TREE = 1;
const ROAD = 64;
const BUILDING = 8;
const GATE_ROAD_FLAGS = 32840;
const GATE_FLAGS = 32776;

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

/** @returns {Object} a city state with free building records and a treasury */
function emptyState(treasury = 1000) {
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, player: 0, size: 0 }));
  return { buildings, city: { treasury }, currentCity: 0, onEvent: null, buildRotation: 0 };
}

const MODELS = { [BuildingType.GatehouseUp]: { cost: 100, image: 5 } };

test("the strip fits on empty ground and lists ten tiles in the native part order", () => {
  const grids = emptyGrids();
  const tiles = gatehouseSiteTiles(grids, null, 40, 40, 0);
  assert.equal(tiles.length, 10);
  assert.ok(tiles.every((tile) => tile.free));
  assert.deepEqual(tiles[0], { x: 40, y: 40, free: true });
  // The second part is the road tile two rows below, the last part starts three rows below.
  assert.deepEqual([tiles[4].x, tiles[4].y], [40, 42]);
  assert.deepEqual([tiles[6].x, tiles[6].y], [40, 43]);
});

test("mode one runs the strip along the columns", () => {
  const tiles = gatehouseSiteTiles(emptyGrids(), null, 40, 40, 1);
  assert.deepEqual([tiles[4].x, tiles[4].y], [42, 40]);
  assert.deepEqual([tiles[6].x, tiles[6].y], [43, 40]);
});

test("a road tile passes on the road parts but blocks the gate parts", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(40, 42)] = ROAD;
  grids.terrain[gridIndex(41, 42)] = ROAD;
  assert.equal(gatehouseSiteFits(grids, null, 40, 40, 0), true);
  grids.terrain[gridIndex(40, 40)] = ROAD;
  assert.equal(gatehouseSiteFits(grids, null, 40, 40, 0), false);
});

test("a tree on a road part and a walker on a gate part block the strip", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(41, 42)] = TREE;
  assert.equal(gatehouseSiteFits(grids, null, 40, 40, 0), false);
  const other = emptyGrids();
  other.walkerIds = new Int16Array(CELLS);
  other.walkerIds[gridIndex(41, 44)] = 3;
  assert.equal(gatehouseSiteFits(other, null, 40, 40, 0), false);
});

test("the strip stays three tiles inside the map", () => {
  assert.equal(gatehouseSiteFits(emptyGrids(), null, 2, 40, 0), false);
  assert.equal(gatehouseSiteFits(emptyGrids(), null, 40, 3, 0), true);
});

test("canPlace refuses a blocked strip with the cleared land reason and a protected area first", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(40, 40)] = TREE;
  assert.equal(canPlace(grids, BuildingType.GatehouseUp, 40, 40, emptyState()).reason, PlacementReason.clearedLand);
  const state = emptyState();
  state.scenarioEntries = { primaryX: [40, 0, 0, 0], primaryY: [40, 0, 0, 0] };
  assert.equal(canPlace(emptyGrids(), BuildingType.GatehouseUp, 40, 40, state).reason, PlacementReason.protectedArea);
});

test("placeBuilding stamps the four parts with the road flags on the road parts only", () => {
  const grids = emptyGrids();
  const state = emptyState(1000);
  const result = placeBuilding(grids, state, BuildingType.GatehouseUp, 40, 40, MODELS);
  assert.equal(result.ok, true);
  assert.equal(grids.terrain[gridIndex(40, 40)], GATE_FLAGS);
  assert.equal(grids.terrain[gridIndex(41, 41)], GATE_FLAGS);
  assert.equal(grids.terrain[gridIndex(40, 42)], GATE_ROAD_FLAGS);
  assert.equal(grids.terrain[gridIndex(41, 42)], GATE_ROAD_FLAGS);
  assert.equal(grids.terrain[gridIndex(40, 44)], GATE_FLAGS);
  assert.equal(grids.terrain[gridIndex(41, 43)], GATE_FLAGS);
  assert.equal(grids.buildingIds[gridIndex(41, 44)], result.id);
  assert.equal(grids.buildingIds[gridIndex(40, 45)], 0);
  assert.equal(state.city.treasury, 900);
  assert.equal(state.buildings[result.id].orientation, 0);
});

test("a rotated gatehouse takes the strip along the columns and keeps its direction byte", () => {
  const grids = emptyGrids();
  const state = emptyState(1000);
  state.buildRotation = 1;
  const result = placeBuilding(grids, state, BuildingType.GatehouseUp, 40, 40, MODELS);
  assert.equal(result.ok, true);
  assert.equal(state.buildings[result.id].orientation, 1);
  assert.equal(grids.terrain[gridIndex(42, 40)], GATE_ROAD_FLAGS);
  assert.equal(grids.terrain[gridIndex(43, 41)], GATE_FLAGS);
  assert.equal(grids.buildingIds[gridIndex(40, 42)], 0);
});

test("the preview shows tile masks when the strip is blocked and no pictures", () => {
  const grids = emptyGrids();
  grids.terrain[gridIndex(40, 40)] = TREE;
  const preview = gatehousePreview(grids, null, null, 40, 40, 0, 0, []);
  assert.equal(preview.fits, false);
  assert.equal(preview.cells.filter((cell) => !cell.valid).length, 1);
  assert.equal(preview.parts.length, 0);
  assert.ok(grids.terrain[gridIndex(40, 40)] !== BUILDING);
});
