// Tests for the city food consumption rate (native CityFoodConsumptionRate) in js/sim/food.js on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import { cityFoodConsumptionRate } from "../js/sim/food.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const TEMPLE_ID = 5;

/** City state whose temple complex is the building TEMPLE_ID of the given type and upgrade. */
function stateWith(type, { placed = 1, upgrade = 0, id = TEMPLE_ID } = {}) {
  const buildings = [];
  buildings[id] = { buildingType: type, templeUpgrade: upgrade };
  return { buildings, city: { templeComplexPlaced: placed, templeComplexBuildingId: id } };
}

test("no temple complex keeps the rate at 25", () => {
  assert.equal(cityFoodConsumptionRate({ buildings: [], city: { templeComplexPlaced: 0, templeComplexBuildingId: 0 } }), 25);
  assert.equal(cityFoodConsumptionRate({ buildings: [], city: null }), 25);
});

test("a Bast temple complex lowers the rate to 20", () => {
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleComplexBast)), 20);
});

test("a plain Bast temple counts by its god group", () => {
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleBast)), 20);
});

test("an Osiris complex lowers the rate only with its first upgrade", () => {
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleComplexOsiris, { upgrade: 0 })), 25);
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleComplexOsiris, { upgrade: 1 })), 20);
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleComplexOsiris, { upgrade: 2 })), 25);
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleComplexOsiris, { upgrade: 3 })), 20);
});

test("other gods and unplaced complexes keep the rate at 25", () => {
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleComplexRa, { upgrade: 3 })), 25);
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleComplexBast, { placed: 0 })), 25);
  assert.equal(cityFoodConsumptionRate(stateWith(BuildingType.TempleComplexSeth)), 25);
});

test("a building id without a temple type keeps the rate at 25", () => {
  assert.equal(cityFoodConsumptionRate({ buildings: [], city: { templeComplexPlaced: 1, templeComplexBuildingId: 7 } }), 25);
});
