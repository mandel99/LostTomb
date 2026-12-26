/** Tests of the record that lives in bytes (cityState.js recordOverBytes) and of the current walker past the walker table. */
import test from "node:test";
import assert from "node:assert/strict";
import { WALKER_CAPACITY, WALKER_RECORD_SIZE, WalkerField, recordOverBytes } from "../js/sim/cityState.js";
import { currentWalkerRecord } from "../js/sim/walkers.js";
import { routeBytes } from "../js/sim/routeSlotTable.js";

test("a record over bytes reads and writes its fields, its lists and its groups in place", () => {
  const bytes = new Uint8Array(WALKER_RECORD_SIZE * 2);
  const view = new DataView(bytes.buffer);
  const record = recordOverBytes(view, WALKER_RECORD_SIZE, WalkerField);
  const at = (name) => WALKER_RECORD_SIZE + WalkerField[name].offset;
  record.destinationX = -2;
  assert.equal(view.getInt16(at("destinationX"), true), -2);
  view.setUint8(at("direction"), 5);
  assert.equal(record.direction, 5);
  record.carriedGoods[2] = 70000;
  assert.equal(view.getInt32(at("carriedGoods") + 8, true), 70000);
  assert.deepEqual([record.carriedGoods.length, record.carriedGoods[2], record.carriedGoods[3]], [4, 70000, 0]);
  record.crossCountrySetup = { targetX: 3, axis: 2 };
  assert.deepEqual([record.monumentToBuilding, record.crossCountryAxis, record.crossCountrySetup.targetX], [3, 2, 3]);
  record.shipLandingX = 9;
  assert.equal(record.formationPositionX, 9, "the names of a union read the same bytes");
  assert.equal(bytes.subarray(0, WALKER_RECORD_SIZE).some((byte) => byte !== 0), false, "nothing before the record changes");
});

test("the current walker is a record of the table, or the start of the route table one past it", () => {
  const walkers = Array.from({ length: 4 }, (_, id) => ({ id, state: 0 }));
  assert.equal(currentWalkerRecord({ walkers, currentWalkerId: 2 }), walkers[2]);
  assert.equal(currentWalkerRecord({ walkers, currentWalkerId: 9 }), undefined);
  const state = { walkers, currentWalkerId: WALKER_CAPACITY };
  const past = currentWalkerRecord(state);
  assert.equal(past.id, WALKER_CAPACITY);
  assert.equal(currentWalkerRecord(state), past, "one record per route table");
  past.actionState = 11;
  assert.equal(routeBytes(state)[WalkerField.actionState.offset], 11);
  routeBytes(state)[WalkerField.direction.offset] = 6;
  assert.equal(past.direction, 6);
});
