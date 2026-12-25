// Tests for the mausoleum part records (js/sim/mausoleumRecords.js): the 116 records of a placed mausoleum with their
// anchor tiles and sizes.
import { test } from "node:test";
import assert from "node:assert/strict";
import { writeMausoleumPart } from "../js/sim/mausoleumRecords.js";
import { writeChainedParts } from "./monumentRecordFixture.js";
import { MAUSOLEUM_PART_COUNT, MausoleumView } from "../js/sim/mausoleumParts.js";
import { monumentFootprint } from "../js/sim/monumentPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * City state with empty building records (index 0 unused, as in the native record table).
 * @param {number} count number of records
 * @returns {{buildings: Array<{id: number, state: number}>, gridStart: number, currentCity: number}} state
 */
function emptyState(count) {
  const buildings = Array.from({ length: count }, (_, id) => ({ id, state: BuildingState.Unused }));
  return { buildings, gridStart: 0, currentCity: 1 };
}

test("written mausoleum records hold their part anchors", () => {
  const state = emptyState(200);
  const parts = monumentFootprint(BuildingType.Mausoleum, 40, 40, MausoleumView.top);
  assert.equal(parts.length, MAUSOLEUM_PART_COUNT);
  writeChainedParts(state, 10, parts.length, (id, part) => writeMausoleumPart(state, id, part, parts[part], 1));
  const root = state.buildings[10];
  assert.equal(root.buildingType, BuildingType.Mausoleum);
  assert.equal(root.prevPartBuildingId, 0);
  assert.equal(root.nextPartBuildingId, 11);
  assert.equal(state.buildings[125].nextPartBuildingId, 0);
  assert.equal(state.buildings[125].prevPartBuildingId, 124);
  assert.equal(state.buildings[11].subtype, 1);
  assert.equal(root.size, 4);
  assert.equal(state.buildings[11].size, 4);
  assert.equal(root.x, 42);
  assert.equal(root.y, 42);
  assert.equal(state.buildings[11].x, 46);
  assert.equal(state.buildings[11].y, 42);
});
