import { test } from "node:test";
import assert from "node:assert/strict";
import { upgradeEmpireObjectFlags, upgradeEventResources, upgradeMapChunks } from "../js/sim/mapUpgrade.js";
import { EVENT_COUNT_BYTES, META } from "../js/assets/saveFile.js";
import { SAVED_CHUNK_TABLE } from "../js/assets/savedChunkTable.js";
import { WALKER_RECORD_SIZE, WalkerField } from "../js/sim/cityState.js";
import { FLOOD_SETTINGS_FIELDS } from "../js/sim/floodSettings.js";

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

/** Empty chunks of a new game, as the map upgrade gets them. */
function emptyChunks() {
  return Object.fromEntries(SAVED_CHUNK_TABLE.map(([name, , size, count]) => [name, new Uint8Array(size * count)]));
}

test("a map before version 117 runs the oldest map steps", () => {
  const chunks = emptyChunks();
  chunks.empireObjects.set([1, 1], 0);
  chunks.empireObjects[24] = 1;
  upgradeMapChunks(chunks, 116);
  const scenario = new DataView(chunks.scenario.buffer);
  assert.equal(scenario.getUint16(META.allowedBuildings, true), 1);
  assert.equal(chunks.empireObjects[24], 0);
  const flood = new DataView(chunks.floodplain.buffer);
  assert.equal(flood.getInt32(FLOOD_SETTINGS_FIELDS.indexOf("season") * 4, true), 180);
  assert.equal(new DataView(chunks.walkers.buffer).getInt16(WALKER_RECORD_SIZE + WalkerField.requestEventId.offset, true), -1);
  assert.equal(chunks.events[EVENT_COUNT_BYTES + 106], 6);
});

test("a map of version 144 keeps its event reasons and walkers", () => {
  const chunks = emptyChunks();
  upgradeMapChunks(chunks, 144);
  assert.equal(chunks.events[EVENT_COUNT_BYTES + 106], 0);
  assert.ok(chunks.walkers.every((value) => value === 0));
  assert.ok(chunks.floodplain.every((value) => value === 0));
});
