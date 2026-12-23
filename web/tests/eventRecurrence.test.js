// Tests for the recurring scenario events and the event table constructor (js/sim/events.js) and the empire image
// refresh (js/sim/empireCityImage.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  EVENT_TABLE_SIZE, EventFlag, EventType, constructEventTable, rearmRecurringEvents, resetScenarioEvent,
  scenarioValueChoose,
} from "../js/sim/events.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { refreshEmpireCityDimensions, refreshEmpireObjectImages } from "../js/sim/empireCityImage.js";
import { EmpireObjectKind } from "../js/sim/empire.js";

/**
 * Creates an event record with fixed scenario values (year fixed at the given value, the others fixed at zero).
 * @param {object} [fields] extra fields to set on the record
 * @returns {object} event record
 */
function fixedEvent(fields = {}) {
  const event = constructEventTable().events[0];
  for (const name of ["item", "amount", "year", "route", "invasion"]) {
    event[`${name}Value`] = 0;
    event[`${name}Min`] = -1;
    event[`${name}Max`] = -1;
  }
  Object.assign(event, fields);
  return event;
}

/**
 * City state around one event.
 * @param {object} event event record
 * @returns {object} state with year, scenario start year and a seeded generator
 */
function stateWith(event, year = 1200) {
  return {
    scenarioEvents: [event],
    rng: createRandomGenerator(12345, 67890),
    year,
    scenario: { startYear: 1000 },
  };
}

test("a fixed scenario value keeps its fixed number without drawing", () => {
  const rng = createRandomGenerator(1, 2);
  const before = rng.values.seed1;
  const value = { value: 0, fixed: 7, min: -1, max: -1 };
  assert.equal(scenarioValueChoose(value, rng), 0);
  assert.equal(value.value, 7);
  assert.equal(rng.values.seed1, before);
});

test("a range value draws inside its bounds", () => {
  const rng = createRandomGenerator(99, 1234);
  for (let i = 0; i < 20; i += 1) {
    const value = { value: 0, fixed: -1, min: 3, max: 9 };
    scenarioValueChoose(value, rng);
    assert.ok(value.value >= 3 && value.value < 9);
  }
});

test("an empty range throws, as the native abort", () => {
  const rng = createRandomGenerator(5, 6);
  assert.throws(() => scenarioValueChoose({ value: 0, fixed: -1, min: -1, max: -1 }, rng), RangeError);
});

test("the reset clears the runtime state and sets the months left from month and year", () => {
  const event = fixedEvent({ month: 3, flags: EventFlag.fired, type: EventType.request, yearValue: 5, yearRuntimeValue: 5 });
  event.isActive = 1;
  event.parentId = 4;
  const rng = createRandomGenerator(777, 888);
  resetScenarioEvent(event, rng);
  assert.equal(event.flags & EventFlag.fired, 0);
  assert.equal(event.monthsLeft, 8);
  assert.equal(event.parentId, -1);
  assert.equal(event.parentPhrase, -1);
  assert.equal(event.isActive, 0);
  assert.equal(event.canComplyShown, 0);
  assert.equal(event.parentCity, 0);
  assert.ok(event.monthsMargin >= 4 && event.monthsMargin <= 8);
  assert.ok(event.coin === 0 || event.coin === 1);
});

test("the reset puts the civic entry on every earthquake crack front only", () => {
  const quake = fixedEvent({ type: EventType.earthquake });
  resetScenarioEvent(quake, createRandomGenerator(3, 4), { x: 10, y: 20 });
  assert.deepEqual(quake.earthquakeLocations, [10, 20, 10, 20, 10, 20, 10, 20]);
  const request = fixedEvent({ type: EventType.request, earthquakeLocations: [1, 2, 3, 4, 5, 6, 7, 8] });
  resetScenarioEvent(request, createRandomGenerator(3, 4), { x: 10, y: 20 });
  assert.deepEqual(request.earthquakeLocations, [1, 2, 3, 4, 5, 6, 7, 8]);
});

