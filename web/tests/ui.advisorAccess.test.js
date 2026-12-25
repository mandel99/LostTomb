// Tests of the check behind every button that opens one advisor (native AdvisorsShowChecked) and of the search the
// overseers button of the side panel runs (native TutorialFindAvailableAdvisor).
import { test } from "node:test";
import assert from "node:assert/strict";
import { Advisor, advisorMayOpen, findAvailableAdvisor } from "../js/ui/advisors/advisorWindow.js";
import { WARNING_NOT_AVAILABLE } from "../js/sim/cityWarnings.js";

/** Number of advisor flags of the saved menu flags chunk. */
const FLAG_COUNT = 15;

/**
 * A city state with the given advisors unlocked.
 * @param {number[]} unlocked advisor numbers whose flag is set
 * @returns {Object} the state with its menu flags
 */
function cityWith(unlocked) {
  const menuFlags = new Array(FLAG_COUNT).fill(0);
  for (const advisor of unlocked) menuFlags[advisor] = 1;
  return { menuFlags };
}

/**
 * The warnings on the strip of a state.
 * @param {Object} state city state
 * @returns {number[]} warning ids of the slots in use
 */
function postedWarnings(state) {
  return (state.cityWarnings ?? []).filter((slot) => slot.inUse).map((slot) => slot.warningId);
}

test("an advisor the assignment lacks posts the warning instead of opening", () => {
  const state = cityWith([Advisor.Labor]);
  assert.equal(advisorMayOpen({ settings: { isCustomScenario: 0 } }, state, Advisor.Trade), false);
  assert.deepEqual(postedWarnings(state), [WARNING_NOT_AVAILABLE]);
});

test("an unlocked advisor opens without a warning", () => {
  const state = cityWith([Advisor.Labor, Advisor.Trade]);
  assert.equal(advisorMayOpen({ settings: { isCustomScenario: 0 } }, state, Advisor.Trade), true);
  assert.deepEqual(postedWarnings(state), []);
});

test("a custom scenario opens every advisor", () => {
  const state = cityWith([]);
  assert.equal(advisorMayOpen({ settings: { isCustomScenario: 1 } }, state, Advisor.Trade), true);
  assert.deepEqual(postedWarnings(state), []);
});

test("the overseers button finds the next unlocked advisor, wrapping to the first, or none", () => {
  assert.equal(findAvailableAdvisor(cityWith([]).menuFlags, Advisor.Labor), null);
  assert.equal(findAvailableAdvisor(cityWith([Advisor.Health]).menuFlags, Advisor.Labor), Advisor.Health);
  assert.equal(findAvailableAdvisor(cityWith([Advisor.Military]).menuFlags, Advisor.Finance), Advisor.Military);
  assert.equal(findAvailableAdvisor(cityWith([Advisor.Finance]).menuFlags, Advisor.Finance), Advisor.Finance);
});
