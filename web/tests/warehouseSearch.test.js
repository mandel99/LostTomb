/** Tests of the yard warehouseman port (sim/warehouseSearch.js and the warehouseman in sim/cargoWalkers.js): the
 * distance with the region penalty, the source search, the gathering rank, the pick-up amounts, the chain withdraw and
 * the idle, load and return steps of a warehouseman. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  mapDistanceWithPenalty, findYardSource, rankYardGathering, pickupAmount, withdrawFromYardChain, yardResourceAmount,
} from "../js/sim/warehouseSearch.js";
import { updateWarehouseman, WarehousemanAction } from "../js/sim/cargoWalkers.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";

/** Storage policy values of the storage records (game/commerce: accept 0, get 2, refuse 1). */
const POLICY_ACCEPT = 0;
const POLICY_GET = 2;
const RESOURCE_COUNT = 36;

/**
 * Builds a city with two storage yards (ids 1 and 2) on road network 1, each with a storage record.
 * Yard 1 is the warehouseman's home; yard 2 holds wood in parts 3.
 * @param {Object} [overrides] fields merged into the storage record of yard 2
 * @returns {Object} city state with buildings, storages and stockpiles
 */
function makeYardState(overrides = {}) {
  const policies = new Array(RESOURCE_COUNT).fill(POLICY_ACCEPT);
  const homeRecord = { id: 1, inUse: 1, buildingId: 1, resourceState: [...policies], getAmount: new Array(RESOURCE_COUNT).fill(0) };
  const sourceRecord = { id: 2, inUse: 1, buildingId: 2, resourceState: [...policies], getAmount: new Array(RESOURCE_COUNT).fill(0), ...overrides };
  const buildings = [null];
  buildings[1] = {
    id: 1, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, x: 5, y: 5, size: 1,
    roadAccessX: 5, roadAccessY: 6, roadNetworkId: 1, distanceFromEntry: 1, storageId: 1,
    nextPartBuildingId: 4, prevPartBuildingId: 0, storedAmount: 0, resourceId: 0, walkerId: 0, walkerId2: 0,
  };
  buildings[2] = {
    id: 2, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, x: 20, y: 5, size: 1,
    roadAccessX: 20, roadAccessY: 6, roadNetworkId: 1, distanceFromEntry: 1, storageId: 2,
    nextPartBuildingId: 3, prevPartBuildingId: 0, storedAmount: 0, resourceId: 0, walkerId: 0, walkerId2: 0,
  };
  buildings[3] = { id: 3, state: BuildingState.InUse, buildingType: BuildingType.StorageRoom, x: 20, y: 5, size: 1,
    nextPartBuildingId: 0, prevPartBuildingId: 2, storedAmount: 30, subtype: ResourceId.Wood };
  buildings[4] = { id: 4, state: BuildingState.InUse, buildingType: BuildingType.StorageRoom, x: 5, y: 5, size: 1,
    nextPartBuildingId: 0, prevPartBuildingId: 1, storedAmount: 0, subtype: 0 };
  return {
    buildings, storages: [null, homeRecord, sourceRecord], city: {
      resourceStockpiled: new Array(RESOURCE_COUNT).fill(0), resourceKnown: new Array(RESOURCE_COUNT).fill(1),
      foodKnown: new Array(RESOURCE_COUNT).fill(1),
    },
    gridStart: 0, mapOrigin: 0,
  };
}

/**
 * Builds a warehouseman record that belongs to yard 1.
 * @param {Object} [fields] fields merged into the record
 * @returns {Object} the walker record
 */
function makeWalker(fields = {}) {
  return {
    id: 7, state: WalkerState.Alive, type: 9, buildingId: 1, actionState: WarehousemanAction.idle, waitTicks: 0,
    x: 5, y: 6, sourceX: 5, sourceY: 6, direction: 0, animationFrame: 0, ...fields,
  };
}

test("the region penalty adds the road region difference unless the first region is -1", () => {
  assert.equal(mapDistanceWithPenalty(0, 0, 3, 1, -1, 5), 3);
  assert.equal(mapDistanceWithPenalty(0, 0, 3, 1, 2, 5), 6);
});

test("pick-up amounts: heavy goods, weapons and chariots take 100, the rest 400", () => {
  assert.equal(pickupAmount(ResourceId.Bricks), 100);
  assert.equal(pickupAmount(ResourceId.Marble), 100);
  assert.equal(pickupAmount(ResourceId.Weapons), 100);
  assert.equal(pickupAmount(ResourceId.Chariots), 100);
  assert.equal(pickupAmount(ResourceId.Wood), 400);
});

