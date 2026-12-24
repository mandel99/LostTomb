// Tests for the kingdom request and gift port (js/sim/requests.js) and the request hook of scenarioHooks.js.
import { test } from "node:test";
import assert from "node:assert/strict";
import { EventType, EventFlag } from "../js/sim/events.js";
import {
  RequestState, RequestItem, processRequest, dispatchRows, dispatchRequest, giftCosts, sendGift, donate,
  advanceGiftNames, isPendingRequest, REQUEST_REMINDER_MONTHS,
} from "../js/sim/requests.js";
import { createEventHooks } from "../js/sim/scenarioHooks.js";
import { createMessageQueue, MessageId, MessageOption, publish } from "../js/sim/cityMessages.js";

/**
 * Builds a request event record with default fields.
 * @param {Object} overrides fields replaced on the record
 * @returns {Object} request record
 */
function makeRequest(overrides = {}) {
  return {
    id: 1, type: EventType.request, month: 3, flags: 0, subtype: 0, parentId: -1,
    itemRuntimeValue: RequestItem.treasury, amountRuntimeValue: 100, yearRuntimeValue: 0, routeRuntimeValue: 0,
    onCompleted: -1, onRefusal: -1, onTooLate: -1, onDefeat: -1, state: RequestState.normal, isActive: 0,
    monthsInitial: 12, monthsLeft: 0, canComplyShown: 0, monthsMargin: 0, coin: 0, senderFaction: 0,
    ...overrides,
  };
}

/**
 * Builds a city state with one request and the stock needed for the tests.
 * @param {Object} [city] overrides of the player record
 * @param {Object[]} [events] request records
 * @returns {Object} city state with an rng that gives seed1 = 2 (delivery in 3 months)
 */
function makeState(city = {}, events = [makeRequest()]) {
  const log = [];
  return {
    year: 10, month: 3, scenario: { startYear: 0 }, scenarioEvents: events, log,
    rng: { advance: () => ({ seed1: 2, random1_15Bit: 0 }) },
    city: {
      treasury: 1000, personalSavings: 800, kingdomRating: 50, carriedIncomeCurrentYear: 0,
      ignoredRequestPenalty: 0, giftCount: 0, giftSent: 0, resourcesStored: new Array(40).fill(0),
      ...city,
    },
    onEvent: (name, data) => log.push([name, data.kind]),
    eventHooks: createEventHooks(),
    cityMessages: createMessageQueue(),
  };
}

/**
 * Messages posted to the city message table, oldest first, as [type, first phrase].
 * @param {Object} state test state
 * @returns {Array<Array<number>>} the posted messages
 */
function posted(state) {
  return state.cityMessages.records.filter((r) => r.type !== 0).sort((a, b) => a.sequence - b.sequence).map((r) => [r.type, r.phrases[0]]);
}

test("gift costs follow the savings (PoliticalUpdateGiftCosts)", () => {
  assert.deepEqual(giftCosts(800), [120, 250, 500]);
});

test("a gift costs the personal savings and raises the kingdom rating by the size bonus", () => {
  const state = makeState({ kingdomRating: 50, giftCount: 0 });
  assert.equal(sendGift(state, 0), true);
  assert.equal(state.city.kingdomRating, 53);
  assert.equal(state.city.giftCount, 1);
  assert.equal(state.city.personalSavings, 680);
});

test("a gift is refused when the savings do not cover it", () => {
  const state = makeState({ personalSavings: 100 });
  assert.equal(sendGift(state, 2), false);
  assert.equal(state.city.personalSavings, 100);
});

test("a donation is clamped to the savings and moves into the treasury", () => {
  const state = makeState({ treasury: 0, personalSavings: 700 });
  assert.equal(donate(state, 5000), 700);
  assert.equal(state.city.treasury, 700);
  assert.equal(state.city.personalSavings, 0);
});

test("gift name variants cycle through four names", () => {
  assert.deepEqual(advanceGiftNames([3, 0, 0], 0), [0, 0, 0]);
});

test("a due request starts and is announced once", () => {
  const state = makeState({}, [makeRequest({ yearRuntimeValue: 10 })]);
  processRequest(state, state.scenarioEvents[0]);
  assert.equal(state.scenarioEvents[0].isActive, 1);
  assert.equal(state.scenarioEvents[0].monthsLeft, 12);
  // RequestStart posts the request message with the start phrase (39 for the generic block).
  assert.deepEqual(posted(state), [[130, 39]]);
});

