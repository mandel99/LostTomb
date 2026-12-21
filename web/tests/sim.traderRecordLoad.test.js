// Tests for the trader record ring loaded from a saved game (js/sim/traderRecords.js): the trade boats chunk, the next
// index chunk and the walker record index that selects a record.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  TRADER_RECORD_COUNT, TRADER_RECORD_SIZE, TRADER_RESOURCE_COUNT, loadTraderTable, traderRecordOf, countTraderTrade,
} from "../js/sim/traderRecords.js";

/** Builds the bytes of one saved trader record with the given counts and one bought and one sold resource. */
function recordBytes(boughtCount, soldCount) {
  const bytes = new Uint8Array(TRADER_RECORD_SIZE);
  const view = new DataView(bytes.buffer);
  view.setInt32(0, boughtCount, true);
  view.setInt32(4, soldCount, true);
  bytes[8 + 3] = 2;
  bytes[44 + 5] = 7;
  view.setInt32(80, 123, true);
  return bytes;
}

test("loadTraderTable reads the trade boats chunk and the next index", () => {
  const boats = new Uint8Array(TRADER_RECORD_SIZE * TRADER_RECORD_COUNT);
  boats.set(recordBytes(4, 9), 3 * TRADER_RECORD_SIZE);
  const next = new Uint8Array(4);
  new DataView(next.buffer).setUint32(0, 5, true);
  const table = loadTraderTable({ tradeBoats: { data: boats }, nextTradeBoat: { data: next } });
  const record = table.records[3];
  assert.equal(record.boughtCount, 4);
  assert.equal(record.soldCount, 9);
  assert.equal(record.boughtResources.length, TRADER_RESOURCE_COUNT);
  assert.equal(record.boughtResources[3], 2);
  assert.equal(record.soldResources[5], 7);
  assert.equal(record.boughtValue, 123);
  assert.equal(table.nextIndex, 5);
});

test("loadTraderTable starts empty when the chunks are missing", () => {
  const table = loadTraderTable({});
  assert.equal(table.records.length, TRADER_RECORD_COUNT);
  assert.equal(table.records[0].boughtCount, 0);
  assert.equal(table.nextIndex, 0);
});

test("a walker selects its loaded record and a trade counts into it", () => {
  const boats = new Uint8Array(TRADER_RECORD_SIZE * TRADER_RECORD_COUNT);
  boats.set(recordBytes(1, 1), 0);
  const state = { traderTable: loadTraderTable({ tradeBoats: { data: boats } }) };
  const walker = { traderRecordId: 0 };
  countTraderTrade(state, walker, 4, true);
  assert.equal(traderRecordOf(state, walker).boughtCount, 2);
  assert.equal(traderRecordOf(state, walker).boughtResources[4], 1);
});
