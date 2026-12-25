// Tests for the upgrades of older saves and missions (js/sim/saveUpgrade.js, native SavedGameStateRead version steps).
import { test } from "node:test";
import assert from "node:assert/strict";
import { cutWalkerChainRings, upgradeLoadedRecords, upgradeSavedGame } from "../js/sim/saveUpgrade.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { WalkerField, createCityState } from "../js/sim/cityState.js";

/** Builds a section of zero bytes. */
const section = (size) => ({ data: new Uint8Array(size) });

test("an old mission gets trade levels, prices and event resources, and the read file stays untouched", () => {
  const sections = { empireObjects: section(98 * 200), events: section(4 + 124 * 150), resourcePrices: section(288), scenario: section(1592), mummyLimit: section(4), sweepTotal: section(4) };
  new DataView(sections.empireObjects.data.buffer).setUint32(68, 1 << 9, true);
  sections.sweepTotal.data[0] = 5;
  const parsed = { format: "save", version: 147, sections };
  const upgraded = upgradeSavedGame(parsed);
  assert.equal(upgraded.sections.empireObjects.data[62 + 9], 2);
  assert.equal(new DataView(upgraded.sections.resourcePrices.data.buffer).getInt32(31 * 8, true), 110);
  assert.equal(upgraded.sections.mummyLimit.data[0], 10);
  assert.equal(upgraded.sections.sweepTotal.data[0], 0);
  assert.equal(sections.sweepTotal.data[0], 5);
  assert.equal(sections.empireObjects.data[62 + 9], 0);
  const current = { ...parsed, version: 160 };
  assert.equal(upgradeSavedGame(current), current);
});

test("a file older than the mission records gets them reset, a newer one keeps its own", () => {
  const stored = Uint8Array.from([7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7]);
  const sectionsOf = () => ({ missionRecords: { data: stored.slice() } });
  const old = upgradeSavedGame({ format: "save", version: 153, sections: sectionsOf() });
  assert.deepEqual([...old.sections.missionRecords.data], [0, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255]);
  const kept = upgradeSavedGame({ format: "save", version: 154, sections: sectionsOf() });
  assert.deepEqual([...kept.sections.missionRecords.data], [...stored]);
});

test("old records split the storage id, turn the statues and link the ships again", () => {
  const building = (buildingType, extra = {}) => ({ state: 1, buildingType, storageId: 3, orientation: 0, houseZooAccess: 7, ...extra });
  const buildings = [null, building(BuildingType.FerryLanding), building(BuildingType.Shipwright), building(BuildingType.Granary),
    building(BuildingType.SmallStatue, { orientation: 67 }), building(BuildingType.SmallStatue, { orientation: 1 })];
  const walkers = [{ type: 0 }, { type: 77, state: 1, actionState: 10, hasLegionAboard: 1, shipFormationId: 2 }];
  const formations = [{ shipWalkerId: 0 }, { shipWalkerId: 9 }, { shipWalkerId: 0 }];
  const city = { foodKnown: [1], resourceKnown: [1], legacyWorkshopStock: new Array(20).fill(4), legacyWorkshopSpace: new Array(20).fill(5) };
  const state = { buildings, walkers, formations, city, pyramidSpeedupCountdown: 3 };
  upgradeLoadedRecords(state, 147);
  assert.deepEqual(buildings.slice(1, 4).map((b) => [b.storageId, b.ferryQueueId, b.repairQueueId]), [[0, 3, 0], [0, 0, 3], [3, 0, 0]]);
  assert.deepEqual([buildings[4].orientation, buildings[5].orientation], [16, 18]);
  assert.deepEqual(formations.map((f) => f.shipWalkerId), [0, 0, 1]);
  assert.deepEqual([city.workshopStock[19], city.workshopStock[20], city.workshopSpace.length, city.foodKnown[0]], [4, 0, 40, 0]);
  assert.equal(state.pyramidSpeedupActive, 1);
});

test("a loaded walker keeps its hit points, passengers and flight setup", () => {
  const data = new Uint8Array(2000 * 388);
  const view = new DataView(data.buffer);
  view.setInt32(388 + WalkerField.hitPoints.offset, 90, true);
  view.setUint8(388 + WalkerField.displacedPeople.offset, 12);
  view.setInt16(388 + WalkerField.monumentToBuilding.offset, 300, true);
  const state = createCityState({ sections: { walkers: { data } } });
  assert.equal(state.walkers[1].hitPoints, 90);
  assert.equal(state.walkers[1].displacedPeople, 12);
  assert.equal(state.walkers[1].crossCountrySetup.targetX, 300);
});

test("a tile list that leads back to its first walker is cut where the ring closes", () => {
  const walkers = [null, { state: 1, nextWalkerIdOnSameTile: 2 }, { state: 1, nextWalkerIdOnSameTile: 3 }, { state: 1, nextWalkerIdOnSameTile: 1 },
    { state: 1, nextWalkerIdOnSameTile: 5 }, { state: 1, nextWalkerIdOnSameTile: 0 }];
  cutWalkerChainRings({ walkers });
  assert.deepEqual(walkers.slice(1).map((walker) => walker.nextWalkerIdOnSameTile), [2, 3, 0, 5, 0]);
});