test("a request is reminded six months before it is overdue, then penalises the kingdom", () => {
  const event = makeRequest({ isActive: 1, monthsLeft: REQUEST_REMINDER_MONTHS + 1, canComplyShown: 1 });
  const state = makeState({ treasury: 0 }, [event]);
  processRequest(state, event);
  assert.deepEqual(posted(state), [[130, 41]]);
  event.monthsLeft = 1;
  processRequest(state, event);
  assert.equal(event.state, RequestState.overdue);
  assert.equal(state.city.kingdomRating, 47);
  assert.equal(state.city.ignoredRequestPenalty, 3);
  assert.deepEqual(posted(state), [[130, 41], [130, 43]]);
});

test("an overdue request that runs out is refused and linked to its refusal", () => {
  const event = makeRequest({ isActive: 1, state: RequestState.overdue, monthsLeft: 1, onRefusal: 2, canComplyShown: 1 });
  const state = makeState({ treasury: 0 }, [event]);
  const linked = [];
  state.eventHooks.chain = (_s, _e, target, outcome) => linked.push([target, outcome]);
  processRequest(state, event);
  assert.equal(event.state, RequestState.ignored);
  assert.equal(event.isActive, 0);
  assert.deepEqual(linked, [[2, 1]]);
});

test("dispatch status lists pending requests: ready, short of money, or troops", () => {
  const events = [
    makeRequest({ id: 0, isActive: 1, amountRuntimeValue: 200 }),
    makeRequest({ id: 1, isActive: 1, itemRuntimeValue: RequestItem.troops }),
    makeRequest({ id: 2, isActive: 1, state: RequestState.finished }),
  ];
  const state = makeState({ treasury: 300 }, events);
  // No legion exists, so the troop request reports no legions on land (TroopsStatus.noLegionsOnLand).
  assert.deepEqual(dispatchRows(state), [{ id: 0, status: 1 }, { id: 1, status: -4 }]);
  state.city.treasury = 150;
  assert.equal(dispatchRows(state)[0].status, -1);
  assert.equal(isPendingRequest(events[2]), false);
});

test("dispatching money pays the treasury into the request expenses and sets the delivery months", () => {
  const event = makeRequest({ id: 0, isActive: 1, amountRuntimeValue: 200 });
  const state = makeState({ treasury: 1000 }, [event]);
  assert.equal(dispatchRequest(state, 0), true);
  assert.equal(event.state, RequestState.dispatched);
  assert.equal(event.monthsLeft, 3);
  assert.equal(state.city.treasury, 800);
  assert.equal(state.city.requestExpenses, 200);
});

test("a dispatched request is delivered when its months run out", () => {
  const event = makeRequest({ isActive: 1, state: RequestState.dispatched, monthsLeft: 1, onCompleted: 3 });
  const state = makeState({}, [event]);
  const linked = [];
  state.eventHooks.chain = (_s, _e, target, outcome) => linked.push([target, outcome]);
  processRequest(state, event);
  assert.equal(event.state, RequestState.finished);
  assert.equal(event.flags & EventFlag.fired, EventFlag.fired);
  assert.deepEqual(linked, [[3, 0]]);
});

test("a debens notice posts its warning and dispatches the current request, a goods notice only with its option set", () => {
  const debens = makeRequest({ id: 0, isActive: 1 });
  const goods = makeRequest({ id: 1, isActive: 1, itemRuntimeValue: 5, amountRuntimeValue: 1 });
  for (const [message, options, dispatched] of [
    [MessageId.CompliancePossibleDebens, 0, [1]], [MessageId.CompliancePossibleStorageYards, 0, []],
    [MessageId.CompliancePossibleStorageYards, MessageOption.Compliance, [1]],
  ]) {
    const state = makeState({}, [debens, goods]);
    const sent = [];
    Object.assign(state, { cityMessages: createMessageQueue(), messageOptions: options, currentRequest: 1,
      onComplianceDispatch: (id) => sent.push(id) });
    publish(state, message, { phrases: new Array(16).fill(-1) });
    assert.deepEqual(sent, dispatched);
  }
});
