// Tests for the warehouseman spawns of the storage yards and granaries (js/sim/storageWalkerSpawn.js), the source
// search that includes granary sources (js/sim/warehouseSearch.js) and the choice of the two wanted kinds.
import { test } from "node:test";
import assert from "node:assert/strict";
import { spawnStorageWarehouseman, spawnStorageWarehousemen } from "../js/sim/storageWalkerSpawn.js";
import { chooseStorageWanted, withdrawFromGranary, findYardSource } from "../js/sim/warehouseSearch.js";
import { WarehousemanAction } from "../js/sim/cargoWalkers.js";
import { addNativeYard } from "./storageFixture.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { WalkerTypeNumber } from "../js/sim/walkerImages.js";
import { TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Storage policy values (storage.js): accept, and get (keep goods for pick-up). */
const ACCEPT = 0;
const GET = 2;
/** Stored amount of a granary food kind that makes the granary a source (native FullLoad). */
const FULL = 400;
/** Id of the first bay of the yard that has id 2. */
const FIRST_BAY = 6;

/**
 * Grids whose every tile is a road, so each storage finds its road access in the first ring slot.
 * @returns {{terrain: Uint32Array, buildingIds: Uint16Array}} grids
 */
function roadEverywhere() {
  return { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE).fill(TERRAIN_ROAD), buildingIds: new Uint16Array(MAP_SIDE * MAP_SIDE) };
}

/**
 * Builds a city with a storage yard that wants grain, a yard with grain in a storage room, a granary that wants
 * grain and a granary holding a full load of it. The optional flags empty the sources.
 * @param {{yardHasGrain?: boolean, granaryHasGrain?: boolean}} [options] which sources hold grain
 * @returns {Object} city state
 */
function makeCity({ yardHasGrain = true, granaryHasGrain = true } = {}) {
  const grain = ResourceId.Grain;
  const record = (buildingId, policy, getAmount = 0) => {
    const resourceState = new Array(37).fill(ACCEPT);
    const getAmounts = new Array(37).fill(0);
    resourceState[grain] = policy;
    getAmounts[grain] = getAmount;
    return { inUse: 1, buildingId, resourceState, getAmount: getAmounts, acceptAmount: [] };
  };
  const granaryStock = new Array(37).fill(0);
  if (granaryHasGrain) granaryStock[grain] = FULL;
  const buildings = [null,
    { id: 1, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, x: 20, y: 5, storageId: 1,
      hasRoadAccess: 1, roadAccessX: 20, roadAccessY: 5, roadNetworkId: 1, distanceFromEntry: 1,
      walkerId: 0, shipwrightBoatId: 0, numWorkers: 10, player: 0 },
    { id: 2 },
    { id: 3 },
    { id: 4, state: BuildingState.InUse, buildingType: BuildingType.Granary, x: 10, y: 9, storageId: 3,
      hasRoadAccess: 1, roadAccessX: 10, roadAccessY: 8, roadNetworkId: 1, distanceFromEntry: 1,
      walkerId: 0, numWorkers: 10, player: 0, granaryResourceStored: [] },
    { id: 5, state: BuildingState.InUse, buildingType: BuildingType.Granary, x: 14, y: 9, storageId: 4,
      hasRoadAccess: 1, roadAccessX: 14, roadAccessY: 8, roadNetworkId: 1, distanceFromEntry: 1,
      walkerId: 0, numWorkers: 0, granaryResourceStored: granaryStock },
  ];
  const storages = [null,
    record(1, GET, 400),
    record(2, ACCEPT),
    record(4, GET, 400),
    record(5, ACCEPT),
  ];
  buildings[4].granaryResourceStored = new Array(37).fill(0);
  const walkers = [null, ...Array.from({ length: 12 }, () => ({ state: WalkerState.Unused }))];
  const state = {
    buildings, storages, walkers, city: { resourceStockpiled: [], resourceKnown: new Array(36).fill(1), foodKnown: new Array(36).fill(1) },
    grids: roadEverywhere(),
    laborConfig: { laborersOf: () => 10 },
  };
  addNativeYard(state, 2, {
    x: 6, y: 5, storageId: 2, hasRoadAccess: 1, roadAccessX: 6, roadAccessY: 5, roadNetworkId: 1, distanceFromEntry: 1,
    walkerId: 0, numWorkers: 0,
  }, yardHasGrain ? [{ resource: grain, amount: FULL }] : [], FIRST_BAY);
  return state;
}