test("a fired yearly event re-arms and moves its year by the years since the start", () => {
  const event = fixedEvent({ flags: EventFlag.fired | EventFlag.recurring, yearValue: 4, yearRuntimeValue: 4, month: 2 });
  const state = stateWith(event, 1200);
  rearmRecurringEvents(state);
  assert.equal(event.flags & EventFlag.fired, 0);
  assert.equal(event.flags & EventFlag.recurring, EventFlag.recurring);
  assert.equal(event.yearRuntimeValue, 4 + 200);
});

test("an active or unfired event is left alone", () => {
  const active = fixedEvent({ flags: EventFlag.fired | EventFlag.recurring, isActive: 1, yearRuntimeValue: 1 });
  const unfired = fixedEvent({ flags: EventFlag.recurring, yearRuntimeValue: 1 });
  rearmRecurringEvents({ scenarioEvents: [active, unfired], rng: createRandomGenerator(1, 1), year: 1100, scenario: { startYear: 1000 } });
  assert.equal(active.flags & EventFlag.fired, EventFlag.fired);
  assert.equal(active.yearRuntimeValue, 1);
  assert.equal(unfired.yearRuntimeValue, 1);
});

test("a by-favour event counts its month down and re-arms when it reaches zero", () => {
  const event = fixedEvent({ flags: EventFlag.fired | EventFlag.byFavour, month: 2 });
  const state = stateWith(event);
  rearmRecurringEvents(state);
  assert.equal(event.month, 1);
  assert.equal(event.flags & EventFlag.fired, EventFlag.fired);
  rearmRecurringEvents(state);
  assert.equal(event.month, 0);
  assert.equal(event.flags & EventFlag.fired, 0);
});

test("the event table has 150 records with their ids and a typed invasion slot", () => {
  const manager = constructEventTable();
  assert.equal(manager.events.length, EVENT_TABLE_SIZE);
  assert.equal(manager.count, 0);
  assert.equal(manager.selectedEvent, -1);
  assert.equal(manager.listScroll, 0);
  assert.equal(manager.events[149].id, 149);
  assert.equal(manager.events[140].type, EventType.invasion);
  assert.equal(manager.events[140].invasionHomeX, 0);
  assert.equal(manager.events[140].invasionIgnoreSoldiers, 0);
});

test("the table constructor runs the record initializer before the id is set", () => {
  const seen = [];
  constructEventTable((record, index) => { seen.push(index); record.id = -5; });
  assert.equal(seen.length, EVENT_TABLE_SIZE);
  assert.equal(constructEventTable().events[3].id, 3);
});

test("the ornament image is offset from the base and clamped to the limit", () => {
  const objects = [
    { inUse: 1, kind: EmpireObjectKind.Ornament, imageOffset: 5, imageId: 0 },
    { inUse: 1, kind: EmpireObjectKind.Ornament, imageOffset: 50, imageId: 0 },
    { inUse: 0, kind: EmpireObjectKind.Ornament, imageOffset: 1, imageId: 9 },
  ];
  refreshEmpireObjectImages(objects, { context: null, scenarioRank: 0, defaultImageBase: 10, defaultImageLimit: 20 });
  assert.equal(objects[0].imageId, 15);
  assert.equal(objects[1].imageId, 20);
  assert.equal(objects[2].imageId, 9);
});

test("the city dimensions come from the first image when the city image is out of the count", () => {
  const objects = [{ inUse: 1, kind: EmpireObjectKind.City, cityType: 0, nameId: 0, imageId: 0, imageWidth: 0, imageHeight: 0 }];
  refreshEmpireCityDimensions(objects, { context: null, scenarioRank: 0, images: [{ width: 64, height: 32 }], imageCount: 0 });
  assert.equal(objects[0].imageWidth, 64);
  assert.equal(objects[0].imageHeight, 32);
});
