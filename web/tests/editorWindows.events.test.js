/** Tests of the editor's event list and event window. */
import { test } from "node:test";
import assert from "node:assert/strict";
import * as list from "../js/sim/editor/scenario/eventList.js";
import * as model from "../js/sim/editor/scenario/eventModel.js";
import { EventFlag, EventType } from "../js/sim/events.js";
import { emptyScenario } from "./editorWindows.fixture.js";

const text = (group, entry) => `${group}/${entry}`;

test("a new event is a request with the native defaults", () => {
  const { scenario } = emptyScenario();
  const event = list.createEvent(scenario);
  assert.equal(scenario.events.count, 1);
  assert.deepEqual([event.id, event.type, event.flags, event.yearValue, event.amountValue, event.monthsInitial], [0, 1, 0, 1, 8, 12]);
  assert.equal(list.eventSummary(scenario.events, event, text), "25/0 +1 8 23/1");
});

test("deleting an event renumbers the ones after it and their links", () => {
  const { scenario } = emptyScenario();
  const table = scenario.events;
  for (let i = 0; i < 4; i += 1) list.createEvent(scenario);
  table.events[0].onCompleted = 3;
  table.events[3].amountValue = 77;
  table.events[3].flags = EventFlag.chainOnly;
  assert.match(list.eventSummary(table, table.events[3], text), /^\*0 \+1 77/);
  table.selectedEvent = 3;
  list.eraseEvent(table, 1);
  assert.equal(table.count, 3);
  assert.equal(table.events.length, 150);
  assert.deepEqual([table.events[2].id, table.events[2].amountValue, table.events[0].onCompleted, table.selectedEvent], [2, 77, 2, -1]);
  assert.equal(list.eraseEvent(table, 3), false);
});

test("a finished copied event is used again and the list is limited", () => {
  const { scenario } = emptyScenario({ year: 5, month: 3 });
  const event = list.createEvent(scenario);
  event.flags = EventFlag.followUp | EventFlag.fired;
  assert.equal(list.appendEvent(scenario), event);
  assert.equal(scenario.events.count, 1);
  event.flags = 0;
  for (let i = 0; i < 200; i += 1) list.createEvent(scenario);
  assert.equal(scenario.events.count, list.EVENT_LIMIT);
});

test("rows select and arrows scroll", () => {
  const { scenario: { events } } = emptyScenario();
  events.count = 2;
  list.scrollEvents(events, true);
  list.scrollEvents(events, true);
  assert.equal(events.listScroll, 1);
  assert.equal(list.selectRow(events, 0), true);
  assert.equal(events.selectedEvent, 1);
  assert.equal(list.selectRow(events, 1), false);
  assert.equal(events.selectedEvent, -1);
});

test("range boxes keep their limits in order", () => {
  const event = { yearValue: 5, yearMin: -1, yearMax: -1 };
  const range = () => [event.yearValue, event.yearMin, event.yearMax];
  model.editRange(event, "year", 1, 9);
  assert.deepEqual(range(), [-1, 5, 9]);
  model.editRange(event, "year", 0, 12);
  assert.deepEqual(range(), [12, -1, -1]);
  model.editRange(event, "year", 0, 4);
  assert.deepEqual(range(), [-1, 4, 12]);
  model.editRange(event, "year", 1, 2);
  assert.deepEqual(range(), [2, -1, -1]);
  model.editRange(event, "year", 2, 8);
  assert.deepEqual(range(), [2, -1, -1]);
});

test("the kind of a request limits its items", () => {
  const event = { type: EventType.request, subtype: 0, itemValue: 21, itemMin: 3, itemMax: 12 };
  model.setEventSubtype(event, model.RequestKind.Famine);
  assert.deepEqual([event.itemValue, event.itemMin, event.itemMax], [1, 3, -1]);
  model.setEventSubtype(event, model.RequestKind.Troops);
  assert.deepEqual(model.allowedItems(event), [37]);
  assert.equal(event.itemValue, 37);
  model.setEventItem(event, 0, 0);
  assert.equal(event.itemValue, -1);
});

test("types, triggers and links follow the native tables", () => {
  assert.equal(model.selectableTypes(false).includes(EventType.mummy), false);
  assert.equal(model.selectableTypes(true).length, 26);
  const event = { type: EventType.invasion, flags: 0, routeValue: 9, routeMin: -1, routeMax: -1 };
  for (const flag of [EventFlag.recurring, EventFlag.chainOnly, EventFlag.byFavour, 0]) {
    model.nextTrigger(event);
    assert.equal(event.flags, flag);
  }
  assert.equal(model.hasPhraseNumber(event), true);
  assert.equal(model.hasLink(event, model.EventLink.Refused), false);
  event.flags = EventFlag.byFavour;
  model.setEventType(event, EventType.request);
  assert.equal(event.flags, 0);
});
