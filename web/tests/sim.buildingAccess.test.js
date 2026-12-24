/** Tests of the monument access finders and the pyramid entrance (sim/buildingAccess.js) and the highest-building removal. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  sunTempleAccessTile, libraryWorkTile, abuSimbelEntranceTile, caesareumWorkTile, lighthouseWorkTile,
  mausoleumWorkTile, royalTombAccessTile, buildingSpecialEntry, monumentAccessPosition,
} from "../js/sim/buildingAccess.js";
import { removeHighestBuilding, MESSAGE_KINGDOM_ROAD_BLOCKED } from "../js/sim/kingdomAccess.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { WalkerDirection } from "../js/sim/walkers.js";

/**
 * Builds a building record with the fields the finders read.
 * @param {number} x map column
 * @param {number} y map row
 * @param {Object} [extra] further fields
 * @returns {Object} building record
 */
function record(x, y, extra = {}) {
  return { x, y, subtype: 0, state: BuildingState.InUse, size: 1, prevPartBuildingId: 0, nextPartBuildingId: 0, ...extra };
}

test("sun temple access tile follows the kind of the part, not its size", () => {
  // Part number, and the expected tile of a part placed at (10, 10): the main part, the gate, a front wall, the corners, the
  // side walls and the last wall in front of the main part, whose size would point into the main part.
  const expected = new Map([[0, [12, 15]], [1, [11, 12]], [2, [10, 10]], [9, [9, 9]], [10, [11, 9]], [11, [9, 10]], [12, [11, 10]], [33, [10, 10]]]);
  for (const [subtype, [x, y]] of expected) {
    assert.deepEqual(sunTempleAccessTile([null, record(10, 10, { subtype })], 1), { x, y }, `part ${subtype}`);
  }
});

test("sun temple part with a number outside the table falls back to the record", () => {
  const buildings = [null, record(4, 6, { subtype: 9999 })];
  assert.deepEqual(sunTempleAccessTile(buildings, 1), { x: 4, y: 6 });
});

test("library tile before stage 3 needs the width table, from stage 3 it is fixed on the root", () => {
  const buildings = [null, record(20, 20, { subtype: 2, monumentStage: 1 }), record(30, 30, { subtype: 0, monumentStage: 3 })];
  assert.equal(libraryWorkTile(buildings, null, 1), null);
  assert.deepEqual(libraryWorkTile(buildings, [0, 0, 5], 1), { x: 22, y: 22 });
  assert.deepEqual(libraryWorkTile(buildings, null, 2), { x: 33, y: 41 });
});

test("Abu Simbel entrance and lighthouse and mausoleum tiles are fixed offsets", () => {
  const buildings = [null, record(10, 10), record(40, 50, { subtype: 2 }), record(40, 50), record(7, 8)];
  assert.deepEqual(abuSimbelEntranceTile(buildings, 3), { x: 46, y: 42 });
  assert.deepEqual(lighthouseWorkTile(buildings, 4), { x: 9, y: 14 });
  assert.deepEqual(mausoleumWorkTile(buildings, 4), { x: 7, y: 8 });
});

test("Caesareum tile depends on the quarter turn of the view", () => {
  const buildings = [null, record(10, 10), record(20, 20, { subtype: 1 })];
  assert.deepEqual(caesareumWorkTile(buildings, 4, 2), { x: 16, y: 9 });
  assert.equal(caesareumWorkTile(buildings, 8, 2), null);
});

test("royal tomb access uses the rule table and the small fallback", () => {
  const buildings = [null, record(10, 10, { subtype: 2 }), record(10, 10, { subtype: 9 }), record(10, 10, { subtype: 20 })];
  assert.deepEqual(royalTombAccessTile(buildings, 1, "medium"), { x: 13, y: 10 });
  assert.deepEqual(royalTombAccessTile(buildings, 2, "small"), { x: 10, y: 10 });
  assert.equal(royalTombAccessTile(buildings, 3, "medium"), null);
});

test("BuildingSpecialEntry shifts a pyramid entry by its layout direction and reads the mastaba row", () => {
  const buildings = [null, record(5, 5, { pyramidSizeVariant: 0 }), record(9, 9, { subtype: 0, pyramidSizeVariant: 0 })];
  const layoutDirections = new Array(288).fill(0);
  layoutDirections[0] = WalkerDirection.bottom;
  const pyramidMap = { buildings, pyramidEntries: [1, 1], mastabaEntries: [1, 1], layoutDirections, pyramidStyle: 4, origin: 1000 };
  const pyramid = buildingSpecialEntry(pyramidMap, 1);
  assert.deepEqual([pyramid.x, pyramid.y], [8, 9]);
  assert.equal(pyramid.tile, 9 * 228 + 8 + 1000);
  const mastaba = buildingSpecialEntry({ ...pyramidMap, pyramidStyle: 5 }, 1);
  assert.deepEqual([mastaba.x, mastaba.y], [9, 11]);
});

test("monument position hook dispatches on the building type and ignores other types", () => {
  const buildings = [null, record(3, 4, { buildingType: BuildingType.Lighthouse }), record(3, 4, { buildingType: BuildingType.Farm })];
  assert.deepEqual(monumentAccessPosition({ buildings }, 1), { x: 5, y: 10 });
  assert.equal(monumentAccessPosition({ buildings }, 2), null);
});

test("removeHighestBuilding turns the newest live building into rubble and reports it", () => {
  const SIDE = 228;
  const buildings = [
    null,
    record(5, 5, { buildingType: BuildingType.House, serialNumber: 3, size: 1 }),
    record(9, 9, { buildingType: BuildingType.Farm, serialNumber: 7, size: 1 }),
    record(12, 12, { buildingType: BuildingType.Farm, serialNumber: 99, size: 1, state: BuildingState.Rubble }),
  ];
  const grids = {
    terrain: new Uint32Array(SIDE * SIDE), buildingIds: new Int32Array(SIDE * SIDE),
    citizenRouting: new Int8Array(SIDE * SIDE), routingDistance: new Uint32Array(SIDE * SIDE),
    footprints: new Uint8Array(SIDE * SIDE), random: new Uint8Array(SIDE * SIDE), images: new Uint32Array(SIDE * SIDE),
  };
  grids.buildingIds[9 * SIDE + 9] = 2;
  const state = { buildings, grids, mapOrigin: 0, mapWidth: 20, mapHeight: 20, city: {}, cityMessages: null, walkers: [] };
  removeHighestBuilding(state);
  assert.equal(buildings[2].state, BuildingState.Rubble);
  assert.equal(buildings[1].state, BuildingState.InUse);
  assert.equal(grids.buildingIds[9 * SIDE + 9], 0);
  assert.equal(state.eventPopup, 1);
  assert.equal(typeof MESSAGE_KINGDOM_ROAD_BLOCKED, "number");
  // Native BuildingRemoveHighestSerial: the undo is dropped.
  assert.equal(state.undoTimer.mode, 0);
});
