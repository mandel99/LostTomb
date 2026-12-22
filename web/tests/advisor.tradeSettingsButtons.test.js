// Tests for the actions of the resource settings window (js/sim/resourceSettings.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { changeTradeAmount, pressExport, pressImport, toggleIndustry, toggleStockpile, tradeAmountLimit } from "../js/sim/resourceSettings.js";
import { TradeMode } from "../js/sim/empireTrade.js";
import { EmpireCityType, EmpireObjectKind, RESOURCE_COUNT } from "../js/sim/empire.js";

const SOLD = 5;

/**
 * City state with one open trading city that sells SOLD.
 * @returns {object} city state with the empire data
 */
function tradeState() {
  const limits = [];
  limits[1] = new Array(RESOURCE_COUNT).fill(0);
  limits[1][SOLD] = 10;
  return {
    city: { tradeStatus: new Array(RESOURCE_COUNT).fill(0), tradeAmountHundreds: new Array(RESOURCE_COUNT).fill(0),
      resourcePermissions: new Array(RESOURCE_COUNT).fill(0), resourceStockpiled: new Array(RESOURCE_COUNT).fill(0), raTradeBonusMonths: 0, raTradePenaltyMonths: 0,
      raTradeMinorPenaltyMonths: 0 },
    empire: {
      objects: [
        { index: 0, kind: EmpireObjectKind.Ornament },
        { index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: true, routeId: 1,
          sold: [SOLD], bought: [] },
      ],
      limits,
      traded: [],
    },
  };
}

test("the import button cycles as the native import rule and refuses with the native warnings", () => {
  const state = tradeState();
  assert.equal(pressImport(state, SOLD), null);
  assert.equal(state.city.tradeStatus[SOLD], TradeMode.importAsNeeded);
  assert.deepEqual(pressImport(state, SOLD + 1), { title: 112, body: 113 });
  state.empire.objects[1].isOpen = false;
  assert.deepEqual(pressImport(state, SOLD), { title: 116, body: 118 });
  assert.deepEqual(pressExport(state, SOLD), { title: 114, body: 115 });
});

test("the amount arrows keep the amount within the resource limit", () => {
  const state = tradeState();
  changeTradeAmount(state, SOLD, 1);
  assert.equal(state.city.tradeAmountHundreds[SOLD], 0);
  changeTradeAmount(state, SOLD, 0);
  assert.equal(state.city.tradeAmountHundreds[SOLD], 1);
  assert.equal(tradeAmountLimit(10, 50000), 10000);
  assert.equal(tradeAmountLimit(11, 50000), 15000);
  assert.equal(tradeAmountLimit(12, 50000), 30000);
  assert.equal(tradeAmountLimit(5, 50000), 15000);
  assert.equal(tradeAmountLimit(5, -1), 0);
});

test("stockpiling ends an export and the industry switch needs a building", () => {
  const state = tradeState();
  state.city.tradeStatus[SOLD] = TradeMode.export;
  toggleStockpile(state, SOLD);
  assert.equal(state.city.resourceStockpiled[SOLD], 1);
  assert.equal(state.city.tradeStatus[SOLD], TradeMode.none);
  toggleIndustry(state, SOLD);
  assert.equal(state.city.resourcePermissions[SOLD], 0);
  state.serviceTotals = new Array(RESOURCE_COUNT).fill(0);
  state.serviceTotals[1] = 2;
  toggleIndustry(state, 9);
  assert.equal(state.city.resourcePermissions[9], 1);
});
