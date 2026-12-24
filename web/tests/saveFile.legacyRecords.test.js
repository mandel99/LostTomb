// Tests for the chunk upgrades of old files (js/assets/saveFile.js widenSection), from game/scenario/SavedSceneReader.c.
import { test } from "node:test";
import assert from "node:assert/strict";
import { widenSection } from "../js/assets/saveFile.js";
import { SAVED_CHUNK_TABLE } from "../js/assets/savedChunkTable.js";

/**
 * @param {string} name chunk name
 * @returns {readonly Array} its row of the current chunk table
 */
const rowOf = (name) => SAVED_CHUNK_TABLE.find((row) => row[0] === name);

test("an old message record moves its second parameter before the year", () => {
  const row = rowOf("messages");
  const data = new Uint8Array(44 * 1000);
  const old = new DataView(data.buffer, 44);
  old.setUint32(0, 70000, true);
  old.setInt16(4, -1200, true);
  old.setUint16(6, 65535, true);
  old.setInt16(8, 130, true);
  old.setInt16(10, 7, true);
  old.setUint8(12, 1);
  old.setUint8(13, 11);
  old.setInt16(14, -1, true);
  old.setInt16(42, 5, true);
  const widened = widenSection({ codec: row[1], elementSize: 44, elementCount: 1000, data }, row);
  assert.equal(widened.data.length, 48 * 1000);
  const view = new DataView(widened.data.buffer, 48);
  assert.deepEqual([view.getUint32(0, true), view.getUint32(4, true), view.getInt16(8, true), view.getInt16(10, true),
    view.getInt16(12, true), view.getUint8(14), view.getUint8(15), view.getInt16(16, true), view.getInt16(44, true),
    view.getInt16(46, true)], [70000, 65535, -1200, 130, 7, 1, 11, -1, 5, 0]);
});

test("an old event table spreads its events and moves the list state behind them", () => {
  const row = rowOf("events");
  const data = new Uint8Array(15628);
  const old = new DataView(data.buffer);
  old.setInt32(0, 2, true);
  old.setInt16(4 + 104, 1, true);
  old.setUint8(4 + 2 * 104 - 1, 9);
  old.setInt32(4 + 150 * 104, 3, true);
  old.setUint8(4 + 150 * 104 + 9, 1);
  const { data: table } = widenSection({ codec: row[1], elementSize: 15628, elementCount: 1, data }, row);
  const view = new DataView(table.buffer);
  assert.equal(table.length, 18628);
  assert.equal(view.getInt32(0, true), 2);
  assert.equal(view.getInt16(4 + 124, true), 1);
  assert.equal(view.getUint8(4 + 124 + 103), 9);
  assert.equal(view.getInt16(4 + 124 + 104, true), 0);
  assert.equal(view.getInt32(4 + 150 * 124, true), 3);
  assert.equal(view.getUint8(4 + 150 * 124 + 9), 1);
});
