// Tests for the Abu Simbel and Caesareum part records (js/sim/seededMonumentRecords.js) and their placement
// definitions (js/sim/monumentPlacement.js): part counts, the part fields, and the stone rule.
import { test } from "node:test";
import assert from "node:assert/strict";
import { SEEDED_MONUMENT_PART_COUNT, writeSeededMonumentPart } from "../js/sim/seededMonumentRecords.js";
import { writeChainedParts } from "./monumentRecordFixture.js";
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

test("writing a part sets the type, the part index, the size and the tile", () => {
  const state = emptyState(40);
  const count = SEEDED_MONUMENT_PART_COUNT[BuildingType.Caesareum];
  const parts = Array.from({ length: count }, (_, k) => ({ size: 2, tiles: [{ x: 10 + k, y: 20 }] }));
  writeChainedParts(state, 5, count, (id, part) => writeSeededMonumentPart(state, BuildingType.Caesareum, id, part, parts[part], 1));
  const root = state.buildings[5];
  assert.equal(root.buildingType, BuildingType.Caesareum);
  assert.equal(root.subtype, 0);
  assert.equal(root.monumentIsRoot, 1);
  assert.equal(state.buildings[13].subtype, 8);
  assert.equal(state.buildings[13].size, 2);
  assert.deepEqual([state.buildings[13].x, state.buildings[13].y], [18, 20]);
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
