// Tests of the fertility region, ring terrain score, dune tile and terrain target ports (game/map fertility and
// vegetation sources).
import { test } from "node:test";
import assert from "node:assert/strict";
import { x87TruncatedProduct } from "../js/sim/x87Product.js";
import { ringTerrainScore } from "../js/sim/desirability.js";
import { refreshFertilityAll, refreshFertilityRegion } from "../js/sim/waterRevalidation.js";
import { setDuneImage } from "../js/sim/surfaceImages.js";
import { findTerrainTarget } from "../js/sim/vegetationGrowth.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

const TERRAIN_MEADOW = 2048;
const TERRAIN_TREE = 1;
const TERRAIN_MARSHLAND = 262144;
const TERRAIN_FLOODPLAIN = 65536;
const TERRAIN_DUNE = 33554432;

/**
 * A 40 by 40 map at the grid origin with empty grids.
 * @returns {Object} city state with grids
 */
function mapState() {
  const cells = MAP_SIDE * MAP_SIDE;
  return {
    mapWidth: 40, mapHeight: 40, gridStart: 0,
    grids: {
      terrain: new Uint32Array(cells), fertility: new Uint8Array(cells), images: new Uint32Array(cells),
      footprints: new Uint8Array(cells), edges: new Uint8Array(cells), random: new Uint8Array(cells),
      variation: new Uint8Array(cells).fill(255), citizenRouting: new Int8Array(cells),
      walkerIds: new Int16Array(cells),
    },
    walkers: [{ type: 0 }],
    flood: { lists: [] },
  };
}

/**
 * A full-grid state for the vegetation search: the rows of the search are absolute grid rows and columns.
 * @returns {Object} city state with grids over the whole grid
 */
function gridState() {
  const state = mapState();
  state.mapWidth = MAP_SIDE;
  state.mapHeight = MAP_SIDE;
  return state;
}

test("x87 truncation keeps the native extended-precision result", () => {
  assert.equal(x87TruncatedProduct(12, 0.08333333333333333, 99), 98);
  assert.equal(x87TruncatedProduct(100, 0.11, 1), 11);
  assert.equal(x87TruncatedProduct(3, 0.03333333333333333, 99), 9);
  assert.equal(x87TruncatedProduct(-3, 0.03333333333333333, 99), -9);
});

test("ring terrain score is 100 inside uniform meadow and 0 without it", () => {
  const cells = MAP_SIDE * MAP_SIDE;
  const terrain = new Uint32Array(cells).fill(TERRAIN_MEADOW);
  const map = { origin: 0, width: 40, height: 40 };
  assert.equal(ringTerrainScore(terrain, map, 10, 10, 4, TERRAIN_MEADOW), 100);
  assert.equal(ringTerrainScore(new Uint32Array(cells), map, 10, 10, 4, TERRAIN_MEADOW), 0);
  assert.equal(ringTerrainScore(terrain, map, 10, 10, 0, TERRAIN_MEADOW), 0);
});

test("fertility region gives floodplain depth and meadow image fertility", () => {
  const state = mapState();
  const tile = 5 * MAP_SIDE + 5;
  state.grids.terrain[tile] = TERRAIN_FLOODPLAIN;
  state.flood.lists = [{ tiles: [{ gridOffset: tile, x: 5, y: 5, depth: 3, isFloodplain: true }] }];
  for (let y = 10; y <= 20; y++) for (let x = 10; x <= 20; x++) state.grids.terrain[y * MAP_SIDE + x] = TERRAIN_MEADOW;
  const calls = [];
  refreshFertilityRegion(state, 0, 0, 39, 39, true, {
    imageBase: 1000, refreshSurface: (s, rect, meadow) => calls.push({ rect, meadow }),
  });
  assert.equal(state.grids.fertility[tile], 9);
  const centre = 15 * MAP_SIDE + 15;
  assert.equal(state.grids.images[centre], 1011);
  assert.equal(state.grids.fertility[centre], 98);
  assert.deepEqual(calls, [{ rect: { left: 0, top: 0, right: 39, bottom: 39 }, meadow: true }]);
});

test("refreshFertilityAll runs the whole map with the meadow pass on", () => {
  const state = mapState();
  const calls = [];
  refreshFertilityAll(state, { refreshSurface: (s, rect, meadow) => calls.push(meadow) });
  assert.deepEqual(calls, [true]);
});

test("dune tile takes its image and the dune bit in mode one", () => {
  const state = mapState();
  const index = 7 * MAP_SIDE + 8;
  state.grids.random[index] = 13;
  state.grids.footprints[index] = 255;
  setDuneImage(state.grids, null, 8, 7, 1);
  assert.equal((state.grids.terrain[index] & TERRAIN_DUNE) !== 0, true);
  assert.equal(state.grids.images[index], 5);
  assert.equal(state.grids.footprints[index], 240);
  assert.equal(state.grids.edges[index], 64);
  state.grids.terrain[index] = TERRAIN_DUNE | TERRAIN_TREE;
  setDuneImage(state.grids, null, 8, 7, 0);
  assert.equal(state.grids.terrain[index], TERRAIN_DUNE);
});

test("terrain target finds a reachable tree and clears the flag when none is reachable", () => {
  const state = gridState();
  state.treesFound = true;
  state.reedsFound = false;
  const tree = 110 * MAP_SIDE + 110;
  state.grids.terrain[tree] = TERRAIN_TREE;
  assert.deepEqual(findTerrainTarget(state, 100, 100, TERRAIN_TREE), { x: 110, y: 110 });
  state.walkers = [{ type: 0 }, { type: 75 }];
  state.grids.walkerIds[tree] = 1;
  state.treesFound = true;
  assert.equal(findTerrainTarget(state, 100, 100, TERRAIN_TREE), null);
  assert.equal(state.treesFound, false);
});

test("reed search needs eight marshland neighbours", () => {
  const state = gridState();
  state.reedsFound = true;
  const reed = 110 * MAP_SIDE + 110;
  state.grids.terrain[reed] = TERRAIN_MARSHLAND;
  assert.equal(findTerrainTarget(state, 100, 100, TERRAIN_MARSHLAND), null);
  assert.equal(state.reedsFound, false);
});