test("the yard amount stops at a missing part link and sums the parts with the kind", () => {
  const state = makeYardState();
  assert.equal(yardResourceAmount(state, 2, ResourceId.Wood), 0);
  state.buildings[3].nextPartBuildingId = 0;
  assert.equal(yardResourceAmount(state, 2, ResourceId.Wood), 0);
});

test("the source search picks a yard that holds the kind and is not set to fetch it", () => {
  const state = makeYardState();
  assert.equal(findYardSource(state, 1, ResourceId.Wood), 2);
  const fetching = makeYardState({ resourceState: [...new Array(RESOURCE_COUNT).fill(POLICY_ACCEPT)] });
  fetching.storages[2].resourceState[ResourceId.Wood] = POLICY_GET;
  assert.equal(findYardSource(fetching, 1, ResourceId.Wood), 0);
});

test("a stockpiled kind is never searched", () => {
  const state = makeYardState();
  state.city.resourceStockpiled[ResourceId.Wood] = 1;
  assert.equal(findYardSource(state, 1, ResourceId.Wood), 0);
});

test("the gathering rank puts the emptiest kind that has a source first", () => {
  const state = makeYardState();
  state.storages[1].resourceState[ResourceId.Wood] = POLICY_GET;
  state.storages[1].getAmount[ResourceId.Wood] = 100;
  state.buildings[4].subtype = ResourceId.Wood;
  state.buildings[4].storedAmount = 25;
  const rank = rankYardGathering(state, 1);
  assert.equal(rank.first, ResourceId.Wood);
  assert.equal(rank.second, 0);
});

test("withdraw takes from the smallest part first and reports what it could not take", () => {
  const state = makeYardState();
  state.buildings[3].nextPartBuildingId = 4;
  state.buildings[4].subtype = ResourceId.Wood;
  state.buildings[4].storedAmount = 10;
  assert.equal(withdrawFromYardChain(state, 2, ResourceId.Wood, 35), 0);
  assert.equal(state.buildings[4].storedAmount, 0);
  assert.equal(state.buildings[4].subtype, 0);
  assert.equal(state.buildings[3].storedAmount, 5);
  assert.equal(withdrawFromYardChain(state, 2, ResourceId.Wood, 100), 95);
});

test("withdraw from a building that is not a storage yard takes nothing", () => {
  const state = makeYardState();
  state.buildings[2].buildingType = BuildingType.StorageRoom;
  assert.equal(withdrawFromYardChain(state, 2, ResourceId.Wood, 10), 10);
});

test("an idle warehouseman searches its yard after the wait and walks to the source", () => {
  const state = makeYardState();
  state.storages[1].resourceState[ResourceId.Wood] = POLICY_GET;
  state.storages[1].getAmount[ResourceId.Wood] = 100;
  const walker = makeWalker();
  state.buildings[1].walkerId = walker.id;
  state.walkers = [null, walker];
  for (let tick = 0; tick < 3; tick += 1) updateWarehouseman(state, walker);
  assert.equal(walker.actionState, WarehousemanAction.toYardSource);
  assert.equal(walker.entertainmentBuildingId, 2);
  assert.equal(walker.carrierStockIndex, ResourceId.Wood);
  assert.equal(walker.destinationX, 20);
  assert.equal(walker.destinationY, 6);
});

test("a warehouseman whose yard lost its slot dies", () => {
  const state = makeYardState();
  const walker = makeWalker();
  state.walkers = [null, walker];
  updateWarehouseman(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("after the load wait the warehouseman takes the pick-up and heads home with it", () => {
  const state = makeYardState();
  const walker = makeWalker({
    actionState: WarehousemanAction.loadAtYard, waitTicks: 4, carrierStockIndex: ResourceId.Wood, entertainmentBuildingId: 2,
    sourceX: 5, sourceY: 6,
  });
  state.buildings[1].walkerId = walker.id;
  state.walkers = [null, walker];
  updateWarehouseman(state, walker);
  assert.equal(walker.carriedAmount, 30);
  assert.equal(walker.resourceId, ResourceId.Wood);
  assert.equal(walker.actionState, WarehousemanAction.returnGoods);
  assert.equal(walker.destinationX, 5);
  assert.equal(walker.destinationY, 6);
  assert.equal(state.buildings[1].walkerId, walker.id, "only the route is given up, the yard keeps its walker");
});