test("the wanted kinds are chosen by fullness (native StorageChooseWanted)", () => {
  assert.deepEqual(chooseStorageWanted(0, 100, 1), { chooseSecond: 1, preferFirst: 1, action: 2 });
  assert.deepEqual(chooseStorageWanted(60, 100, 1), { chooseSecond: 0, preferFirst: 1, action: 1 });
  assert.deepEqual(chooseStorageWanted(100, 100, 1), { chooseSecond: 0, preferFirst: 1, action: 0 });
  assert.deepEqual(chooseStorageWanted(40, 120, 2), { chooseSecond: 0, preferFirst: 1, action: 1 });
  assert.deepEqual(chooseStorageWanted(40, 40, 2), { chooseSecond: 1, preferFirst: 0, action: 2 });
  assert.deepEqual(chooseStorageWanted(120, 120, 2), { chooseSecond: 0, preferFirst: 0, action: 0 });
  assert.deepEqual(chooseStorageWanted(0, 100, 0), { chooseSecond: 0, preferFirst: 0, action: 0 });
});

test("a storage yard spawns an idle warehouseman in its first slot for the grain it is short of", () => {
  const state = makeCity();
  const home = state.buildings[1];
  const id = spawnStorageWarehouseman(state, home);
  assert.notEqual(id, 0);
  const walker = state.walkers[id];
  assert.equal(walker.type, WalkerTypeNumber.warehouseman);
  assert.equal(walker.actionState, WarehousemanAction.idle);
  assert.equal(walker.carrierStockIndex, ResourceId.Grain);
  assert.equal(walker.buildingId, 1);
  assert.equal(home.walkerId, id);
  assert.equal(walker.x, 20);
});

test("no warehouseman spawns when the yard has no source of the kind", () => {
  const state = makeCity({ yardHasGrain: false, granaryHasGrain: false });
  assert.equal(spawnStorageWarehouseman(state, state.buildings[1]), 0);
  assert.equal(state.buildings[1].walkerId, 0);
});

test("a yard with a live warehouseman in both slots spawns nothing more", () => {
  const state = makeCity();
  const home = state.buildings[1];
  home.walkerId = spawnStorageWarehouseman(state, home);
  home.shipwrightBoatId = spawnStorageWarehouseman(state, home);
  assert.notEqual(home.shipwrightBoatId, 0);
  assert.equal(spawnStorageWarehouseman(state, home), 0);
});

test("a granary with a source holding a full load spawns a warehouseman", () => {
  const state = makeCity({ yardHasGrain: false });
  const granary = state.buildings[4];
  assert.equal(findYardSource(state, 4, ResourceId.Grain), 5);
  const id = spawnStorageWarehouseman(state, granary);
  assert.notEqual(id, 0);
  assert.equal(state.walkers[id].carrierStockIndex, ResourceId.Grain);
});

test("a granary source below a full load is not a source", () => {
  const state = makeCity({ yardHasGrain: false, granaryHasGrain: false });
  assert.equal(findYardSource(state, 4, ResourceId.Grain), 0);
  assert.equal(spawnStorageWarehouseman(state, state.buildings[4]), 0);
});

test("a granary's pick-up takes from its food stock and reports the amount not taken", () => {
  const granary = { granaryResourceStored: new Array(37).fill(0) };
  granary.granaryResourceStored[ResourceId.Grain] = 150;
  assert.equal(withdrawFromGranary(granary, ResourceId.Grain, 100), 0);
  assert.equal(granary.granaryResourceStored[ResourceId.Grain], 50);
  assert.equal(withdrawFromGranary(granary, ResourceId.Grain, 100), 50);
  assert.equal(granary.granaryResourceStored[ResourceId.Grain], 0);
});

test("the city-wide dispatch spawns one warehouseman per storage with a need", () => {
  const state = makeCity();
  assert.equal(spawnStorageWarehousemen(state), 2);
  const walkers = state.walkers.filter((w) => w && w.state !== WalkerState.Unused);
  assert.equal(walkers.length, 2);
});
