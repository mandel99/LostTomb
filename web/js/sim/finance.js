/**
 * City finance: monthly tax collection and the tax estimate, monthly interest on debt, wages and salary,
 * and the yearly rollovers of the finance record.
 * Original owners: game/city/Taxes.c (CityTaxesCollectMonth, CityTaxesEstimate), game/city/FinanceMoney.c,
 * game/simulation/FinanceCalendar.c (FinancePayMonthlyInterest, FinancePayMonthlyWages, FinancePayMonthlySalary,
 * the FinanceRollover* steps) and game/platform/WindowsSimulation.c (TaxesContext, FinanceStep).
 * Inputs the native code reads from the scenario are passed in as arguments.
 */
import { BuildingState } from "./cityState.js";
import { refreshFinanceTotals } from "./advisorFinance.js";
import { emitCalendarEvent } from "./gameTime.js";
import { adjustByPercentage, scaleValueToPercent, PERCENTAGE_SCALE_OK } from "./percentage.js";
import { BuildingType } from "./buildMenu.js";
import { x87RatioMultiply } from "./x87Product.js";

/** Treasury floor below which the monthly salary is not paid (FinancePayMonthlySalary). */
export const SALARY_TREASURY_FLOOR = -5000;
/** Number of house tiers in the tax tables (ALL HOUSES rows). */
export const HOUSE_TIER_COUNT = 20;
/** First house tier whose population counts as the upper band (Taxes.c: subtype >= 14). */
const UPPER_BAND_FIRST_TIER = 14;
/** Percentage added to the tax metric of a house with the bonus (Taxes.c). */
const TAX_BONUS_PERCENT = 110;
/** Tax difficulty scale per difficulty (WindowsSimulation.c taxDifficultyScales); every level is 50 percent. */
const TAX_DIFFICULTY_SCALE = 50;
/** Percentage that the Ra group removes from the debt interest rate (FinancePayMonthlyInterest). */
const RA_INTEREST_REDUCTION = 5;
/** Months per year used by the interest, wages and the tax estimate. */
const MONTHS_PER_YEAR = 12;

/** Building types and weight of the shares of the family savings (native mansionShares). */
const MANSION_SHARES = Object.freeze([
  { types: [BuildingType.PersonalMansion], weight: 1 },
  { types: [BuildingType.FamilyMansion], weight: 2 },
  { types: [BuildingType.DynastyMansion], weight: 3 },
]);
/** Building types and weight of the shares of the treasury (native palaceShares). */
const PALACE_SHARES = Object.freeze([
  { types: [BuildingType.TaxCollector, BuildingType.TaxCollectorUp], weight: 2 },
  { types: [BuildingType.Courthouse], weight: 3 },
  { types: [BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.VillagePalace,
    BuildingType.TownPalace], weight: 50 },
]);

/**
 * Part of an amount of money one building of a share row holds (native CityFinanceMoneyShare): the row's weight over the
 * weights of every building that shares the money.
 * @param {number} money the shared amount
 * @param {number} index share row of the building
 * @param {ReadonlyArray<{types: number[], weight: number}>} table share rows
 * @param {ArrayLike<number>} counts building counts by type (state.totalBuildings)
 * @returns {number} the share, 0 without money or buildings
 */
export function moneyShare(money, index, table, counts) {
  if (money < 1) return 0;
  const total = table.reduce((sum, row) => sum + row.weight * row.types.reduce((count, type) => count + (counts[type] ?? 0), 0), 0) | 0;
  return total === 0 ? 0 : x87RatioMultiply(table[index].weight, total, money);
}

/**
 * Money a thief finds in a building (native CityFinanceBuildingMoneyValue): the mansions share the family savings, the
 * palaces, tax collectors and courthouses share the treasury.
 * @param {Object} state city state with buildings, city and totalBuildings
 * @param {number} id building id
 * @returns {number} the money value, 0 for any other building
 */
export function buildingMoneyValue(state, id) {
  const building = state.buildings[id];
  if (building?.state !== BuildingState.InUse) return 0;
  const counts = state.totalBuildings ?? [];
  const mansion = MANSION_SHARES.findIndex((row) => row.types.includes(building.buildingType));
  if (mansion >= 0) return moneyShare(state.city.personalSavings, mansion, MANSION_SHARES, counts);
  const palace = PALACE_SHARES.findIndex((row) => row.types.includes(building.buildingType));
  return palace >= 0 ? moneyShare(state.city.treasury, palace, PALACE_SHARES, counts) : 0;
}

