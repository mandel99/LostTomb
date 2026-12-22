// Tests of the monument goal slots (monumentSlots.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { rebuildMonumentSlots, monumentDefinitionForBuilding } from "../js/sim/monumentSlots.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * A city with free records and the given goals.
 * @param {number[]} goals goal definition ids
 * @returns {Object} the state
 */
function cityWith(goals) {
  return {
    buildings: Array.from({ length: 700 }, (_, id) => ({ id, state: BuildingState.Unused })),
    highestBuildingId: 0, goalDefinitionIds: goals, pyramidStyle: 4,
    city: { monumentDefinitionIds: [9, 9, 9], monumentBuildingIds: [9, 9, 9] },
  };
}

test("an obelisk and a pyramid fill the goal slots that name their definitions", () => {
  const state = cityWith([22, 14, 23]);
  state.buildings[3] = { id: 3, state: BuildingState.Created, buildingType: BuildingType.LargeObelisk };
  state.buildings[10] = { id: 10, state: BuildingState.InUse, buildingType: BuildingType.Pyramid, pyramidSizeVariant: 1 };
  // Records inside the pyramid's 36 parts are skipped.
  state.buildings[20] = { id: 20, state: BuildingState.InUse, buildingType: BuildingType.SmallObelisk };
  state.highestBuildingId = 20;
  assert.equal(monumentDefinitionForBuilding(state, 10), 14);
  rebuildMonumentSlots(state);
  assert.deepEqual(state.city.monumentDefinitionIds, [0, 14, 23]);
  assert.deepEqual(state.city.monumentBuildingIds, [0, 10, 3]);
});

test("a mausoleum takes the row of the scenario's mausoleum size and a second sphinx part is ignored", () => {
  const state = cityWith([26, 21, 0]);
  state.buildings[1] = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.Sphinx, prevPartBuildingId: 0 };
  state.buildings[2] = { id: 2, state: BuildingState.InUse, buildingType: BuildingType.Sphinx, prevPartBuildingId: 1 };
  state.buildings[5] = { id: 5, state: BuildingState.InUse, buildingType: BuildingType.Mausoleum };
  state.buildings[6] = { id: 6, state: BuildingState.InUse, buildingType: BuildingType.Mausoleum, serialNumber: -1 };
  state.highestBuildingId = 6;
  rebuildMonumentSlots(state);
  assert.deepEqual(state.city.monumentDefinitionIds, [26, 21, 0]);
  assert.deepEqual(state.city.monumentBuildingIds, [5, 1, 0]);
});
