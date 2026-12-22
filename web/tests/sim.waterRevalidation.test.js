// Tests of the water revalidation (waterRevalidation.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { rebuildFertility, revalidateWaterImages } from "../js/sim/waterRevalidation.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/**
 * A 40x40 map at the grid origin with a water column at map column 10.
 * @returns {Object} city state
 */
function waterState() {
  const cells = MAP_SIDE * MAP_SIDE;
  const terrain = new Uint32Array(cells);
  for (let y = 0; y < 40; y++) terrain[y * MAP_SIDE + 10] = 4;
  return { grids: { terrain, fertility: new Uint8Array(cells) }, gridStart: 0, mapWidth: 40, mapHeight: 40, scenarioMetadata: null };
}

test("fertility falls with the distance from water and water tiles have none", () => {
  const state = waterState();
  rebuildFertility(state, 0, 0, 39, 39);
  const { terrain, fertility } = state.grids;
  const at = (x) => 20 * MAP_SIDE + x;
  assert.equal(fertility[at(10)], 0);
  assert.equal(terrain[at(10)] & 128, 0);
  // Climate 0 searches 46 tiles: within the first 34 the fertility is full scale (distance 0 after the threshold).
  assert.equal(terrain[at(11)] & 128, 128);
  assert.equal(fertility[at(11)], 95);
  assert.equal(fertility[at(30)], 95);
});

test("the revalidation leaves a plain map unchanged apart from the fertility", () => {
  const state = waterState();
  let refreshed = 0;
  state.surfaceRefresh = () => { refreshed++; };
  const before = state.grids.terrain.slice();
  revalidateWaterImages(state);
  assert.equal(refreshed, 0);
  for (let i = 0; i < before.length; i++) {
    if ((before[i] & ~128) !== (state.grids.terrain[i] & ~128 & ~67108864)) assert.fail(`terrain ${i}`);
  }
});
