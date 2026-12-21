// Tests for the building count rebuild (js/sim/cultureCoverage.js countActiveBuildings, native CityRebuildBuildingCounts).
import { test } from "node:test";
import assert from "node:assert/strict";
import { countActiveBuildings } from "../js/sim/cultureCoverage.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/**
 * City state with the given buildings at ids 1 and up.
 * @param {Array<Object>} list building field overrides
 * @returns {Object} city state
 */
function makeState(list) {
  return {
    buildings: [null, ...list.map((b, i) => ({ id: i + 1, state: BuildingState.InUse, prevPartBuildingId: 0, numWorkers: 1, ...b }))],
    walkers: [],
    city: {},
  };
}

test("a bandstand counts as a booth and a bandstand, and its show days count down", () => {
  const state = makeState([{ buildingType: BuildingType.Bandstand, jugglerShowDays: 3, musicianShowDays: 1 }]);
  countActiveBuildings(state);
  assert.equal(state.activeBuildings[BuildingType.Booth], 1);
  assert.equal(state.activeBuildings[BuildingType.Bandstand], 1);
  assert.equal(state.totalBuildings[BuildingType.Bandstand], 1);
  const bandstand = state.buildings[1];
  assert.equal(bandstand.jugglerShowDays, 2);
  assert.equal(bandstand.musicianShowDays, 0);
  assert.equal(bandstand.activeShowCount, 2);
});

test("a non-root bandstand part is not counted as active", () => {
  const state = makeState([{ buildingType: BuildingType.Bandstand }, { buildingType: BuildingType.Bandstand, prevPartBuildingId: 1 }]);
  countActiveBuildings(state);
  assert.equal(state.activeBuildings[BuildingType.Bandstand], 1);
  assert.equal(state.totalBuildings[BuildingType.Bandstand], 2);
});

test("a staffed fishing wharf without a boat is counted on the city record and in service slot seven", () => {
  const state = makeState([{ buildingType: BuildingType.FishingWharf, boatWalkerId: 0 }]);
  countActiveBuildings(state);
  assert.equal(state.city.staffedFishingWharves, 1);
  assert.equal(state.city.fishingWharvesWithoutBoat, 1);
  assert.equal(state.serviceActives[7], 1);
});

test("a dead immigrant link is cleared and the docks are listed", () => {
  const state = makeState([{ buildingType: BuildingType.Dock, farmWaterAccess: 1, immigrantWalkerId: 4 }]);
  countActiveBuildings(state);
  assert.equal(state.city.dockBuildingIds[0], 1);
  assert.equal(state.totalBuildings[BuildingType.Dock], 1);
  assert.equal(state.buildings[1].immigrantWalkerId, 0);
});
