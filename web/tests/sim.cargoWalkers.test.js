// Tests for the goods-moving walkers (js/sim/cargoWalkers.js), the storage queries (js/sim/storage.js) and the cart
// image choice (js/sim/walkerImages.js) on a small synthetic city: a road row between a producer and a storage room.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  updateCartPusher, updateMarketBuyer, updateMarketTrader, CARGO_WALKER_UPDATES,
  CartPusherAction,
} from "../js/sim/cargoWalkers.js";
import { spawnCart } from "../js/sim/walkerSpawn.js";
import {
  storageAccepts, storageDeliver, storageWithdraw, storageyardResourceAmount,
} from "../js/sim/storage.js";
import { addNativeYard, BAYS_PER_YARD } from "./storageFixture.js";
import { storageDestination } from "../js/sim/warehousemanDeliveries.js";
import { cartImageFor, cartSpriteGroup, WalkerTypeNumber, STONE_RESOURCES } from "../js/sim/walkerImages.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";

const SIZE = 228;
/** Road flag of the terrain grid (TerrainFlag.road). */
const ROAD = 64;
/** Storage policy values used by the tests (storage.js STORAGE_POLICY_ACCEPT and refusal). */
const ACCEPT = 0;
const REFUSE = 1;
/** Row of the road that joins the producer and the storage room. */
const ROW = 5;
/** First bay of the yard whose root has id 2. */
const BAY = 3;

/**
 * Builds a city with a road row from x=2 to x=12, a producer at x=2 and a storage room at x=12.
 * @param {{policy?: number}} [options] storage policy of the grain resource
 * @returns {Object} city state
 */
function makeCity({ policy = ACCEPT } = {}) {
  const terrain = new Uint32Array(SIZE * SIZE);
  for (let x = 2; x <= 12; x += 1) terrain[ROW * SIZE + x] = ROAD;
  const resourceState = new Array(37).fill(REFUSE);
  resourceState[ResourceId.Grain] = policy;
  const buildings = [null,
    { id: 1, state: BuildingState.InUse, buildingType: BuildingType.Granary, x: 2, y: ROW, resourceId: ResourceId.Grain,
      storedAmount: 0, walkerId: 0, storageId: 0 },
  ];
  const storages = [null, {
    id: 1, buildingId: 2, inUse: 1, resourceState, acceptAmount: new Array(37).fill(3200), getAmount: new Array(37).fill(3200),
  }];
  const walkers = [null, ...Array.from({ length: 9 }, () => ({ state: WalkerState.Unused }))];
  /* The native destination search walks the routing grid and reads the road access and road network of the buildings. */
  const citizenRouting = new Int8Array(SIZE * SIZE).fill(-1);
  for (let x = 2; x <= 12; x += 1) citizenRouting[ROW * SIZE + x] = 0;
  const state = {
    buildings, storages, walkers, grids: { terrain, citizenRouting }, orientation: 0, laborConfig: { laborersOf: () => 1 },
  };
  addNativeYard(state, 2, { x: 12, y: ROW });
  for (const building of state.buildings.slice(1)) {
    Object.assign(building, { roadAccessX: building.x ?? 0, roadAccessY: building.y ?? 0, roadNetworkId: 0 });
  }
  return state;
}

/**
 * Spawns a cart pusher at the producer and marks the producer as its home.
 * @param {Object} state city state
 * @param {number} amount load in the cart
 * @returns {Object} the cart pusher record
 */
function spawnAtProducer(state, amount) {
  const producer = state.buildings[1];
  const id = spawnCart(state, producer, producer, ResourceId.Grain, amount);
  state.walkers[id].waitTicks = 0;
  producer.walkerId = id;
  return state.walkers[id];
}

test("storage accepts and refuses by policy", () => {
  const state = makeCity();
  assert.equal(storageAccepts(state, 2, ResourceId.Grain), true);
  assert.equal(storageAccepts(state, 2, ResourceId.Gold), false);
  const refusing = makeCity({ policy: REFUSE });
  assert.equal(storageAccepts(refusing, 2, ResourceId.Grain), false);
});

test("storage add and remove keep the stored amount", () => {
  const state = makeCity();
  assert.equal(storageDeliver(state, BAY, ResourceId.Grain, 100), 100);
  assert.equal(storageyardResourceAmount(state, 2, ResourceId.Grain), 100);
  assert.equal(state.buildings[2].storedAmount, 0, "the root holds no goods");
  assert.equal(storageWithdraw(state, 2, ResourceId.Grain, 40), 0);
  assert.equal(storageyardResourceAmount(state, 2, ResourceId.Grain), 60);
  assert.equal(storageWithdraw(state, 2, ResourceId.Grain, 500), 440, "reports what it could not take");
  assert.equal(storageyardResourceAmount(state, 2, ResourceId.Grain), 0);
  assert.equal(state.buildings[BAY].subtype, 0, "an emptied bay loses its resource");
});

test("the storage room reached first by road is the destination of a load", () => {
  const state = makeCity();
  const walker = { x: 3, y: ROW };
  const result = { x: 0, y: 0 };
  /* All bays of a yard share the road tile of the root; of equal candidates the last one listed wins (native nearest). */
  assert.equal(storageDestination(state, 0, walker, ResourceId.Grain, 0, result), BAY + BAYS_PER_YARD - 1);
  assert.deepEqual(result, { x: 12, y: ROW });
  assert.equal(storageDestination(makeCity({ policy: REFUSE }), 0, walker, ResourceId.Grain, 0, { x: 0, y: 0 }), 0);
});

