// Tests of the bazaar buyer load (js/sim/bazaar.js buyerShop, native BuyerLoad.c): carriers take the owner of the
// buyer, and a failed carrier create still writes into walker slot 0 as the native code does.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { spawnWalkers } from "../js/sim/walkerSpawn.js";
import { BazaarWalkerType, buyerShop } from "../js/sim/bazaar.js";
import { resetBazaarRecord } from "../js/sim/bazaarStock.js";

/** Width of the city grid in cells. */
const GRID_SIZE = 228;
/** Terrain flag of a road tile. */
const ROAD_FLAG = 64;
/** Row of the test road under the buildings. */
const ROAD_ROW = 10;
/** Walker table size of the test city. */
const WALKER_COUNT = 40;

/**
 * A bazaar record in use at (5, 8).
 * @returns {Object} the record
 */
function bazaar() {
  return resetBazaarRecord({
    id: 1, state: BuildingState.InUse, buildingType: BuildingType.Bazaar, numWorkers: 10, x: 5, y: 8, size: 2,
    gridOffset: 8 * GRID_SIZE + 5, roadAccessX: 5, roadAccessY: ROAD_ROW, roadNetworkId: 1, distanceFromEntry: 1,
    hasRoadAccess: 1, storageId: 0, player: 0, walkerId: 0, walkerId2: 0, shipwrightBoatId: 0, walkerSpawnDelay: 0,
  });
}

/**
 * A granary record in use at (20, 8) holding grain.
 * @param {number} grain stored grain
 * @returns {Object} the record
 */
function granary(grain) {
  const stored = new Array(37).fill(0);
  stored[ResourceId.Grain] = grain;
  return {
    id: 2, state: BuildingState.InUse, buildingType: BuildingType.Granary, numWorkers: 10, x: 20, y: 8, size: 2,
    gridOffset: 8 * GRID_SIZE + 20, roadAccessX: 20, roadAccessY: ROAD_ROW, roadNetworkId: 1, distanceFromEntry: 1,
    hasRoadAccess: 1, storageId: 1, player: 0, walkerId: 0, prevPartBuildingId: 0, granaryResourceStored: stored,
  };
}

/**
 * A city with a road, a bazaar, a granary with grain and empty walker slots.
 * @returns {Object} city state
 */
function makeCity() {
  const terrain = new Uint8Array(GRID_SIZE * GRID_SIZE);
  const routing = new Int8Array(GRID_SIZE * GRID_SIZE).fill(-1);
  for (let x = 0; x < GRID_SIZE; x += 1) {
    terrain[ROAD_ROW * GRID_SIZE + x] = ROAD_FLAG;
    routing[ROAD_ROW * GRID_SIZE + x] = 0;
  }
  return {
    grids: { terrain, citizenRouting: routing },
    buildings: [null, bazaar(), granary(800)],
    walkers: Array.from({ length: WALKER_COUNT }, (_, id) => ({ id, state: WalkerState.Unused, type: 0, buildingId: 0 })),
    storages: [null, { inUse: 1, buildingId: 2, resourceState: new Array(37).fill(0) }],
    city: { resourceStockpiled: [], tradeStatus: [] },
    foodConfig: { foodResources: [ResourceId.Grain, ResourceId.Meat] },
    laborConfig: { laborersOf: () => 10 },
    currentPlayer: 0,
    day: 1,
    houseModels: [],
  };
}

/**
 * Spawns the bazaar's walkers and returns the food buyer that loads grain at the granary.
 * @param {Object} state city state
 * @returns {Object} the buyer record
 */
function spawnBuyer(state) {
  spawnWalkers(state);
  const buyer = state.walkers[state.buildings[1].walkerId2];
  buyer.buyerSourceCount = 3;
  return buyer;
}

test("the carriers of a buyer load take the owner of the buyer", () => {
  const state = makeCity();
  const buyer = spawnBuyer(state);
  buyer.owner = 2;
  buyerShop(state, buyer, 1, 2);
  const carriers = state.walkers.filter((w) => w.type === BazaarWalkerType.deliveryBoy);
  assert.equal(carriers.length, 8);
  assert.ok(carriers.every((carrier) => carrier.owner === 2));
});

test("a stockpiled resource is not loaded and creates no carriers", () => {
  const state = makeCity();
  const buyer = spawnBuyer(state);
  state.city.resourceStockpiled[ResourceId.Grain] = 1;
  buyerShop(state, buyer, 1, 2);
  assert.equal(state.buildings[2].granaryResourceStored[ResourceId.Grain], 800);
  assert.equal(buyer.buyerAmounts[0], 0);
  assert.equal(state.walkers.filter((w) => w.type === BazaarWalkerType.deliveryBoy).length, 0);
});

test("a failed carrier create still writes into walker slot 0 and books the load", () => {
  const state = makeCity();
  const buyer = spawnBuyer(state);
  for (let id = 1; id < WALKER_COUNT; id += 1) {
    if (id !== buyer.id) state.walkers[id].state = WalkerState.Alive;
  }
  buyerShop(state, buyer, 1, 2);
  assert.equal(state.buildings[2].granaryResourceStored[ResourceId.Grain], 0);
  assert.equal(buyer.buyerAmounts[0], 800);
  assert.equal(state.walkers[0].carrierStockIndex, 0);
  assert.equal(state.walkers[0].buildingId, buyer.buildingId);
  assert.equal(state.walkers[0].leadingWalkerId, 0);
});
