// Tests of the city-wide building links (buildingLinks.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { recordPlacedBuilding, releaseBuildingLinks } from "../js/sim/buildingLinks.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * A city with one record of the given type.
 * @param {number} type BuildingType value
 * @returns {Object} the state
 */
function cityWith(type) {
  const buildings = Array.from({ length: 4 }, (_, id) => ({ id, state: BuildingState.Unused }));
  buildings[2] = { id: 2, state: BuildingState.InUse, buildingType: type, x: 30, y: 31, gridOffset: 7098 };
  const city = { palacePlaced: 0, palaceGridOffset: 0, mansionPlaced: 0, monumentBuildingIds: [0, 2, 0], monumentDefinitionIds: [0, 20, 0] };
  return { buildings, city, cities: [city], currentCity: 0, storages: [], ferryQueues: [], repairQueue: [] };
}

test("a palace is recorded when placed and released when freed", () => {
  const state = cityWith(BuildingType.CityPalace);
  recordPlacedBuilding(state, 2);
  assert.deepEqual([state.city.palacePlaced, state.city.palaceBuildingId, state.city.palaceX, state.city.palaceY, state.city.palaceGridOffset], [1, 2, 30, 31, 7098]);
  releaseBuildingLinks(state, 2);
  assert.deepEqual([state.city.palacePlaced, state.city.palaceGridOffset], [0, 0]);
});

test("a mansion sets and clears the mansion flag and a monument frees its goal slot", () => {
  const mansion = cityWith(BuildingType.FamilyMansion);
  recordPlacedBuilding(mansion, 2);
  assert.equal(mansion.city.mansionPlaced, 1);
  releaseBuildingLinks(mansion, 2);
  assert.equal(mansion.city.mansionPlaced, 0);
  const obelisk = cityWith(BuildingType.SmallObelisk);
  releaseBuildingLinks(obelisk, 2);
  assert.deepEqual(obelisk.city.monumentBuildingIds, [0, 0, 0]);
  assert.deepEqual(obelisk.city.monumentDefinitionIds, [0, 0, 0]);
});
