// Tests for the flood list builder (buildFloodLists in js/sim/floodBuild.js, native FloodsBuild and FloodListInsert).
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { buildFloodLists, floodListsOf } from "../js/sim/floodBuild.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const TERRAIN_WATER = 4;
const TERRAIN_GROUNDWATER = 128;
const TERRAIN_MEADOW = 2048;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_OUTSIDE_MAP = 524288;

/**
 * @param {number} width map width
 * @param {number} height map height
 * @returns {Object} city state with a grid whose border is outside the map and the given tile terrain set by place
 */
function makeState(width = 10, height = 10) {
  const terrain = new Uint32Array(CELLS);
  for (let y = 0; y < MAP_SIDE; y++) {
    for (let x = 0; x < MAP_SIDE; x++) {
      if (x >= width || y >= height) terrain[gridIndex(x, y)] = TERRAIN_OUTSIDE_MAP;
    }
  }
  return { mapWidth: width, mapHeight: height, gridStart: 0, grids: { terrain, random: new Uint8Array(CELLS) } };
}

/**
 * @param {Object} state city state
 * @param {number} x map x
 * @param {number} y map y
 * @param {number} bits terrain bits to set
 * @returns {void}
 */
function place(state, x, y, bits) {
  state.grids.terrain[gridIndex(x, y)] |= bits;
}

test("a lone floodplain tile with no water or floodplain neighbour joins no list", () => {
  const state = makeState();
  place(state, 4, 4, TERRAIN_FLOODPLAIN);
  const { hasFloodplain } = buildFloodLists(state);
  assert.equal(hasFloodplain, false);
  assert.ok(floodListsOf(state).every((list) => list.tiles.length === 0));
});

test("a floodplain tile beside water goes to the last list and gains groundwater, losing meadow", () => {
  const state = makeState();
  place(state, 4, 4, TERRAIN_FLOODPLAIN | TERRAIN_MEADOW);
  place(state, 5, 4, TERRAIN_WATER);
  const { lists, hasFloodplain, progress } = buildFloodLists(state);
  assert.equal(hasFloodplain, true);
  const tile = lists[29].tiles.find((entry) => entry.gridOffset === gridIndex(4, 4));
  assert.ok(tile, "the floodplain tile is in the last list");
  assert.equal(tile.isFloodplain, true);
  assert.equal(tile.depth, 30);
  const terrain = state.grids.terrain[gridIndex(4, 4)];
  assert.equal((terrain & TERRAIN_GROUNDWATER) !== 0, true);
  assert.equal((terrain & TERRAIN_MEADOW) === 0, true);
  assert.equal(progress >= 1, true);
});

test("the water tile beside a last-list tile joins the list one level below", () => {
  const state = makeState();
  place(state, 4, 4, TERRAIN_FLOODPLAIN);
  place(state, 5, 4, TERRAIN_WATER);
  const { lists } = buildFloodLists(state);
  const below = lists[28].tiles.map((entry) => entry.gridOffset);
  assert.ok(below.includes(gridIndex(5, 4)));
  assert.equal(lists[28].tiles.find((entry) => entry.gridOffset === gridIndex(5, 4)).isFloodplain, false);
});

test("tiles in a list are sorted by the random byte of the tile", () => {
  const state = makeState();
  place(state, 4, 4, TERRAIN_FLOODPLAIN);
  place(state, 5, 4, TERRAIN_WATER);
  place(state, 6, 4, TERRAIN_FLOODPLAIN);
  place(state, 6, 5, TERRAIN_WATER);
  for (let i = 0; i < CELLS; i++) state.grids.random[i] = (i * 37) & 255;
  const { lists } = buildFloodLists(state);
  const keys = lists[29].tiles.map((tile) => state.grids.random[tile.gridOffset]);
  assert.ok(keys.length > 1);
  assert.deepEqual(keys, [...keys].sort((a, b) => a - b));
});

test("a map with no floodplain leaves every list empty", () => {
  const state = makeState(3, 3);
  const { lists, progress } = buildFloodLists(state);
  assert.equal(lists.length, 30);
  assert.equal(progress, 0);
  assert.ok(lists.every((list) => list.tiles.length === 0));
});
