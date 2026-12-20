// Tests for the calendar (js/sim/gameTime.js): tick phases per day, 16-day months and 12-month years.
import { test } from "node:test";
import assert from "node:assert/strict";
import { advanceTickCounter, advanceDay, advanceMonth, TICKS_PER_DAY, DAYS_PER_MONTH, MONTHS_PER_YEAR } from "../js/sim/gameTime.js";

test("constants match the C day tick", () => {
  assert.equal(TICKS_PER_DAY, 51);
  assert.equal(DAYS_PER_MONTH, 16);
  assert.equal(MONTHS_PER_YEAR, 12);
});

test("the tick counter wraps after phase 50 and reports the day step", () => {
  const time = { tick: 0 };
  let due = 0;
  for (let i = 0; i < TICKS_PER_DAY; i += 1) {
    if (advanceTickCounter(time)) due += 1;
  }
  assert.equal(due, 1);
  assert.equal(time.tick, 0);
});

test("day, month and year roll over at 16 days and 12 months", () => {
  const time = { tick: 0, day: 0, month: 0, year: 0, totalDays: 0 };
  let monthEnds = 0;
  let yearEnds = 0;
  for (let d = 0; d < DAYS_PER_MONTH * MONTHS_PER_YEAR; d += 1) {
    if (advanceDay(time)) {
      monthEnds += 1;
      if (advanceMonth(time)) {
        yearEnds += 1;
        time.year += 1;
      }
    }
  }
  assert.equal(time.totalDays, 192);
  assert.equal(monthEnds, 12);
  assert.equal(yearEnds, 1);
  assert.equal(time.month, 0);
  assert.equal(time.year, 1);
  assert.equal(time.day, 0);
});
