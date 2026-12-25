// Tests for the id list the water access pass, the meeting place search and the laborer's work search share
// (js/sim/sharedIdList.js) and for its saved chunk (wellList).
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { SHARED_ID_ENTRIES, writeSharedId } from "../js/sim/sharedIdList.js";
import { stepWaterAccess } from "../js/sim/cityPhasesB.js";
import { linkNativeHuts } from "../js/sim/natives.js";
import { buildSavedChunks } from "../js/sim/saveGameWriter.js";

/** Row length of the city grid. */
const GRID_SIDE = 228;
/** Bytes of one entry of the saved list. */
const ENTRY_BYTES = 2;

/**
 * Builds a small city state of unused building records.
 * @param {number} count building records
 * @returns {Object} the state
 */
function makeState(count = 10) {
  const buildings = Array.from({ length: count }, (_, id) => ({
    id, state: BuildingState.Unused, buildingType: 0, x: 0, y: 0, size: 1, houseSize: 0, subtype: 0,
  }));
  return {
    buildings, mapWidth: 20, mapHeight: 20, mapOrigin: 0,
    grids: { terrain: new Uint32Array(GRID_SIDE * GRID_SIDE), buildingIds: new Uint16Array(GRID_SIDE * GRID_SIDE) },
  };
}

/**
 * Puts a building record in use.
 * @param {Object} state state with buildings
 * @param {number} id building id
 * @param {number} buildingType building type
 * @param {number} x map column
 * @param {number} y map row
 * @returns {void}
 */
function place(state, id, buildingType, x, y) {
  Object.assign(state.buildings[id], { state: BuildingState.InUse, buildingType, x, y });
}

/**
 * Reads the entries of the saved list chunk.
 * @param {Object} source live source of the save writer
 * @param {number} count entries to read
 * @returns {number[]} the first entries
 */
function savedEntries(source, count) {
  const chunk = buildSavedChunks(source).find((entry) => entry.name === "wellList");
  const view = new DataView(chunk.data.buffer, chunk.data.byteOffset, chunk.data.byteLength);
  assert.equal(chunk.data.length, SHARED_ID_ENTRIES * ENTRY_BYTES);
  return Array.from({ length: count }, (_, index) => view.getInt16(index * ENTRY_BYTES, true));
}

test("the water access pass lists its wells from the first entry and leaves the entries behind them", () => {
  const state = makeState();
  place(state, 3, BuildingType.Well, 4, 4);
  place(state, 5, BuildingType.Well, 9, 9);
  state.sharedIds = [7, 8, 9];
  stepWaterAccess(state);
  assert.deepEqual(state.sharedIds, [3, 5, 9]);
});

test("the meeting place search lists the meeting places it links the huts to", () => {
  const state = makeState();
  place(state, 2, BuildingType.NativeMeeting, 12, 10);
  place(state, 3, BuildingType.NativeHut, 10, 10);
  place(state, 4, BuildingType.NativeMeeting, 2, 2);
  linkNativeHuts(state);
  assert.deepEqual(state.sharedIds, [2, 4]);
  assert.equal(state.buildings[3].subtype, 2);
});

test("the saved list holds the written entries over the loaded ones", () => {
  const loaded = new Uint8Array(SHARED_ID_ENTRIES * ENTRY_BYTES);
  const view = new DataView(loaded.buffer);
  [36, 7, 7, 47, 47].forEach((id, index) => view.setInt16(index * ENTRY_BYTES, id, true));
  const parsed = { sections: { wellList: { data: loaded } } };
  const state = {};
  assert.deepEqual(savedEntries({ parsed, state }, 6), [36, 7, 7, 47, 47, 0], "no user has written: the loaded list stands");
  writeSharedId(state, 0, 203);
  writeSharedId(state, 1, 239);
  writeSharedId(state, 0, 36);
  assert.deepEqual(savedEntries({ parsed, state }, 6), [36, 239, 7, 47, 47, 0]);
});
