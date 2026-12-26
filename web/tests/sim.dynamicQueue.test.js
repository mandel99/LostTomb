// Tests of the shipyard repair queue snapshot (HistoryExport and HistoryImport).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  DynamicQueueList, QUEUE_SNAPSHOT_BYTES, QUEUE_SNAPSHOT_COUNT, createProgramShipQueues, importShipQueues, loadShipQueues, resetShipQueueFlags,
} from "../js/sim/dynamicQueue.js";

/** Snapshot of a queue as a view. */
function snapshotOf(queue) {
  const view = new DataView(new ArrayBuffer(QUEUE_SNAPSHOT_BYTES));
  queue.snapshot(view, 0);
  return view;
}

test("a partly filled queue keeps its ids over a save", () => {
  const queue = new DynamicQueueList();
  for (let id = 1; id <= 9; id += 1) queue.push(id);
  const view = snapshotOf(queue);
  assert.equal(view.getInt32(0, true), 9);
  assert.equal(view.getInt32(4, true), 10);
  assert.deepEqual([...queue], [1, 2, 3, 4, 5, 6, 7, 8, 9]);
});

test("a save wraps the count of a full queue to zero", () => {
  const queue = new DynamicQueueList();
  for (let id = 1; id <= 10; id += 1) queue.push(id);
  const view = snapshotOf(queue);
  assert.equal(view.getInt32(0, true), 0);
  assert.equal(queue.length, 0);
  assert.equal(queue.shift(), undefined);
});

test("the program starts with five sized queues and five without a ring", () => {
  const queues = createProgramShipQueues();
  assert.equal(queues[0], undefined);
  assert.deepEqual(queues.slice(1).map((queue) => queue.ringCapacity), [20, 20, 20, 20, 20, 0, 0, 0, 0, 0]);
  assert.ok(queues.slice(1).every((queue) => queue.ringHead === 1 && queue.ringTail === 0 && queue.length === 0 && queue.ringFlag === 0));
});

test("a load keeps the ring the program has unless the saved one is larger", () => {
  const saved = new DynamicQueueList();
  for (let id = 1; id <= 3; id += 1) saved.push(id);
  saved.ringFlag = 1;
  const view = snapshotOf(saved);
  // A ring that is large enough stays, with the words the program has in it: the saved words are not read.
  const sized = new DynamicQueueList(20);
  sized.push(70);
  sized.restore(view, 0);
  assert.equal(sized.ringCapacity, 20);
  assert.deepEqual([sized.length, sized.ringHead, sized.ringTail, sized.ringFlag], [3, 1, 3, 1]);
  assert.deepEqual([...sized], [70, 0, 0]);
  // A smaller ring is replaced by an empty one of the saved size.
  const small = new DynamicQueueList();
  small.restore(view, 0);
  assert.equal(small.ringCapacity, 10);
  assert.deepEqual([...small], [0, 0, 0]);
  small.reserve(5);
  assert.equal(small.length, 3, "a ring that is large enough is left alone");
  small.reserve(30);
  assert.deepEqual([small.ringCapacity, small.length, small.ringHead, small.ringTail], [30, 0, 1, 0]);
});

test("a game file is imported into the queues of the program, and a new map only clears their flags", () => {
  const queues = createProgramShipQueues();
  const chunk = new Uint8Array(QUEUE_SNAPSHOT_COUNT * QUEUE_SNAPSHOT_BYTES);
  const view = new DataView(chunk.buffer);
  const saved = new DynamicQueueList();
  saved.push(5);
  saved.ringFlag = 1;
  saved.snapshot(view, QUEUE_SNAPSHOT_BYTES);
  assert.equal(importShipQueues(queues, { data: chunk }), queues);
  assert.deepEqual([queues[2].length, queues[2].ringFlag, queues[2].ringTail], [1, 1, 1]);
  assert.equal(importShipQueues(queues, undefined), queues, "a missing chunk leaves the queues");
  resetShipQueueFlags(queues);
  assert.deepEqual([queues[2].length, queues[2].ringFlag, queues[2].ringTail], [1, 0, 1]);
  // A program that has just started gives the same result as the loader of a city state.
  const fresh = loadShipQueues({ data: chunk });
  assert.deepEqual([fresh[2].length, fresh[2].ringFlag], [1, 1]);
});