/**
 * Applies the difficulty tax scale to a tax amount (AdjustTax in Taxes.c).
 * @param {number} taxRate city tax rate in percent
 * @param {number} weighted unsigned weighted population total
 * @returns {number} tax amount as an unsigned 32-bit value
 */
function adjustTax(taxRate, weighted) {
  const taxed = adjustByPercentage(weighted | 0, taxRate);
  return adjustByPercentage(taxed, TAX_DIFFICULTY_SCALE) >>> 0;
}

/**
 * Charges a construction (native FinanceProcessConstruction): the amount leaves the treasury and is added to the
 * construction expense of the year. The native guards (an active player, no map editor) always hold for the city played.
 * @param {Object} state city state
 * @param {number} amount cost of the construction, negative for a credit
 * @returns {void}
 */
export function processConstruction(state, amount) {
  const city = state.city;
  city.treasury = (city.treasury - amount) | 0;
  city.constructionCurrentYear = ((city.constructionCurrentYear ?? 0) + amount) >>> 0;
  state.onEvent?.("treasuryChanged", { treasury: city.treasury });
}

/**
 * Stores a treasury change and emits treasuryChanged when the value differs.
 * @param {Object} state city state
 * @param {number} next new treasury value (int32)
 */
export function setTreasury(state, next) {
  const city = state.city;
  const value = next | 0;
  if (value === city.treasury) return;
  const delta = (value - city.treasury) | 0;
  city.treasury = value;
  emitCalendarEvent(state, "treasuryChanged", { treasury: value, delta });
}

/** Half and whole of the tax income unit of a house (BuildingHouseTaxIncome). */
const HOUSE_TAX_HALF = 5000;
const HOUSE_TAX_UNIT = 10000;

/**
 * Tax a house generated this year in whole debens (native BuildingHouseTaxIncome): the record keeps it in ten-thousandths.
 * @param {Object} house house record
 * @returns {number} debens, rounded
 */
export function houseTaxDebens(house) {
  return Math.trunc((((house.houseTaxIncome ?? 0) + HOUSE_TAX_HALF) | 0) / HOUSE_TAX_UNIT);
}

/**
 * Collects the monthly taxes of the active city (CityTaxesCollectMonth). Houses in use with a population are
 * weighted by their tax multiplier; the collected share adds to the treasury and to the year totals.
 * The loop runs over the building ids 1..highestBuildingId, as the native code does.
 * @param {Object} state city state with buildings and the city record
 * @param {number[]} taxMultipliers HouseModel.taxMultiplier per tier (state.houseTaxMultipliers)
 * @returns {number} PERCENTAGE_SCALE_OK, or the overflow status that stops the coverage update
 */
export function collectMonthlyTaxes(state, taxMultipliers = state.houseTaxMultipliers) {
  const city = state.city;
  const taxRate = city.taxRate | 0;
  const buildings = state.buildings;
  const highest = Math.min(state.highestBuildingId ?? buildings.length - 1, buildings.length - 1);
  city.taxPopulationCollected.fill(0);
  city.taxPopulationUncollected.fill(0);
  city.taxWeighted.fill(0);
  city.tierPopulation.fill(0);
  for (let id = 1; id <= highest; id += 1) {
    const house = buildings[id];
    if (house.state !== BuildingState.InUse || house.houseSize === 0) continue;
    const tier = house.subtype;
    const band = tier >= UPPER_BAND_FIRST_TIER ? 1 : 0;
    let metric = (taxMultipliers[tier] ?? 0) >>> 0;
    if (house.taxBonus !== 0) metric = adjustByPercentage(metric | 0, TAX_BONUS_PERCENT) >>> 0;
    const population = house.housePopulation >>> 0;
    city.tierPopulation[tier] = (city.tierPopulation[tier] + population) >>> 0;
    const weighted = Math.imul(population, metric) >>> 0;
    if (house.taxCollectorService !== 0) {
      city.taxPopulationCollected[band] = (city.taxPopulationCollected[band] + population) >>> 0;
      const history = Math.imul(Math.imul(TAX_DIFFICULTY_SCALE, taxRate), weighted) >>> 0;
      house.houseTaxIncome = (house.houseTaxIncome + history) | 0;
      city.taxWeighted[band * 2] = (city.taxWeighted[band * 2] + weighted) >>> 0;
    } else {
      city.taxPopulationUncollected[band] = (city.taxPopulationUncollected[band] + population) >>> 0;
      city.taxWeighted[band * 2 + 1] = (city.taxWeighted[band * 2 + 1] + weighted) >>> 0;
    }
  }
  let income = adjustTax(taxRate, city.taxWeighted[2]);
  city.taxesCollected[1] = (city.taxesCollected[1] + income) >>> 0;
  const plebs = adjustTax(taxRate, city.taxWeighted[0]);
  income = (income + plebs) >>> 0;
  city.taxesCollected[0] = (city.taxesCollected[0] + plebs) >>> 0;
  city.taxesUncollected[1] = (city.taxesUncollected[1] + adjustTax(taxRate, city.taxWeighted[3])) >>> 0;
  city.taxesUncollected[0] = (city.taxesUncollected[0] + adjustTax(taxRate, city.taxWeighted[1])) >>> 0;
  setTreasury(state, city.treasury + income);

  return computeCoverage(city);
}

