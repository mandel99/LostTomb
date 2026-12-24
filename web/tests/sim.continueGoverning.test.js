import test from "node:test";
import assert from "node:assert/strict";
import { continueGoverning } from "../js/sim/missionEnd.js";

/** A won city whose salary expense copy lags behind the salary paid this year. */
function wonCity() {
  return { city: { countdownActive: 0, countdownValue: 3, countdownExtensionMonths: 0, salary: 40, rankClamped: 6,
    salaryCurrentYear: 120, salaryExpenseCurrentYear: 80 }, forceWin: true, outcome: 1, victoryCheated: 1 };
}

test("continuing to govern adds the months, ends the salary and copies the salary expense (VictoryContinueGoverning)", () => {
  for (const [parameter, months] of [[1, 24], [2, 60]]) {
    const state = wonCity();
    continueGoverning(state, parameter);
    assert.deepEqual(state.city, { countdownActive: 1, countdownValue: 3 + months, countdownExtensionMonths: months,
      salary: 0, rankClamped: 0, salaryCurrentYear: 120, salaryExpenseCurrentYear: 120 });
    assert.equal(state.outcome, 0);
  }
});

test("a parameter without months only restarts the countdown flag", () => {
  const state = wonCity();
  continueGoverning(state, 0);
  assert.equal(state.city.salary, 40);
  assert.equal(state.city.salaryExpenseCurrentYear, 80);
  assert.equal(state.city.countdownActive, 1);
});
