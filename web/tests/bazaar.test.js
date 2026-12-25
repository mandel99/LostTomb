// Tests of the bazaar (market): stock fields, goods search and buyer spawn, buyer shopping and carriers, the supply the
// market trader hands to houses (js/sim/bazaar.js, js/sim/bazaarStock.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, BuildingField, WalkerField, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { spawnWalkers, createWalkerRecord } from "../js/sim/walkerSpawn.js";
import {
  BazaarWalkerType, buyerShop, carrierTick, findMarketDestination, hundredsMaxIndex, marketFoodDestination,
  marketFoodItems, marketGoodsDestination, marketGoodsItems, marketTraderStock,
} from "../js/sim/bazaar.js";
import { houseMarketSupply, resetBazaarRecord, updateBazaarSupply } from "../js/sim/bazaarStock.js";
import { updateMarketBuyer } from "../js/sim/cargoWalkers.js";

/** Width of the city grid in cells. */
const GRID_SIZE = 228;
/** Terrain flag of a road tile. */
const ROAD_FLAG = 64;
/** Row of the test road under the buildings. */
const ROAD_ROW = 10;

/**
 * A bazaar record in use at (5, 8).
 * @param {Object} [extra] fields to add or override
 * @returns {Object} the record
 */
function bazaar(extra = {}) {
  return resetBazaarRecord({
    id: 1, state: BuildingState.InUse, buildingType: BuildingType.Bazaar, numWorkers: 10, x: 5, y: 8, size: 2,
    gridOffset: 8 * GRID_SIZE + 5, roadAccessX: 5, roadAccessY: ROAD_ROW, roadNetworkId: 1, distanceFromEntry: 1,
    hasRoadAccess: 1, storageId: 0, player: 0, walkerId: 0, walkerId2: 0, shipwrightBoatId: 0, walkerSpawnDelay: 0,
    ...extra,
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
 * A city with the road row, a bazaar, a granary with grain and room for walkers.
 * @param {{grain?: number}} [options] stored grain of the granary
 * @returns {Object} city state
 */
function makeCity({ grain = 800 } = {}) {
  const terrain = new Uint8Array(GRID_SIZE * GRID_SIZE);
  const routing = new Int8Array(GRID_SIZE * GRID_SIZE).fill(-1);
  for (let x = 0; x < GRID_SIZE; x += 1) {
    terrain[ROAD_ROW * GRID_SIZE + x] = ROAD_FLAG;
    routing[ROAD_ROW * GRID_SIZE + x] = 0;
  }
  return {
    grids: { terrain, citizenRouting: routing },
    buildings: [null, bazaar(), granary(grain)],
    walkers: Array.from({ length: 40 }, (_, id) => ({ id, state: WalkerState.Unused, type: 0, buildingId: 0 })),
    storages: [null, { inUse: 1, buildingId: 2, resourceState: new Array(37).fill(0) }],
    city: { resourceStockpiled: [], tradeStatus: [] },
    foodConfig: { foodResources: [ResourceId.Grain, ResourceId.Meat] },
    laborConfig: { laborersOf: () => 10 },
    day: 1,
    houseModels: [],
  };
}

test("the bazaar record fields are in the building field table", () => {
  assert.equal(BuildingField.resourceStock.offset, 86);
  assert.equal(BuildingField.resourceStock.count, 36);
  assert.equal(BuildingField.bazaarSupply.count, 4);
  assert.equal(BuildingField.shipwrightBoatId.offset, 182);
  assert.equal(WalkerField.buyerAmounts.count, 4);
  assert.equal(WalkerField.carriedGoods.count, 4);
});

test("the food selection asks for empty foods first, then low foods (MarketFoodItems, MarketFoodDestination)", () => {
  const state = makeCity();
  const b = state.buildings[1];
  b.resourceStock[0] = 700;
  b.resourceStock[1] = 0;
  const counts = new Array(27).fill(0);
  counts[0] = 1;
  counts[1] = 1;
  const nearest = new Array(27).fill(0);
  nearest[0] = 11;
  nearest[1] = 22;
  assert.deepEqual(marketFoodItems(state, 1, counts), [1, -1, -1, -1]);
  assert.equal(marketFoodDestination(state, 1, counts, nearest), 22);
  b.resourceStock[1] = 300;
  assert.deepEqual(marketFoodItems(state, 1, counts), [1, -1, -1, -1]);
  assert.equal(marketFoodDestination(state, 1, counts, nearest), 22);
  assert.equal(b.bazaarFetchSlot, 1);
});

test("the goods selection takes an empty slot first and marks the fetch slot (MarketGoodsDestination)", () => {
  const state = makeCity();
  const b = state.buildings[1];
  b.resourceStock[8] = 50;
  b.resourceStock[9] = 0;
  b.resourceStock[10] = 20;
  const counts = new Array(27).fill(0);
  counts[9] = 1;
  counts[10] = 1;
  const nearest = new Array(27).fill(0);
  nearest[9] = 5;
  nearest[10] = 6;
  assert.deepEqual(marketGoodsItems(state, 1, counts), [9, 10, -1, -1]);
  assert.equal(marketGoodsDestination(state, 1, counts, nearest), 5);
  assert.equal(b.bazaarFetchSlot, 9);
  b.resourceStock[9] = 60;
  assert.equal(marketGoodsDestination(state, 1, counts, nearest), 6);
  assert.equal(b.bazaarFetchSlot, 10);
});

test("hundredsMaxIndex returns the first largest positive hundreds", () => {
  assert.equal(hundredsMaxIndex([50, 120, 340, 340]), 2);
  assert.equal(hundredsMaxIndex([0, 99, -300, 0]), -1);
});

test("the goods search lists a granary within range and picks it as the first stop (MarketFindStorageDestination)", () => {
  const state = makeCity();
  const found = findMarketDestination(state, 1, false, { ready: false });
  assert.equal(found.destination, 2);
  assert.deepEqual(found.items, [0, -1, -1, -1]);
  state.kingdomSuppliesGrain = 1;
  assert.equal(findMarketDestination(state, 1, false, { ready: false }).destination, 0);
});

test("a luxury timer that ran out removes the goods source, a running timer counts down", () => {
  const state = makeCity();
  const yard = { id: 3, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, x: 12, y: 8, size: 3,
    roadAccessX: 12, roadAccessY: ROAD_ROW, hasRoadAccess: 1, distanceFromEntry: 1, nextPartBuildingId: 4, prevPartBuildingId: 0,
    storageId: 2 };
  state.buildings.push(yard);
  /* A native yard is the root and eight rooms; the amount query reads all eight links (StorageyardResourceAmount). */
  for (let part = 4; part <= 11; part += 1) {
    state.buildings.push({ id: part, state: BuildingState.InUse, buildingType: BuildingType.StorageRoom,
      subtype: part === 4 ? ResourceId.Pottery : 0, storedAmount: part === 4 ? 400 : 0, prevPartBuildingId: part - 1,
      nextPartBuildingId: part === 11 ? 0 : part + 1 });
  }
  state.storages.push({ inUse: 1, buildingId: 3, resourceState: new Array(37).fill(0) });
  assert.equal(findMarketDestination(state, 1, true, { ready: false }).destination, 0);
  state.buildings[1].bazaarSupply[0] = 2;
  const found = findMarketDestination(state, 1, true, { ready: false });
  assert.equal(found.destination, 3);
  assert.equal(state.buildings[1].bazaarSupply[0], 1);
});

test("the daily pass starts a food buyer toward the granary on the bazaar's search day", () => {
  const state = makeCity();
  assert.equal(spawnWalkers(state) > 0, true);
  const bz = state.buildings[1];
  assert.ok(bz.walkerId2 > 0);
  const buyer = state.walkers[bz.walkerId2];
  assert.equal(buyer.type, BazaarWalkerType.buyer);
  assert.equal(buyer.buildingId, 1);
  assert.equal(buyer.entertainmentBuildingId, 2);
  assert.equal(buyer.actionState, 8);
  assert.deepEqual(buyer.carriedGoods, [0, -1, -1, -1]);
  assert.equal(buyer.destinationY, ROAD_ROW);
  assert.equal(bz.shipwrightBoatId, 0);
  state.walkers[bz.walkerId2].state = WalkerState.Unused;
  state.day = 2;
  spawnWalkers(state);
  assert.equal(bz.walkerId2, 0);
});

test("a buyer loads grain, its carriers follow it and the stock arrives when the buyer is home", () => {
  const state = makeCity();
  spawnWalkers(state);
  const bz = state.buildings[1];
  const buyer = state.walkers[bz.walkerId2];
  buyer.buyerSourceCount = 3;
  buyerShop(state, buyer, 1, 2);
  assert.equal(state.buildings[2].granaryResourceStored[ResourceId.Grain], 0);
  assert.equal(buyer.buyerAmounts[0], 800);
  assert.equal(buyer.actionState, 9);
  const carriers = state.walkers.filter((w) => w.type === BazaarWalkerType.deliveryBoy);
  assert.equal(carriers.length, 8);
  assert.equal(carriers[0].leadingWalkerId, buyer.id);
  assert.equal(carriers[1].leadingWalkerId, carriers[0].id);
  assert.equal(carriers[0].carrierStockIndex, 0);
  for (const carrier of carriers) carrierTick(state, carrier);
  assert.equal(bz.resourceStock[0], 0);
  assert.ok(carriers.every((carrier) => carrier.state === WalkerState.Alive));
  buyer.state = WalkerState.Dead;
  for (const carrier of carriers) carrierTick(state, carrier);
  assert.equal(bz.resourceStock[0], 800);
  assert.ok(carriers.every((carrier) => carrier.state === WalkerState.Dead));
});

test("a buyer that reaches its source shops and goes home with its load", () => {
  const state = makeCity({ grain: 250 });
  spawnWalkers(state);
  const bz = state.buildings[1];
  const buyer = state.walkers[bz.walkerId2];
  buyer.x = 20;
  buyer.y = ROAD_ROW;
  buyer.gridOffset = ROAD_ROW * GRID_SIZE + 20;
  buyer.destinationX = buyer.x;
  buyer.destinationY = buyer.y;
  buyer.buyerSourceCount = 3;
  updateMarketBuyer(state, buyer);
  assert.equal(buyer.buyerAmounts[0], 200);
  assert.equal(state.buildings[2].granaryResourceStored[ResourceId.Grain], 50);
  assert.equal(buyer.actionState, 9);
});

test("a buyer whose bazaar does not list it dies (MarketBuyerLive: walkerId2 or shipwrightBoatId)", () => {
  const state = makeCity();
  spawnWalkers(state);
  const bz = state.buildings[1];
  const buyer = state.walkers[bz.walkerId2];
  bz.walkerId2 = 0;
  updateMarketBuyer(state, buyer);
  assert.equal(buyer.state, WalkerState.Dead);
});

test("the trader's stock check is the largest food plus the largest goods stock", () => {
  const state = makeCity();
  const b = state.buildings[1];
  assert.equal(marketTraderStock(state, 1), 0);
  b.resourceStock[0] = 300;
  b.resourceStock[1] = 500;
  b.resourceStock[11] = 40;
  assert.equal(marketTraderStock(state, 1), 540);
  assert.equal(marketTraderStock(state, 2), 0);
});

test("a house takes foods and luxury goods from the bazaar (HouseMarketSupply, MarketSupplyGood)", () => {
  const state = makeCity();
  state.houseModels = Array.from({ length: 21 }, () => ({ foodTypes: 2, beer: 2, pottery: 0, linen: 0, jewelry: 0 }));
  const house = { id: 3, state: BuildingState.InUse, houseSize: 2, size: 2, housePopulation: 10, subtype: 5,
    houseInventory: new Array(12).fill(0), houseBeer: 0 };
  state.buildings.push(house);
  const b = state.buildings[1];
  b.resourceStock[0] = 500;
  b.resourceStock[1] = 200;
  b.resourceStock[8] = 100;
  assert.equal(houseMarketSupply(state, 3, 1), 1);
  assert.equal(house.houseInventory[0], 20);
  assert.equal(b.resourceStock[0], 480);
  assert.equal(house.houseInventory[1], 10);
  assert.equal(b.resourceStock[1], 190);
  assert.equal(house.houseBeer, 16);
  assert.equal(house.houseInventory[8], 16);
  assert.equal(b.resourceStock[8], 84);
  assert.equal(b.bazaarSupply[3], 10);
  assert.equal(houseMarketSupply(state, 99, 1), 0);
});

test("a house with no people gets nothing, and the demand timers rise for houses in range", () => {
  const state = makeCity();
  state.houseModels = Array.from({ length: 21 }, () => ({ foodTypes: 1, beer: 0, pottery: 1, linen: 0, jewelry: 0 }));
  const near = { id: 3, state: BuildingState.InUse, houseSize: 1, size: 1, housePopulation: 5, subtype: 2, x: 8, y: 9 };
  const far = { id: 4, state: BuildingState.InUse, houseSize: 1, size: 1, housePopulation: 5, subtype: 2, x: 60, y: 9 };
  state.buildings.push(near, far);
  updateBazaarSupply(state, 1, 10);
  assert.deepEqual(state.buildings[1].bazaarSupply, [10, 0, 0, 0]);
  const empty = { id: 5, state: BuildingState.InUse, houseSize: 1, size: 1, housePopulation: 0, subtype: 2, x: 8, y: 9 };
  state.buildings.push(empty);
  assert.equal(houseMarketSupply(state, 5, 1), 0);
});

test("createWalkerRecord gives a buyer its slot arrays", () => {
  const state = makeCity();
  const id = createWalkerRecord(state, { type: BazaarWalkerType.buyer, x: 1, y: 1, direction: 0, owner: 0, maxRoamLength: 0 });
  assert.deepEqual(state.walkers[id].buyerAmounts, [0, 0, 0, 0]);
  assert.equal(state.walkers[id].buyerSourceCount, 0);
});

test("a fancy bazaar sends its second trader out where the patrol search of the first one ended", () => {
  const state = makeCity({ grain: 0 });
  const bz = state.buildings[1];
  state.desirabilityGrid = new Int8Array(GRID_SIZE * GRID_SIZE);
  state.desirabilityGrid[bz.gridOffset] = 31;
  state.mapWidth = GRID_SIZE;
  state.mapHeight = GRID_SIZE;
  bz.resourceStock[0] = 300;
  bz.walkerSpawnDelay = 9;
  bz.walkerRoamDirection = 0;
  // Not the search day of this bazaar: a buyer's road search would put the bazaar's own road back in the cells.
  state.day = 2;
  spawnWalkers(state);
  const first = state.walkers[bz.walkerId];
  const second = state.walkers[bz.traderWalkerId];
  assert.equal(first.type, BazaarWalkerType.trader);
  assert.equal(second.type, BazaarWalkerType.trader);
  assert.notEqual(bz.walkerId, bz.traderWalkerId);
  // The first trader starts at the bazaar's road and patrols north: the patrol point is the bazaar's tile eight rows
  // up, at row 0, and the road within six tiles of it is not there (the road is row 10), so the search ends one tile
  // past the corner of its box: (5 + 6 + 1, 0 + 6 + 1).
  assert.equal(first.y, ROAD_ROW);
  assert.equal(first.roamChoseDestination, 1);
  assert.deepEqual([second.x, second.y], [12, 7], "the second trader starts where the first one's search ended");
  assert.equal(bz.walkerRoamDirection, 4, "both traders moved the patrol cycle of the bazaar");
});

test("on the search day of a fancy bazaar the buyers' road search brings its second trader back to its own road", () => {
  const state = makeCity({ grain: 0 });
  const bz = state.buildings[1];
  state.desirabilityGrid = new Int8Array(GRID_SIZE * GRID_SIZE);
  state.desirabilityGrid[bz.gridOffset] = 31;
  state.mapWidth = GRID_SIZE;
  state.mapHeight = GRID_SIZE;
  bz.resourceStock[0] = 300;
  bz.walkerSpawnDelay = 9;
  spawnWalkers(state);
  const first = state.walkers[bz.walkerId];
  const second = state.walkers[bz.traderWalkerId];
  assert.deepEqual([second.x, second.y], [first.x, first.y]);
  assert.equal(second.y, ROAD_ROW);
});
