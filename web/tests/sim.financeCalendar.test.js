// Tests for the yearly finance rollover (js/sim/finance.js rolloverYearlyFinance), as FinanceCalendar.c and
// FinanceHandleYearChange define it.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  createCityState, CITY_RECORD_SIZE, BUILDING_RECORD_SIZE, BUILDING_CAPACITY, CityField, BuildingField, BuildingState, writeValue,
} from "../js/sim/cityState.js";
import { rolloverYearlyFinance } from "../js/sim/finance.js";

/**
 * Byte size of one stored element type.
 * @param {string} type value type
 * @returns {number} size in bytes
 */
function sizeOf(type) {
  return { U8: 1, I8: 1, U16: 2, I16: 2, U32: 4, I32: 4 }[type] ?? 4;
}

/**
 * Builds a state with one city and houses. Each house is { id, population }.
 * @param {Object} cityValues city fields to set
 * @param {Object[]} houses in-use house records
 * @param {number} highestBuildingId value of the highest building id
 * @returns {Object} city state
 */
function makeState(cityValues, houses, highestBuildingId) {
  const cityBytes = new Uint8Array(CITY_RECORD_SIZE * 2);
  const cv = new DataView(cityBytes.buffer);
  for (const [name, value] of Object.entries(cityValues)) {
    const spec = CityField[name];
    if (spec.count) {
      value.forEach((n, i) => writeValue(cv, 0, { offset: spec.offset + i * sizeOf(spec.type), type: spec.type }, n));
    } else {
      writeValue(cv, 0, spec, value);
    }
  }
  const buildingBytes = new Uint8Array(BUILDING_RECORD_SIZE * BUILDING_CAPACITY);
  const bv = new DataView(buildingBytes.buffer);
  for (const h of houses) {
    const at = h.id * BUILDING_RECORD_SIZE;
    writeValue(bv, at, BuildingField.state, BuildingState.InUse);
    writeValue(bv, at, BuildingField.houseSize, 1);
    writeValue(bv, at, BuildingField.housePopulation, h.population);
  }
  const state = createCityState({
    sections: {
      cities: { data: cityBytes },
      currentCity: { data: new Uint8Array([0, 0, 0, 0]) },
      buildings: { data: buildingBytes },
    },
  });
  Object.assign(state, { month: 0, year: 0, highestBuildingId });
  return state;
}

test("the yearly rollover copies every current-year ledger total to its previous-year field and clears it", () => {
  const state = makeState({
    wagesCurrentYear: 11, wageUnitsCurrentYear: 12, tradeIncomeCurrentYear: 13, tradeExpenseCurrentYear: 14,
    constructionCurrentYear: 15, interestCurrentYear: 16, salaryCurrentYear: 17, sundriesCurrentYear: 18,
    festivalCostCurrentYear: 19, festivalEventsCurrentYear: 20, specialExpensesCurrentYear: 21,
    taxesCurrentYear: 22, taxesPreviousYear: 99,
  }, [], 0);
  rolloverYearlyFinance(state);
  const c = state.city;
  assert.equal(c.wagesPreviousYear, 11);
  assert.equal(c.wageUnitsPreviousYear, 12);
  assert.equal(c.tradeIncomePreviousYear, 13);
  assert.equal(c.tradeExpensePreviousYear, 14);
  assert.equal(c.constructionPreviousYear, 15);
  assert.equal(c.interestPreviousYear, 16);
  assert.equal(c.salaryPreviousYear, 17);
  assert.equal(c.sundriesPreviousYear, 18);
  assert.equal(c.festivalCostPreviousYear, 19);
  assert.equal(c.specialExpensesPreviousYear, 21);
  for (const name of ["wagesCurrentYear", "wageUnitsCurrentYear", "tradeIncomeCurrentYear", "tradeExpenseCurrentYear",
    "constructionCurrentYear", "interestCurrentYear", "salaryCurrentYear", "sundriesCurrentYear", "festivalCostCurrentYear",
    "festivalEventsCurrentYear", "specialExpensesCurrentYear"]) {
    assert.equal(c[name], 0, name);
  }
  // The tax year total is not part of the rollover: it is only replaced by the next tax collection.
  assert.equal(c.taxesCurrentYear, 22);
});

test("the tax reset takes last year's collected total and clears the house tax income only up to the highest building id", () => {
  const state = makeState({ taxesCollected: [4, 6], taxesUncollected: [1, 2] },
    [{ id: 1, population: 10 }, { id: 2, population: 10 }], 1);
  state.buildings[1].houseTaxIncome = 77;
  state.buildings[2].houseTaxIncome = 55;
  rolloverYearlyFinance(state);
  assert.equal(state.city.taxesPreviousYear, 10);
  assert.deepEqual(state.city.taxesCollected, [0, 0]);
  assert.deepEqual(state.city.taxesUncollected, [0, 0]);
  assert.equal(state.buildings[1].houseTaxIncome, 0);
  assert.equal(state.buildings[2].houseTaxIncome, 55);
});
