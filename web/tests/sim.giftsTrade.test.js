// Tests for the Pharaoh gift port (js/sim/giftEvents.js) and the trade route hooks of scenarioHooks.js.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createMessageQueue, MessageId } from "../js/sim/cityMessages.js";
import { EventType, processScenarioEvent } from "../js/sim/events.js";
import { GiftState, processGift } from "../js/sim/giftEvents.js";
import { createEventTrade, createEventHooks } from "../js/sim/scenarioHooks.js";
import { ResourceId } from "../js/sim/buildMenu.js";

/**
 * Builds a gift event record with default fields: a deben gift of 100 due in year 1200 month 3.
 * @param {Object} overrides fields replaced on the record
 * @returns {Object} gift record
 */
function makeGift(overrides = {}) {
  return {
    id: 4, type: EventType.giftFromPharaoh, month: 3, flags: 0, subtype: 0, parentId: -1,
    itemRuntimeValue: ResourceId.Deben, amountRuntimeValue: 100, yearRuntimeValue: 0, routeRuntimeValue: 0,
    onCompleted: -1, onRefusal: -1, onTooLate: -1, onDefeat: -1, state: 0, isActive: 0,
    monthsInitial: 0, monthsLeft: 0, senderFaction: 0,
    ...overrides,
  };
}

/**
 * Builds a city state for the gift tests.
 * @param {Object} [overrides] fields replaced on the state
 * @returns {Object} city state with a message queue and a treasury
 */
function makeState(overrides = {}) {
  return {
    year: 1200, month: 3, scenario: { startYear: 1200 }, messageOptions: 0, eventPopup: 0,
    cityMessages: createMessageQueue(),
    city: { treasury: 500, carriedIncomeCurrentYear: 0 },
    ...overrides,
  };
}

/**
 * Lists the message types posted to the queue.
 * @param {Object} state city state with cityMessages
 * @returns {number[]} message type ids in posting order
 */
function postedTypes(state) {
  return state.cityMessages.records.filter((record) => record.type !== 0).map((record) => record.type);
}

test("a deben gift due this month is offered with the alternative notice and posts the gift message", () => {
  const state = makeState();
  const gift = makeGift();
  processGift(state, gift);
  assert.equal(gift.isActive, 1);
  assert.equal(gift.state, GiftState.offered - 1);
  assert.equal(state.eventPopup, 1);
  assert.deepEqual(postedTypes(state), [MessageId.Gift]);
  assert.equal(state.city.treasury, 500, "an offer does not pay");
});

test("a gift outside its month or a chain-only gift does nothing", () => {
  const state = makeState();
  const late = makeGift({ month: 4 });
  processGift(state, late);
  assert.equal(late.isActive, 0);
  const chained = makeGift({ flags: 1 });
  processGift(state, chained);
  assert.equal(chained.isActive, 0);
  assert.deepEqual(postedTypes(state), []);
});

test("a goods gift without storage has no room: the offer waits, then reminds and ends too late", () => {
  const state = makeState();
  const gift = makeGift({ itemRuntimeValue: 1 });
  processGift(state, gift);
  assert.equal(gift.state, GiftState.offered);
  assert.equal(gift.monthsLeft, 1);
  processGift(state, gift);
  assert.equal(gift.state, GiftState.reminded);
  assert.equal(postedTypes(state).length, 2);
  processGift(state, gift);
  assert.equal(gift.state, GiftState.tooLate, "a reminder without room is too late");
  processGift(state, gift);
  assert.equal(gift.state, GiftState.finished);
  assert.equal(gift.isActive, 0);
  assert.equal(gift.flags & 4, 4, "the finished gift is marked fired");
});

test("an accepted deben gift is paid into the treasury and the carried income of the year", () => {
  const state = makeState();
  const gift = makeGift({ state: GiftState.accepted, isActive: 1 });
  processGift(state, gift);
  assert.equal(state.city.treasury, 600);
  assert.equal(state.city.carriedIncomeCurrentYear, 100);
  assert.equal(gift.state, GiftState.finished);
  assert.equal(gift.isActive, 0);
  assert.deepEqual(postedTypes(state), [MessageId.Gift]);
});

test("a refused gift pays nothing and ends; a finished gift is not processed again", () => {
  const state = makeState();
  const gift = makeGift({ state: GiftState.refused, isActive: 1 });
  processGift(state, gift);
  assert.equal(state.city.treasury, 500);
  assert.equal(gift.state, GiftState.finished);
  processGift(state, gift);
  assert.deepEqual(postedTypes(state), [MessageId.Gift]);
});

test("a demand increase on an open route raises the limit to the low step and posts the route message", () => {
  const empire = {
    objects: [{ kind: 1, routeId: 0, isOpen: true, index: 5 }],
    limits: [new Array(36).fill(0)],
  };
  const state = makeState({ empire, city: { treasury: 500, tradeStatus: new Array(36).fill(0) } });
  state.trade = createEventTrade(undefined, state);
  state.eventHooks = createEventHooks();
  const event = {
    id: 2, type: EventType.demandIncrease, month: 3, flags: 0, yearRuntimeValue: 0, routeRuntimeValue: 0,
    itemRuntimeValue: 3, amountRuntimeValue: 0, onCompleted: -1, state: 0, isActive: 0,
  };
  processScenarioEvent(state, event);
  assert.equal(empire.limits[0][3], 15);
  assert.ok(postedTypes(state).includes(273), "the demand message is posted for an open route");
  assert.equal(state.trade.cityForRoute(0), 5);
  assert.equal(state.trade.routeOpen(0), true);
  assert.equal(state.trade.routeOpen(1), false);
});

test("the route limits read and write the empire rows as a flat array of 36 resources per route", () => {
  const empire = { objects: [], limits: [new Array(36).fill(0), new Array(36).fill(7)] };
  const state = makeState({ empire });
  const trade = createEventTrade(undefined, state);
  assert.equal(trade.routeLimits[36 + 2], 7);
  trade.routeLimits[36 + 2] = 40;
  assert.equal(empire.limits[1][2], 40);
  assert.equal(trade.routeLimits[99], 0, "a missing row reads as zero");
  trade.routeLimits[99] = 5;
  assert.equal(empire.limits.length, 2, "a missing row is not written");
});

test("an accepted gift carries its answers and amount in the message and chains its follow-up", () => {
  const state = makeState();
  const chained = [];
  state.eventHooks = { ...state.eventHooks, isChainTarget: () => true, chain: (_state, event, target, outcome) => chained.push([target, outcome]) };
  const gift = makeGift({ onCompleted: 9 });
  processGift(state, gift);
  assert.equal(state.cityMessages.records[0].phrases[11], 5);
  gift.state = GiftState.accepted;
  processGift(state, gift);
  assert.equal(state.cityMessages.records[1].phrases[10], 100);
  assert.deepEqual(chained, [[9, 0]]);
});
