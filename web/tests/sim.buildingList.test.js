// Tests for the building list the house rebuild and the water lift rebuild share (js/sim/buildingList.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  BUILDING_LIST_ENTRIES, clearBuildingList, decodeBuildingList, encodeBuildingList, listBuildings, listedBuildingIds,
} from "../js/sim/buildingList.js";

/** Bytes of one entry of the saved list. */
const ENTRY_BYTES = 2;

/**
 * Builds the bytes of a list chunk that starts with the given ids.
 * @param {number[]} ids leading entries
 * @returns {Uint8Array} chunk bytes
 */
function chunkOf(ids) {
  const bytes = new Uint8Array(BUILDING_LIST_ENTRIES * ENTRY_BYTES);
  const view = new DataView(bytes.buffer);
  ids.forEach((id, index) => view.setInt16(index * ENTRY_BYTES, id, true));
  return bytes;
}

test("the list chunk of a saved game is read into the ids and written back", () => {
  const state = { buildingListIds: decodeBuildingList(chunkOf([7, 9, 3999])) };
  assert.equal(state.buildingListIds.length, BUILDING_LIST_ENTRIES);
  assert.deepEqual([...state.buildingListIds.subarray(0, 4)], [7, 9, 3999, 0]);
  const written = encodeBuildingList(state, new Uint8Array(BUILDING_LIST_ENTRIES * ENTRY_BYTES));
  assert.deepEqual(written, chunkOf([7, 9, 3999]));
  // A file without the chunk gives an empty list.
  assert.deepEqual([...decodeBuildingList(undefined).subarray(0, 2)], [0, 0]);
});

test("a loaded city brings the ids of its file but no count: nothing is listed before the next rebuild", () => {
  const state = { buildingListIds: decodeBuildingList(chunkOf([7, 9])) };
  assert.equal(listedBuildingIds(state).length, 0);
  assert.deepEqual([...state.buildingListIds.subarray(0, 2)], [7, 9]);
});

test("listing buildings sets the count and keeps the entries after the last one", () => {
  const state = { buildingListIds: decodeBuildingList(chunkOf([7, 9, 11, 13])) };
  assert.deepEqual([...listBuildings(state, [21, 22])], [21, 22]);
  assert.deepEqual([...listedBuildingIds(state)], [21, 22]);
  assert.deepEqual([...state.buildingListIds.subarray(0, 5)], [21, 22, 11, 13, 0]);
});

test("clearing the list zeroes every entry and the count", () => {
  const state = { buildingListIds: decodeBuildingList(chunkOf([7, 9, 11])) };
  listBuildings(state, [21, 22]);
  clearBuildingList(state);
  assert.equal(listedBuildingIds(state).length, 0);
  assert.ok(state.buildingListIds.every((id) => id === 0));
});

test("the count is the program's: a city given the cell of an earlier one lists as many of its own ids", () => {
  const cells = { count: 0 };
  const first = { buildingListCells: cells };
  listBuildings(first, [21, 22, 23]);
  const loaded = { buildingListCells: cells, buildingListIds: decodeBuildingList(chunkOf([7, 9])) };
  assert.deepEqual([...listedBuildingIds(loaded)], [7, 9, 0]);
});
