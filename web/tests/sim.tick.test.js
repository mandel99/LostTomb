// Tests for the simulation tick (js/sim/simulationTick.js): the dispatcher, the census phase, finance and events.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame } from "../js/assets/saveFile.js";
import { createCityState, CITY_RECORD_SIZE, CityField, AGE_BUCKET_COUNT } from "../js/sim/cityState.js";
import { advanceTick, runDayStep } from "../js/sim/simulationTick.js";
import { TICKS_PER_DAY, DAYS_PER_MONTH, MONTHS_PER_YEAR } from "../js/sim/gameTime.js";

/** Builds a state with one city and a chosen starting calendar. */
function makeState(cityValues = {}, time = {}) {
  const bytes = new Uint8Array(CITY_RECORD_SIZE * 2);
  const v = new DataView(bytes.buffer);
  for (const [name, value] of Object.entries(cityValues)) {
    const spec = CityField[name];
    if (name === "peopleAtAge") {
      value.forEach((n, i) => v.setInt16(spec.offset + i * 2, n, true));
    } else if (spec.type === "u32") {
      v.setUint32(spec.offset, value, true);
    } else {
      v.setInt32(spec.offset, value, true);
    }
  }
  const state = createCityState({
    sections: {
      cities: { data: bytes },
      currentCity: { data: new Uint8Array([0, 0, 0, 0]) },
    },
  });
  Object.assign(state, { tick: 0, day: 0, month: 0, year: 0, totalDays: 0 }, time);
  return state;
}

test("population census sums the age buckets at phase 11", () => {
  const state = makeState({ peopleAtAge: new Array(AGE_BUCKET_COUNT).fill(3), highestPopulation: 10 }, { tick: 11 });
  advanceTick(state);
  assert.equal(state.city.population, 300);
  assert.equal(state.city.highestPopulation, 300);
  assert.equal(state.tick, 12);
});

test("a day has 51 ticks and then reports newDay", () => {
  const events = [];
  const state = makeState({}, {});
  state.onEvent = (name, data) => events.push([name, data]);
  for (let i = 0; i < TICKS_PER_DAY; i += 1) advanceTick(state);
  assert.equal(state.totalDays, 1);
  assert.equal(state.day, 1);
  assert.equal(state.tick, 0);
  assert.equal(events.filter(([n]) => n === "newDay").length, 1);
});

test("monthly wages are paid, emit treasuryChanged and the year calendar ends after 12 months", () => {
  // Cost = (workers * wageRate / 10) / 12 = (10 * 120 / 10) / 12 = 10.
  const state = makeState({ treasury: 1000, laborEmployed: 10, wageRate: 120 });
  const events = [];
  state.onEvent = (name, data) => events.push([name, data]);
  const ticksPerYear = TICKS_PER_DAY * DAYS_PER_MONTH * MONTHS_PER_YEAR;
  for (let i = 0; i < ticksPerYear; i += 1) advanceTick(state);
  assert.equal(state.year, 1);
  assert.equal(state.month, 0);
  const newMonths = events.filter(([n]) => n === "newMonth").length;
  const newYears = events.filter(([n]) => n === "newYear").length;
  assert.equal(newMonths, 12);
  assert.equal(newYears, 1);
  const changes = events.filter(([n]) => n === "treasuryChanged");
  assert.equal(changes.length, 12);
  assert.equal(changes[0][1].delta, -10);
  assert.equal(state.city.treasury, 1000 - 12 * 10);
  assert.equal(state.city.wagesPreviousYear, 120);
});

test("monthly salary is paid only when the mansion is placed and the treasury is above the floor", () => {
  const paid = makeState({ treasury: 100, mansionPlaced: 1, salary: 30 }, { day: DAYS_PER_MONTH - 1, totalDays: 15 });
  runDayStep(paid);
  assert.equal(paid.city.treasury, 70);
  assert.equal(paid.city.salaryCurrentYear, 30);
  assert.equal(paid.city.personalSavings, 30);

  const unpaid = makeState({ treasury: -6000, mansionPlaced: 1, salary: 30 }, { day: DAYS_PER_MONTH - 1 });
  runDayStep(unpaid);
  assert.equal(unpaid.city.treasury, -6000);
});

test("a real saved game runs one day of ticks without errors", (t) => {
  const buffer = gameFile("Save/00000000.sav");
  if (!buffer) return t.skip("game save not installed");
  const state = createCityState(parseSaveGame(buffer));
  const startDays = state.totalDays;
  for (let i = 0; i < TICKS_PER_DAY * 2; i += 1) advanceTick(state);
  assert.equal(state.totalDays, startDays + 2);
});

test("the day step refreshes the roads at a month end only", () => {
  let passes = 0;
  const state = makeState({});
  state.roadRefresh = () => { passes += 1; };
  state.day = 3;
  runDayStep(state);
  assert.equal(passes, 0);
  state.day = 15;
  runDayStep(state);
  assert.equal(passes, 1);
});

test("the month end refreshes the water images, rebuilds the citizen routes and the year wrap ends the undo", () => {
  let passes = 0;
  const state = makeState({});
  state.waterRefresh = () => { passes += 1; };
  state.grids = { terrain: new Uint32Array(51984), buildingIds: new Uint16Array(51984), citizenRouting: new Int8Array(51984).fill(9) };
  state.mapOrigin = 0;
  state.mapWidth = 10;
  state.mapHeight = 10;
  state.undoTimer = { mode: 1, ready: 0 };
  state.month = 4;
  state.day = 3;
  runDayStep(state);
  assert.equal(passes, 0);
  assert.equal(state.grids.citizenRouting[0], 9);
  state.day = 15;
  runDayStep(state);
  assert.equal(passes, 1);
  assert.equal(state.grids.citizenRouting[0], 4);
  assert.equal(state.undoTimer.mode, 1);
  state.month = 11;
  state.day = 15;
  runDayStep(state);
  assert.equal(state.undoTimer.mode, 0);
});
