// Tests for the empire trade rules (js/sim/empireTrade.js): the import and export checks on open trading cities,
// the trade status guard and setter, and the per-route traded counts.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  TradeMode, canImportResource, canExportResource, setTradeStatus, countTraded,
} from "../js/sim/empireTrade.js";
import { EmpireCityType, EmpireObjectKind, RESOURCE_COUNT } from "../js/sim/empire.js";

/** Resources used by the fixture: one the city sells, one the city buys. */
const SOLD = 5;
const BOUGHT = 7;
/** Route of the trading city. */
const ROUTE = 1;

/**
 * Builds a state with one trading city on route 1 that sells SOLD and buys BOUGHT, with a trade limit of 10 for each.
 * @param {{open?: boolean, limit?: number}} [options] whether the city is open and its route limit
 * @returns {Object} city state with the empire data
 */
function makeState({ open = true, limit = 10 } = {}) {
  const limits = [];
  limits[ROUTE] = new Array(RESOURCE_COUNT).fill(0);
  limits[ROUTE][SOLD] = limit;
  limits[ROUTE][BOUGHT] = limit;
  return {
    city: { tradeStatus: new Array(RESOURCE_COUNT).fill(0), raTradeBonusMonths: 0, raTradePenaltyMonths: 0, raTradeMinorPenaltyMonths: 0 },
    empire: {
      objects: [
        { index: 0, kind: EmpireObjectKind.Ornament },
        {
          index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: open, routeId: ROUTE,
          sold: [SOLD], bought: [BOUGHT],
        },
      ],
      routes: [],
      limits,
      traded: [],
    },
  };
}

test("an open trading city lets the empire import what it sells and export what it buys", () => {
  const state = makeState();
  assert.equal(canImportResource(state, SOLD), true);
  assert.equal(canImportResource(state, BOUGHT), false);
  assert.equal(canExportResource(state, BOUGHT), true);
  assert.equal(canExportResource(state, SOLD), false);
});

test("a closed city or a city without a limit trades nothing", () => {
  assert.equal(canImportResource(makeState({ open: false }), SOLD), false);
  assert.equal(canExportResource(makeState({ limit: 0 }), BOUGHT), false);
});

test("an import status is cleared when the empire cannot import the resource", () => {
  const state = makeState();
  state.city.tradeStatus[BOUGHT] = TradeMode.import;
  assert.equal(setTradeStatus(state, BOUGHT, TradeMode.import), TradeMode.none);
  assert.equal(setTradeStatus(state, SOLD, TradeMode.import), TradeMode.import);
});

test("an export status is cleared when the empire cannot export the resource", () => {
  const state = makeState();
  assert.equal(setTradeStatus(state, SOLD, TradeMode.exportSurplus), TradeMode.none);
  assert.equal(setTradeStatus(state, BOUGHT, TradeMode.export), TradeMode.export);
});

test("setTradeStatus refuses an unknown mode and a resource outside the table", () => {
  const state = makeState();
  assert.equal(setTradeStatus(state, SOLD, 9), -1);
  assert.equal(setTradeStatus(state, 0, TradeMode.import), -1);
  assert.equal(state.city.tradeStatus[SOLD], 0);
});

test("countTraded adds one to the route's traded table for the trading city", () => {
  const state = makeState();
  state.empire.traded[ROUTE] = new Array(RESOURCE_COUNT).fill(0);
  countTraded(state, 1, SOLD);
  countTraded(state, 1, SOLD);
  countTraded(state, 0, SOLD);
  assert.equal(state.empire.traded[ROUTE][SOLD], 2);
});

test("countTraded does nothing without empire data", () => {
  const state = { city: {} };
  assert.doesNotThrow(() => countTraded(state, 1, SOLD));
});
