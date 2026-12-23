// Tests for the upgrades of saves older than version 147 (js/sim/oldSaveUpgrade.js) and the walker name repair of every load.
import { test } from "node:test";
import assert from "node:assert/strict";
import { upgradeLoadedRecords, upgradeSavedGame } from "../js/sim/saveUpgrade.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BUILDING_RECORD_SIZE, BuildingField, CITY_RECORD_SIZE, CityField, WALKER_RECORD_SIZE, WalkerField } from "../js/sim/cityState.js";
import { repairWalkerNames } from "../js/sim/walkerNames.js";

/** Builds a section of bytes that count up, so a moved run can be told apart. */
const counted = (size) => ({ data: Uint8Array.from({ length: size }, (_, i) => (i * 7 + (i >> 8)) & 255) });
const viewOf = (section) => new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);

/** Sections an old file is upgraded in. */
function oldSections() {
  return {
    scenario: counted(1592), empireObjects: counted(98 * 200), cities: counted(CITY_RECORD_SIZE * 2), empireCities: counted(106 * 61),
    buildings: counted(BUILDING_RECORD_SIZE * 4000), storages: counted(196 * 200), floodplain: counted(36),
    walkers: counted(WALKER_RECORD_SIZE * 2000), serviceVisits: counted(64), messages: counted(48 * 1000), gameIsReplay: counted(1),
    cityBookmarks: counted(32), events: { data: new Uint8Array(4 + 124 * 150) }, resourcePrices: counted(288),
  };
}

test("the oldest record layouts move to the current one", () => {
  const sections = oldSections();
  const first = viewOf(sections.buildings);
  first.setInt16(BUILDING_RECORD_SIZE + BuildingField.buildingType.offset, BuildingType.Granary, true);
  first.setInt16(2 * BUILDING_RECORD_SIZE + BuildingField.buildingType.offset, BuildingType.HouseCrudeHut, true);
  const messages = viewOf(sections.messages);
  messages.setInt16(10, 50, true);
  messages.setInt16(48 + 10, 51, true);
  messages.setInt16(96 + 10, 0, true);
  sections.empireObjects.data.set([1, 1], 98);
  sections.empireObjects.data[98 + 24] = 2;
  const up = upgradeSavedGame({ format: "save", version: 117, sections }).sections;
  const { data: cities } = up.cities;
  // The runs of PlayerRelayout.c: unchanged start, twelve new bytes, the moved tail.
  assert.deepEqual(cities.subarray(0, 10134), sections.cities.data.subarray(0, 10134));
  assert.ok(cities.subarray(10194, 10206).every((byte) => byte === 0));
  assert.deepEqual(cities.subarray(10206, 10266), sections.cities.data.subarray(10194, 10254));
  const { data: buildings } = up.buildings;
  const old = sections.buildings.data;
  const granary = BUILDING_RECORD_SIZE;
  assert.ok(buildings.subarray(granary + 146, granary + 158).every((byte) => byte === 0));
  assert.deepEqual(buildings.subarray(granary + 158, granary + 171), old.subarray(granary + 146, granary + 159));
  assert.deepEqual(buildings.subarray(granary + 204, granary + 256), old.subarray(granary + 192, granary + 244));
  const house = 2 * BUILDING_RECORD_SIZE;
  assert.deepEqual(buildings.subarray(house, house + 184), old.subarray(house, house + 184));
  assert.deepEqual(up.storages.data.subarray(52, 112), sections.storages.data.subarray(46, 106));
  assert.deepEqual(up.empireCities.data.subarray(42, 72), sections.empireCities.data.subarray(36, 66));
  assert.deepEqual(up.empireCities.data.subarray(78, 106), sections.empireCities.data.subarray(66, 94));
  assert.deepEqual([0, 1, 2].map((i) => viewOf(up.messages).getInt16(i * 48 + 10, true)), [149, 250, 0]);
  assert.equal(viewOf(up.messages).getInt16(16, true), -1);
  assert.equal(up.empireObjects.data[98 + 24], 1);
  assert.deepEqual([...new Int32Array(up.floodplain.data.slice().buffer)], [180, 70, 100, 180, 70, 100, 0, 100, 100]);
  assert.equal(viewOf(up.walkers).getInt16(WALKER_RECORD_SIZE + WalkerField.requestEventId.offset, true), -1);
  assert.equal(up.cityBookmarks.data[0], 255);
  assert.deepEqual([...up.events.data.subarray(109, 116)], [0, 6, 6, 6, 6, 0, 0]);
});

