// Tests for the event action handlers of js/sim/events.js against game/events/EventActions.c.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createMessageQueue } from "../js/sim/cityMessages.js";
import { createCrtRandom, crtRandomNext } from "../js/sim/random.js";
import { EventType, EventFlag, invasionCalledOff, processScenarioEvent } from "../js/sim/events.js";

/**
 * Builds an event record with the fields the action handlers read.
 * @param {Object} overrides fields replaced on the record
 * @returns {Object} event record
 */
function makeEvent(overrides = {}) {
  return {
    id: 4, type: EventType.message, month: 3, flags: 0, subtype: 0, parentId: -1,
    itemRuntimeValue: 0, amountRuntimeValue: 0, yearRuntimeValue: 0, routeRuntimeValue: 0,
    onCompleted: -1, onRefusal: -1, onTooLate: -1, onDefeat: -1, state: 0, isActive: 0,
    senderFaction: 0, ...overrides,
  };
}

/**
 * Builds a city state for the action handlers, with a message queue and a host trade state.
 * @param {Object} overrides fields replaced on the state
 * @returns {Object} city state
 */
function makeState(overrides = {}) {
  return {
    year: 1200, month: 3, climate: 0, scenario: { startYear: 1200 },
    cityMessages: createMessageQueue(), messageOptions: 0, eventPopup: 0,
    city: { wageRateKingdom: 20, kingdomRating: 50, healthRating: 70, ignoredRequestPenalty: 0 },
    ratingHooks: { templeWageBonus: 0 },
    ...overrides,
  };
}

test("invasionCalledOff clears the active flag and marks the event fired", () => {
  const event = makeEvent({ type: EventType.invasion, isActive: 1 });
  invasionCalledOff(event);
  assert.equal(event.isActive, 0);
  assert.equal((event.flags & EventFlag.fired) !== 0, true);
});

test("a message event raises the event popup and chains its target", () => {
  const chained = [];
  const event = makeEvent({ type: EventType.message, subtype: 1, onCompleted: 9 });
  const state = makeState({
    eventHooks: {
      isChainTarget: (_s, _e, target) => target === 9,
      chain: (_s, _e, target, action) => chained.push([target, action]),
    },
  });
  processScenarioEvent(state, event);
  assert.equal(state.eventPopup, 1);
  assert.equal(state.cityMessages.records.some((r) => r.type !== undefined), true);
  assert.deepEqual(chained, [[9, 0]]);
  assert.equal((event.flags & EventFlag.fired) !== 0, true);
});

test("a price decrease on an empty price row fires without chaining, as the native early return", () => {
  const chained = [];
  const event = makeEvent({ type: EventType.priceDecrease, itemRuntimeValue: 1, amountRuntimeValue: 5, onCompleted: 2 });
  const prices = [9, 9, 9, 0];
  const state = makeState({
    trade: { prices, routeLimits: [], resourceCount: 2 },
    eventHooks: { isChainTarget: () => true, chain: (_s, _e, target) => chained.push(target) },
  });
  processScenarioEvent(state, event);
  assert.deepEqual(prices, [9, 9, 9, 0]);
  assert.deepEqual(chained, []);
  assert.equal((event.flags & EventFlag.fired) !== 0, true);
});

test("a price increase raises both values of the row", () => {
  const event = makeEvent({ type: EventType.priceIncrease, itemRuntimeValue: 1, amountRuntimeValue: 3 });
  const prices = [1, 2, 10, 20];
  processScenarioEvent(makeState({ trade: { prices, routeLimits: [], resourceCount: 2 } }), event);
  assert.deepEqual(prices, [1, 2, 13, 23]);
});

test("a price decrease above the buy floor lowers both values", () => {
  const event = makeEvent({ type: EventType.priceDecrease, itemRuntimeValue: 0, amountRuntimeValue: 3 });
  const prices = [10, 8];
  processScenarioEvent(makeState({ trade: { prices, routeLimits: [], resourceCount: 2 } }), event);
  assert.deepEqual(prices, [7, 5]);
});

test("a demand increase raises the route limit by the native steps", () => {
  const cases = [[0, 15], [14, 15], [15, 25], [24, 25], [25, 40], [39, 40], [40, 40]];
  for (const [before, after] of cases) {
    const event = makeEvent({ type: EventType.demandIncrease, itemRuntimeValue: 0, routeRuntimeValue: 0 });
    const routeLimits = [before];
    processScenarioEvent(makeState({ trade: { prices: [], routeLimits, resourceCount: 1, routeOpen: () => false } }), event);
    assert.equal(routeLimits[0], after, `limit ${before}`);
  }
});

test("a demand decrease lowers the route limit and refreshes the resource status", () => {
  const event = makeEvent({ type: EventType.demandDecrease, itemRuntimeValue: 2, routeRuntimeValue: 0 });
  const routeLimits = [0, 0, 30];
  const updated = [];
  const trade = {
    prices: [], routeLimits, resourceCount: 3, routeOpen: () => false,
    statusUpdate: (resource) => updated.push(resource),
  };
  processScenarioEvent(makeState({ trade }), event);
  assert.equal(routeLimits[2], 25);
  assert.deepEqual(updated, [2]);
});

test("the land trade problem phrase follows the low byte of the climate", () => {
  const phrasesFor = (climate) => {
    let seen = null;
    const event = makeEvent({ type: EventType.landTradeProblem });
    const state = makeState({
      climate,
      trade: { prices: [], routeLimits: [], resourceCount: 1, cityCount: () => 1, setTraderCooldown: () => {} },
      eventHooks: { buildPayload: (_s, _e, phrases) => { seen = phrases.slice(); } },
    });
    processScenarioEvent(state, event);
    return seen;
  };
  // Climate 2 uses the land phrase; any other climate uses the other land phrase.
  assert.equal(phrasesFor(2)[1], 223);
  assert.equal(phrasesFor(2 + 256)[1], 223);
  assert.equal(phrasesFor(0)[1], 243);
});

test("a flood event draws its change from the CRT random and leaves the game generator alone", () => {
  const change = (crtRandomNext(createCrtRandom(7)) % 8 + 3) * 10;
  const settings = { nextQuality: 0 };
  const state = makeState({ crtSeed: 7, flood: { settings } });
  processScenarioEvent(state, makeEvent({ type: EventType.floodBetter }));
  assert.equal(settings.nextQuality, Math.min(100, change));
});
