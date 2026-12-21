/** Tests of the gift goods storage search (sim/giftStorage.js, native CityUndoStoreAnywhere) on synthetic states. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { giftStorage, storeAnywhere } from "../js/sim/giftStorage.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";

/**
 * Builds a state with one granary (record 1) and a storage yard of two bays (records 2 to 4).
 * @returns {Object} city state
 */
function makeState() {
  const base = { state: 1, hasRoadAccess: 1, distanceFromEntry: 5, numWorkers: 5, subtype: 0, storedAmount: 0 };
  const granary = { ...base, id: 1, buildingType: BuildingType.Granary, storageId: 1, granaryResourceStored: [2000, 0, 0, 0, 0, 0, 0, 0, 0] };
  const yard = { ...base, id: 2, buildingType: BuildingType.StorageYard, storageId: 2, nextPartBuildingId: 3, prevPartBuildingId: 0 };
  const bayOne = { ...base, id: 3, buildingType: BuildingType.StorageRoom, storageId: 0, nextPartBuildingId: 4, prevPartBuildingId: 2 };
  const bayTwo = { ...base, id: 4, buildingType: BuildingType.StorageRoom, storageId: 0, nextPartBuildingId: 0, prevPartBuildingId: 3 };
  const policy = () => Array.from({ length: 40 }, () => 0);
  const amounts = (value) => Array.from({ length: 40 }, () => value);
  return {
    buildings: [undefined, granary, yard, bayOne, bayTwo], highestBuildingId: 4, city: {},
    storages: [undefined,
      { resourceState: policy(), acceptAmount: amounts(1200), getAmount: amounts(0) },
      { resourceState: policy(), acceptAmount: amounts(500), getAmount: amounts(0) }],
  };
}

test("the capacity probe counts the room without storing and a food gift fills the granary first", () => {
  const state = makeState();
  const room = giftStorage.capacity(state, ResourceId.Grain);
  assert.equal(room, 1200 + 500);
  assert.equal(state.buildings[1].granaryResourceStored[ResourceId.Grain], 0);
  assert.equal(giftStorage.store(state, ResourceId.Grain, 700), 700);
  assert.equal(state.buildings[1].granaryResourceStored[ResourceId.Grain], 700);
  assert.equal(state.buildings[1].granaryResourceStored[0], 1300);
});

test("a goods gift skips the granary and a yard without workers or road access", () => {
  const state = makeState();
  assert.equal(storeAnywhere(state, ResourceId.Pottery, 1000000, true), 500);
  state.buildings[2].numWorkers = 0;
  assert.equal(storeAnywhere(state, ResourceId.Pottery, 1000000, true), 0);
  state.buildings[2].numWorkers = 3;
  state.buildings[2].hasRoadAccess = 0;
  assert.equal(storeAnywhere(state, ResourceId.Pottery, 1000000, true), 0);
});

test("a policy that neither accepts nor gets keeps the building out", () => {
  const state = makeState();
  state.storages[1].resourceState[ResourceId.Grain] = 1;
  assert.equal(storeAnywhere(state, ResourceId.Grain, 100, true), 100);
  state.storages[2].resourceState[ResourceId.Grain] = 1;
  assert.equal(storeAnywhere(state, ResourceId.Grain, 100, true), 0);
});
