// Tests for the record repairs of a loaded game (js/sim/loadRepairs.js, native SavedGameInitialize steps).
import { test } from "node:test";
import assert from "node:assert/strict";
import { checkFerryPassengers, cleanRouteSlots, dropOutsideInvasionPoints, findFestivalSquareAnchor, repairGranaries, repairLoadedState } from "../js/sim/loadRepairs.js";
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

test("the festival square position is found again after loading", () => {
  const city = { festivalSquareX: 3, festivalSquareY: 4 };
  const buildings = [null, { state: 0, buildingType: BuildingType.FestivalSquare, x: 9, y: 9 }, { state: 1, buildingType: BuildingType.FestivalSquare, x: 20, y: 31 }];
  findFestivalSquareAnchor({ buildings, city });
  assert.deepEqual([city.festivalSquareX, city.festivalSquareY], [20, 31]);
  findFestivalSquareAnchor({ buildings: [null], city });
  assert.deepEqual([city.festivalSquareX, city.festivalSquareY], [-1, -1]);
});

test("a loaded game lists the granaries of the supply before the first supply step (InitGranaryStocks)", () => {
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
  assert.equal(state.granarySupply.candidateCount, 1);
  assert.equal(state.granarySupply.candidateIds[0], 1);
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
