/** Tests of the undo list mapping and reserved id of the allocator, the city warning strip and the water-road link update. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { allocateHouseRecord, findFreeRecordSlot, undoIdsOf, initNewGameAllocation } from "../js/sim/buildingAllocator.js";
import { postCityWarning, cityWarningSlots, WARNING_DATA_LIMIT, WARNING_EDITOR_SUPPRESSED, TEXT_GROUP_WARNINGS } from "../js/sim/cityWarnings.js";
import { updateCitizenRect } from "../js/sim/routingGrids.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

/**
 * Record table of the given count, all unused, with index 0 the unused slot.
 * @param {number} count number of records from id 1
 * @returns {Object[]} record list
 */
function emptyTable(count) {
  return Array.from({ length: count + 1 }, (_, id) => ({ id, state: BuildingState.Unused }));
}

test("undo list is armed only with ready 1, mode 1 and a count", () => {
  const ids = new Array(525).fill(0);
  ids[0] = 7;
  ids[1] = 9;
  assert.equal(undoIdsOf({}), null);
  assert.equal(undoIdsOf({ undoTimer: { ready: 0, mode: 1, count: 2, ids } }), null);
  assert.equal(undoIdsOf({ undoTimer: { ready: 1, mode: 0, count: 2, ids } }), null);
  assert.equal(undoIdsOf({ undoTimer: { ready: 1, mode: 1, count: 0, ids } }), null);
  assert.deepEqual(undoIdsOf({ undoTimer: { ready: 1, mode: 1, count: 2, ids } }), [7, 9]);
});

test("a record in the armed undo list is skipped by the slot search", () => {
  const state = { buildings: emptyTable(3), undoTimer: { ready: 1, mode: 1, count: 1, ids: [1] } };
  assert.equal(findFreeRecordSlot(state, 0, undoIdsOf(state)), 2);
});

test("a new house takes the reserved id of the city record", () => {
  const state = {
    buildings: emptyTable(4), city: { allocationReservedId: 3 }, allocation: { nextSerial: 5 },
    houseModels: [{ crimeBase: 0 }, { crimeBase: 0 }, { crimeBase: 0 }, { crimeBase: 0 }, { crimeBase: 0 }, { crimeBase: 0 }],
    grids: { random: new Uint8Array(MAP_SIDE * MAP_SIDE), terrain: new Uint32Array(MAP_SIDE * MAP_SIDE) },
    gridStart: 0, highestBuildingId: 0, health: null,
  };
  const id = allocateHouseRecord(state, 0, BuildingType.HouseCrudeHut, 2, 2);
  assert.equal(id, 1);
  assert.equal(state.buildings[1].reservedId, 3);
  assert.equal(state.buildings[1].serialNumber, 5);
});

test("initNewGameAllocation clears the records, the serial and the highest id ever, not the highest id", () => {
  const state = { allocation: { nextSerial: 9 }, highestBuildingId: 12, highestBuildingEver: 20, buildings: [{ id: 1, state: 1 }] };
  initNewGameAllocation(state);
  assert.deepEqual(state.allocation, { nextSerial: 0 });
  assert.equal(state.highestBuildingEver, 0);
  assert.equal(state.highestBuildingId, 12);
  assert.equal(state.buildings.length, 4000);
  assert.equal(state.buildings[1].state, BuildingState.Unused);
});

test("a full record table posts the data-limit warning", () => {
  const buildings = Array.from({ length: 4000 }, (_, id) => ({ id, state: BuildingState.InUse }));
  const state = { buildings, grids: {} };
  const id = allocateHouseRecord(state, 0, BuildingType.HouseCrudeHut, 2, 2);
  assert.equal(id, 0);
  const slots = cityWarningSlots(state);
  assert.equal(slots[0].inUse, 1);
  assert.equal(slots[0].warningId, WARNING_DATA_LIMIT);
  assert.equal(slots[0].textGroup, TEXT_GROUP_WARNINGS);
  assert.equal(slots[0].textIndex, WARNING_DATA_LIMIT - 2);
  assert.equal(state.warningRedraw, 1);
});

test("warning gates and the five-slot strip follow native CityWarningPost", () => {
  const state = { warningGate: { enabled: 0, constructionEnabled: 1, editorActive: 0 } };
  assert.equal(postCityWarning(state, WARNING_DATA_LIMIT), false);
  state.warningGate = { enabled: 1, constructionEnabled: 1, editorActive: 1 };
  assert.equal(postCityWarning(state, WARNING_EDITOR_SUPPRESSED), false);
  assert.equal(postCityWarning(state, WARNING_DATA_LIMIT), true);
  state.warningGate = { enabled: 1, constructionEnabled: 1, editorActive: 0 };
  for (let i = 0; i < 4; i++) assert.equal(postCityWarning(state, WARNING_DATA_LIMIT), true);
  assert.equal(postCityWarning(state, WARNING_DATA_LIMIT), false);
  assert.equal(cityWarningSlots(state).filter((slot) => slot.inUse === 1).length, 5);
});

test("water road without a bridge piece loses its road flag on a link update only", () => {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  const index = gridIndex(5, 5);
  const water = 4;
  const road = 64;
  const state = {
    grids: { terrain, buildingIds: new Uint16Array(terrain.length), tileDirection: new Uint8Array(terrain.length) },
    mapOrigin: 0, mapWidth: MAP_SIDE, mapHeight: MAP_SIDE,
  };
  state.grids.citizenRouting = new Int8Array(terrain.length);
  terrain[index] = water | road;
  updateCitizenRect(state, 5, 5, 5, 5, 0);
  assert.equal(terrain[index] & road, road);
  updateCitizenRect(state, 5, 5, 5, 5, 1);
  assert.equal(terrain[index] & road, 0);
  terrain[index] = water | road;
  state.grids.tileDirection[index] = 2;
  updateCitizenRect(state, 5, 5, 5, 5, 1);
  assert.equal(terrain[index] & road, road);
});
