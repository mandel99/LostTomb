/** Tests of the canal water byte, the canal full or empty image choice and the water lift image update. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { refreshCanalImage, CanalRefresh } from "../js/sim/canalRouting.js";
import { irrigateCanalsFrom } from "../js/sim/canalIrrigation.js";
import { resetWaterTiles, updateWaterLiftImage } from "../js/sim/waterLifts.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const CANAL = 256;
const CANAL_BASE = 1000;
const DRY = 48;
const BASES = { canal: CANAL_BASE, plazaRoad: 3000, pavedRoad: 2000, dirtRoad: 2500, floodplainRoad: 4000, floodplainEdge: 5000 };
/** Size-2 footprint offsets of a lift origin (the 2x2 square). */
const SQUARE = [0, 1, MAP_SIDE, MAP_SIDE + 1];

/** @returns {Object} empty grids of the city size with the canal bases and the canal water byte */
function grids() {
  return {
    images: new Uint32Array(CELLS),
    buildingIds: new Int16Array(CELLS),
    footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS),
    terrain: new Uint32Array(CELLS),
    canalWater: new Uint8Array(CELLS),
    citizenRouting: new Int8Array(CELLS).fill(4),
    orientation: 0,
    imageBases: BASES,
  };
}

/** @returns {Object} a city state with free building records and no floods */
function state() {
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, player: 0, size: 0, buildingType: 0 }));
  return { buildings, city: { treasury: 1000 }, currentCity: 0, onEvent: null };
}

test("a canal fill wets the canal images and leaves the canal water byte alone (CanalFloodFill)", () => {
  const g = grids();
  const row = gridIndex(100, 100);
  for (let dx = -1; dx <= 1; dx++) {
    g.terrain[row + dx] = CANAL;
    g.images[row + dx] = CANAL_BASE + DRY;
  }
  irrigateCanalsFrom(g, state(), row, new Uint8Array(CELLS));
  for (let dx = -1; dx <= 1; dx++) {
    assert.equal(g.images[row + dx], CANAL_BASE);
    assert.equal(g.canalWater[row + dx], 0);
  }
});

test("the channel pass keeps the variant of the image and stores the channel row value (MapRefreshChannelRegion)", () => {
  const g = grids();
  const index = gridIndex(100, 100);
  g.terrain[index] = CANAL;
  g.terrain[index - MAP_SIDE] = CANAL;
  g.terrain[index + MAP_SIDE] = CANAL;
  g.images[index] = CANAL_BASE;
  assert.equal(refreshCanalImage(g, state(), null, index), true);
  const full = g.images[index];
  assert.ok(full - CANAL_BASE < DRY, "a wet canal stays wet");
  assert.notEqual(g.canalWater[index], 0, "the byte holds the channel row value");
  g.images[index] = full + DRY;
  assert.equal(refreshCanalImage(g, state(), null, index), true);
  assert.equal(g.images[index] - full, DRY, "a dry canal stays dry");
  assert.equal(refreshCanalImage(g, state(), null, index, CanalRefresh.set), true);
  assert.equal(g.images[index], full, "MapSetChannelImage always gives the wet variant");
});

test("a canal reset clears the water byte of dry canals and dries its image", () => {
  const g = grids();
  const dry = gridIndex(50, 50);
  g.terrain[dry] = CANAL;
  g.images[dry] = CANAL_BASE;
  g.canalWater[dry] = 1;
  resetWaterTiles(g, state());
  assert.equal(g.canalWater[dry], 0);
  assert.equal(g.images[dry], CANAL_BASE + DRY);
});

test("a water lift takes the empty image of its facing, and the flood and access variants", () => {
  const g = grids();
  const s = state();
  const origin = gridIndex(60, 60);
  g.waterLiftBases = { primary: [100, 200, 300, 400], alternate: [500, 600, 700, 800] };
  s.buildings[1] = { id: 1, state: 1, buildingType: BuildingType.WaterLift, gridOffset: origin, x: 60, y: 60, orientation: 2, waterAccessState: 0 };
  assert.equal(updateWaterLiftImage(g, s, 1), true);
  for (const delta of SQUARE) assert.equal(g.images[origin + delta], 300);

  s.flood = { lists: [{ tiles: [{ gridOffset: origin + 1, isFloodplain: false }] }] };
  updateWaterLiftImage(g, s, 1);
  assert.equal(g.images[origin], 304);

  s.buildings[1].waterAccessState = 2;
  updateWaterLiftImage(g, s, 1);
  assert.equal(g.images[origin + MAP_SIDE], 308);
});

test("a water lift image is not written without the lift bases", () => {
  const g = grids();
  const s = state();
  const origin = gridIndex(70, 70);
  s.buildings[2] = { id: 2, state: 1, buildingType: BuildingType.WaterLift, gridOffset: origin, x: 70, y: 70, orientation: 0 };
  assert.equal(updateWaterLiftImage(g, s, 2), false);
  assert.equal(g.images[origin], 0);
});
