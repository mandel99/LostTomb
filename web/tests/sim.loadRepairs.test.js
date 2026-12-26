// Tests for the record repairs of a loaded game (js/sim/loadRepairs.js, native SavedGameInitialize steps).
import { readFileSync } from "node:fs";
import { test } from "node:test";
import assert from "node:assert/strict";
import { invasionInputsOf, storeInvasionPoint } from "../js/sim/hostConfig.js";
import { checkFerryPassengers, cleanRouteSlots, dropOutsideInvasionPoints, findFestivalSquareAnchor, needsWaterRevalidation, repairGranaries, repairLoadedState } from "../js/sim/loadRepairs.js";
import { WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { FERRY_BOAT_TYPE } from "../js/sim/ferry.js";

test("a granary gets its free space and round order amounts", () => {
  const stored = new Array(36).fill(0);
  stored[1] = 700;
  const storage = { acceptAmount: new Array(36).fill(900), getAmount: new Array(36).fill(0) };
  storage.acceptAmount[2] = 5000;
  repairGranaries({ buildings: [null, { state: 1, buildingType: BuildingType.Granary, granaryResourceStored: stored, storageId: 1 }], storages: [null, storage] });
  assert.equal(stored[0], 2500);
  assert.equal(storage.acceptAmount[1], 1600);
  assert.equal(storage.acceptAmount[2], 5000);
  assert.equal(storage.getAmount[1], 800);
});

test("route slots of dead walkers or of walkers with another slot are freed", () => {
  const walkers = [null, { state: WalkerState.Alive, slotLinkId: 1 }, { state: WalkerState.Dead, slotLinkId: 2 }, { state: WalkerState.Alive, slotLinkId: 9 }];
  const routeOwners = Int16Array.from([0, 1, 2, 3]);
  cleanRouteSlots({ walkers, routeOwners });
  assert.deepEqual([...routeOwners], [0, 1, 0, 0]);
});

test("a passenger without a path or without a boat dies", () => {
  const passenger = () => ({ state: WalkerState.Alive, actionState: 6, type: 1 });
  const walkers = [null, passenger(), passenger(), passenger(), { state: WalkerState.Alive, type: FERRY_BOAT_TYPE, formationId: 1, actionState: 0 }];
  checkFerryPassengers({ walkers, ferryPaths: [null, { active: 1, children: [1, 0, 0, 0] }, { active: 1, children: [2, 0, 0, 0] }] });
  assert.deepEqual(walkers.slice(1, 4).map((w) => w.state), [WalkerState.Alive, WalkerState.Dead, WalkerState.Dead]);
});

test("invasion points outside the map diamond are unset", () => {
  const state = { mapWidth: 100, mapHeight: 100, invasionPoints: [{ x: 50, y: 50 }, { x: 0, y: 0 }, { x: -1, y: -1 }] };
  dropOutsideInvasionPoints(state);
  assert.deepEqual(state.invasionPoints, [{ x: 50, y: 50 }, { x: -1, y: -1 }, { x: -1, y: -1 }]);
});

test("an invasion point outside the map is unset in the scenario cells too", () => {
  /** Bytes of a scenario section that holds every point cell. */
  const scenarioBytes = 2048;
  const section = { data: new Uint8Array(scenarioBytes) };
  storeInvasionPoint(section, 0, 50, 50);
  storeInvasionPoint(section, 1, 0, 0);
  storeInvasionPoint(section, 2, 50, -1);
  const state = { mapWidth: 100, mapHeight: 100, scenarioMetadata: section, invasionPoints: invasionInputsOf(section).invasionPoints };
  dropOutsideInvasionPoints(state);
  const stored = invasionInputsOf(section).invasionPoints;
  assert.deepEqual(stored.slice(0, 3), [{ x: 50, y: 50 }, { x: -1, y: -1 }, { x: -1, y: -1 }]);
  assert.deepEqual(stored, state.invasionPoints);
  storeInvasionPoint(section, stored.length, 7, 7);
  assert.deepEqual(invasionInputsOf(section).invasionPoints, stored, "a slot past the last one is not written");
});

test("the festival square position is found again after loading", () => {
  const city = { festivalSquareX: 3, festivalSquareY: 4 };
  const buildings = [null, { state: 0, buildingType: BuildingType.FestivalSquare, x: 9, y: 9 }, { state: 1, buildingType: BuildingType.FestivalSquare, x: 20, y: 31 }];
  findFestivalSquareAnchor({ buildings, city });
  assert.deepEqual([city.festivalSquareX, city.festivalSquareY], [20, 31]);
  findFestivalSquareAnchor({ buildings: [null], city });
  assert.deepEqual([city.festivalSquareX, city.festivalSquareY], [-1, -1]);
});

test("the record repairs leave the granary supply to the load step after the kingdom access (InitGranaryStocks)", () => {
  const granary = {
    id: 1, state: 1, buildingType: BuildingType.Granary, x: 40, y: 40, hasRoadAccess: 1, distanceFromEntry: 3, storageId: 1,
    granaryResourceStored: new Array(36).fill(0),
  };
  granary.granaryResourceStored[1] = 700;
  const storage = { resourceState: new Array(36).fill(0), acceptAmount: new Array(36).fill(800), getAmount: new Array(36).fill(800) };
  const state = {
    mapWidth: 100, mapHeight: 100, invasionPoints: [], buildings: [null, granary], walkers: [null], storages: [null, storage], city: {}, foodConfig: {},
  };
  repairLoadedState(state, null);
  assert.equal(state.granarySupply, undefined, "the access of the file may be out of date");
  const source = readFileSync(new URL("../js/ui/screens/cityScreen.js", import.meta.url), "utf8");
  const access = source.indexOf("updateKingdomAccess(state);");
  const supply = source.indexOf("runGranarySupplyStep(state);", access);
  assert.ok(access > 0 && supply > access && supply < source.indexOf("finishLoadedImages(context, state, this.map"));
});

test("only a file older than version 141 gets its water computed again", () => {
  assert.deepEqual([140, 141, 160, null, undefined].map(needsWaterRevalidation), [true, false, false, false, false]);
});

test("a loaded game starts the warship wharf count from the wharves in use (BuildingCountActiveWarshipWharves)", () => {
  const wharf = (id, state) => ({ id, state, buildingType: BuildingType.WarshipWharf, x: 10 + id, y: 10 });
  const state = {
    mapWidth: 100, mapHeight: 100, invasionPoints: [], walkers: [null], storages: [null], city: {}, foodConfig: {},
    buildings: [null, wharf(1, 1), wharf(2, 6), wharf(3, 1), { id: 4, state: 1, buildingType: BuildingType.Dock, x: 30, y: 30 }, wharf(5, 3)],
  };
  repairLoadedState(state, null);
  assert.equal(state.warshipWharfCount, 2, "only the wharves in use count: not the demolished one, the created one or the dock");
  state.highestBuildingId = 2;
  repairLoadedState(state, null);
  assert.equal(state.warshipWharfCount, 1, "the count stops at the highest record id");
});

test("a loaded game gives every storage slot back to the building that names it (the link resets of a load)", () => {
  const yard = { id: 1, state: 1, buildingType: BuildingType.StorageYard, x: 10, y: 10, storageId: 2 };
  const slot = () => ({ inUse: 0, buildingId: 0, resourceState: new Array(36).fill(0), acceptAmount: new Array(36).fill(0), getAmount: new Array(36).fill(0) });
  const storages = [null, slot(), slot()];
  /* A stale link: slot 1 names the yard, the yard names slot 2. */
  storages[1].buildingId = 1;
  const state = {
    mapWidth: 100, mapHeight: 100, invasionPoints: [], buildings: [null, yard], walkers: [null], storages, city: {}, foodConfig: {},
  };
  repairLoadedState(state, null);
  assert.equal(storages[1].buildingId, 0);
  assert.equal(storages[2].buildingId, 1);
  assert.equal(storages[2].inUse, 1);
  assert.equal(yard.storageId, 2);
});

test("a loaded game gets the lists of known resources and foods (InitResources)", () => {
  const state = {
    mapWidth: 100, mapHeight: 100, invasionPoints: [], buildings: [null], walkers: [null], storages: [null], city: {}, foodConfig: {},
  };
  repairLoadedState(state, null);
  assert.ok(Array.isArray(state.city.resourceKnown));
  assert.ok(Array.isArray(state.city.foodKnown));
});
