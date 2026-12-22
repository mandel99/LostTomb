// Tests of the walker deletion (walkerDelete.js) and the repair queue removal (dynamicQueue.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { deleteWalker } from "../js/sim/walkerDelete.js";
import { DynamicQueueList } from "../js/sim/dynamicQueue.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";

/**
 * A city state with one walker of a type at id 1.
 * @param {Object} fields walker fields
 * @param {Object} [extra] state fields
 * @returns {Object} the state
 */
function stateWith(fields, extra = {}) {
  const walker = { id: 1, state: WalkerState.Alive, type: 0, buildingId: 0, entertainmentBuildingId: 0, ...fields };
  return { walkers: [null, walker], buildings: [null], city: {}, currentWalkerId: 1, ...extra };
}

test("a deleted trader frees its trade city slot and the record is cleared", () => {
  const city = { traderBlocked: 1, traderWalkers: [0, 1, 0] };
  const state = stateWith({ type: 1, tradeCityId: 2, carriedGoods: [3, 4] }, { empire: { objects: [null, null, city] } });
  deleteWalker(state, 1);
  assert.deepEqual(city.traderWalkers, [0, 0, 0]);
  assert.equal(city.traderBlocked, 0);
  const record = state.walkers[1];
  assert.equal(record.id, 1);
  assert.equal(record.state, WalkerState.Unused);
  assert.equal(record.type, 0);
  assert.deepEqual(record.carriedGoods, [0, 0]);
});

test("a deleted lumberjack lowers its wood cutter's count and a warship the boats out", () => {
  const cutter = { id: 1, state: BuildingState.InUse, assignedWalkerCount: 3 };
  const state = stateWith({ type: 75, buildingId: 1 }, { buildings: [null, cutter] });
  deleteWalker(state, 1);
  assert.equal(cutter.assignedWalkerCount, 2);
  const ship = stateWith({ type: 93 }, { city: { boatsOut: 2 } });
  deleteWalker(ship, 1);
  assert.equal(ship.city.boatsOut, 1);
});

test("a deleted warship leaves its shipyard queue and a plague walker the plague count", () => {
  const queue = new DynamicQueueList();
  queue.push(4);
  queue.push(1);
  queue.push(7);
  const state = stateWith({ type: 78, entertainmentBuildingId: 1 }, {
    buildings: [null, { id: 1, repairQueueId: 2 }], shipQueues: [undefined, undefined, queue],
  });
  deleteWalker(state, 1);
  assert.deepEqual([...queue], [4, 7]);
  assert.equal(queue.ringTail, 2);
  const plague = stateWith({ type: 98 }, { city: { plagueWalkers: 0 } });
  deleteWalker(plague, 1);
  assert.equal(plague.city.plagueWalkers, 0);
});

test("a deleted cart pusher frees its home slot", () => {
  const home = { id: 1, walkerId: 1, buildingType: 0 };
  const state = stateWith({ type: 4, buildingId: 1 }, { buildings: [null, home] });
  deleteWalker(state, 1);
  assert.equal(home.walkerId, 0);
});