test("a cart pusher waits at the producer without a storage", () => {
  const state = makeCity({ policy: REFUSE });
  const walker = spawnAtProducer(state, 100);
  for (let tick = 0; tick < 40; tick += 1) updateCartPusher(state, walker);
  assert.equal(walker.actionState, CartPusherAction.waiting);
  assert.equal(walker.waitReason, 1);
  assert.equal(walker.state, WalkerState.Alive);
});

test("a cart pusher walks the load to the storage, unloads it and walks home", () => {
  const state = makeCity();
  const walker = spawnAtProducer(state, 100);
  let reachedStorage = false;
  for (let tick = 0; tick < 2000 && walker.state === WalkerState.Alive; tick += 1) {
    updateCartPusher(state, walker);
    if (walker.actionState === CartPusherAction.toStorageYard) reachedStorage = true;
  }
  assert.equal(reachedStorage, true);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(storageyardResourceAmount(state, 2, ResourceId.Grain), 100);
  assert.equal(walker.carriedAmount, 0);
});

test("a market buyer dies when its bazaar is gone", () => {
  const state = makeCity();
  state.buildings[1].state = BuildingState.Unused;
  const walker = { id: 3, type: WalkerTypeNumber.marketBuyer, state: WalkerState.Alive, buildingId: 1,
    actionState: 8, animationFrame: 0, direction: 0, gridOffset: 0 };
  state.walkers[3] = walker;
  updateMarketBuyer(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

/**
 * A market trader roaming from the bazaar of the test city (building 1 becomes a bazaar).
 * @param {Object} state test city
 * @param {number} food food stock of the bazaar slot 0
 * @returns {Object} the trader record
 */
function makeTrader(state, food) {
  const bazaar = state.buildings[1];
  bazaar.buildingType = BuildingType.Bazaar;
  bazaar.size = 1;
  bazaar.resourceStock = new Array(36).fill(0);
  bazaar.resourceStock[0] = food;
  state.foodConfig = { foodResources: [ResourceId.Grain] };
  const walker = { id: 4, type: WalkerTypeNumber.marketTrader, state: WalkerState.Alive, buildingId: 1,
    actionState: 1, animationFrame: 0, direction: 0, previousDirection: 0, roamLength: 96, maxRoamLength: 384,
    roamChoseDestination: 1, roamRandomCounter: 0, roamTurnDirection: 0, roamTicksUntilTurn: 100, gridOffset: 2 + ROW * SIZE,
    x: 2, y: ROW, previousX: 2, previousY: ROW, progressOnTile: 0, isOnRoad: 1, waitTicks: 0 };
  bazaar.walkerId = 4;
  state.walkers[4] = walker;
  return walker;
}

test("a market trader keeps roaming while its market holds stock (MarketTraderLive)", () => {
  const state = makeCity();
  const walker = makeTrader(state, 300);
  updateMarketTrader(state, walker);
  assert.equal(walker.state, WalkerState.Alive);
  assert.equal(walker.maxRoamLength, 384);
  assert.ok(walker.roamLength < 384);
});

test("a market trader with an empty market heads back after 96 roam steps (MarketTraderLive)", () => {
  const state = makeCity();
  const walker = makeTrader(state, 0);
  updateMarketTrader(state, walker);
  assert.ok(walker.state === WalkerState.Dead || walker.actionState === 2);
});

test("the cart images follow the load bands and the stone rule", () => {
  assert.equal(cartImageFor({ carriedAmount: 0, resourceId: ResourceId.Grain }), null);
  assert.deepEqual(cartImageFor({ carriedAmount: 150, resourceId: ResourceId.Grain }),
    { group: cartSpriteGroup(ResourceId.Grain), offset: 0 });
  assert.equal(cartImageFor({ carriedAmount: 300, resourceId: ResourceId.Grain }).offset, 8);
  assert.equal(cartImageFor({ carriedAmount: 500, resourceId: ResourceId.Grain }).offset, 16);
  assert.equal(cartImageFor({ carriedAmount: 500, resourceId: ResourceId.Bricks }).offset, 0);
  assert.ok(STONE_RESOURCES.includes(ResourceId.Marble));
});

test("the cart sprite groups follow the native table", () => {
  assert.equal(cartSpriteGroup(ResourceId.Grain), 117);
  assert.equal(cartSpriteGroup(ResourceId.Granite), 142);
  assert.equal(cartSpriteGroup(ResourceId.Chariots), 144);
  assert.equal(cartSpriteGroup(ResourceId.Copper), 146);
  assert.equal(cartSpriteGroup(ResourceId.Sandstone), 147);
  assert.equal(cartSpriteGroup(ResourceId.Oil), 674);
  assert.equal(cartSpriteGroup(ResourceId.Marble), 678);
  assert.equal(cartSpriteGroup(ResourceId.Gold), 137);
});

test("the dispatch map covers the goods-moving types", () => {
  assert.deepEqual(Object.keys(CARGO_WALKER_UPDATES).map(Number).sort((a, b) => a - b), [4, 9, 26, 39]);
});
