// The record index of a tick must name the same records as a scan of the whole table.
import test from "node:test";
import assert from "node:assert/strict";
import { buildingIdsOf, buildingTypesChanged, typeGroup, walkerIdsOf, walkerTypesChanged, withRecordIndex } from "../js/sim/recordIndex.js";
import { closestTargetRoute, TerrainUsage } from "../js/sim/routeSearch.js";

const LOW = 71;
const HIGH = 74;
const either = typeGroup((type) => type === LOW || type === HIGH);
const high = typeGroup((type) => type === HIGH);

/** City with buildings of the given types from id 1. */
const cityOf = (...types) => ({ buildings: [{ buildingType: HIGH }, ...types.map((buildingType) => ({ buildingType }))], walkers: [null, { type: LOW }] });

test("lists the ids of a group in record order, without record zero", () => {
  const state = cityOf(HIGH, 10, LOW, HIGH, LOW);
  assert.deepEqual(buildingIdsOf(state, either), [1, 3, 4, 5]);
  withRecordIndex(state, () => {
    assert.deepEqual(buildingIdsOf(state, either), [1, 3, 4, 5]);
    assert.deepEqual(buildingIdsOf(state, high), [1, 4]);
    assert.deepEqual(walkerIdsOf(state, high), []);
  });
});

test("a record created or changed in the tick is found, and a list in use stays as it was", () => {
  const state = cityOf(HIGH, 10);
  withRecordIndex(state, () => {
    const before = buildingIdsOf(state, high);
    state.buildings[2].buildingType = HIGH;
    state.buildings.push({ buildingType: HIGH });
    buildingTypesChanged();
    assert.deepEqual(buildingIdsOf(state, high), [1, 2, 3]);
    assert.deepEqual(before, [1]);
    state.walkers[1].type = HIGH;
    walkerTypesChanged();
    assert.deepEqual(walkerIdsOf(state, high), [1]);
  });
});

test("outside a tick, and for another city, the table itself is read", () => {
  const state = cityOf(10);
  const other = cityOf(HIGH);
  withRecordIndex(state, () => {
    assert.deepEqual(buildingIdsOf(state, high), []);
    assert.deepEqual(buildingIdsOf(other, high), [1]);
  });
  assert.throws(() => withRecordIndex(state, () => { buildingIdsOf(state, high); throw new Error("stopped"); }), /stopped/);
  state.buildings[1].buildingType = HIGH;
  assert.deepEqual(buildingIdsOf(state, high), [1]);
});

test("of several route targets on one tile the last listed wins, and a search leaves no marks behind", () => {
  const cells = 228 * 228;
  const grids = { terrain: new Uint32Array(cells), citizenRouting: new Int8Array(cells) };
  const start = 228 * 50 + 50;
  assert.equal(closestTargetRoute(grids, start, [start + 9, start + 3, start + 3], TerrainUsage.roads).choice, 3);
  assert.equal(closestTargetRoute(grids, start, [start + 9], TerrainUsage.roads).choice, 1);
  assert.equal(closestTargetRoute(grids, start, [], TerrainUsage.roads).choice, 0);
});
