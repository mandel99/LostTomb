/** Tests of the canal and bridge images, the plaza road crossing test, the canal irrigation fill and the route margin. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { bridgeImageAt, canalImageAt, canPlaceCanalOnRoad, refreshCanalImage } from "../js/sim/canalRouting.js";
import { irrigateCanalsFrom } from "../js/sim/canalIrrigation.js";
import { canPlaceRoadTile } from "../js/sim/construction.js";
import { plannedRoute } from "../js/sim/constructionDrag.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const CANAL = 256;
const ROAD = 64;
const WATER = 4;
const BUILDABLE = 8192;
const IRRIGATED = 2 ** 24;
const PLAZA = 128;
const CANAL_BASE = 1000;
const PLAZA_BASE = 3000;
const DRY = 48;
const BASES = { canal: CANAL_BASE, plazaRoad: PLAZA_BASE, pavedRoad: 2000, dirtRoad: 2500, floodplainRoad: 4000, floodplainEdge: 5000 };

/** @returns {Object} empty grids of the city size with the canal bases */
function grids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    citizenRouting: new Int8Array(CELLS).fill(4),
    orientation: 0,
    imageBases: BASES,
  };
}

/** @returns {Object} a city state with free building records */
function state() {
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, player: 0, size: 0, buildingType: 0 }));
  return { buildings, city: { treasury: 1000 }, currentCity: 0, onEvent: null };
}

/**
 * Lays a full-height canal column.
 * @param {Object} g grids to change
 * @param {number} x column of the canal
 * @returns {void}
 */
function canalColumn(g, x) {
  for (let y = 0; y < MAP_SIDE; y++) {
    g.terrain[gridIndex(x, y)] = CANAL;
    g.images[gridIndex(x, y)] = CANAL_BASE + 1;
  }
}

test("a north-south canal takes the north-south image offset and the dry variant keeps the dry shift", () => {
  const g = grids();
  canalColumn(g, 10);
  const index = gridIndex(10, 100);
  assert.equal(canalImageAt(g, state(), null, index, 0), CANAL_BASE + 1);
  assert.equal(canalImageAt(g, state(), null, index, DRY), CANAL_BASE + 1 + DRY);
  assert.equal(refreshCanalImage(g, state(), null, index), true);
  assert.equal(g.images[index], CANAL_BASE + 1);
  g.images[index] = CANAL_BASE + 1 + DRY;
  assert.equal(refreshCanalImage(g, state(), null, index), true);
  assert.equal(g.images[index], CANAL_BASE + 1 + DRY);
  assert.equal(g.edges[index] & 64, 64);
});

test("an east-west canal takes the east-west image offset", () => {
  const g = grids();
  const index = gridIndex(50, 50);
  g.terrain[index] = CANAL;
  g.terrain[index - 1] = CANAL;
  g.terrain[index + 1] = CANAL;
  assert.equal(canalImageAt(g, state(), null, index, 0), CANAL_BASE);
});

test("a canal without a group base yields no image", () => {
  const g = { ...grids(), imageBases: {} };
  assert.equal(canalImageAt(g, state(), null, gridIndex(3, 3), 0), null);
  assert.equal(refreshCanalImage(g, state(), null, gridIndex(3, 3)), false);
});

test("a bridge on a north-south canal takes the 15 shift on dirt ground and 42 on buildable ground", () => {
  const g = grids();
  canalColumn(g, 10);
  const index = gridIndex(10, 100);
  g.terrain[index] = CANAL | ROAD;
  assert.equal(bridgeImageAt(g, state(), null, index), CANAL_BASE + 1 + 15);
  g.terrain[index] |= BUILDABLE;
  assert.equal(bridgeImageAt(g, state(), null, index), CANAL_BASE + 1 + 42);
});

test("a bridge keeps the dry state of the old canal image", () => {
  const g = grids();
  canalColumn(g, 10);
  const index = gridIndex(10, 100);
  g.terrain[index] = CANAL | ROAD;
  g.images[index] = CANAL_BASE + DRY;
  assert.equal(bridgeImageAt(g, state(), null, index), CANAL_BASE + 1 + DRY + 15);
});

test("a bridge may be placed on a canal tile that a road can cross, and only there", () => {
  const g = grids();
  canalColumn(g, 10);
  assert.equal(canPlaceRoadTile(g, 10, 100), true);
  g.terrain[gridIndex(9, 100)] = ROAD;
  assert.equal(canPlaceRoadTile(g, 10, 100), true);
  g.terrain[gridIndex(10, 99)] = ROAD;
  assert.equal(canPlaceRoadTile(g, 10, 100), false);
  g.terrain[gridIndex(9, 100)] = 0;
  g.terrain[gridIndex(10, 99)] = 0;
  g.terrain[gridIndex(10, 100)] |= WATER;
  assert.equal(canPlaceRoadTile(g, 10, 100), false);
});

test("a canal may cross a plaza road with at most two connections and no crossing", () => {
  const g = grids();
  const index = gridIndex(60, 60);
  g.terrain[index] = ROAD;
  g.footprints[index] = PLAZA;
  g.images[index] = PLAZA_BASE;
  g.terrain[index - MAP_SIDE] = ROAD;
  assert.equal(canPlaceCanalOnRoad(g, state(), index), true);
  g.terrain[index + 1] = ROAD;
  g.terrain[index + MAP_SIDE] = ROAD;
  assert.equal(canPlaceCanalOnRoad(g, state(), index), false);
  g.terrain[index + 1] = 0;
  g.terrain[index + MAP_SIDE] = 0;
  assert.equal(canPlaceCanalOnRoad(g, state(), index), true);
  g.images[index] = PLAZA_BASE + 3;
  assert.equal(canPlaceCanalOnRoad(g, state(), index), false);
});

test("a canal fill irrigates the connected canal tiles and wets their dry images", () => {
  const g = grids();
  const row = gridIndex(100, 100);
  for (let dx = -1; dx <= 1; dx++) {
    g.terrain[row + dx] = CANAL;
    g.images[row + dx] = CANAL_BASE + DRY;
  }
  const visited = new Uint8Array(CELLS);
  assert.equal(irrigateCanalsFrom(g, state(), row, visited), 3);
  assert.equal(g.images[row], CANAL_BASE);
  assert.equal(g.images[row - 1], CANAL_BASE + DRY - DRY);
  assert.notEqual(g.terrain[gridIndex(98, 98)] & IRRIGATED, 0);
  assert.notEqual(g.terrain[gridIndex(102, 102)] & IRRIGATED, 0);
  assert.equal(g.terrain[gridIndex(104, 100)] & IRRIGATED, 0);
});

test("a canal fill reports the water lifts beside the walk and skips water tiles", () => {
  const g = grids();
  const s = state();
  s.buildings[1] = { id: 1, state: 1, buildingType: BuildingType.WaterLift };
  const row = gridIndex(70, 70);
  g.terrain[row] = CANAL;
  g.terrain[row + 1] = CANAL | WATER;
  g.buildingIds[row - 1] = 1;
  g.terrain[row - 1] |= 8;
  const seen = [];
  assert.equal(irrigateCanalsFrom(g, s, row, new Uint8Array(CELLS), (id) => seen.push(id)), 1);
  assert.deepEqual(seen, [1]);
});

test("a planned road keeps off the map-edge margin", () => {
  const g = grids();
  const s = state();
  assert.equal(plannedRoute(g, s, BuildingType.Road, 3, 10, 5, 10) !== null, true);
  assert.equal(plannedRoute(g, s, BuildingType.Road, 2, 10, 5, 10), null);
});
