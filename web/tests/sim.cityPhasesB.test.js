// Tests for the ported city tick phases, part B (js/sim/cityPhasesB.js), on small hand-built states.
import { test } from "node:test";
import assert from "node:assert/strict";
import * as phasesB from "../js/sim/cityPhasesB.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Grid stride of the native map (228 cells per row). */
const STRIDE = 228;
/** Terrain flag of a road tile (TerrainFlag.road in cityRenderer.js). */
const ROAD = 64;
/** Terrain flag of irrigated land (TerrainFlagIrrigated). */
const IRRIGATED = 2 ** 24;

/**
 * Builds a state with a 228-wide tile grid, a building table and two city records.
 * @param {number} [count=12] building table length
 * @returns {Object} the state
 */
function makeState(count = 12) {
  const buildings = Array.from({ length: count }, () => ({
    state: BuildingState.Unused, buildingType: 0, subtype: 0, x: 0, y: 0, size: 1, houseSize: 0,
    housePopulation: 0, houseWaterService: 0, hasWellAccess: 0, waterAccessState: 0, hasRoadAccess: 0,
    storedAmount: 0, secondaryResourceModel: 0, secondaryInputStock: 0, prevPartBuildingId: 0,
    jugglerShowDays: 0, musicianShowDays: 0, dancerShowDays: 0, houseEntertainment: 0, houseGodCount: 0,
    houseEducationLevel: 0, houseHealthLevel: 0,
  }));
  const cityRecord = () => ({
    playerActive: 0, population: 0, festivalSizeChoice: 0, resourcesStored: Array(36).fill(0),
    workshopStock: Array(40).fill(0), workshopSpace: Array(40).fill(0), storageSpace: Array(36).fill(0),
    venueShows: Array(8).fill(0), festivalCosts: [0, 0, 0],
  });
  const cities = [cityRecord(), cityRecord()];
  return {
    buildings, cities, city: cities[0], mapWidth: 20, mapHeight: 20, mapOrigin: 0,
    grids: { terrain: new Uint32Array(STRIDE * STRIDE), buildingIds: new Uint16Array(STRIDE * STRIDE) },
  };
}

/**
 * Puts a building record in use.
 * @param {Object} state state with buildings
 * @param {number} id building id
 * @param {Object} fields fields to set
 * @returns {void}
 */
function place(state, id, fields) {
  Object.assign(state.buildings[id], { state: BuildingState.InUse, size: 1 }, fields);
}

test("module exports one function per ported step", () => {
  assert.deepEqual(Object.keys(phasesB).sort(), [
    "stepEntertainment", "stepHighestIds", "stepWarehouseStock", "stepWaterAccess", "stepWorkshopStock",
    "workshopCapacity",
  ]);
});

test("highest id is the last building record that is not unused", () => {
  const state = makeState(10);
  place(state, 3, {});
  place(state, 7, {});
  state.buildings[8].state = BuildingState.Unused;
  phasesB.stepHighestIds(state);
  assert.equal(state.highestBuildingId, 7);
  state.buildings[7].state = BuildingState.DeletedByGame;
  phasesB.stepHighestIds(state);
  assert.equal(state.highestBuildingId, 7);
});

test("water access: houses take their service, a well marks the square around it, irrigated farms count", () => {
  const state = makeState();
  place(state, 2, { houseSize: 2, housePopulation: 5, houseWaterService: 1, hasWellAccess: 1 });
  place(state, 3, { buildingType: BuildingType.Well, x: 10, y: 10 });
  place(state, 4, { houseSize: 1, housePopulation: 3, x: 11, y: 11, waterAccessState: 0, hasWellAccess: 0 });
  place(state, 5, { buildingType: 100, x: 5, y: 5 });
  place(state, 6, { buildingType: 100, x: 7, y: 7 });
  state.grids.terrain[5 * STRIDE + 5] = IRRIGATED;
  state.grids.buildingIds[11 * STRIDE + 11] = 4;
  phasesB.stepWaterAccess(state);
  assert.equal(state.buildings[2].waterAccessState, 1);
  assert.equal(state.buildings[4].hasWellAccess, 1, "well radius 2 reaches the house at (11, 11)");
  assert.equal(state.buildings[5].waterAccessState, 1, "irrigated square waters the farm");
  assert.equal(state.buildings[6].waterAccessState, 0, "dry square leaves the farm unwatered");
});

