// Tests for the scenario event port (js/sim/events.js) and the event record decoder (js/assets/saveFile.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { createMessageQueue } from "../js/sim/cityMessages.js";
import {
  EventType, EventFlag, isEventDue, processScenarioEvent, runScenarioEvents, stepEarthquake, runEarthquakeSteps,
} from "../js/sim/events.js";
import { decodeScenarioEvents } from "../js/assets/saveFile.js";

/**
 * Fixed random generator with a 15-bit value.
 * @param {number} random1_15Bit value returned by advance()
 * @returns {{advance: function(): Object}} generator
 */
function fixedRng(random1_15Bit) {
  return { advance: () => ({ seed1: 0, random1_15Bit, random1_7Bit: 0 }) };
}

/**
 * Builds an event record with default fields.
 * @param {Object} overrides fields replaced on the record
 * @returns {Object} event record
 */
function makeEvent(overrides = {}) {
  return {
    id: 1, type: EventType.message, month: 3, flags: 0, subtype: 0, parentId: -1,
    itemRuntimeValue: 0, amountRuntimeValue: 0, yearRuntimeValue: 0, routeRuntimeValue: 0,
    onCompleted: -1, onRefusal: -1, onTooLate: -1, onDefeat: -1, state: 0, isActive: 0,
    earthquakeDuration: 0, earthquakeDelay: 1, earthquakeTicks: 0,
    earthquakeLocations: [5, 5, 6, 6, 7, 7, 8, 8], earthquakeStep: 0, senderFaction: 0,
    ...overrides,
  };
}

/**
 * Builds a city state for event tests.
 * @param {Object} overrides fields replaced on the state
 * @returns {Object} city state
 */
function makeState(overrides = {}) {
  return {
    year: 1200, month: 3, mapWidth: 20, mapHeight: 20, climate: 0,
    scenario: { startYear: 1200 },
    cityMessages: createMessageQueue(),
    messageOptions: 0,
    rng: fixedRng(0),
    city: {
      wageRateKingdom: 20, kingdomRating: 50, healthRating: 70, ignoredRequestPenalty: 0,
      population: 0,
    },
    ratingHooks: { templeWageBonus: 0 },
    ...overrides,
  };
}

/**
 * Lists the message ids that were posted to a state.
 * @param {Object} state city state
 * @returns {number[]} message type ids
 */
function postedTypes(state) {
  return state.cityMessages.records.filter((record) => record.type !== 0).map((record) => record.type);
}

test("an event is due only in its year and month and when not fired or chain-only", () => {
  const state = makeState();
  const event = makeEvent({ yearRuntimeValue: 0, month: 3 });
  assert.equal(isEventDue(state, event), true);
  assert.equal(isEventDue(state, makeEvent({ yearRuntimeValue: 0, month: 4 })), false);
  assert.equal(isEventDue(state, makeEvent({ yearRuntimeValue: 1, month: 3 })), false);
  assert.equal(isEventDue(state, makeEvent({ yearRuntimeValue: 0, month: 3, flags: EventFlag.fired })), false);
  assert.equal(isEventDue(state, makeEvent({ yearRuntimeValue: 0, month: 3, flags: EventFlag.chainOnly })), false);
  assert.equal(isEventDue(state, makeEvent({ yearRuntimeValue: 0, month: 3, flags: EventFlag.fired }), true), true);
});

test("a due price increase raises the buy and sell prices and posts a message", () => {
  const state = makeState({
    trade: { prices: [10, 10, 4, 4], routeLimits: [], resourceCount: 2 },
  });
  const event = makeEvent({ type: EventType.priceIncrease, yearRuntimeValue: 0, month: 3, itemRuntimeValue: 1,
    amountRuntimeValue: 3 });
  processScenarioEvent(state, event);
  assert.deepEqual(state.trade.prices, [10, 10, 7, 7]);
  assert.ok(event.flags & EventFlag.fired);
  assert.ok(postedTypes(state).includes(277));
});

test("a price decrease stops at the floor and does nothing when the buy price is zero", () => {
  const state = makeState({ trade: { prices: [5, 5, 1, 1], routeLimits: [], resourceCount: 2 } });
  processScenarioEvent(state, makeEvent({ type: EventType.priceDecrease, itemRuntimeValue: 1, amountRuntimeValue: 3 }));
  assert.deepEqual(state.trade.prices, [5, 5, 2, 0]);
  const quiet = makeState({ trade: { prices: [0, 0, 0, 0], routeLimits: [], resourceCount: 2 } });
  processScenarioEvent(quiet, makeEvent({ type: EventType.priceDecrease, itemRuntimeValue: 1, amountRuntimeValue: 3 }));
  assert.deepEqual(quiet.trade.prices, [0, 0, 0, 0]);
});

