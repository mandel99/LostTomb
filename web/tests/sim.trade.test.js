// Tests for the trade hooks (js/sim/trade.js) on a small synthetic city: one storage room with road access, a
// trader walker, the trade counters and the yearly reset.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  TRADE_HOOKS, TRADE_LOAD, stepTraders, yearlyTrade, largestYardStock,
} from "../js/sim/trade.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { TradeMode } from "../js/sim/empireTrade.js";
import { tradeCanExport, exportableResource } from "../js/sim/trade.js";
import { tradeCanImport } from "../js/sim/tradeYards.js";
import { addNativeYard } from "./storageFixture.js";

/** Resource used by the tests (a storable good, not gold). */
const WHEAT = 5;
/** Building id of the yard root and of its first bay in the fixture. */
const YARD = 1;
const BAY = 2;

/**
 * Builds a city with one storage room at (4, 4) holding the given stock.
 * @param {{stock?: number, resource?: number}} [options] stock amount and its resource id
 * @returns {Object} city state
 */
function makeCity({ stock = 0, resource = WHEAT } = {}) {
  const state = {
    buildings: [null],
    storages: [null, { resourceState: [], acceptAmount: new Array(36).fill(3200), getAmount: new Array(36).fill(3200) }],
    laborConfig: { laborersOf: () => 1 },
    walkers: [],
    city: exportCity(stock),
    empire: { objects: [null, { routeId: 0, bought: [WHEAT], sold: [WHEAT] }] },
  };
  addNativeYard(state, YARD, { x: 4, y: 4, distanceFromEntry: 1 }, [stock > 0 ? { resource, amount: stock } : null]);
  return state;
}

/**
 * Builds the city record of the fixtures: wheat is set to export and the stock above the kept amount (zero hundreds).
 * @param {number} stock stored wheat
 * @returns {Object} city record
 */
function exportCity(stock) {
  const tradeStatus = new Array(36).fill(0);
  tradeStatus[WHEAT] = TradeMode.export;
  const resourcesStored = new Array(36).fill(0);
  resourcesStored[WHEAT] = stock;
  return { treasury: 0, tradeStatus, tradeAmountHundreds: new Array(36).fill(0), resourcesStored };
}

test("largestYardStock picks the resource with the most goods", () => {
  const state = makeCity({ stock: 300 });
  assert.equal(largestYardStock(state, YARD), WHEAT);
  assert.equal(largestYardStock(makeCity(), YARD), 0);
});

test("a trader buys one load from a stocked yard and the bought counter rises", () => {
  const state = makeCity({ stock: 300 });
  stepTraders(state);
  const walker = { x: 0, y: 0, tradeCityId: 1 };
  assert.equal(TRADE_HOOKS.yardSearch(state, walker, 1, 0)?.yard, YARD);
  assert.equal(TRADE_HOOKS.storageCanExport(state, walker, YARD), 1);
  const resource = TRADE_HOOKS.tradeExport(state, walker, YARD);
  assert.equal(resource, WHEAT);
  assert.equal(state.buildings[BAY].storedAmount, 300 - TRADE_LOAD);
  TRADE_HOOKS.recordBought(state, walker, resource);
  assert.equal(state.tradeStats.bought[WHEAT], 1);
});

test("a trader sells its carried resource into the yard", () => {
  const state = makeCity();
  state.city.tradeStatus[WHEAT] = TradeMode.import;
  state.city.tradeAmountHundreds[WHEAT] = 10;
  state.city.treasury = 1000;
  const walker = { x: 0, y: 0, tradeCityId: 1 };
  assert.equal(TRADE_HOOKS.storageCanImport(state, walker, YARD), 1);
  assert.equal(TRADE_HOOKS.yardSearch(state, walker, 1, 0)?.yard, YARD);
  assert.equal(TRADE_HOOKS.tradeImport(state, walker, YARD), WHEAT);
  assert.equal(state.city.caravanImportResource, WHEAT + 1, "the cursor passes the delivered resource");
  assert.equal(state.buildings[BAY].storedAmount, TRADE_LOAD);
  TRADE_HOOKS.recordSold(state, walker, WHEAT);
  assert.equal(state.tradeStats.sold[WHEAT], 1);
});

test("the empire city id of a trader selects its city record, not the object of that index", () => {
  const state = makeCity();
  state.city.treasury = 1000;
  state.city.tradeStatus[WHEAT] = TradeMode.import;
  state.city.tradeAmountHundreds[WHEAT] = 10;
  state.empire = {
    objects: [{ kind: 1, index: 0, routeId: 0, sold: [], bought: [] }, { kind: 0 }, { kind: 1, index: 2, routeId: 1, sold: [WHEAT], bought: [] }],
    cities: [{ inUse: 0 }, { inUse: 1, mapObject: 0 }, { inUse: 1, mapObject: 2 }],
    limits: [[], new Array(36).fill(25)],
    traded: [],
  };
  assert.equal(TRADE_HOOKS.tradeImport(state, { tradeCityId: 1 }, YARD), 0);
  assert.equal(TRADE_HOOKS.tradeImport(state, { tradeCityId: 2 }, YARD), WHEAT);
  TRADE_HOOKS.recordSold(state, { tradeCityId: 2 }, WHEAT);
  assert.equal(state.empire.traded[1][WHEAT], 1);
});

test("a trader with nothing to sell cannot import", () => {
  const state = makeCity();
  assert.equal(TRADE_HOOKS.storageCanImport(state, { tradeCityId: 1 }, YARD), 0);
  assert.equal(TRADE_HOOKS.tradeImport(state, { tradeCityId: 1 }, YARD), 0);
});

