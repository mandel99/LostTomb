// Tests for the startup projection records (js/sim/projectionRecords.js): the word formulas of one projected record,
// the 32-bit wraparound, the royal tomb part tables (167, 158, 437 and 513 parts), their special parts, and the
// registration of the four royal tomb types for monument placement.
import { test } from "node:test";
import assert from "node:assert/strict";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import {
  createProjectionRecord, projectionRecordUpdate, projectionRecordsUpdate, royalTombPartTable,
  royalTombProjectionRecords, ROYAL_TOMB_PART_COUNT, ROYAL_TOMB_SPECIAL_PART, startupProjectionSettings,
} from "../js/sim/projectionRecords.js";
import { checkMonumentSite, isMonumentPlacementType, monumentDefinition, monumentFootprint } from "../js/sim/monumentPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const WORD = 4294967296;

test("a projected record holds the native word formulas", () => {
  const record = projectionRecordUpdate(createProjectionRecord(5, 2, 0, 0), { scale: 15, step: 30 });
  assert.equal(record.mapTileOffset, 5 + 2 * MAP_SIDE);
  assert.equal(record.differenceStep, 3 * 31);
  assert.equal(record.sumScale, 7 * 15);
  assert.equal(record.sumStep, 7 * 31);
  assert.equal(record.differenceScale, 3 * 15);
  assert.equal(record.reverseSumStep, WORD - 7 * 31);
  assert.equal(record.reverseDifferenceScale, WORD - 3 * 15);
  assert.equal(record.reverseDifferenceStep, WORD - 3 * 31);
  assert.equal(record.reverseSumScale, WORD - 7 * 15);
});

test("projection keeps the preserved words and wraps differences below zero", () => {
  const record = projectionRecordUpdate(createProjectionRecord(0, 1, 9, 4), { scale: 15, step: 30 });
  assert.equal(record.preservedWord2, 9);
  assert.equal(record.preservedWord3, 4);
  assert.equal(record.differenceScale, (WORD - 1) * 15 % WORD);
  assert.equal(record.differenceScale, WORD - 15);
});

test("the batch update projects only the leading count", () => {
  const records = [createProjectionRecord(1, 1, 0, 0), createProjectionRecord(2, 2, 0, 0)];
  projectionRecordsUpdate(records, 1, { scale: 1, step: 1 });
  assert.equal(records[0].sumStep, 2 * 2);
  assert.equal(records[1].sumStep, 0);
});

test("royal tomb part tables have the native part counts and special parts", () => {
  for (const tomb of ["small", "medium", "large", "grand"]) {
    const table = royalTombPartTable(tomb);
    assert.equal(table.length, ROYAL_TOMB_PART_COUNT[tomb], tomb);
    const special = table[ROYAL_TOMB_SPECIAL_PART[tomb]];
    assert.equal(special.kind, ROYAL_TOMB_SPECIAL_PART[tomb], tomb);
    assert.ok(Object.isFrozen(table[0]));
  }
  assert.equal(ROYAL_TOMB_PART_COUNT.small, 167);
  assert.equal(ROYAL_TOMB_PART_COUNT.medium, 158);
  assert.equal(ROYAL_TOMB_PART_COUNT.large, 437);
  assert.equal(ROYAL_TOMB_PART_COUNT.grand, 513);
});

test("royal tomb records keep signed offsets and the startup settings", () => {
  assert.deepEqual(startupProjectionSettings(), { scale: 15, step: 30 });
  const records = royalTombProjectionRecords("small");
  const table = royalTombPartTable("small");
  for (let i = 0; i < table.length; i++) {
    assert.equal(records[i].mapX | 0, table[i].dx);
    assert.equal(records[i].mapY | 0, table[i].dy);
    assert.equal(records[i].preservedWord2, table[i].size);
  }
});

test("royal tomb types are registered for monument placement", () => {
  const types = [BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb];
  const counts = [167, 158, 437, 513];
  types.forEach((type, i) => {
    assert.equal(isMonumentPlacementType(type), true);
    assert.equal(monumentDefinition(type).parts.length, counts[i]);
    assert.equal(monumentFootprint(type, 50, 50).length, counts[i]);
  });
  const empty = new Uint32Array(MAP_SIDE * MAP_SIDE + 2 * MAP_SIDE + 2);
  const result = checkMonumentSite({ terrain: empty }, BuildingType.SmallRoyalTomb, 50, 50);
  assert.equal(result.ok, false);
  assert.equal(result.reason, "terrain");
});