test("a wage raise stops at the wage maximum, counting the temple bonus", () => {
  const state = makeState({ city: { wageRateKingdom: 40, kingdomRating: 0, healthRating: 0, ignoredRequestPenalty: 0 },
    ratingHooks: { templeWageBonus: 0 } });
  processScenarioEvent(state, makeEvent({ type: EventType.wageIncrease, amountRuntimeValue: 5 }));
  assert.equal(state.city.wageRateKingdom, 45);
  const blocked = makeState({ city: { wageRateKingdom: 40, kingdomRating: 0, healthRating: 0, ignoredRequestPenalty: 0 },
    ratingHooks: { templeWageBonus: 2 } });
  processScenarioEvent(blocked, makeEvent({ type: EventType.wageIncrease, amountRuntimeValue: 5 }));
  assert.equal(blocked.city.wageRateKingdom, 40);
});

test("a reputation decrease lowers the kingdom rating and records the ignored-request penalty", () => {
  const state = makeState();
  const event = makeEvent({ type: EventType.reputationDecrease, amountRuntimeValue: 7 });
  processScenarioEvent(state, event);
  assert.equal(state.city.kingdomRating, 43);
  assert.equal(state.city.ignoredRequestPenalty, 7);
  assert.equal(event.isActive, 0);
});

test("contaminated water asks the host for a health change by the health band", () => {
  const seen = [];
  const state = makeState({ city: { wageRateKingdom: 0, kingdomRating: 0, healthRating: 85, ignoredRequestPenalty: 0 },
    eventHooks: { changeHealth: (_s, delta) => seen.push(delta) } });
  processScenarioEvent(state, makeEvent({ type: EventType.contaminatedWater }));
  assert.deepEqual(seen, [-50]);
});

test("the monthly pass skips chain-only events and runs the rest in table order", () => {
  const order = [];
  const state = makeState({
    scenarioEvents: [
      makeEvent({ id: 0, type: EventType.locusts, flags: EventFlag.chainOnly }),
      makeEvent({ id: 1, type: EventType.locusts }),
    ],
    eventHooks: { locusts: () => order.push("locusts") },
  });
  runScenarioEvents(state);
  assert.deepEqual(order, ["locusts"]);
});

test("a due earthquake starts, breaks its first tile and posts the earthquake message", () => {
  const broken = [];
  const state = makeState({ eventHooks: { breakTile: (_s, x, y) => broken.push([x, y]) } });
  const event = makeEvent({ type: EventType.earthquake, earthquakeLocations: [3, 4, 0, 0, 0, 0, 0, 0] });
  assert.equal(stepEarthquake(state, event), 1);
  assert.equal(event.state, 1);
  assert.equal(event.isActive, 1);
  assert.deepEqual(broken, [[3, 4]]);
  assert.ok(postedTypes(state).includes(261));
});

test("a running earthquake moves a front inside the map and ends after its duration", () => {
  const event = makeEvent({ type: EventType.earthquake, state: 1, isActive: 1, amountRuntimeValue: 0,
    earthquakeLocations: [0, 0, 9, 9, 0, 0, 0, 0], earthquakeDelay: 1 });
  const rng = { values: { random1_7Bit: 17 }, advance: () => { throw new Error("the step reads without advancing"); } };
  const state = makeState({ rng, mapWidth: 10, mapHeight: 10, scenarioEvents: [event] });
  runEarthquakeSteps(state);
  assert.equal(event.earthquakeStep, 1);
  assert.equal(event.state, 1);
  assert.equal(event.earthquakeDuration, 1);
  event.earthquakeDuration = 24;
  stepEarthquake(state, event);
  assert.equal(event.state, 2);
  assert.equal(event.isActive, 0);
});

test("the event decoder reads the named fields of each 124-byte record", () => {
  const data = new Uint8Array(4 + 124);
  const view = new DataView(data.buffer);
  view.setInt32(0, 1, true);
  view.setInt16(4, 7, true);
  data[6] = EventType.priceIncrease;
  data[7] = 3;
  view.setInt16(4 + 4, 9, true);
  view.setInt16(4 + 36, 2, true);
  view.setUint32(4 + 40, EventFlag.byFavour, true);
  const [record] = decodeScenarioEvents({ data });
  assert.equal(record.id, 7);
  assert.equal(record.type, EventType.priceIncrease);
  assert.equal(record.month, 3);
  assert.equal(record.itemRuntimeValue, 9);
  assert.equal(record.onCompleted, 2);
  assert.equal(record.flags, EventFlag.byFavour);
  assert.equal(record.earthquakeLocations.length, 8);
});

test("the event decoder keeps the bytes after the chain mark, the last thirteen of the record", () => {
  const RECORD = 124;
  const TAIL_START = 111;
  const data = new Uint8Array(4 + RECORD);
  new DataView(data.buffer).setInt32(0, 1, true);
  for (let at = TAIL_START; at < RECORD; at += 1) data[4 + at] = at;
  const [record] = decodeScenarioEvents({ data });
  assert.deepEqual(record.reserved, Array.from({ length: RECORD - TAIL_START }, (_, i) => TAIL_START + i));
});