test("yardSearch finds nothing when no yard has goods or wanted resources", () => {
  const state = makeCity();
  assert.equal(TRADE_HOOKS.yardSearch(state, { x: 0, y: 0 }, 0, 0), null);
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

test("the new year clears the traded amounts of the open routes only", () => {
  const state = makeCity();
  state.empire = {
    objects: [null, { kind: 1, index: 1, routeId: 0, isOpen: true }, { kind: 1, index: 2, routeId: 1, isOpen: false }],
    traded: [new Array(36).fill(7), new Array(36).fill(7)],
  };
  yearlyTrade(state);
  assert.equal(state.empire.traded[0][WHEAT], 0);
  assert.equal(state.empire.traded[0][0], 7);
  assert.equal(state.empire.traded[1][WHEAT], 7);
});

test("stepTraders installs the hooks once and keeps existing ones", () => {
  const custom = { yardSearch: () => null };
  const state = { walkers: [], tradeHooks: custom };
  stepTraders(state);
  assert.equal(state.tradeHooks, custom);
});

test("a trade moves one native load of 100 goods", () => {
  assert.equal(TRADE_LOAD, 100);
  const state = makeCity({ stock: 100 });
  assert.equal(TRADE_HOOKS.tradeExport(state, { x: 0, y: 0 }, YARD), WHEAT);
  assert.equal(state.buildings[BAY].storedAmount, 0);
});

test("a trader does not take a stock shorter than one load", () => {
  const state = makeCity({ stock: 99 });
  assert.equal(TRADE_HOOKS.storageCanExport(state, {}, YARD), 0);
  assert.equal(TRADE_HOOKS.tradeExport(state, { x: 0, y: 0 }, YARD), 0);
  assert.equal(state.buildings[BAY].storedAmount, 99);
});

test("a load that does not fit goes to the backup search, which delivers the resource of the main cursor", () => {
  const state = makeCity({ stock: 350 });
  state.storages[1].acceptAmount[WHEAT] = 400;
  state.city.treasury = 1000;
  state.city.tradeStatus[WHEAT] = TradeMode.import;
  state.city.tradeAmountHundreds[WHEAT] = 10;
  const walker = { x: 0, y: 0, tradeCityId: 1 };
  assert.equal(TRADE_HOOKS.tradeImport(state, walker, YARD), WHEAT + 1, "the backup cursor only tests, the main cursor names the load");
  assert.equal(state.buildings[BAY].storedAmount, 400, "the part of the first load that fits stays in the bay unpaid");
});

test("the export rules follow the trade status and the kept stock", () => {
  const state = makeCity({ stock: 300 });
  assert.equal(tradeCanExport(state, {}, WHEAT), true);
  state.city.tradeAmountHundreds[WHEAT] = 3;
  assert.equal(tradeCanExport(state, {}, WHEAT), false);
  state.city.tradeAmountHundreds[WHEAT] = 0;
  state.city.tradeStatus[WHEAT] = TradeMode.import;
  assert.equal(tradeCanExport(state, {}, WHEAT), false);
  state.city.tradeStatus[WHEAT] = TradeMode.exportSurplus;
  state.exportKeep = [];
  state.exportKeep[WHEAT] = 300;
  assert.equal(tradeCanExport(state, {}, WHEAT), false);
});

test("a trader reads what its city buys and sells from the city record, which a lost route clears", () => {
  const state = makeCity({ stock: 300 });
  const flags = () => new Array(36).fill(0);
  state.empire.objects[1].cityId = 1;
  state.empire.cities = [{ buys: flags(), sells: flags() }, { buys: flags(), sells: flags() }];
  state.empire.cities[1].buys[WHEAT] = 1;
  const trader = { tradeCityId: 1 };
  assert.equal(tradeCanExport(state, trader, WHEAT), true, "the record lists the resource");
  state.empire.cities[1].buys[WHEAT] = 0;
  assert.equal(tradeCanExport(state, trader, WHEAT), false, "the object still lists it, the record does not");
  state.city.treasury = 1000;
  state.city.tradeStatus[WHEAT] = TradeMode.import;
  state.city.tradeAmountHundreds[WHEAT] = 10;
  assert.equal(tradeCanImport(state, 1, WHEAT), false, "the record sells nothing");
  state.empire.cities[1].sells[WHEAT] = 1;
  assert.equal(tradeCanImport(state, 1, WHEAT), true);
});

test("the export takes the last stocked room, not the largest stock", () => {
  const state = makeCity({ stock: 100 });
  const other = 6;
  state.city.tradeStatus[other] = TradeMode.export;
  state.city.resourcesStored[other] = 900;
  state.buildings[3].subtype = other;
  state.buildings[3].storedAmount = 900;
  assert.equal(exportableResource(state, YARD), other);
  state.buildings[3].storedAmount = 50;
  assert.equal(exportableResource(state, YARD), 0, "a short stock of the last room ends the walk");
});

test("a caravan trades at the upgraded storage yard and at no other building", () => {
  const selling = makeCity();
  selling.city.tradeStatus[WHEAT] = TradeMode.import;
  selling.city.tradeAmountHundreds[WHEAT] = 10;
  selling.city.treasury = 1000;
  selling.buildings[YARD].buildingType = BuildingType.StorageYardUp;
  const walker = { x: 0, y: 0, tradeCityId: 1 };
  assert.equal(TRADE_HOOKS.tradeImport(selling, walker, YARD), WHEAT);
  const buying = makeCity({ stock: 300 });
  buying.buildings[YARD].buildingType = BuildingType.StorageYardUp;
  assert.equal(TRADE_HOOKS.tradeExport(buying, walker, YARD), WHEAT);
  buying.buildings[YARD].buildingType = BuildingType.Firehouse;
  assert.equal(TRADE_HOOKS.tradeExport(buying, walker, YARD), 0);
});
