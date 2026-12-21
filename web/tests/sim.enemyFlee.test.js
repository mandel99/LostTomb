// Tests for the enemies-to-leave consumer (js/sim/military/enemyFlee.js) and the forced troops request
// resolution (js/sim/requests.js troopsRequestDispatched).
import { test } from "node:test";
import assert from "node:assert/strict";
import { setEnemiesFleeing, isFleeingEnemyType } from "../js/sim/military/enemyFlee.js";
import { troopsRequestDispatched } from "../js/sim/requests.js";
import { WalkerState } from "../js/sim/cityState.js";

/**
 * Builds walkers: the given types, alive, with grid offsets 10, 20, ...
 * @param {number[]} types walker type ids
 * @returns {Object} city state
 */
function makeState(types) {
  const walkers = [null, ...types.map((type, i) => ({ type, state: WalkerState.Alive, actionState: 1, gridOffset: (i + 1) * 10 }))];
  return { walkers, city: { enemiesToLeave: 0, forceRequestResolution: 0 } };
}

test("the first living invaders leave up to the count and the count is cleared", () => {
  const state = makeState([44, 10, 54, 45]);
  state.city.enemiesToLeave = 2;
  assert.equal(setEnemiesFleeing(state), 2);
  assert.equal(state.walkers[1].actionState, 4);
  assert.equal(state.walkers[2].actionState, 1);
  assert.equal(state.walkers[3].actionState, 4);
  assert.equal(state.walkers[4].actionState, 1);
  assert.equal(state.city.enemiesToLeave, 0);
});

test("no enemies to leave does nothing and the invader type test covers the ranges", () => {
  const state = makeState([44]);
  assert.equal(setEnemiesFleeing(state), 0);
  assert.equal(state.walkers[1].actionState, 1);
  assert.equal(isFleeingEnemyType(57), true);
  assert.equal(isFleeingEnemyType(10), false);
});

test("a forced resolution is used up and needs no losses", () => {
  const state = makeState([]);
  state.city.forceRequestResolution = 10;
  assert.deepEqual(troopsRequestDispatched(state, 50, 0), { dispatched: 1, lossPercent: 0 });
  assert.equal(state.city.forceRequestResolution, 0);
});

test("without a forced resolution a short legion fails and a strong one loses by surplus", () => {
  const state = makeState([]);
  assert.deepEqual(troopsRequestDispatched(state, 50, 40), { dispatched: 0, lossPercent: 100 });
  assert.deepEqual(troopsRequestDispatched(state, 50, 100), { dispatched: 1, lossPercent: 15 });
  assert.deepEqual(troopsRequestDispatched(state, 0, 0), { dispatched: 1, lossPercent: null });
});
