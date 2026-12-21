// Tests for the vegetation regrowth tick (js/sim/vegetationGrowth.js): the diamond row spans, the land-fallback walk
// over the citizen routing grid, and one tick on a small synthetic map with a tree, a marsh tile and a woodcutter.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  createVegetationState, routeFindLandFallback, stepVegetationGrowth, vegetationRows,
} from "../js/sim/vegetationGrowth.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/** Builds a routing object with every tile open (cost 0) and no fighting. @returns {Object} routing grids */
function openRouting() {
  return { citizen: new Int8Array(MAP_SIDE * MAP_SIDE), terrain: new Uint32Array(MAP_SIDE * MAP_SIDE), blocked: new Set() };
}

test("diamond rows cover the playable map with one span per row", () => {
  const rows = vegetationRows(4, 4);
  assert.equal(rows.length, 4);
  const total = rows.reduce((sum, row) => sum + row.length, 0);
  assert.ok(total > 0);
  assert.deepEqual(rows[0], { start: 113 + 112 * MAP_SIDE, length: 2 });
});

test("land-fallback walk finds a target over open ground and misses a wall of blocked tiles", () => {
  const routing = openRouting();
  const targets = Int32Array.from([gridIndex(5, 5)]);
  assert.equal(routeFindLandFallback(routing, 2, 2, targets, 0, 1), true);
  for (let x = 0; x < MAP_SIDE; x += 1) routing.citizen[gridIndex(x, 3)] = -1;
  assert.equal(routeFindLandFallback(routing, 2, 2, targets, 0, 1), false);
});

test("a tick grows a tree tile and records the woodcutter's tree search", () => {
  const grids = {
    terrain: new Uint32Array(MAP_SIDE * MAP_SIDE), variation: new Uint8Array(MAP_SIDE * MAP_SIDE).fill(255),
    citizenRouting: new Int8Array(MAP_SIDE * MAP_SIDE), images: new Uint32Array(MAP_SIDE * MAP_SIDE).fill(77),
    random: new Uint8Array(MAP_SIDE * MAP_SIDE), fertility: new Uint8Array(MAP_SIDE * MAP_SIDE),
  };
  const tree = gridIndex(100, 100);
  grids.terrain[tree] = 1;
  grids.variation[tree] = 10;
  const buildings = [];
  buildings[1] = {
    state: BuildingState.InUse, numWorkers: 2, buildingType: BuildingType.WoodCutter, roadAccessX: 99, roadAccessY: 100,
  };
  let seed = 7;
  const rng = { advance: () => { seed = (seed * 31 + 11) % 32768; return { random1_15Bit: seed }; } };
  const state = {
    grids, buildings, highestBuildingId: 1, rng, walkers: [], mapWidth: MAP_SIDE, mapHeight: MAP_SIDE,
    city: { templeComplexPlaced: 0 },
  };
  stepVegetationGrowth(state);
  assert.ok(grids.variation[tree] > 10, "tree grew");
  assert.equal(typeof state.treesFound, "boolean");
  assert.equal(state.vegetation.waterPresent, true);
  assert.ok(createVegetationState().candidates.length === 4000);
  assert.notEqual(grids.images[tree], 77, "the grown tree takes its vegetation image again");
});

/** Builds a one-tree map with a woodcutter and a fixed roll of zero, for the saved rate tests. @returns {Object} state */
function rateState(vegetationRates) {
  const grids = {
    terrain: new Uint32Array(MAP_SIDE * MAP_SIDE), variation: new Uint8Array(MAP_SIDE * MAP_SIDE).fill(255),
    citizenRouting: new Int8Array(MAP_SIDE * MAP_SIDE), images: new Uint32Array(MAP_SIDE * MAP_SIDE),
    random: new Uint8Array(MAP_SIDE * MAP_SIDE), fertility: new Uint8Array(MAP_SIDE * MAP_SIDE),
  };
  grids.terrain[gridIndex(100, 100)] = 1;
  grids.variation[gridIndex(100, 100)] = 10;
  const rng = { advance: () => ({ random1_15Bit: 0 }) };
  return { grids, buildings: [], rng, walkers: [], mapWidth: MAP_SIDE, mapHeight: MAP_SIDE, city: { templeComplexPlaced: 0 },
    vegetationRates };
}

test("saved vegetation rates replace the defaults of the growth", () => {
  const withDefaults = rateState(undefined);
  stepVegetationGrowth(withDefaults);
  assert.equal(withDefaults.grids.variation[gridIndex(100, 100)], 10 + 35, "default water base 35 with a roll of 0");
  const saved = rateState({ landBase: 0, waterBase: 0, landExtra: 0, waterExtra: 0 });
  stepVegetationGrowth(saved);
  assert.equal(saved.grids.variation[gridIndex(100, 100)], 10, "saved zero rates leave the tree unchanged");
});
