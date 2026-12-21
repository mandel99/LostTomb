// Tests for the trade money of the storage-yard hooks (js/sim/trade.js): a load taken by a trader credits the sell
// price, a load left by a trader charges the buy price, and the RA exports bonus raises the sale.
import { test } from "node:test";
import assert from "node:assert/strict";
import { TRADE_HOOKS, tradePrice } from "../js/sim/trade.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Resource used by the tests (a storable good, not gold). */
const WHEAT = 5;
/** Building id of the storage room in the fixture. */
const YARD = 1;
/** Buy and sell prices of the fixture's wheat. */
const BUY_PRICE = 10;
const SELL_PRICE = 20;

/**
 * Builds a city with one storage room at (4, 4) holding the given stock, a treasury and a trade price table.
 * @param {{stock?: number, bonusMonths?: number}} [options] stock amount and RA exports bonus months
 * @returns {Object} city state
 */
function makeCity({ stock = 0, bonusMonths = 0 } = {}) {
  const yard = {
    state: BuildingState.InUse, buildingType: BuildingType.StorageRoom, hasRoadAccess: 1, x: 4, y: 4,
    storageId: 1, resourceId: stock > 0 ? WHEAT : 0, storedAmount: stock,
    nextPartBuildingId: 0, prevPartBuildingId: 0,
  };
  const prices = new Array(60).fill(0);
  prices[WHEAT * 2] = BUY_PRICE;
  prices[WHEAT * 2 + 1] = SELL_PRICE;
  return {
    buildings: [null, yard],
    storages: [null, { resourceState: [] }],
    walkers: [],
    city: {
      treasury: 500, tradeIncomeCurrentYear: 0, tradeExpenseCurrentYear: 0, raExportsBonusMonths: bonusMonths,
      tradeStatus: Object.assign(new Array(36).fill(0), { [WHEAT]: 2 }), tradeAmountHundreds: new Array(36).fill(0),
      resourcesStored: Object.assign(new Array(36).fill(0), { [WHEAT]: stock }),
    },
    trade: { prices },
  };
}

test("tradePrice reads the buy and sell pair of a resource", () => {
  const state = makeCity();
  assert.equal(tradePrice(state, WHEAT, false), BUY_PRICE);
  assert.equal(tradePrice(state, WHEAT, true), SELL_PRICE);
  assert.equal(tradePrice({}, WHEAT, true), 0);
});

test("a trader taking a load credits the sell price to the treasury and the trade income", () => {
  const state = makeCity({ stock: 300 });
  assert.equal(TRADE_HOOKS.tradeExport(state, { x: 0, y: 0 }, YARD), WHEAT);
  assert.equal(state.city.treasury, 500 + SELL_PRICE);
  assert.equal(state.city.tradeIncomeCurrentYear, SELL_PRICE);
  assert.equal(state.city.tradeExpenseCurrentYear, 0);
});

test("the RA exports bonus raises the sale by 150 percent", () => {
  const state = makeCity({ stock: 300, bonusMonths: 2 });
  TRADE_HOOKS.tradeExport(state, { x: 0, y: 0 }, YARD);
  const bonus = Math.floor((SELL_PRICE * 150) / 100);
  assert.equal(state.city.treasury, 500 + bonus);
  assert.equal(state.city.tradeIncomeCurrentYear, bonus);
});

test("a trader leaving a load charges the buy price to the treasury and the trade expense", () => {
  const state = makeCity();
  const walker = { x: 0, y: 0, tradeResource: WHEAT };
  assert.equal(TRADE_HOOKS.tradeImport(state, walker, YARD), WHEAT);
  assert.equal(state.city.treasury, 500 - BUY_PRICE);
  assert.equal(state.city.tradeExpenseCurrentYear, BUY_PRICE);
  assert.equal(state.city.tradeIncomeCurrentYear, 0);
});

test("a refused trade moves no money", () => {
  const state = makeCity();
  assert.equal(TRADE_HOOKS.tradeExport(state, { x: 0, y: 0 }, YARD), 0);
  assert.equal(TRADE_HOOKS.tradeImport(state, { x: 0, y: 0, tradeResource: 0 }, YARD), 0);
  assert.equal(state.city.treasury, 500);
});
