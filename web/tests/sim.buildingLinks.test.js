// Tests of the city-wide building links (buildingLinks.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { recordPlacedBuilding, releaseBuildingLinks } from "../js/sim/buildingLinks.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { countedDocks } from "../js/sim/constructionRequirements.js";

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

test("a new dock raises the dock count at once, so the dock limit holds before the next count step", () => {
  const state = cityWith(BuildingType.Dock);
  state.totalBuildings = new Array(237).fill(0);
  state.totalBuildings[BuildingType.Dock] = 9;
  recordPlacedBuilding(state, 2);
  assert.equal(state.totalBuildings[BuildingType.Dock], 10);
  assert.equal(countedDocks(state), 10);
  const upgraded = cityWith(BuildingType.DockUp);
  upgraded.totalBuildings = new Array(237).fill(0);
  recordPlacedBuilding(upgraded, 2);
  assert.equal(upgraded.totalBuildings[BuildingType.Dock], 1, "an upgraded dock counts in the dock slot too");
  const other = cityWith(BuildingType.WarshipWharf);
  other.totalBuildings = new Array(237).fill(0);
  recordPlacedBuilding(other, 2);
  assert.equal(other.totalBuildings[BuildingType.Dock], 0);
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

test("a released ferry queue resumes only the first half of its passengers and frees its slot", async () => {
  const { ferryQueuesRelease } = await import("../js/sim/ferry.js");
  const walkers = Array.from({ length: 6 }, (_, id) => ({ id, actionState: 9, actionStateBeforeWait: 1 }));
  const state = cityWith(BuildingType.FerryLanding);
  Object.assign(state.buildings[2], { ferryQueueId: 1, linkedFerryBuildingId: 0 });
  state.walkers = walkers;
  state.ferryQueues = [null, { state: 1, buildingId: 2, passengers: [1, 2, 3, 4, 5] }];
  ferryQueuesRelease(state, 2);
  assert.deepEqual(walkers.slice(1).map((w) => w.actionState), [1, 1, 1, 9, 9]);
  assert.deepEqual(state.ferryQueues[1].passengers, []);
  releaseBuildingLinks(state, 2);
  assert.equal(state.ferryQueues[1].state, 0);
});

test("the last part of a lighthouse refreshes the whole map and other parts do not (RefreshAfterMonument)", () => {
  const state = cityWith(BuildingType.Lighthouse);
  let refreshes = 0;
  state.surfaceRefresh = () => { refreshes += 1; };
  state.buildings[2].subtype = 0;
  releaseBuildingLinks(state, 2);
  assert.equal(refreshes, 0);
  state.buildings[2].subtype = 1;
  releaseBuildingLinks(state, 2);
  assert.equal(refreshes, 1);
});

test("a freed roadblock redraws the road of its tile (MapRefreshRoadRegion)", () => {
  const state = cityWith(BuildingType.Roadblock);
  const cells = 228 * 228;
  state.gridStart = 0;
  state.grids = { terrain: new Uint32Array(cells), images: new Uint32Array(cells), edges: new Uint8Array(cells),
    buildingIds: new Uint16Array(cells), footprints: new Uint8Array(cells) };
  const index = 31 * 228 + 30;
  state.grids.terrain[index] = 64;
  releaseBuildingLinks(state, 2);
  assert.equal(state.grids.edges[index] & 64, 64, "the road tile is marked for drawing again");
});

test("a warship wharf raises the wharf count when placed and lowers it when its links are released", () => {
  const state = cityWith(BuildingType.WarshipWharf);
  state.warshipWharfCount = 5;
  recordPlacedBuilding(state, 2);
  assert.equal(state.warshipWharfCount, 6);
  releaseBuildingLinks(state, 2);
  assert.equal(state.warshipWharfCount, 5);
  const plain = cityWith(BuildingType.WarshipWharf);
  recordPlacedBuilding(plain, 2);
  releaseBuildingLinks(plain, 2);
  assert.equal(plain.warshipWharfCount, undefined, "a state without the count keeps none");
});

test("a released fort clears its legion and places the other legions at their first soldier on the map", () => {
  const state = cityWith(BuildingType.Fort);
  state.buildings[2].formationId = 1;
  const legion = (fields) => ({ state: 1, isLegion: 1, missileAttackTimeout: 0, x: 5, y: 5, standardWalkerId: 0, memberIds: new Array(16).fill(0), ...fields });
  state.formations = Array.from({ length: 50 }, () => ({ state: 0, isLegion: 0, memberIds: new Array(16).fill(0) }));
  state.formations[1] = legion({ walkerType: 12 });
  state.formations[2] = legion({ walkerType: 11 });
  state.formations[2].memberIds[0] = 3;
  state.walkers = [null, null, null, { id: 3, state: 1, actionState: 12, x: 40, y: 41 }];
  releaseBuildingLinks(state, 2);
  assert.equal(state.formations[1].state, 0, "the legion of the fort is cleared");
  assert.deepEqual([state.formations[2].x, state.formations[2].y], [40, 41], "the legion totals run after the clear");
});
