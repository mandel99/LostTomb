// Tests for the city state decoder (js/sim/cityState.js) on a real saved game and on synthetic records.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame } from "../js/assets/saveFile.js";
import {
  createCityState, CityField, BuildingField, WalkerField, BuildingState, WalkerState,
  CITY_RECORD_SIZE, BUILDING_RECORD_SIZE, WALKER_RECORD_SIZE, BUILDING_CAPACITY, WALKER_CAPACITY,
} from "../js/sim/cityState.js";

const SAVE_PATH = "Save/00000000.sav";

/** Builds a section with a given byte length, filled by the writer callback. */
function section(length, write) {
  const data = new Uint8Array(length);
  if (write) write(new DataView(data.buffer));
  return { data };
}

/** Builds a 4-byte little-endian section. */
function u32Section(value) {
  return section(4, (v) => v.setUint32(0, value, true));
}

test("createCityState decodes time, treasury and ratings of a real save", (t) => {
  const buffer = gameFile(SAVE_PATH);
  if (!buffer) return t.skip("game save not installed");
  const state = createCityState(parseSaveGame(buffer));
  assert.ok(state.tick >= 0 && state.tick <= 50, `tick ${state.tick}`);
  assert.ok(state.day >= 0 && state.day <= 15, `day ${state.day}`);
  assert.ok(state.month >= 0 && state.month <= 11, `month ${state.month}`);
  assert.equal(state.cities.length, 2);
  const city = state.city;
  assert.equal(typeof city.treasury, "number");
  assert.equal(city.peopleAtAge.length, 100);
  assert.ok(Number.isInteger(city.taxRate));
  assert.ok(Number.isInteger(city.cultureRating) && Number.isInteger(city.kingdomRating));
  assert.equal(state.buildings.length, BUILDING_CAPACITY);
  assert.equal(state.walkers.length, WALKER_CAPACITY);
  assert.ok(Number.isInteger(state.year), "year is a signed value (negative before year 0)");
  for (const b of state.buildings) {
    assert.ok(b.state >= BuildingState.Unused && b.state <= BuildingState.DeletedByPlayer, `building ${b.id} state`);
  }
  for (const w of state.walkers.filter((x) => x.state === WalkerState.Alive).slice(0, 50)) {
    assert.ok(Number.isInteger(w.type) && Number.isInteger(w.x), `walker ${w.id} fields`);
  }
});

test("the house demand counters of the evolve pass sit in the city record", () => {
  /* Counters without a place in the record would be lost by a save (HouseCheckRequirements, CityHousesResetDemands). */
  const offsets = {
    housesMissingWater: 17156, housesMissingWell: 17160, unusedHouseDemand: 17184, housesMissingFood: 17196,
    housesMissingMoreHealth: 17216, housesRequiringDentist: 17220, housesRequiringCourthouse: 17224, housesRequiringHealth: 17228,
    housesMissingSecondLuxury: 18172, housesRequiringMoreCourthouse: 18248, unusedDemandCounters: 17060,
  };
  for (const [name, offset] of Object.entries(offsets)) assert.equal(CityField[name]?.offset, offset, name);
  assert.equal(CityField.unusedDemandCounters.count, 8);
});

test("createCityState reads named fields from synthetic CityRecord bytes", () => {
  const cityBytes = section(CITY_RECORD_SIZE * 2, (v) => {
    const base = CITY_RECORD_SIZE;
    v.setInt32(CityField.treasury.offset, 1234, true);
    v.setInt32(CityField.taxRate.offset, 7, true);
    v.setInt32(CityField.population.offset, 999, true);
    v.setInt32(CityField.cultureRating.offset, -3, true);
    v.setInt32(CityField.kingdomRating.offset, 55, true);
    v.setInt32(base + CityField.treasury.offset, -20, true);
    v.setInt32(base + CityField.prosperityRating.offset, 9, true);
  });
  const parsed = {
    sections: {
      cities: cityBytes,
      currentCity: u32Section(1),
      tickCounter: u32Section(12),
      day: u32Section(3),
      month: u32Section(4),
      year: u32Section(500),
      totalDays: u32Section(70),
    },
  };
  const state = createCityState(parsed);
  assert.equal(state.tick, 12);
  assert.equal(state.day, 3);
  assert.equal(state.month, 4);
  assert.equal(state.year, 500);
  assert.equal(state.totalDays, 70);
  assert.equal(state.city.treasury, -20, "current city is index 1");
  assert.equal(state.city.prosperityRating, 9);
  assert.equal(state.cities[0].treasury, 1234);
  assert.equal(state.cities[0].taxRate, 7);
  assert.equal(state.cities[0].population, 999);
  assert.equal(state.cities[0].cultureRating, -3);
  assert.equal(state.cities[0].kingdomRating, 55);
});

