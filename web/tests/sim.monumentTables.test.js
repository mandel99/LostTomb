// Tests for the monument part tables: the sun temple and lighthouse tables against the native rows, the seeded
// Abu Simbel and Caesareum tables (projectionRecords.js monumentPartTable), and the royal tomb goods resource.
import { test } from "node:test";
import assert from "node:assert/strict";
import { SUN_TEMPLE_PARTS, LIGHTHOUSE_PARTS } from "../js/sim/monumentPlacement.js";
import { monumentPartTable } from "../js/sim/projectionRecords.js";
import { TOMB_GOODS_RESOURCE } from "../js/sim/tombMaterials.js";
import { ResourceId } from "../js/sim/buildMenu.js";

test("sun temple table has the native hundred parts, first and last rows", () => {
  assert.equal(SUN_TEMPLE_PARTS.length, 100);
  assert.deepEqual({ ...SUN_TEMPLE_PARTS[0] }, { dx: -3, dy: -8, size: 5, kind: 0 });
  assert.deepEqual({ ...SUN_TEMPLE_PARTS[99] }, { dx: -1, dy: 9, size: 3, kind: 12 });
});

test("lighthouse table matches the two native rows", () => {
  assert.deepEqual(LIGHTHOUSE_PARTS.map((p) => ({ ...p })), [
    { dx: 0, dy: 0, size: 6, kind: 0 },
    { dx: 2, dy: 6, size: 1, kind: 1 },
  ]);
});

test("caesareum table has nine square parts at the seeded offsets", () => {
  const table = monumentPartTable("caesareum");
  assert.equal(table.length, 9);
  assert.deepEqual(table.map((p) => p.size), [5, 5, 5, 5, 5, 5, 5, 5, 5]);
  assert.deepEqual({ ...table[0] }, { dx: -7, dy: -7, size: 5, kind: 0 });
  assert.deepEqual({ ...table[8] }, { dx: 3, dy: 3, size: 5, kind: 8 });
});

test("abu simbel table has sixteen parts with the stairs at index 13", () => {
  const table = monumentPartTable("abuSimbel");
  assert.equal(table.length, 16);
  assert.deepEqual({ ...table[1] }, { dx: 1, dy: -11, size: 3, kind: 6 });
  assert.deepEqual({ ...table[13] }, { dx: 4, dy: -2, size: 3, kind: 9 });
  assert.deepEqual({ ...table[15] }, { dx: -2, dy: -8, size: 6, kind: 11 });
});

test("seeded monument tables are frozen and cached", () => {
  const table = monumentPartTable("abuSimbel");
  assert.equal(Object.isFrozen(table), true);
  assert.equal(monumentPartTable("abuSimbel"), table);
  assert.throws(() => monumentPartTable("unknown"), /unknown seeded monument/);
});

test("royal tomb goods use the Lamps resource", () => {
  assert.equal(TOMB_GOODS_RESOURCE, ResourceId.Lamps);
  assert.equal(TOMB_GOODS_RESOURCE, 34);
});