test("workshop stock is rebuilt only when player two is active and counts roads", () => {
  const state = makeState();
  place(state, 4, { buildingType: BuildingType.Brewery, subtype: 2, storedAmount: 30, x: 4, y: 4 });
  state.grids.terrain[4 * STRIDE + 5] = ROAD;
  state.cities[0].workshopStock[2] = 9;
  phasesB.stepWorkshopStock(state);
  assert.equal(state.cities[1].workshopStock[2], 0, "inactive second slot leaves the table to the first");
  assert.equal(state.cities[0].workshopStock[2], 9);
  state.cities[1].playerActive = 1;
  phasesB.stepWorkshopStock(state);
  assert.equal(state.cities[1].workshopStock[2], 30);
  assert.equal(state.cities[1].workshopSpace[2], 170, "workshop capacity 200 minus the stock");
  assert.equal(state.buildings[4].hasRoadAccess, 1);
});

test("workshop without a road adds nothing", () => {
  const state = makeState();
  place(state, 4, { buildingType: BuildingType.Brewery, subtype: 2, storedAmount: 30, x: 4, y: 4 });
  state.cities[1].playerActive = 1;
  phasesB.stepWorkshopStock(state);
  assert.equal(state.cities[1].workshopStock[2], 0);
  assert.equal(state.buildings[4].hasRoadAccess, 0);
});

test("warehouse rooms add capacity and stock through their yard", () => {
  const state = makeState();
  place(state, 2, { buildingType: BuildingType.StorageYard, x: 4, y: 4 });
  place(state, 3, { buildingType: BuildingType.StorageRoom, subtype: 0, prevPartBuildingId: 2 });
  place(state, 4, { buildingType: BuildingType.StorageRoom, subtype: 5, storedAmount: 100, prevPartBuildingId: 2 });
  place(state, 6, { buildingType: BuildingType.StorageRoom, subtype: 5, storedAmount: 50, prevPartBuildingId: 9 });
  state.grids.terrain[4 * STRIDE + 5] = ROAD;
  state.cities[1].playerActive = 1;
  phasesB.stepWarehouseStock(state);
  const city = state.cities[1];
  assert.equal(city.storageSpace[0], 400);
  assert.equal(city.storageSpace[5], 300);
  assert.equal(city.resourcesStored[5], 100, "the room without a yard adds nothing");
  assert.equal(state.buildings[2].hasRoadAccess, 1);
});

test("entertainment: house averages, venue shows, advice mode and festival costs", () => {
  const state = makeState();
  state.city.population = 600;
  state.city.festivalSizeChoice = 3;
  place(state, 1, { houseSize: 1, housePopulation: 5, houseEntertainment: 4, houseGodCount: 1, houseEducationLevel: 3 });
  place(state, 2, { houseSize: 1, housePopulation: 5, houseEntertainment: 2, houseGodCount: 2, houseEducationLevel: 3 });
  place(state, 5, { buildingType: BuildingType.Booth });
  place(state, 6, { buildingType: BuildingType.Bandstand, jugglerShowDays: 1 });
  place(state, 7, { buildingType: BuildingType.Zoo });
  phasesB.stepEntertainment(state);
  const city = state.city;
  assert.equal(city.averageEntertainment, 3);
  assert.equal(city.averageReligion, 1, "1.5 truncates to 1");
  assert.equal(city.averageEducation, 3);
  assert.deepEqual(city.venueShows.slice(0, 4), [1, 1, 0, 2]);
  assert.equal(city.festivalSquareNoShows, 100);
  assert.equal(city.entertainmentAdviceMode, 5, "the zoo has the most no-show weight");
  assert.deepEqual(city.festivalCosts, [40, 80, 160]);
  assert.equal(city.festivalGrandBeer, 200);
  assert.equal(city.festivalGrandUnavailable, 1);
  assert.equal(city.festivalSizeChoice, 2, "grand festival falls back to large without beer");
});

test("the highest id step raises the highest id the city ever had and never lowers it", () => {
  const state = makeState(10);
  place(state, 6, {});
  state.highestBuildingEver = 4;
  phasesB.stepHighestIds(state);
  assert.equal(state.highestBuildingEver, 6);
  state.buildings[6].state = BuildingState.Unused;
  phasesB.stepHighestIds(state);
  assert.equal(state.highestBuildingEver, 6);
});