/**
 * Computes the three coverage percentages into taxCoverage: plebs, nobles and all taxpayers (the tail of
 * CityTaxesCollectMonth). A percentage overflow stops the computation, keeping the values already stored.
 * @param {Object} city the active city record
 * @returns {number} PERCENTAGE_SCALE_OK, or the overflow status
 */
function computeCoverage(city) {
  const plebCollected = city.taxPopulationCollected[0];
  const nobleCollected = city.taxPopulationCollected[1];
  const plebs = scaleValueToPercent(plebCollected, (city.taxPopulationUncollected[0] + plebCollected) | 0);
  if (plebs.status !== PERCENTAGE_SCALE_OK) return plebs.status;
  city.taxCoverage[0] = plebs.value >>> 0;
  const nobles = scaleValueToPercent(nobleCollected, (city.taxPopulationUncollected[1] + nobleCollected) | 0);
  if (nobles.status !== PERCENTAGE_SCALE_OK) return nobles.status;
  city.taxCoverage[1] = nobles.value >>> 0;
  const numerator = (plebCollected + nobleCollected) | 0;
  const denominator = (city.taxPopulationUncollected[1] + city.taxPopulationUncollected[0] + numerator) | 0;
  const all = scaleValueToPercent(numerator, denominator);
  if (all.status !== PERCENTAGE_SCALE_OK) return all.status;
  city.taxCoverage[2] = all.value >>> 0;
  return PERCENTAGE_SCALE_OK;
}

/** Highest tax rate in percent (FinanceAdvisorChangeTax). */
export const TAX_RATE_MAX = 25;

/**
 * Changes the tax rate by one step, estimates the taxes again and updates the finance totals and the tribute
 * (FinanceAdvisorChangeTax).
 * @param {Object} state city state
 * @param {number} step 1 raises the rate, -1 lowers it
 * @returns {number} the new tax rate
 */
export function changeTaxRate(state, step) {
  const city = state.city;
  city.taxRate = Math.min(TAX_RATE_MAX, Math.max(0, (city.taxRate | 0) + step));
  estimateTaxes(state);
  refreshFinanceTotals(state);
  return city.taxRate;
}

/**
 * Estimates the taxes of the year and the forecast (CityTaxesEstimate): the collectable taxes of the houses,
 * the year-to-date collection, and the forecast for the remaining months of the year.
 * @param {Object} state city state with the month
 * @param {number[]} taxMultipliers HouseModel.taxMultiplier per tier
 */
export function estimateTaxes(state, taxMultipliers = state.houseTaxMultipliers) {
  const city = state.city;
  const taxRate = city.taxRate | 0;
  const buildings = state.buildings;
  const highest = Math.min(state.highestBuildingId ?? buildings.length - 1, buildings.length - 1);
  city.taxWeighted[0] = 0;
  city.taxWeighted[2] = 0;
  for (let id = 1; id <= highest; id += 1) {
    const house = buildings[id];
    if (house.state !== BuildingState.InUse || house.houseSize === 0) continue;
    const tier = house.subtype;
    if (house.taxCollectorService !== 0) {
      const band = tier >= UPPER_BAND_FIRST_TIER ? 1 : 0;
      city.taxWeighted[band * 2] = (city.taxWeighted[band * 2] + Math.imul(house.housePopulation, taxMultipliers[tier] ?? 0)) >>> 0;
    }
  }
  const nobles = adjustTax(taxRate, city.taxWeighted[2]);
  const plebs = adjustTax(taxRate, city.taxWeighted[0]);
  const collected = (city.taxesCollected[0] + city.taxesCollected[1]) >>> 0;
  const remainingMonths = MONTHS_PER_YEAR - state.month;
  city.taxesCurrentYear = collected;
  city.taxForecast = (Math.imul(nobles + plebs, remainingMonths) + collected) >>> 0;
}

