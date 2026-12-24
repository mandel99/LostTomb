/** Tests of the per-trader records: the ring of records created for caravan leaders and trade ships, and the bought and
 * sold counts per resource. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { TRADER_RECORD_COUNT, countTraderTrade, createTraderRecord, traderRecordOf } from "../js/sim/traderRecords.js";

test("createTraderRecord gives each walker its own cleared record and wraps the ring after the last entry", () => {
  const state = {};
  const first = { traderRecordId: 7 };
  createTraderRecord(state, first);
  assert.equal(first.traderRecordId, 0);
  const second = {};
  createTraderRecord(state, second);
  assert.equal(second.traderRecordId, 1);
  for (let i = 2; i < TRADER_RECORD_COUNT; i += 1) createTraderRecord(state, {});
  const wrapped = {};
  createTraderRecord(state, wrapped);
  assert.equal(wrapped.traderRecordId, 0);
});

test("countTraderTrade counts bought and sold goods per resource in the walker's record", () => {
  const state = {};
  const caravan = {};
  createTraderRecord(state, caravan);
  countTraderTrade(state, caravan, 5, true);
  countTraderTrade(state, caravan, 5, true);
  countTraderTrade(state, caravan, 9, false);
  const record = traderRecordOf(state, caravan);
  assert.equal(record.boughtCount, 2);
  assert.equal(record.boughtResources[5], 2);
  assert.equal(record.soldCount, 1);
  assert.equal(record.soldResources[9], 1);
});

test("countTraderTrade ignores walkers without a record and resources outside the table", () => {
  const state = {};
  countTraderTrade(state, { traderRecordId: 3 }, 4, true);
  assert.equal(traderRecordOf(state, { traderRecordId: 3 }), null);
  const caravan = {};
  createTraderRecord(state, caravan);
  countTraderTrade(state, caravan, 36, false);
  countTraderTrade(state, caravan, -1, true);
  assert.equal(traderRecordOf(state, caravan).boughtCount, 0);
  assert.equal(traderRecordOf(state, caravan).soldCount, 0);
});

test("countTraderTrade counts resource 0 as the native does, which tests no resource id", () => {
  const state = {};
  const trader = {};
  createTraderRecord(state, trader);
  countTraderTrade(state, trader, 0, true);
  const record = traderRecordOf(state, trader);
  assert.equal(record.boughtCount, 1);
  assert.equal(record.boughtResources[0], 1);
});

test("countTraderTrade adds the buy price of a bought good and the sell price of a sold good to the record's values", () => {
  const prices = new Array(72).fill(0);
  prices[5 * 2] = 140;
  prices[5 * 2 + 1] = 110;
  prices[9 * 2] = 60;
  prices[9 * 2 + 1] = 45;
  const state = { trade: { prices } };
  const ship = {};
  createTraderRecord(state, ship);
  countTraderTrade(state, ship, 5, true);
  countTraderTrade(state, ship, 5, true);
  countTraderTrade(state, ship, 9, false);
  const record = traderRecordOf(state, ship);
  assert.equal(record.boughtValue, 280);
  assert.equal(record.soldValue, 45);
});
