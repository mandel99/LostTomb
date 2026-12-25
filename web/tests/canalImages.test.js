/** Tests of the canal and bridge images, the plaza road crossing test, the canal irrigation fill and the route margin. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { bridgeImageAt, canalImageAt, canPlaceCanalOnRoad, CanalRefresh, refreshCanalImage } from "../js/sim/canalRouting.js";
import { refreshChannelRegion, updateChannelImages } from "../js/sim/imageRefresh.js";
import { refreshFloodTiles } from "../js/sim/rotationImages.js";
import { FloodTileMargins } from "../js/sim/floodWorld.js";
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

/**
 * Builds a city state over the grids of the fixture, for the region passes.
 * @param {Object} g city grids
 * @returns {Object} city state with the grids and the full map size
 */
function regionState(g) {
  return { ...state(), grids: g, mapOrigin: 0, mapWidth: MAP_SIDE, mapHeight: MAP_SIDE };
}

test("the channel update gives the dry canals of its rectangle their image with water, the region pass keeps the dry one", () => {
  const g = grids();
  canalColumn(g, 10);
  for (let y = 0; y < MAP_SIDE; y++) g.images[gridIndex(10, y)] = CANAL_BASE + 1 + DRY;
  const city = regionState(g);
  refreshChannelRegion(city, 10, 100, 10, 100, g);
  assert.equal(g.images[gridIndex(10, 100)], CANAL_BASE + 1 + DRY, "the region pass keeps the variant of the image");
  updateChannelImages(city, 10 - 3, 100 - 3, 10 + 3, 100 + 3, g);
  for (let y = 97; y <= 103; y++) assert.equal(g.images[gridIndex(10, y)], CANAL_BASE + 1, `row ${y} takes the image with water`);
  assert.equal(g.images[gridIndex(10, 96)], CANAL_BASE + 1 + DRY, "a canal above the rectangle keeps its image");
  assert.equal(g.images[gridIndex(10, 104)], CANAL_BASE + 1 + DRY, "a canal below the rectangle keeps its image");
});

test("the channel update leaves a canal tile under water, under a building or with a fixed image", () => {
  const g = grids();
  canalColumn(g, 10);
  for (let y = 0; y < MAP_SIDE; y++) g.images[gridIndex(10, y)] = CANAL_BASE + 1 + DRY;
  g.terrain[gridIndex(10, 99)] |= WATER;
  g.terrain[gridIndex(10, 100)] |= 8;
  g.footprints[gridIndex(10, 101)] = PLAZA;
  g.buildingIds[gridIndex(10, 102)] = 3;
  updateChannelImages(regionState(g), 10, 98, 10, 103, g);
  assert.equal(g.images[gridIndex(10, 98)], CANAL_BASE + 1);
  assert.equal(g.images[gridIndex(10, 99)], CANAL_BASE + 1 + DRY, "under water");
  assert.equal(g.images[gridIndex(10, 100)], CANAL_BASE + 1 + DRY, "under a building");
  assert.equal(g.images[gridIndex(10, 101)], CANAL_BASE + 1 + DRY, "a fixed image");
  assert.equal(g.images[gridIndex(10, 102)], CANAL_BASE + 1 + DRY, "a tile that holds a building id");
  assert.equal(g.images[gridIndex(10, 103)], CANAL_BASE + 1);
});

test("the set and dry re-image leave a canal tile that holds a building id, the region re-image takes it", () => {
  const g = grids();
  canalColumn(g, 10);
  const index = gridIndex(10, 100);
  g.buildingIds[index] = 3;
  g.images[index] = CANAL_BASE + 1 + DRY;
  assert.equal(refreshCanalImage(g, state(), null, index, CanalRefresh.set), false);
  assert.equal(refreshCanalImage(g, state(), null, index, CanalRefresh.dry), false);
  assert.equal(g.images[index], CANAL_BASE + 1 + DRY);
  g.images[index] = 0;
  assert.equal(refreshCanalImage(g, state(), null, index, CanalRefresh.region), true);
  assert.equal(g.images[index], CANAL_BASE + 1 + DRY, "an image below the canal group counts as dry");
});

test("a tile the flood water left gives the canals within three tiles their image with water; a flooded or dry tile keeps them", () => {
  for (const [change, wet] of [["receded", true], ["flooded", false], ["dry", false]]) {
    const g = grids();
    canalColumn(g, 10);
    for (let y = 0; y < MAP_SIDE; y++) g.images[gridIndex(10, y)] = CANAL_BASE + 1 + DRY;
    const city = { ...regionState(g), gridStart: 0 };
    refreshFloodTiles(null, city, g, 0, [{ x: 12, y: 100, margins: FloodTileMargins[change] }]);
    const expected = wet ? CANAL_BASE + 1 : CANAL_BASE + 1 + DRY;
    assert.deepEqual([97, 100, 103].map((y) => g.images[gridIndex(10, y)]), [expected, expected, expected], change);
    assert.equal(g.images[gridIndex(10, 96)], CANAL_BASE + 1 + DRY, `${change}: a canal four rows away keeps its image`);
  }
});

test("a canal that floods after the tile beside it keeps the channel value the redraw around that tile gave it", () => {
  const surface = () => ({
    ...grids(), canalWater: new Uint8Array(CELLS), random: new Uint8Array(CELLS), meadow: new Uint8Array(CELLS),
    fertility: new Uint8Array(CELLS),
  });
  const canal = gridIndex(10, 100);
  const twin = surface();
  canalColumn(twin, 10);
  refreshCanalImage(twin, state(), null, canal);
  const row = twin.canalWater[canal];
  assert.notEqual(row, 0, "the channel row of a straight canal has a value");

  const g = surface();
  canalColumn(g, 10);
  const city = { ...regionState(g), gridStart: 0 };
  // The step floods the tile east of the canal first: the canals around it are redrawn while the canal tile is still dry.
  g.terrain[gridIndex(11, 100)] |= WATER;
  refreshFloodTiles(null, city, g, 0, [{ x: 11, y: 100, margins: FloodTileMargins.flooded }]);
  assert.equal(g.canalWater[canal], row);
  // Then the canal tile floods: the canal pass leaves a canal under water alone, so the value stays in the byte.
  g.terrain[canal] |= WATER;
  refreshFloodTiles(null, city, g, 0, [{ x: 10, y: 100, margins: FloodTileMargins.flooded }]);
  assert.equal(g.canalWater[canal], row);

  // Had both tiles been under water before the first redraw, the byte would never have been written.
  const late = surface();
  canalColumn(late, 10);
  late.terrain[gridIndex(11, 100)] |= WATER;
  late.terrain[canal] |= WATER;
  refreshFloodTiles(null, { ...regionState(late), gridStart: 0 }, late, 0, [
    { x: 11, y: 100, margins: FloodTileMargins.flooded }, { x: 10, y: 100, margins: FloodTileMargins.flooded },
  ]);
  assert.equal(late.canalWater[canal], 0);
});
