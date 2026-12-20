// Tests for the native citizen routing grid (js/sim/routingGrids.js): the cost of open, road, blocked and building tiles.
import { test } from "node:test";
import assert from "node:assert/strict";
import { buildCitizenRouting, citizenCostAt } from "../js/sim/routingGrids.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Terrain flags of the fixtures (native TerrainFlags.h). */
const ROAD = 64;
const WATER = 4;
const FLOODPLAIN = 65536;
const TREE = 1;
const RUBBLE = 4096;
const ACCESS_RAMP = 1024;
const ROCK = 2;

/**
 * Builds a fixture city state whose terrain is all clear land except the given tiles.
 * @param {Object<number, number>} flags terrain flags by grid index
 * @returns {Object} city state with grids
 */
function fixture(flags) {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (const [index, value] of Object.entries(flags)) terrain[Number(index)] = value >>> 0;
  return {
    grids: { terrain, buildingIds: new Int16Array(terrain.length) },
    buildings: [],
    mapOrigin: 0,
    mapWidth: MAP_SIDE,
    mapHeight: MAP_SIDE,
  };
}

test("a road tile costs 0 and a clear tile costs 4", () => {
  const state = fixture({ 10: ROAD });
  assert.equal(citizenCostAt(state, 10), 0);
  assert.equal(citizenCostAt(state, 11), 4);
});

test("ramps and rubble cost 2, trees cost 4", () => {
  const state = fixture({ 1: ACCESS_RAMP, 2: RUBBLE, 3: TREE });
  assert.equal(citizenCostAt(state, 1), 2);
  assert.equal(citizenCostAt(state, 2), 2);
  assert.equal(citizenCostAt(state, 3), 4);
});

test("water on floodplain is blocked; rock is blocked", () => {
  const state = fixture({ 5: WATER | FLOODPLAIN, 6: ROCK });
  assert.equal(citizenCostAt(state, 5), -1);
  assert.equal(citizenCostAt(state, 6), -1);
});

test("the built grid holds 0 on road tiles and 4 on clear tiles", () => {
  const state = fixture({ 7: ROAD });
  const grid = buildCitizenRouting(state);
  assert.equal(grid.length, MAP_SIDE * MAP_SIDE);
  assert.equal(grid[7], 0);
  assert.equal(grid[8], 4);
  assert.equal(state.grids.citizenRouting, grid);
});
