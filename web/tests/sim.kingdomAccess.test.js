/** Tests of the kingdom access (sim/kingdomAccess.js): the entry flood, house road access and the undo of houses. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateKingdomAccess, floodKingdomDistance, EMPTY_HOUSE_FAILURE_LIMIT } from "../js/sim/kingdomAccess.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { TERRAIN_ROAD } from "../js/sim/roadNetworks.js";

const SIDE = 228;

/**
 * Builds a city with a road row at y 5 (x 1 to 10), an isolated road at y 15 (x 1 to 3), the kingdom entry at (1, 5)
 * and the exit at (10, 5).
 * @param {Object[]} buildings building records placed after the empty slot 0
 * @returns {Object} city state
 */
function kingdomState(buildings) {
  const terrain = new Uint32Array(SIDE * SIDE);
  for (let x = 1; x <= 10; x += 1) terrain[5 * SIDE + x] = TERRAIN_ROAD;
  for (let x = 1; x <= 3; x += 1) terrain[15 * SIDE + x] = TERRAIN_ROAD;
  const city = { kingdomEntryX: 1, kingdomEntryY: 5, kingdomExitTile: 5 * SIDE + 10 };
  const citizenRouting = new Int8Array(SIDE * SIDE).fill(-1);
  for (let i = 0; i < terrain.length; i += 1) if (terrain[i] === TERRAIN_ROAD) citizenRouting[i] = 0;
  return {
    city, grids: { terrain, citizenRouting }, mapOrigin: 0, mapWidth: 20, mapHeight: 20, buildings: [null, ...buildings],
  };
}

/**
 * Removes the road of the entry row at one x in both the terrain and the citizen routing grid.
 * @param {Object} state city state from kingdomState
 * @param {number} x column of the road tile to remove
 * @returns {void}
 */
function cutRoadAt(state, x) {
  state.grids.terrain[5 * SIDE + x] = 0;
  state.grids.citizenRouting[5 * SIDE + x] = -1;
}

test("without the citizen routing grid the step leaves houses alone", () => {
  const lone = house(8, 10);
  const state = kingdomState([lone]);
  delete state.grids.citizenRouting;
  for (let i = 0; i < 9; i += 1) updateKingdomAccess(state);
  assert.equal(lone.state, BuildingState.InUse);
  assert.equal(lone.accessFailureTicks, 0);
});

/**
 * Builds a house record.
 * @param {number} x footprint x
 * @param {number} y footprint y
 * @param {number} [type] building type
 * @returns {Object} house record in use
 */
function house(x, y, type = BuildingType.HouseCrudeHut) {
  return {
    state: BuildingState.InUse, houseSize: 1, size: 1, x, y, buildingType: type, housePopulation: 0,
    gridOffset: y * SIDE + x, distanceFromEntry: 0, accessFailureTicks: 0,
  };
}

test("the entry flood gives distance 1 at the entry and counts steps along the road", () => {
  const state = kingdomState([]);
  const distance = new Uint32Array(state.grids.terrain.length);
  floodKingdomDistance(state.grids, distance, 5 * SIDE + 1);
  assert.equal(distance[5 * SIDE + 1], 1);
  assert.equal(distance[5 * SIDE + 10], 10);
  assert.equal(distance[15 * SIDE + 1], 0);
});

test("a house on the connected road takes its distance from the entry", () => {
  const home = house(3, 4);
  const state = kingdomState([home]);
  updateKingdomAccess(state);
  assert.ok(home.distanceFromEntry > 0);
  assert.equal(home.accessFailureTicks, 0);
  assert.equal(home.state, BuildingState.InUse);
});

test("an empty crude hut on a disconnected road is undone after the failure limit", () => {
  const hut = house(2, 13);
  const state = kingdomState([hut]);
  for (let i = 0; i < EMPTY_HOUSE_FAILURE_LIMIT; i += 1) updateKingdomAccess(state);
  assert.equal(hut.distanceFromEntry, 0);
  assert.equal(hut.state, BuildingState.InUse);
  updateKingdomAccess(state);
  assert.equal(hut.state, BuildingState.Undo);
});

test("a house without any road in reach counts failures and is undone after five checks", () => {
  const lone = house(8, 10);
  const state = kingdomState([lone]);
  for (let i = 0; i < 5; i += 1) updateKingdomAccess(state);
  assert.equal(lone.accessFailureTicks, 5);
  assert.equal(lone.state, BuildingState.Undo);
});

test("a cut-off exit without a repair hook leaves the buildings unchanged", () => {
  const state = kingdomState([]);
  cutRoadAt(state, 6);
  const before = state.buildings.length;
  updateKingdomAccess(state);
  assert.equal(state.buildings.length, before);
});

test("the repair hook runs up to fifteen times when the exit stays cut off", () => {
  const state = kingdomState([]);
  cutRoadAt(state, 6);
  let repairs = 0;
  let removed = 0;
  state.kingdomHooks = {
    repairRoute: () => { repairs += 1; },
    removeHighestBuilding: () => { removed += 1; },
  };
  updateKingdomAccess(state);
  assert.equal(repairs, 15);
  assert.equal(removed, 1);
});

test("a missing kingdom entry does nothing", () => {
  const state = kingdomState([house(3, 4)]);
  delete state.city.kingdomEntryX;
  updateKingdomAccess(state);
  assert.equal(state.buildings[1].distanceFromEntry, 0);
});
