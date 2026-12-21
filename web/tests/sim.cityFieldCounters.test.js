/**
 * City record positions of the collapse and theft counters (PlayerRecord.h static asserts: kingdomYearCounterG,
 * festivalCostCurrentYear, festivalEventsCurrentYear and sundriesCurrentYear, which the counters share by union).
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { CityField } from "../js/sim/cityState.js";

test("the collapse and theft counters share the position of their union members", () => {
  assert.equal(CityField.collapseCount.type, "i32");
  assert.equal(CityField.robberyCount.offset, CityField.festivalCostCurrentYear.offset);
  assert.equal(CityField.robberyCount.type, "i16");
  assert.equal(CityField.savingsLost.offset, CityField.festivalEventsCurrentYear.offset);
  assert.equal(CityField.stolenAmountTotal.offset, CityField.sundriesCurrentYear.offset);
});
