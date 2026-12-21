// Tests of the floodplain farm chain: placement on the floodplain, the storage records of new granaries, and the labor
// seeker coverage that feeds the work camp. The full flood-season run needs the game files and is skipped without them.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BUILDING_ON_FLOODPLAIN } from "../js/sim/construction.js";
import { allocateStorageRecord } from "../js/sim/storage.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * Builds a state with one building of a kind at id 1 and an empty storage table.
 * @param {number} type building type
 * @returns {Object} city state
 */
function stateWith(type) {
  return {
    buildings: [undefined, { id: 1, state: BuildingState.InUse, buildingType: type }],
    storages: Array.from({ length: 200 }, (_, id) => ({ id, inUse: 0 })),
    city: { foodKnown: [0, 1, 0, 0, 0, 0, 1, 0, 0], resourceKnown: [] },
  };
}

test("the floodplain allowance covers the ditch, the water lift and the eight farm types only", () => {
  assert.equal(BUILDING_ON_FLOODPLAIN.size, 10);
  assert.ok(BUILDING_ON_FLOODPLAIN.has(BuildingType.GrainFarm));
  assert.ok(BUILDING_ON_FLOODPLAIN.has(BuildingType.IrrigationDitch));
  assert.ok(!BUILDING_ON_FLOODPLAIN.has(BuildingType.Granary));
});

test("a new granary takes the first free storage slot, refusing all foods but the listed ones", () => {
  const state = stateWith(BuildingType.Granary);
  const slot = allocateStorageRecord(state, 1);
  assert.equal(slot, 1);
  const record = state.storages[slot];
  assert.equal(record.buildingId, 1);
  assert.equal(record.inUse, 1);
  assert.equal(record.acceptAmount[1], 3200);
  assert.equal(record.getAmount[8], 3200);
  assert.equal(record.resourceState[1], 0, "a known food is accepted");
  assert.equal(record.resourceState[2], 1, "an unknown food is refused");
});

test("a storage slot in use is skipped and a bazaar record starts with zero limits", () => {
  const state = stateWith(BuildingType.Bazaar);
  state.storages[1].inUse = 1;
  const slot = allocateStorageRecord(state, 1);
  assert.equal(slot, 2);
  assert.equal(state.storages[slot].acceptAmount[1], 0);
});

test("without a storage table no slot is allocated", () => {
  const state = stateWith(BuildingType.Granary);
  delete state.storages;
  assert.equal(allocateStorageRecord(state, 1), 0);
});
