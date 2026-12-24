// Tests for the city finance (js/sim/finance.js): tax collection and estimate, interest, wages, salary and rollovers.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame } from "../js/assets/saveFile.js";
import {
  createCityState, CITY_RECORD_SIZE, BUILDING_RECORD_SIZE, BUILDING_CAPACITY, CityField, BuildingField, BuildingState, writeValue,
} from "../js/sim/cityState.js";
import {
  collectMonthlyTaxes, estimateTaxes, payMonthlyInterest, payMonthlyWages, payMonthlySalary, rolloverYearlyFinance, houseTaxDebens,
} from "../js/sim/finance.js";
import { adjustByPercentage, scaleValueToPercent, PERCENTAGE_SCALE_OK } from "../js/sim/percentage.js";
import { advanceTick } from "../js/sim/simulationTick.js";

/**
 * Builds a state with one city and the given houses. Each house is { id, subtype, population, collected, bonus }.
 * Building id 0 is unused, as in the native table.
 * @param {Object} cityValues city fields to set
 * @param {Object[]} houses house records
 * @returns {Object} city state
 */
function makeState(cityValues = {}, houses = []) {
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
    writeValue(bv, at, BuildingField.subtype, h.subtype);
    writeValue(bv, at, BuildingField.housePopulation, h.population);
    writeValue(bv, at, BuildingField.taxCollectorService, h.collected ? 1 : 0);
    writeValue(bv, at, BuildingField.taxBonus, h.bonus ? 1 : 0);
  }
  const state = createCityState({
    sections: {
      cities: { data: cityBytes },
      currentCity: { data: new Uint8Array([0, 0, 0, 0]) },
      buildings: { data: buildingBytes },
    },
  });
  Object.assign(state, { month: 0, year: 0, highestBuildingId: houses.length ? Math.max(...houses.map((h) => h.id)) : 0 });
  return state;
}

/**
 * Byte size of one stored element type.
 * @param {string} type value type
 * @returns {number} size in bytes
 */
function sizeOf(type) {
  return type === "u8" || type === "i8" ? 1 : type === "i16" || type === "u16" ? 2 : 4;
}

test("percentage helpers truncate toward zero and scale to percent", () => {
  assert.equal(adjustByPercentage(-7, 50), -3);
  assert.equal(adjustByPercentage(200, 110), 220);
  assert.deepEqual(scaleValueToPercent(1, 3), { status: PERCENTAGE_SCALE_OK, value: 33 });
  assert.equal(scaleValueToPercent(5, 0).value, 0);
});

test("monthly tax collection weights the population, adds the collected share and sets the coverage", () => {
  // Plebs house: 10 people, collected. Multiplier 2, rate 10 percent: weighted 20.
  // Plebs tax = AdjustByPercentage(AdjustByPercentage(20, 10), 50) = 1. History = 50 * 10 * 20 = 10000.
  const state = makeState({ taxRate: 10, treasury: 100 }, [{ id: 1, subtype: 0, population: 10, collected: true }]);
  state.houseTaxMultipliers = [2];
  assert.equal(collectMonthlyTaxes(state), PERCENTAGE_SCALE_OK);
  assert.equal(state.city.treasury, 101);
  assert.equal(state.city.taxesCollected[0], 1);
  assert.equal(state.city.taxesCollected[1], 0);
  assert.equal(state.buildings[1].houseTaxIncome, 10000);
  assert.equal(state.city.taxCoverage[0], 100);
  assert.equal(state.city.tierPopulation[0], 10);
});

test("uncollected houses add to the uncollected totals and lower the coverage", () => {
  const state = makeState({ taxRate: 10, treasury: 0 }, [
    { id: 1, subtype: 0, population: 10, collected: true },
    { id: 2, subtype: 0, population: 10, collected: false },
  ]);
  state.houseTaxMultipliers = [2];
  collectMonthlyTaxes(state);
  assert.equal(state.city.taxPopulationUncollected[0], 10);
  assert.equal(state.city.taxCoverage[0], 50);
  assert.equal(state.buildings[2].houseTaxIncome, 0);
});

test("the upper band starts at tier 14 and the tax bonus raises the metric by 10 percent", () => {
  const state = makeState({ taxRate: 100, treasury: 0 }, [{ id: 1, subtype: 14, population: 100, collected: true, bonus: true }]);
  state.houseTaxMultipliers = Array.from({ length: 20 }, (_, i) => (i === 14 ? 1 : 0));
  collectMonthlyTaxes(state);
  // Metric 1 with the bonus is 1.1 -> 1; weighted 100; upper tax = 100 * 100 % = 100, then 50 percent = 50.
  assert.equal(state.city.taxesCollected[1], 50);
  assert.equal(state.city.taxesCollected[0], 0);
  assert.equal(state.city.treasury, 50);
});

