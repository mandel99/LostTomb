import test from "node:test";
import assert from "node:assert/strict";
import { addHeat } from "../js/sim/cellHeat.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * Builds a small city state with one building on the cell at the grid origin plus one column.
 * @param {number} type building type
 * @returns {Object} city state
 */
function makeState(type) {
  const size = 228 * 4;
  const state = {
    gridStart: 0, mapOrigin: 0, difficulty: 2,
    grids: { terrain: new Uint32Array(size), buildingIds: new Int16Array(size), images: new Int16Array(size), footprints: new Uint8Array(size), edges: new Uint8Array(size), random: new Uint8Array(size), heat: new Int16Array(size) },
    city: { treasury: 1000, personalSavings: 1000 },
    buildings: [null, { id: 1, state: BuildingState.InUse, buildingType: type, x: 1, y: 1, size: 1, moneyValue: 500, prevPartBuildingId: 0, nextPartBuildingId: 0 }],
  };
  state.grids.buildingIds[229 + 0] = 1;
  state.buildings[1].gridOffset = 229;
  state.grids.buildingIds[229] = 1;
  return state;
}

test("heat below the threshold keeps the building", () => {
  const state = makeState(BuildingType.HouseCrudeHut);
  for (let i = 0; i < 10; i += 1) addHeat(state, 229, 10);
  assert.equal(state.grids.heat[229], 10);
  assert.equal(state.buildings[1].state, BuildingState.InUse);
});

test("heat above the threshold collapses the building", () => {
  const state = makeState(BuildingType.Granary ?? BuildingType.Well + 1);
  for (let i = 0; i < 11; i += 1) addHeat(state, 229, 10);
  assert.equal(state.buildings[1].state, BuildingState.Rubble);
  assert.equal(state.city.collapseCount, 1);
});

test("the theft count of a collapsed treasury building stays a signed 16-bit value", () => {
  const state = makeState(BuildingType.TaxCollector);
  state.city.robberyCount = 32767;
  for (let i = 0; i < 11; i += 1) addHeat(state, 229, 10);
  assert.equal(state.buildings[1].state, BuildingState.Rubble);
  assert.equal(state.city.robberyCount, -32768);
});
