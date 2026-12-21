// Tests for the import and export buttons of the resource settings window (js/ui/advisors/pages/tradePage.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { pressTradeSettingsButton, tradeSettingsButtonAt } from "../js/ui/advisors/pages/tradePage.js";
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
    city: { tradeStatus: new Array(RESOURCE_COUNT).fill(0), raTradeBonusMonths: 0, raTradePenaltyMonths: 0,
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

test("the import and export buttons are found under their window rectangles", () => {
  assert.equal(tradeSettingsButtonAt(30, 220), "import");
  assert.equal(tradeSettingsButtonAt(400, 220), "export");
  assert.equal(tradeSettingsButtonAt(30, 100), null);
});

test("pressing the import button moves the status as the native import rule does", () => {
  const state = tradeState();
  assert.equal(pressTradeSettingsButton(state, SOLD, "import"), TradeMode.importAsNeeded);
  assert.equal(pressTradeSettingsButton(state, SOLD, "export"), -1);
  assert.equal(pressTradeSettingsButton(state, SOLD, "stockpile"), -1);
});
