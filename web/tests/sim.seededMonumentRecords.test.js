// Tests for the Abu Simbel and Caesareum part records (js/sim/seededMonumentRecords.js) and their placement
// definitions (js/sim/monumentPlacement.js): part counts, the free-run check, the chain links, and the stone rule.
import { test } from "node:test";
import assert from "node:assert/strict";
import { SEEDED_MONUMENT_PART_COUNT, seededMonumentRecordIds, writeSeededMonumentRecords } from "../js/sim/seededMonumentRecords.js";
import { monumentDefinition, monumentFootprint, monumentStockCovers } from "../js/sim/monumentPlacement.js";
import { monumentPartTable } from "../js/sim/projectionRecords.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * Empty building records for a record run test.
 * @param {number} count number of records
 * @returns {{buildings: Array<Object>, gridStart: number}} state with unused records
 */
function emptyState(count) {
  return { buildings: Array.from({ length: count }, () => ({ state: BuildingState.Unused })), gridStart: 0 };
}

test("seeded monuments take their native part counts", () => {
  assert.equal(SEEDED_MONUMENT_PART_COUNT[BuildingType.AbuSimbel], 16);
  assert.equal(SEEDED_MONUMENT_PART_COUNT[BuildingType.Caesareum], 9);
  assert.equal(monumentPartTable("abuSimbel").length, 16);
  assert.equal(monumentPartTable("caesareum").length, 9);
});

test("a seeded monument needs a free run of records and a known type", () => {
  const state = emptyState(40);
  assert.equal(seededMonumentRecordIds(state, 5, BuildingType.Caesareum).length, 9);
  assert.equal(seededMonumentRecordIds(state, 5, BuildingType.AbuSimbel).length, 16);
  assert.equal(seededMonumentRecordIds(state, 5, BuildingType.Mausoleum), null);
  state.buildings[12].state = BuildingState.InUse;
  assert.equal(seededMonumentRecordIds(state, 5, BuildingType.Caesareum), null);
});

test("writing records links the parts in order and sets the type and part index", () => {
  const state = emptyState(40);
  const ids = seededMonumentRecordIds(state, 5, BuildingType.Caesareum);
  const parts = ids.map((id, k) => ({ size: 2, tiles: [{ x: 10 + k, y: 20 }] }));
  writeSeededMonumentRecords(state, BuildingType.Caesareum, ids, parts, 1);
  const root = state.buildings[5];
  assert.equal(root.buildingType, BuildingType.Caesareum);
  assert.equal(root.prevPartBuildingId, 0);
  assert.equal(root.nextPartBuildingId, 6);
  assert.equal(state.buildings[13].subtype, 8);
  assert.equal(state.buildings[13].prevPartBuildingId, 12);
  assert.equal(state.buildings[13].nextPartBuildingId, 0);
  assert.equal(state.buildings[5].state, BuildingState.Created, "a new record keeps the created state until the lifecycle step");
});

test("Abu Simbel and Caesareum have placement definitions with their part tables and no stone", () => {
  const abu = monumentDefinition(BuildingType.AbuSimbel);
  const cae = monumentDefinition(BuildingType.Caesareum);
  assert.equal(abu.kind, "abuSimbel");
  assert.equal(cae.kind, "caesareum");
  assert.equal(abu.parts.length, 16);
  assert.equal(cae.parts.length, 9);
  assert.equal(abu.stoneNeeded, undefined);
  assert.equal(monumentStockCovers(null, BuildingType.AbuSimbel), true);
  assert.equal(monumentFootprint(BuildingType.Caesareum, 20, 20, 0).length > 0, true);
});
