// Tests for the luxury needs of a house (js/sim/houseTradeGoods.js) and the culture table (js/sim/empireCulture.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { houseTradeGoods } from "../js/sim/houseTradeGoods.js";
import { EMPIRE_CULTURE_TABLE, LUXURY_NAME_BASE, luxurySlotOfName } from "../js/sim/empireCulture.js";
import { EmpireCityType, EmpireObjectKind, RESOURCE_COUNT } from "../js/sim/empire.js";
import { ResourceId } from "../js/sim/buildMenu.js";
import { TradeMode } from "../js/sim/empireTrade.js";

/**
 * City state with a foreign trading city of the given culture that sells luxury goods, on a route with a limit.
 * @param {number} nameId city name id
 * @param {number} status trade status of luxury goods
 * @returns {object} city state with the empire data
 */
function luxuryState(nameId, status = TradeMode.none) {
  const limits = [];
  limits[1] = new Array(RESOURCE_COUNT).fill(0);
  limits[1][ResourceId.LuxuryGoods] = 10;
  const tradeStatus = new Array(RESOURCE_COUNT).fill(0);
  tradeStatus[ResourceId.LuxuryGoods] = status;
  return {
    city: { tradeStatus },
    serviceTotals: Object.assign(new Array(36).fill(0), { 19: 1 }),
    empire: {
      objects: [
        { index: 0, kind: EmpireObjectKind.Ornament },
        { index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: true, routeId: 1,
          nameId, sold: [ResourceId.LuxuryGoods], bought: [] },
      ],
      limits,
    },
  };
}

test("the culture table has 66 names and luxury names from the first luxury slot", () => {
  assert.equal(EMPIRE_CULTURE_TABLE.length, 66);
  assert.equal(luxurySlotOfName(0), 0);
  assert.equal(luxurySlotOfName(2), 2);
  assert.equal(luxurySlotOfName(99), -1);
  assert.equal(EMPIRE_CULTURE_TABLE[0][1], LUXURY_NAME_BASE);
});

test("an exporting house counts the trading city of its culture's luxury slot", () => {
  const nameId = 2;
  const { counts, count } = houseTradeGoods(luxuryState(nameId), false);
  assert.equal(counts[luxurySlotOfName(nameId)], 1);
  assert.equal(count, 1);
});

test("an import clears the slots of the cities that are already imported", () => {
  const imported = houseTradeGoods(luxuryState(2, TradeMode.import), true);
  assert.equal(imported.count, 0);
  const open = houseTradeGoods(luxuryState(2, TradeMode.none), true);
  assert.equal(open.counts[luxurySlotOfName(2)], 1);
});

test("without luxury industry the first slot is needed for imports", () => {
  const state = luxuryState(2);
  state.serviceTotals[19] = 0;
  assert.equal(houseTradeGoods(state, true).counts[0], 1);
});

test("the luxury kinds count the jewelers and the imported cultures (native EmpireCountLuxuryGoodsKinds)", async () => {
  const { countLuxuryKinds } = await import("../js/sim/tradeSpawn.js");
  const state = luxuryState(2, TradeMode.import);
  state.serviceTotals[19] = 0;
  assert.equal(countLuxuryKinds(state), 1);
  state.serviceTotals[19] = 1;
  assert.equal(countLuxuryKinds(state), 2);
  state.city.tradeStatus[ResourceId.LuxuryGoods] = TradeMode.export;
  assert.equal(countLuxuryKinds(state), 1);
});
