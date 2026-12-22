/** Tests of the canal routing predicates (sim/canalRouting.js) and the canal-aware road planner on synthetic grids. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { canPlaceCanalOnRoad, canPlaceRoadOnCanalObject, roadUnderCanal } from "../js/sim/canalRouting.js";
import { plannedRoute } from "../js/sim/constructionDrag.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const CANAL = 256;
const ROAD = 64;
const CANAL_BASE = 1000;
const PAVED_BASE = 2000;
const CANAL_NORTH_SOUTH = CANAL_BASE + 1;
const CANAL_EAST_WEST = CANAL_BASE;
const PAVED_NORTH_SOUTH = PAVED_BASE + 2;
const BASES = { canal: CANAL_BASE, pavedRoad: PAVED_BASE, dirtRoad: 3000, floodplainRoad: 4000, floodplainEdge: 5000 };

/** @returns {Object} empty grids of the city size with open routing and no canal bases */
function emptyGrids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    citizenRouting: new Int8Array(CELLS).fill(4),
    orientation: 0,
  };
}

/** @returns {Object} a city state with free building records */
function emptyState() {
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, player: 0, size: 0, buildingType: 0 }));
  return { buildings, city: { treasury: 1000 }, currentCity: 0, onEvent: null };
}

/**
 * Lays a full-height canal column at the given column with the given image.
 * @param {Object} grids grids to change
 * @param {number} x column of the canal
 * @param {number} image runtime image id of the canal tiles
 * @returns {void}
 */
function layCanalColumn(grids, x, image) {
  for (let y = 0; y < MAP_SIDE; y++) {
    const index = gridIndex(x, y);
    grids.terrain[index] = CANAL;
    grids.images[index] = image;
  }
}

test("roadUnderCanal allows a bridge across a north-south canal with no road on the east-west neighbours", () => {
  const grids = { ...emptyGrids(), imageBases: BASES };
  const index = gridIndex(5, 5);
  grids.terrain[index] = CANAL;
  grids.images[index] = CANAL_NORTH_SOUTH;
  assert.equal(roadUnderCanal(grids, index), true);
  grids.terrain[gridIndex(4, 5)] = ROAD;
  assert.equal(roadUnderCanal(grids, index), true);
  grids.terrain[gridIndex(5, 4)] = ROAD;
  assert.equal(roadUnderCanal(grids, index), false);
});

test("roadUnderCanal refuses a bridge when a road lies along the crossing axis or no canal base is known", () => {
  const grids = { ...emptyGrids(), imageBases: BASES };
  const index = gridIndex(5, 5);
  grids.terrain[index] = CANAL;
  grids.images[index] = CANAL_EAST_WEST;
  assert.equal(roadUnderCanal(grids, index), true);
  grids.terrain[gridIndex(4, 5)] = ROAD;
  assert.equal(roadUnderCanal(grids, index), false);
  const unknown = { ...emptyGrids() };
  unknown.terrain[index] = CANAL;
  unknown.images[index] = CANAL_EAST_WEST;
  assert.equal(roadUnderCanal(unknown, index), false);
});

test("a road route crosses a canal column by a bridge only when the canal image allows it", () => {
  const open = emptyGrids();
  layCanalColumn(open, 5, CANAL_NORTH_SOUTH);
  open.imageBases = BASES;
  const route = plannedRoute(open, emptyState(), BuildingType.Road, 3, 10, 7, 10);
  assert.ok(route, "a bridge route exists");
  assert.ok(route.some((tile) => tile.x === 5 && tile.y === 10), "the route stands on the canal");

  const blocked = emptyGrids();
  layCanalColumn(blocked, 5, CANAL_NORTH_SOUTH);
  assert.equal(plannedRoute(blocked, emptyState(), BuildingType.Road, 3, 10, 7, 10), null);
});

test("canPlaceCanalOnRoad accepts a paved road whose axis runs along the canal and refuses a canal beside the road", () => {
  const grids = { ...emptyGrids(), imageBases: BASES };
  const index = gridIndex(6, 6);
  grids.terrain[index] = ROAD;
  grids.images[index] = PAVED_NORTH_SOUTH;
  // A paved road lies on buildable ground: a tile height above 4 (native MapTileIsBuildableForEditorAt).
  grids.desirability = new Int8Array(grids.terrain.length).fill(5);
  assert.equal(canPlaceCanalOnRoad(grids, emptyState(), index), true);
  grids.desirability.fill(0);
  assert.equal(canPlaceCanalOnRoad(grids, emptyState(), index), false);
  grids.desirability.fill(5);
  grids.terrain[gridIndex(6, 5)] = CANAL;
  assert.equal(canPlaceCanalOnRoad(grids, emptyState(), index), false);
});

test("canPlaceRoadOnCanalObject follows the canal tile rule and accepts a tile without a flood object", () => {
  const grids = { ...emptyGrids(), imageBases: BASES };
  const index = gridIndex(7, 7);
  grids.terrain[index] = CANAL;
  grids.images[index] = CANAL_NORTH_SOUTH;
  assert.equal(canPlaceRoadOnCanalObject(grids, index), true);
  const object = gridIndex(9, 9);
  assert.equal(canPlaceRoadOnCanalObject(grids, object), true);
  assert.equal(canPlaceRoadOnCanalObject(grids, object, new Set([object])), false);
});