/**
 * Monthly interest on a negative treasury (FinancePayMonthlyInterest). The rate is reduced by 5 when the Ra group
 * temple complex stands. The interest adds to the treasury debt and to the year total.
 * @param {Object} state city state
 * @param {{interestRate:number, raTempleComplex?:boolean}} options debt rate in percent and the Ra group flag
 */
export function payMonthlyInterest(state, { interestRate, raTempleComplex = false }) {
  const city = state.city;
  let rate = interestRate >>> 0;
  if (city.templeComplexPlaced !== 0 && raTempleComplex) {
    rate = Math.max(0, (rate | 0) - RA_INTEREST_REDUCTION);
  }
  if (city.treasury >= 0) return;
  const adjusted = adjustByPercentage((0 - city.treasury) | 0, rate | 0);
  const monthly = Math.trunc(adjusted / MONTHS_PER_YEAR) >>> 0;
  setTreasury(state, city.treasury - monthly);
  city.interestCurrentYear = (city.interestCurrentYear + monthly) >>> 0;
}

/**
 * Monthly wages: cost = (workers * wageRate / 10) / 12 in 32-bit arithmetic (FinancePayMonthlyWages).
 * @param {Object} state city state
 */
export function payMonthlyWages(state) {
  const city = state.city;
  const product = Math.imul(city.laborEmployed, city.wageRate) >>> 0;
  const cost = Math.trunc(Math.trunc((product | 0) / 10) / MONTHS_PER_YEAR) >>> 0;
  setTreasury(state, city.treasury - cost);
  city.wagesCurrentYear = (city.wagesCurrentYear + cost) >>> 0;
  city.wageUnitsCurrentYear = (city.wageUnitsCurrentYear + city.wageRate) >>> 0;
}

/**
 * Monthly salary of the personal mansion, paid unless the treasury is in debt beyond the floor (FinancePayMonthlySalary).
 * @param {Object} state city state
 */
export function payMonthlySalary(state) {
  const city = state.city;
  if (city.treasury <= SALARY_TREASURY_FLOOR || city.mansionPlaced === 0) return;
  const salary = city.salary;
  city.salaryCurrentYear = (city.salaryCurrentYear + salary) >>> 0;
  city.personalSavings = (city.personalSavings + salary) | 0;
  setTreasury(state, city.treasury - salary);
}

/**
 * Yearly finance rollover (FinanceHandleYearChange and the FinanceRollover* steps): the current-year totals become the
 * previous-year totals and the current totals restart at zero. The house tax income of the year restarts too.
 * The festival cost and events and the requests and festivals restart as well (FinanceRolloverSundries and
 * FinanceRolloverRequestsFestivals; the requests and festivals ledger is the specialExpenses fields). The house tax
 * income loop runs over the building ids 1..highestBuildingId, as FinanceHandleYearChange does.
 * @param {Object} state city state
 */
export function rolloverYearlyFinance(state) {
  const city = state.city;
  city.taxesPreviousYear = (city.taxesCollected[0] + city.taxesCollected[1]) >>> 0;
  city.taxesCollected.fill(0);
  city.taxesUncollected.fill(0);
  const buildings = state.buildings;
  const highest = Math.min(state.highestBuildingId ?? buildings.length - 1, buildings.length - 1);
  for (let id = 1; id <= highest; id += 1) {
    const house = buildings[id];
    if (house.state === BuildingState.InUse && house.houseSize !== 0) house.houseTaxIncome = 0;
  }
  rollover(city, "wagesCurrentYear", "wagesPreviousYear");
  rollover(city, "wageUnitsCurrentYear", "wageUnitsPreviousYear");
  rollover(city, "tradeIncomeCurrentYear", "tradeIncomePreviousYear");
  rollover(city, "tradeExpenseCurrentYear", "tradeExpensePreviousYear");
  rollover(city, "constructionCurrentYear", "constructionPreviousYear");
  rollover(city, "interestCurrentYear", "interestPreviousYear");
  rollover(city, "salaryCurrentYear", "salaryPreviousYear");
  rollover(city, "sundriesCurrentYear", "sundriesPreviousYear");
  rollover(city, "festivalCostCurrentYear", "festivalCostPreviousYear");
  city.festivalEventsCurrentYear = 0;
  rollover(city, "specialExpensesCurrentYear", "specialExpensesPreviousYear");
}

/**
 * Copies one current-year total to its previous-year field and clears the current one.
 * @param {Object} city city record
 * @param {string} current name of the current-year field
 * @param {string} previous name of the previous-year field
 */
function rollover(city, current, previous) {
  city[previous] = city[current];
  city[current] = 0;
}
