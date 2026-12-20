// Tests for the trade hooks (js/sim/trade.js) on a small synthetic city: one storage room with road access, a
// trader walker, the trade counters and the yearly reset.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  TRADE_HOOKS, TRADE_LOAD, stepTraders, yearlyTrade, largestYardStock, followLeader,
} from "../js/sim/trade.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Resource used by the tests (a storable good, not gold). */
const WHEAT = 5;
/** Building id of the storage room in the fixture. */
const YARD = 1;

/**
 * Builds a city with one storage room at (4, 4) holding the given stock.
 * @param {{stock?: number, resource?: number}} [options] stock amount and its resource id
 * @returns {Object} city state
 */
function makeCity({ stock = 0, resource = WHEAT } = {}) {
  const yard = {
    state: BuildingState.InUse, buildingType: BuildingType.StorageRoom, hasRoadAccess: 1, x: 4, y: 4,
    storageId: 1, resourceId: stock > 0 ? resource : 0, storedAmount: stock,
    nextPartBuildingId: 0, prevPartBuildingId: 0,
  };
  return {
    buildings: [null, yard],
    storages: [null, { resourceState: [] }],
    walkers: [],
  };
}

test("largestYardStock picks the resource with the most goods", () => {
  const state = makeCity({ stock: 300 });
  assert.equal(largestYardStock(state, YARD), WHEAT);
  assert.equal(largestYardStock(makeCity(), YARD), 0);
});

test("a trader buys one load from a stocked yard and the bought counter rises", () => {
  const state = makeCity({ stock: 300 });
  stepTraders(state);
  const walker = { x: 0, y: 0 };
  assert.equal(TRADE_HOOKS.yardSearch(state, walker, 0, 0), YARD);
  assert.equal(TRADE_HOOKS.storageCanExport(state, walker, YARD), 1);
  const resource = TRADE_HOOKS.tradeExport(state, walker, YARD);
  assert.equal(resource, WHEAT);
  assert.equal(state.buildings[YARD].storedAmount, 300 - TRADE_LOAD);
  TRADE_HOOKS.recordBought(state, walker, resource);
  assert.equal(state.tradeStats.bought[WHEAT], 1);
});

test("a trader sells its carried resource into the yard", () => {
  const state = makeCity();
  const walker = { x: 0, y: 0, tradeResource: WHEAT };
  assert.equal(TRADE_HOOKS.storageCanImport(state, walker, YARD), 1);
  assert.equal(TRADE_HOOKS.tradeImport(state, walker, YARD), WHEAT);
  assert.equal(walker.tradeResource, 0);
  assert.equal(state.buildings[YARD].storedAmount, TRADE_LOAD);
  TRADE_HOOKS.recordSold(state, walker, WHEAT);
  assert.equal(state.tradeStats.sold[WHEAT], 1);
});

test("a trader with nothing to sell cannot import", () => {
  const state = makeCity();
  assert.equal(TRADE_HOOKS.storageCanImport(state, { tradeResource: 0 }, YARD), 0);
  assert.equal(TRADE_HOOKS.tradeImport(state, { tradeResource: 0 }, YARD), 0);
});

test("yardSearch returns 0 when no yard has goods or wanted resources", () => {
  const state = makeCity();
  assert.equal(TRADE_HOOKS.yardSearch(state, { x: 0, y: 0 }, 0, 0), 0);
});

test("yearlyTrade reports the year's totals and clears the counters", () => {
  const state = makeCity({ stock: 300 });
  stepTraders(state);
  TRADE_HOOKS.recordBought(state, {}, WHEAT);
  TRADE_HOOKS.recordBought(state, {}, WHEAT);
  TRADE_HOOKS.recordSold(state, {}, WHEAT);
  assert.deepEqual(yearlyTrade(state), { bought: 2, sold: 1 });
  assert.equal(state.tradeStats.lastYearBought, 2);
  assert.deepEqual(yearlyTrade(state), { bought: 0, sold: 0 });
});

test("the donkey follow hook moves the walker to its leader", () => {
  const state = { walkers: [null, { x: 9, y: 2 }, { destinationX: 0, destinationY: 0 }] };
  followLeader(state, state.walkers[2], 1);
  assert.equal(state.walkers[2].destinationX, 9);
  assert.equal(state.walkers[2].destinationY, 2);
});

test("stepTraders installs the hooks once and keeps existing ones", () => {
  const custom = { yardSearch: () => 0 };
  const state = { walkers: [], tradeHooks: custom };
  stepTraders(state);
  assert.equal(state.tradeHooks, custom);
  assert.equal(state.walkerHooks.follow, followLeader);
});

test("a trade moves one native load of 100 goods", () => {
  assert.equal(TRADE_LOAD, 100);
  const state = makeCity({ stock: 100 });
  assert.equal(TRADE_HOOKS.tradeExport(state, { x: 0, y: 0 }, YARD), WHEAT);
  assert.equal(state.buildings[YARD].storedAmount, 0);
});

test("a trader does not take a stock shorter than one load", () => {
  const state = makeCity({ stock: 99 });
  assert.equal(TRADE_HOOKS.storageCanExport(state, {}, YARD), 0);
  assert.equal(TRADE_HOOKS.tradeExport(state, { x: 0, y: 0 }, YARD), 0);
  assert.equal(state.buildings[YARD].storedAmount, 99);
});

test("a trader leaves its load only when the whole load fits, and keeps it otherwise", () => {
  const state = makeCity({ stock: 350 });
  const walker = { x: 0, y: 0, tradeResource: WHEAT };
  assert.equal(TRADE_HOOKS.storageCanImport(state, walker, YARD), 0);
  assert.equal(TRADE_HOOKS.tradeImport(state, walker, YARD), 0);
  assert.equal(walker.tradeResource, WHEAT);
  assert.equal(state.buildings[YARD].storedAmount, 350);
});
