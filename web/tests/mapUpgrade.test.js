import { test } from "node:test";
import assert from "node:assert/strict";
import { upgradeEmpireObjectFlags, upgradeEventResources } from "../js/sim/mapUpgrade.js";

/** Builds a DataView of the given byte length. */
function bytes(length) {
  return new DataView(new ArrayBuffer(length));
}

test("old empire object bitmasks become one trade level per resource", () => {
  const view = bytes(98 * 200);
  view.setUint32(64, 1 << 3, true);
  view.setUint32(68, (1 << 3) | (1 << 5), true);
  view.setUint32(72, 1 << 31 >>> 0, true);
  upgradeEmpireObjectFlags(view);
  const level = (resource) => view.getUint8(62 + resource);
  assert.equal(level(3), 3);
  assert.equal(level(5), 2);
  assert.equal(level(31), 1);
  assert.equal(level(0), 0);
  for (let resource = 32; resource < 36; resource += 1) assert.equal(level(resource), 2);
  assert.equal(view.getUint8(98 + 62 + 32), 2);
});

test("event resources past the old last resource move up five and the new prices reset", () => {
  const events = bytes(4 + 124 * 2);
  const prices = bytes(8 * 36);
  events.setInt16(0, 2, true);
  events.setUint8(4 + 2, 1);
  events.setInt16(4 + 4, 31, true);
  events.setInt16(4 + 6, -1, true);
  events.setInt16(4 + 8, 12, true);
  events.setInt16(4 + 10, 31, true);
  events.setUint8(4 + 124 + 2, 2);
  events.setInt16(4 + 124 + 4, 31, true);
  upgradeEventResources(events, prices);
  assert.deepEqual([4, 6, 8, 10].map((at) => events.getInt16(4 + at, true)), [36, 12, 36, -1]);
  assert.equal(events.getInt16(4 + 124 + 4, true), 31);
  assert.deepEqual([31, 35].map((r) => [prices.getInt32(r * 8, true), prices.getInt32(r * 8 + 4, true)]), [[110, 85], [72, 54]]);
});