test("building and walker records use the native strides and named fields", () => {
  const buildings = section(BUILDING_RECORD_SIZE * 3, (v) => {
    const at = BUILDING_RECORD_SIZE * 2;
    v.setUint8(at + BuildingField.state.offset, BuildingState.InUse);
    v.setUint8(at + BuildingField.size.offset, 3);
    v.setInt16(at + BuildingField.x.offset, 40, true);
    v.setInt16(at + BuildingField.y.offset, -2, true);
    v.setInt16(at + BuildingField.buildingType.offset, 9, true);
    v.setInt16(at + BuildingField.housePopulation.offset, 14, true);
  });
  const walkers = section(WALKER_RECORD_SIZE * 2, (v) => {
    const at = WALKER_RECORD_SIZE;
    v.setUint8(at + WalkerField.type.offset, 33);
    v.setUint8(at + WalkerField.state.offset, 1);
    v.setUint8(at + WalkerField.direction.offset, 6);
    v.setInt16(at + WalkerField.x.offset, 12, true);
    v.setInt16(at + WalkerField.y.offset, 77, true);
  });
  const state = createCityState({ sections: { buildings, walkers } });
  assert.equal(state.buildings.length, 3);
  assert.equal(state.buildings[2].state, BuildingState.InUse);
  assert.equal(state.buildings[2].size, 3);
  assert.equal(state.buildings[2].x, 40);
  assert.equal(state.buildings[2].y, -2);
  assert.equal(state.buildings[2].buildingType, 9);
  assert.equal(state.buildings[2].housePopulation, 14);
  assert.equal(state.walkers.length, 2);
  assert.deepEqual(
    { type: state.walkers[1].type, state: state.walkers[1].state, direction: state.walkers[1].direction, x: state.walkers[1].x, y: state.walkers[1].y },
    { type: 33, state: 1, direction: 6, x: 12, y: 77 },
  );
});

test("advisor fields of a real save decode to plausible values", (t) => {
  const buffer = gameFile(SAVE_PATH);
  if (!buffer) return t.skip("game save not installed");
  const city = createCityState(parseSaveGame(buffer)).city;
  assert.ok(city.happiness >= 0 && city.happiness <= 100, `happiness ${city.happiness}`);
  assert.equal(city.laborCategories.length, 10);
  assert.equal(city.militaryCounts.length, 11);
  assert.equal(city.resourcesStored.length, 36);
  assert.equal(city.resourceStockpiled.length, 36);
  assert.equal(city.godMoods.length, 5);
  assert.equal(city.populationHistory.length, 2400);
  assert.equal(city.granaryFoodTotals.length, 9);
  assert.ok(city.population >= 0, `population ${city.population}`);
  assert.ok(city.migrationPercentage >= -100 && city.migrationPercentage <= 100, `migration ${city.migrationPercentage}`);
  for (const row of city.laborCategories) {
    assert.ok(Number.isInteger(row.demand) && Number.isInteger(row.allocated) && Number.isInteger(row.priority));
  }
});

test("labor categories decode as five-word rows and walker image fields are named", () => {
  const cityBytes = section(CITY_RECORD_SIZE, (v) => {
    const row = CityField.laborCategories.offset + 3 * CityField.laborCategories.stride;
    v.setInt32(row, 7, true);
    v.setInt32(row + 4, 5, true);
    v.setInt32(row + 16, 2, true);
    v.setInt32(CityField.happiness.offset, 61, true);
    const rank = CityField.largestRoadNetworks.offset + 2 * CityField.largestRoadNetworks.stride;
    v.setUint32(rank, 12, true);
    v.setUint32(rank + 4, 345, true);
  });
  const walkers = section(WALKER_RECORD_SIZE, (v) => {
    v.setInt32(WalkerField.imageId.offset, 930, true);
    v.setInt8(WalkerField.progressOnTile.offset, -4);
    v.setUint8(WalkerField.isOnRoad.offset, 1);
    v.setInt16(WalkerField.crossCountryX.offset, 33, true);
    v.setInt8(WalkerField.cartOffset.offset + 1, -9);
    v.setInt32(WalkerField.cartImageId.offset, 412, true);
  });
  const state = createCityState({ sections: { cities: cityBytes, walkers } });
  assert.equal(state.cities[0].laborCategories.length, 10);
  assert.deepEqual(state.cities[0].laborCategories[3], { demand: 7, allocated: 5, covered: 0, buildingCount: 0, priority: 2 });
  assert.equal(state.cities[0].happiness, 61);
  assert.equal(state.cities[0].largestRoadNetworks.length, 10);
  assert.deepEqual(state.cities[0].largestRoadNetworks[2], { id: 12, size: 345 });
  assert.deepEqual(state.cities[0].largestRoadNetworks[3], { id: 0, size: 0 });
  const w = state.walkers[0];
  assert.equal(w.imageId, 930);
  assert.equal(w.progressOnTile, -4);
  assert.equal(w.isOnRoad, 1);
  assert.equal(w.crossCountryX, 33);
  assert.deepEqual(w.cartOffset, [0, -9]);
  assert.equal(w.cartImageId, 412);
});
