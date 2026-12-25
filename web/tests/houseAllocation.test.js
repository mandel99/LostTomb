/** Tests of the house record allocator (sim/buildingAllocator.js) and the house demand counters (sim/houseEvolve.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { allocateHouseRecord, findFreeRecordSlot } from "../js/sim/buildingAllocator.js";
import { houseRequirementsMet, resetHouseDemands } from "../js/sim/houseEvolve.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/**
 * Record table with the given states by id (index 0 is the unused slot).
 * @param {number[]} states state byte per id from 1
 * @returns {Object} state with buildings
 */
function tableOf(states) {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  states.forEach((value, i) => { buildings[i + 1] = { id: i + 1, state: value }; });
  return { buildings };
}

test("findFreeRecordSlot takes the lowest unused id", () => {
  assert.equal(findFreeRecordSlot(tableOf([1, 0, 0]), 0), 2);
  assert.equal(findFreeRecordSlot(tableOf([1, 1]), 0), 3);
});

test("findFreeRecordSlot skips ids in the undo list", () => {
  assert.equal(findFreeRecordSlot(tableOf([0, 0]), 0, [1]), 2);
});

test("findFreeRecordSlot needs a run of free ids for a contiguous building", () => {
  // id 1 is free but id 2 is taken, so the run of two starts at id 3.
  assert.equal(findFreeRecordSlot(tableOf([0, 1, 0, 0]), 2), 3);
});

test("allocateHouseRecord writes the created house record and its serial", () => {
  const grids = { random: new Uint8Array(MAP_SIDE * MAP_SIDE).fill(214), terrain: new Uint32Array(MAP_SIDE * MAP_SIDE) };
  const state = {
    buildings: [{ id: 0, state: BuildingState.Unused }],
    highestBuildingId: 0,
    gridStart: 0,
    grids,
    houseModels: [{ crimeBase: 7 }],
    city: { healthRating: 0, allocationReservedId: 3 },
    allocation: { nextSerial: 5 },
  };
  const id = allocateHouseRecord(state, 0, BuildingType.HouseCrudeHut, 10, 10);
  const record = state.buildings[id];
  assert.equal(id, 1);
  assert.equal(record.state, BuildingState.Created);
  assert.equal(record.buildingType, BuildingType.HouseCrudeHut);
  assert.equal(record.subtype, 0);
  assert.equal(record.size, 1);
  assert.equal(record.houseSize, 1);
  assert.equal(record.houseCrimeRisk, 7);
  assert.equal(record.serialNumber, 5);
  assert.equal(record.reservedId, 3);
  assert.equal(record.houseSentiment, 50);
  assert.equal(record.gridOffset, gridIndex(10, 10));
  assert.equal(record.spawnWaitRandom, 86);
  assert.equal(record.walkerRoamDirection, 6);
  assert.equal(state.allocation.nextSerial, 6);
  assert.equal(state.highestBuildingId, 1);
});

test("allocateHouseRecord flags a house with water on its footprint ring", () => {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  terrain[gridIndex(11, 10)] = 4;
  const state = {
    buildings: [{ id: 0, state: BuildingState.Unused }], highestBuildingId: 0, gridStart: 0,
    grids: { terrain, random: new Uint8Array(MAP_SIDE * MAP_SIDE) },
    houseModels: [{ crimeBase: 0 }], city: { healthRating: 0 },
  };
  const id = allocateHouseRecord(state, 0, BuildingType.HouseCrudeHut, 10, 10);
  assert.equal(state.buildings[id].hasWaterNearby, 1);
});

test("allocateHouseRecord refuses a taken selected id and a non-house kind", () => {
  const state = { ...tableOf([1]), gridStart: 0, houseModels: [{ crimeBase: 0 }], city: { healthRating: 0 }, grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE) } };
  assert.equal(allocateHouseRecord(state, 0, BuildingType.HouseCrudeHut, 1, 1, 0, 1), 0);
  assert.throws(() => allocateHouseRecord(state, 0, BuildingType.Road, 1, 1));
});

test("houseRequirementsMet counts the unmet water requirement and resetHouseDemands clears it", () => {
  const state = { city: { housesMissingWater: 0 } };
  const ctx = { state, models: [{ water: 2 }], luxuryKinds: 2 };
  const dry = { subtype: 0, size: 1, waterAccessState: 0, hasWellAccess: 0 };
  assert.equal(houseRequirementsMet(ctx, dry, false), false);
  assert.equal(state.city.housesMissingWater, 1);
  resetHouseDemands(state);
  assert.equal(state.city.housesMissingWater, 0);
});

test("resetHouseDemands also clears the cell nothing counts and the first value of the four unused pairs", () => {
  const state = { city: { housesMissingFood: 12, housesMissingSecondLuxury: 3, unusedHouseDemand: 9, unusedDemandCounters: [1, 2, 3, 4, 5, 6, 7, 8] } };
  resetHouseDemands(state);
  assert.equal(state.city.housesMissingFood, 0);
  assert.equal(state.city.unusedHouseDemand, 0);
  assert.deepEqual(state.city.unusedDemandCounters, [0, 2, 0, 4, 0, 6, 0, 8]);
  /* The second luxury counter is not in the native reset. */
  assert.equal(state.city.housesMissingSecondLuxury, 3);
});

test("houseRequirementsMet counts a missing education level as unmet", () => {
  const state = { city: {} };
  const ctx = { state, models: [{ education: 1 }], luxuryKinds: 2 };
  const record = { subtype: 0, size: 1, waterAccessState: 1, houseEducationLevel: 0 };
  assert.equal(houseRequirementsMet(ctx, record, false), false);
  assert.equal(state.city.housesMissingEducation, 1);
  assert.equal(state.city.housesMissingMoreEducation ?? 0, 0);
});
