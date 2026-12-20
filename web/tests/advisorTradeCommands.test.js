// Tests for the trade advisor commands (js/ui/advisors/pages/tradePage.js): the row lookup, the status command, the
// price filter and the list scroll, on a list of 20 resources.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  resourceForRow, setRowTradeStatus, toggleTradeFilter, scrollTradeList,
} from "../js/ui/advisors/pages/tradePage.js";
import { TradeMode } from "../js/sim/empireTrade.js";
import { RESOURCE_COUNT, EmpireCityType, EmpireObjectKind } from "../js/sim/empire.js";

/** Resource codes of the list: 20 entries, so the scroll range is 1 to 6. */
const LIST = Array.from({ length: 20 }, (_, i) => i + 1);

/**
 * Builds a city state with the list and no trading city, so every status request is refused unless it is None.
 * @param {number} [scroll=1] first row of the list
 * @returns {Object} city state with the list order
 */
function makeState(scroll = 1) {
  return {
    city: { tradeStatus: new Array(RESOURCE_COUNT).fill(0), resourceScroll: scroll, resourceListFilter: 0 },
    resourceIds: LIST,
    empire: {
      objects: [{ index: 0, kind: EmpireObjectKind.Ornament }, { index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: true, routeId: 1, sold: [2], bought: [] }],
      routes: [],
      limits: [[], [0, 0, 10]],
      traded: [],
    },
  };
}

test("resourceForRow follows the scroll position", () => {
  assert.equal(resourceForRow(makeState(1), 0), 1);
  assert.equal(resourceForRow(makeState(3), 0), 3);
  assert.equal(resourceForRow(makeState(3), 14), 17);
});

test("setRowTradeStatus sets the status of the resource in a row when the empire can serve it", () => {
  const state = makeState(1);
  assert.equal(setRowTradeStatus(state, 1, TradeMode.import), TradeMode.import);
  assert.equal(state.city.tradeStatus[2], TradeMode.import);
  assert.equal(setRowTradeStatus(state, 0, TradeMode.import), TradeMode.none);
});

test("setRowTradeStatus refuses an empty row", () => {
  assert.equal(setRowTradeStatus(makeState(1), 40, TradeMode.export), -1);
});

test("toggleTradeFilter flips the price filter", () => {
  const state = makeState();
  assert.equal(toggleTradeFilter(state), 1);
  assert.equal(toggleTradeFilter(state), 0);
});

test("scrollTradeList keeps the first row between 1 and the list length less 14", () => {
  const state = makeState(1);
  assert.equal(scrollTradeList(state, 3), 4);
  assert.equal(scrollTradeList(state, 100), 6);
  assert.equal(scrollTradeList(state, -100), 1);
});

test("a list that fits on the page does not scroll", () => {
  const state = makeState(1);
  state.resourceIds = LIST.slice(0, 5);
  assert.equal(scrollTradeList(state, 2), 1);
});
