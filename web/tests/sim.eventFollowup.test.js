// Tests for the chained follow-up events (js/sim/eventFollowup.js) and the gift dialog answers (js/sim/giftEvents.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { scheduleFollowup, fixedRange, scenarioValueChoiceCount } from "../js/sim/eventFollowup.js";
import { acceptGift, refuseGift, laterGift, GiftDialog } from "../js/sim/giftEvents.js";
import { EventType } from "../js/sim/events.js";

/** Builds a parent request event and a template event with the given delay in months. @returns {Object} state */
function followupState(delay) {
  const parent = { id: 0, type: EventType.request, month: 3, routeRuntimeValue: 2, itemRuntimeValue: 4, amountRuntimeValue: 50,
    phraseVariant: 1, flags: 0, isActive: 1, state: 0 };
  const template = { id: 1, type: EventType.request, month: 0, routeRuntimeValue: -1, routeValue: -1, routeMin: 1, routeMax: 3,
    itemRuntimeValue: 0, itemValue: -1, itemMin: 0, itemMax: 9, amountRuntimeValue: 0, yearRuntimeValue: delay, flags: 0 };
  return { scenarioEvents: [parent, template], month: 10, year: 1000, scenario: { startYear: 990 } };
}

test("choice counts and accepted ranges follow the native rules", () => {
  assert.equal(scenarioValueChoiceCount(5, -1, -1), 1);
  assert.equal(scenarioValueChoiceCount(-1, 2, 6), 5);
  assert.equal(scenarioValueChoiceCount(-1, -1, 4), 0);
  assert.deepEqual(fixedRange(-1, 1, 3), { low: 1, high: 3 });
  assert.deepEqual(fixedRange(2, 1, 3), { low: -1, high: -1 });
});

test("a follow-up is appended with the parent's route and its due month and year", () => {
  const state = followupState(4);
  const event = scheduleFollowup(state, state.scenarioEvents[0], 1, 7);
  assert.equal(state.scenarioEvents.length, 3);
  assert.equal(event.id, 2);
  assert.equal(event.routeRuntimeValue, 2);
  assert.equal(event.parentPhrase, 7);
  assert.equal(event.parentId, 0);
  assert.equal(event.month, 2);
  assert.equal(event.yearRuntimeValue, 1000 - 990 + 1);
});

test("a missing template schedules nothing", () => {
  const state = followupState(0);
  assert.equal(scheduleFollowup(state, state.scenarioEvents[0], 9, 0), null);
  assert.equal(state.scenarioEvents.length, 2);
});

test("dialog answers respect the buttons shown and the gift record", () => {
  const gift = { id: 0, type: EventType.giftFromPharaoh, isActive: 1, state: 2, monthsLeft: 0, amountRuntimeValue: 100,
    itemRuntimeValue: 3, senderFaction: 0, month: 0, yearRuntimeValue: 0, flags: 0 };
  const state = { scenarioEvents: [gift], month: 0, year: 0, scenario: { startYear: 0 }, city: {} };
  const payload = { amount: 100, item: 3, unusedPhraseB: 1 };
  assert.equal(refuseGift(state, payload, GiftDialog.accept), false);
  assert.equal(laterGift(state, { ...payload }, GiftDialog.later), true);
  assert.equal(gift.state, 8, "offered gift (2) answered later takes the too-late branch");
  assert.equal(acceptGift(state, { ...payload }, 0), false, "no accept button shown");
});
