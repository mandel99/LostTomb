// Tests of the shipyard repair queue snapshot (HistoryExport and HistoryImport).
import { test } from "node:test";
import assert from "node:assert/strict";
import { DynamicQueueList, QUEUE_SNAPSHOT_BYTES } from "../js/sim/dynamicQueue.js";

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
