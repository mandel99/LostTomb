/**
 * City record positions of the collapse and theft counters (PlayerRecord.h static asserts: kingdomYearCounterG,
 * festivalCostCurrentYear, festivalEventsCurrentYear and sundriesCurrentYear, which the counters share by union).
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingField, CityField, linkRecordAliases } from "../js/sim/cityState.js";

test("the collapse and theft counters share the position of their union members", () => {
  assert.equal(CityField.collapseCount.type, "i32");
  assert.equal(CityField.robberyCount.offset, CityField.festivalCostCurrentYear.offset);
  assert.equal(CityField.robberyCount.type, "i16");
  assert.equal(CityField.savingsLost.offset, CityField.festivalEventsCurrentYear.offset);
  assert.equal(CityField.stolenAmountTotal.offset, CityField.sundriesCurrentYear.offset);
});

test("counters of different sign share one value", () => {
  const city = linkRecordAliases({ festivalCostCurrentYear: 2, robberyCount: 2, festivalEventsCurrentYear: 0 }, CityField);
  city.robberyCount += 1;
  city.savingsLost = 45;
  assert.equal(city.festivalCostCurrentYear, 3);
  assert.equal(city.festivalEventsCurrentYear, 45);
  city.festivalCostCurrentYear = 65535;
  assert.equal(city.robberyCount, -1);
});

test("the stock arrays and the named goods of a building share their words", () => {
  const building = linkRecordAliases({ id: 1, granaryFood: new Array(9).fill(0), granaryResourceStored: new Array(36).fill(0),
    houseInventory: new Array(12).fill(0) }, BuildingField);
  building.granaryResourceStored[2] = 400;
  assert.equal(building.granaryFood[2], 400);
  assert.equal(building.granaryFood.length, 9);
  assert.equal(building.resourceStock, building.granaryResourceStored);
  building.houseInventory[8] = 12;
  building.houseInventory[1] = 7;
  assert.equal(building.houseBeer, 12);
  assert.deepEqual(building.houseFood, [0, 7, 0, 0, 0, 0, 0, 0]);
  building.houseLinen = 3;
  assert.equal(building.houseInventory[10], 3);
  building.bazaarPotterySupply = 55;
  building.bazaarSupply[0] = 0;
  assert.equal(building.bazaarPotterySupply, 0);
});
