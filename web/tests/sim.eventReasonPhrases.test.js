// Tests for the reason phrases of the event outcomes (js/sim/eventReasonPhrases.js), the resource allow lists, the
// deferred filter and the chain target test of the follow-up events (js/sim/eventFollowup.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { EventOutcome, announcementText, reasonGroup, reasonPhrase, reasonTextVariant } from "../js/sim/eventReasonPhrases.js";
import { eventDeferredAllows, eventResourceInRange, isChainTarget } from "../js/sim/eventFollowup.js";
import { EventFlag, EventType } from "../js/sim/events.js";
import { ResourceId } from "../js/sim/buildMenu.js";

test("reason groups follow the outcome tables", () => {
  const request = { type: EventType.request, subtype: 0 };
  assert.equal(reasonGroup(request, EventOutcome.completed), 8);
  assert.equal(reasonGroup(request, EventOutcome.refused), 10);
  assert.equal(reasonGroup(request, EventOutcome.tooLate), 9);
  assert.equal(reasonGroup({ type: EventType.giftFromPharaoh }, EventOutcome.tooLate), 52);
  assert.equal(reasonGroup({ type: EventType.request, subtype: 2 }, EventOutcome.defeat), 5);
  assert.equal(reasonGroup(request, 9), -1);
});

test("text variants keep the base text for variant 0 and pair the others", () => {
  assert.equal(reasonTextVariant(8, 0), 8);
  assert.equal(reasonTextVariant(8, 1), 298);
  assert.equal(reasonTextVariant(9, 2), 301);
  assert.equal(reasonTextVariant(1000, 0), -1);
});

test("a gift from a faction shifts its announcement text by one", () => {
  assert.equal(announcementText({ type: EventType.giftFromPharaoh, senderFaction: 0 }), 293);
  assert.equal(announcementText({ type: EventType.giftFromPharaoh, senderFaction: 1 }), 292);
});

test("an outcome with a small variant takes the message text of its event", () => {
  const state = { scenarioEvents: [] };
  const event = { id: 0, type: EventType.request, subtype: 0, senderFaction: 0, reason: [0, 0, 0, 0],
    onCompleted: -1, onRefusal: -1, onTooLate: -1, onDefeat: -1 };
  assert.equal(reasonPhrase(state, event, EventOutcome.completed), 47);
});

test("a variant of six or more reads the reason table by group and linked column", () => {
  const linked = { id: 1, type: EventType.request, subtype: 0 };
  const event = { id: 0, type: EventType.request, subtype: 0, senderFaction: 0, reason: [6, 0, 0, 0],
    onCompleted: 1, onRefusal: -1, onTooLate: -1, onDefeat: -1 };
  const row = Array.from({ length: 54 }, () => Array.from({ length: 36 }, () => 0));
  row[8][2] = 7;
  const state = { scenarioEvents: [event, linked], reasonTable: row };
  assert.equal(reasonPhrase(state, event, EventOutcome.completed), -1, "variant 7 is not a text");
  row[8][2] = 0;
  assert.equal(reasonPhrase(state, event, EventOutcome.completed), 47);
});

test("request resource lists follow the request subtype", () => {
  const famine = { type: EventType.request, subtype: 5 };
  assert.equal(eventResourceInRange(famine, ResourceId.Grain), true);
  assert.equal(eventResourceInRange(famine, ResourceId.Wood), false);
  const troops = { type: EventType.request, subtype: 1 };
  assert.equal(eventResourceInRange(troops, ResourceId.Troops), true);
  assert.equal(eventResourceInRange(troops, ResourceId.Grain), false);
  assert.equal(eventResourceInRange({ type: EventType.giftFromPharaoh }, ResourceId.Troops), false);
  assert.equal(eventResourceInRange({ type: EventType.demandIncrease }, ResourceId.Gold), false);
});

test("the deferred filter allows invasions only while the invasion flag is set", () => {
  const state = { scenarioEvents: [{ type: EventType.invasion }, { type: EventType.request }], invasionSearchFlag: 1,
    currentEventIndex: 0 };
  assert.equal(eventDeferredAllows(state, 0), true);
  assert.equal(eventDeferredAllows(state, 1), false);
  assert.equal(eventDeferredAllows(state, 5), false);
});

test("a chain step needs a distinct chain-only event", () => {
  const state = { scenarioEvents: [
    { id: 0, type: EventType.request, flags: 0 },
    { id: 1, type: EventType.request, flags: EventFlag.chainOnly },
    { id: 2, type: EventType.request, flags: 0 },
  ] };
  assert.equal(isChainTarget(state, state.scenarioEvents[0], 1), true);
  assert.equal(isChainTarget(state, state.scenarioEvents[1], 1), false);
  assert.equal(isChainTarget(state, state.scenarioEvents[0], 2), false);
  assert.equal(isChainTarget(state, state.scenarioEvents[0], 9), false);
});
