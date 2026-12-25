// Tests for the land caravan spawn (js/sim/tradeSpawn.js): the weight of a city, the caravan with its two donkeys at
// the kingdom entry, the entry delay and the cooldown, and the sea routes that are skipped.
import { test } from "node:test";
import assert from "node:assert/strict";
import { spawnTradeCaravans, tradeWeight } from "../js/sim/tradeSpawn.js";
import { stepTraders } from "../js/sim/trade.js";
import { WalkerState } from "../js/sim/cityState.js";
import { TraderType, TradeCaravanAction } from "../js/sim/walkerTypes/traders.js";
import { EmpireCityType, EmpireObjectKind, EmpireRouteKind, RESOURCE_COUNT } from "../js/sim/empire.js";

/** Resources of the fixture: two the city lists, with a fee of 30 (weight 3) each. */
const FIRST = 4;
const SECOND = 6;
/** Route ids: land route 1, sea route 2. */
const LAND_ROUTE = 1;
const SEA_ROUTE = 2;
/** Walker table size of the fixture. */
const SLOTS = 12;

/**
 * Builds a state with one open trading city on the given route, a kingdom entry and an empty walker table.
 * @param {{route?: number, fees?: number[]}} [options] route id and the route limits of the two resources
 * @returns {Object} city state with the empire data
 */
function makeState({ route = LAND_ROUTE, fees = [30, 30] } = {}) {
  const limits = [];
  limits[route] = new Array(RESOURCE_COUNT).fill(0);
  limits[route][FIRST] = fees[0];
  limits[route][SECOND] = fees[1];
  const routes = [];
  routes[LAND_ROUTE] = { kind: EmpireRouteKind.Land };
  routes[SEA_ROUTE] = { kind: EmpireRouteKind.Sea };
  const walkers = Array.from({ length: SLOTS }, (_, id) => ({ id, state: WalkerState.Unused }));
  return {
    city: { kingdomEntryX: 3, kingdomEntryY: 4, landTraderCooldown: 0, seaTraderCooldown: 0, raNoTradeMonths: 0 },
    walkers,
    empire: {
      objects: [
        { index: 0, kind: EmpireObjectKind.Ornament },
        {
          index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: true, routeId: route,
          sold: [FIRST], bought: [SECOND], traderEntryDelay: 0,
        },
      ],
      routes,
      limits,
      traded: [],
    },
  };
}

test("a fee of 30 on two resources gives a weight of three", () => {
  const state = makeState();
  const weight = tradeWeight(state.empire.objects[1], state.empire, { bonus: 0, penalty: 0, minorPenalty: 0 });
  assert.equal(weight, 3);
});

test("the weight averages the candidates and rounds up", () => {
  const state = makeState({ fees: [30, 10] });
  assert.equal(tradeWeight(state.empire.objects[1], state.empire, { bonus: 0, penalty: 0, minorPenalty: 0 }), 2);
});

test("an open land city sends a caravan with two donkeys from the kingdom entry", () => {
  const state = makeState();
  const leader = spawnTradeCaravans(state);
  assert.ok(leader > 0);
  const caravan = state.walkers[leader];
  assert.equal(caravan.type, TraderType.tradeCaravan);
  assert.equal(caravan.x, 3);
  assert.equal(caravan.y, 4);
  assert.equal(caravan.tradeCityId, 1);
  assert.equal(caravan.actionState, TradeCaravanAction.waiting);
  assert.equal(caravan.waitTicks, 10);
  const donkeys = state.walkers.filter((w) => w.type === TraderType.caravanDonkey);
  assert.equal(donkeys.length, 2);
  assert.equal(donkeys[0].leadingWalkerId, leader);
  assert.equal(donkeys[1].leadingWalkerId, donkeys[0].id);
  assert.equal(state.empire.objects[1].traderWalkers[0], leader);
  assert.equal(state.empire.objects[1].traderEntryDelay, 4);
});

test("the caravan and its donkeys belong to the current player", () => {
  const state = makeState();
  state.currentPlayer = 1;
  const leader = spawnTradeCaravans(state);
  const made = state.walkers.filter((w) => w.type === TraderType.tradeCaravan || w.type === TraderType.caravanDonkey);
  assert.equal(made.length, 3);
  assert.ok(made.every((w) => w.owner === 1));
  assert.equal(state.walkers[leader].owner, 1);
});

test("the entry delay counts down before the next caravan", () => {
  const state = makeState();
  state.empire.objects[1].traderEntryDelay = 2;
  assert.equal(spawnTradeCaravans(state), 0);
  assert.equal(state.empire.objects[1].traderEntryDelay, 1);
});

test("a running cooldown blocks the caravan but resets the entry delay", () => {
  const state = makeState();
  state.city.landTraderCooldown = 3;
  assert.equal(spawnTradeCaravans(state), 0);
  assert.equal(state.city.landTraderCooldown, 2);
  assert.equal(state.empire.objects[1].traderEntryDelay, 4);
  assert.equal(state.walkers.some((w) => w.state !== WalkerState.Unused), false);
});

test("a sea city does not send a caravan", () => {
  const state = makeState({ route: SEA_ROUTE });
  assert.equal(spawnTradeCaravans(state), 0);
});

test("stepTraders runs the caravan spawn once the empire data exists", () => {
  const state = makeState();
  stepTraders(state);
  assert.equal(state.walkers.filter((w) => w.type === TraderType.tradeCaravan).length, 1);
});

test("without empire data nothing spawns", () => {
  const state = makeState();
  delete state.empire;
  assert.equal(spawnTradeCaravans(state), 0);
});

test("a caravan spawn that finds the walker table full ends the update, with id 0 in the slot and no trader record", () => {
  const state = makeState();
  // A second open city, which would send its own caravan if the update went on after the first one.
  state.empire.objects.push({ ...state.empire.objects[1], index: 2, traderEntryDelay: 0 });
  for (let id = 1; id < SLOTS; id += 1) state.walkers[id].state = WalkerState.Alive;
  assert.equal(spawnTradeCaravans(state), 0);
  assert.equal(state.empire.objects[1].traderWalkers[0], 0);
  assert.equal(state.empire.objects[1].traderEntryDelay, 4, "the entry delay of the first city was set");
  assert.equal(state.empire.objects[2].traderEntryDelay, 0, "the second city was not reached");
  assert.equal(state.walkers[0].tradeCityId, 1, "the caravan fields went to record zero");
  assert.equal(state.walkers[0].leadingWalkerId, 0, "both donkeys wrote record zero behind a leader of id 0");
  assert.equal(state.walkers[0].state, WalkerState.Unused);
  assert.equal(state.traderTable, undefined, "no trader record was taken");
});