test("the tax estimate forecasts the remaining months from the collected total", () => {
  const state = makeState({ taxRate: 10, taxesCollected: [7, 3] }, [{ id: 1, subtype: 0, population: 10, collected: true }]);
  state.houseTaxMultipliers = [2];
  state.month = 3;
  estimateTaxes(state);
  // Weighted 20 -> plebs 1, nobles 0. Forecast = (0 + 1) * (12 - 3) + (7 + 3) = 19.
  assert.equal(state.city.taxesCurrentYear, 10);
  assert.equal(state.city.taxForecast, 19);
});

test("monthly interest on a debt is reduced by the Ra group and adds to the year total", () => {
  const plain = makeState({ treasury: -1000 });
  payMonthlyInterest(plain, { interestRate: 10 });
  // Adjusted 100, monthly 100 / 12 = 8.
  assert.equal(plain.city.treasury, -1008);
  assert.equal(plain.city.interestCurrentYear, 8);

  const ra = makeState({ treasury: -1000, templeComplexPlaced: 1 });
  payMonthlyInterest(ra, { interestRate: 10, raTempleComplex: true });
  // Rate 5: adjusted 50, monthly 4.
  assert.equal(ra.city.treasury, -1004);
});

test("no interest is charged on a positive treasury", () => {
  const state = makeState({ treasury: 500 });
  payMonthlyInterest(state, { interestRate: 10 });
  assert.equal(state.city.treasury, 500);
  assert.equal(state.city.interestCurrentYear, 0);
});

test("wages and salary keep their monthly rules", () => {
  const wages = makeState({ treasury: 1000, laborEmployed: 10, wageRate: 120 });
  payMonthlyWages(wages);
  assert.equal(wages.city.treasury, 990);
  assert.equal(wages.city.wageUnitsCurrentYear, 120);

  const salary = makeState({ treasury: -5000, mansionPlaced: 1, salary: 30 });
  payMonthlySalary(salary);
  assert.equal(salary.city.treasury, -5000);
});

test("the yearly rollover moves the current-year totals to the previous year and clears the house tax income", () => {
  const state = makeState({
    taxesCollected: [4, 6], wagesCurrentYear: 50, interestCurrentYear: 8, salaryCurrentYear: 30, constructionCurrentYear: 9,
  }, [{ id: 1, subtype: 0, population: 10, collected: true }]);
  state.buildings[1].houseTaxIncome = 77;
  rolloverYearlyFinance(state);
  assert.equal(state.city.taxesPreviousYear, 10);
  assert.deepEqual(state.city.taxesCollected, [0, 0]);
  assert.equal(state.city.wagesPreviousYear, 50);
  assert.equal(state.city.wagesCurrentYear, 0);
  assert.equal(state.city.interestPreviousYear, 8);
  assert.equal(state.city.salaryPreviousYear, 30);
  assert.equal(state.city.constructionPreviousYear, 9);
  assert.equal(state.buildings[1].houseTaxIncome, 0);
});

test("a real saved game runs taxes and a year rollover without errors", (t) => {
  const buffer = gameFile("Save/00000000.sav");
  if (!buffer) return t.skip("game save not installed");
  const state = createCityState(parseSaveGame(buffer));
  state.houseTaxMultipliers = Array.from({ length: 20 }, () => 0);
  collectMonthlyTaxes(state);
  rolloverYearlyFinance(state);
  assert.equal(Number.isInteger(state.city.treasury), true);
  advanceTick(state);
});

test("mansions share the savings and palaces the treasury by weight", async () => {
  const { buildingMoneyValue } = await import("../js/sim/finance.js");
  const totalBuildings = [];
  Object.assign(totalBuildings, { 77: 1, 79: 1, 86: 1, 184: 1, 187: 1 });
  const building = (buildingType) => ({ state: 1, buildingType });
  const state = { totalBuildings, city: { personalSavings: 1000, treasury: 5500 },
    buildings: [null, building(77), building(79), building(86), building(184), building(187), building(70)] };
  assert.deepEqual([1, 2, 3, 4, 5, 6].map((id) => buildingMoneyValue(state, id)), [250, 750, 200, 300, 5000, 0]);
  state.city.treasury = -10;
  assert.equal(buildingMoneyValue(state, 5), 0);
});

test("the house tax is shown in whole debens, rounded", () => {
  assert.equal(houseTaxDebens({ houseTaxIncome: 30600 }), 3);
  assert.equal(houseTaxDebens({ houseTaxIncome: 5000 }), 1);
  assert.equal(houseTaxDebens({ houseTaxIncome: 4999 }), 0);
});