test("a version 122 file widens the stored goods before the players move", () => {
  const sections = oldSections();
  viewOf(sections.cities).setInt16(10134, -5, true);
  const up = upgradeSavedGame({ format: "save", version: 123, sections }).sections;
  const same = upgradeSavedGame({ format: "save", version: 124, sections }).sections;
  assert.deepEqual(same.cities.data, sections.cities.data);
  assert.notDeepEqual(up.cities.data, sections.cities.data);
  assert.equal(CityField.storageSpace.offset, 18528);
});

test("old records get their difficulty, warship source and unshown monuments", () => {
  const building = (buildingType, extra) => ({ state: 1, buildingType, storageId: 0, ...extra });
  const buildings = [null, building(BuildingType.Lighthouse, { complexCompletionShown: 1 }), building(BuildingType.SmallObelisk, { pyramidCompletionShown: 1 }),
    building(BuildingType.Sphinx)];
  const walkers = [{ type: 0 }, { type: 78, state: 1, actionState: 10, x: 8, y: 9 }, { type: 78, state: 1, actionState: 4, x: 8, y: 9 }];
  const formations = [{ requestEventId: 3 }, { requestEventId: 3, ticksWithoutTarget: 5 }];
  const city = { difficulty: 0, sphinxCompletionShown: 1 };
  const state = { buildings, walkers, formations, city, walkerNames: new Array(41).fill(0) };
  upgradeLoadedRecords(state, 118, { difficulty: 3 });
  assert.deepEqual([city.difficulty, city.sphinxCompletionShown], [3, 0]);
  assert.deepEqual([walkers[1].savedSourceX, walkers[1].savedSourceY, walkers[2].savedSourceX], [8, 9, undefined]);
  assert.deepEqual([buildings[1].complexCompletionShown, buildings[2].pyramidCompletionShown], [0, 0]);
  assert.deepEqual(formations.map((f) => f.requestEventId), [3, -1]);
  assert.equal(formations[1].ticksWithoutTarget, 0);
});

test("every load repairs the walker names", () => {
  const buildings = [null, { buildingType: BuildingType.TempleRa }, { buildingType: BuildingType.Zoo }, { buildingType: BuildingType.Well }];
  const walkers = [null, { type: 27, buildingId: 1, nameId: 4 }, { type: 27, buildingId: 3, nameId: 4, nameGroup: 9 }, { type: 91, buildingId: 2 },
    { type: 91, buildingId: 3 }, { type: 63, nameId: 7 }, { type: 24, nameId: 2 }, { type: 43, formationIndex: 1, nameId: 2 }, { type: 44, formationIndex: 2, nameId: 2 }];
  const formations = [{}, { enemyType: 3 }, { enemyType: 12 }];
  const walkerNames = new Array(41).fill(17);
  repairWalkerNames({ buildings, walkers, formations, walkerNames });
  assert.deepEqual(walkers.slice(1).map((w) => w.nameGroup), [267, 9, 263, 257, -2, 256, 288, -1]);
  assert.deepEqual([walkers[3].resourceId, walkers[4].resourceId, walkers[5].nameId, walkers[8].nameId], [15, 40, -1, 2]);
  assert.deepEqual([walkerNames[294 - 267], walkerNames[294 - 263], walkerNames[294 - 256], walkerNames[294 - 288]], [0, 17, 0, 0]);
});
