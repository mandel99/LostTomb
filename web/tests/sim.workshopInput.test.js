// Tests for the workshop raw-material input (js/sim/workshopInput.js), the producer's cart pusher (industrySpawn.js
// spawnIndustry) and the workshop branch of the cart pusher's destination (cargoWalkers.js) on a small
// synthetic city: a road row with a clay pit, a potter and a storage room.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  workshopInputModel, workshopTypeAcceptsInput, workshopHasInput, addWorkshopInput, findWorkshopDestination,
} from "../js/sim/workshopInput.js";
import { spawnIndustry } from "../js/sim/industrySpawn.js";
import { updateCartPusher, CartPusherAction } from "../js/sim/cargoWalkers.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { WalkerTypeNumber } from "../js/sim/walkerImages.js";

const SIZE = 228;
/** Road flag of the terrain grid (TerrainFlag.road). */
const ROAD = 64;
/** Row of the road joining the clay pit, the potter and the storage room. */
const ROW = 5;
/** Input model of clay for a potter (WorkshopInputClay). */
const CLAY_MODEL = 5;

/**
 * Builds a road row from x=2 to x=12 with a clay pit at x=2, a potter at x=8 and a storage room at x=12.
 * @returns {Object} city state
 */
function makeCity() {
  const terrain = new Uint32Array(SIZE * SIZE);
  for (let x = 2; x <= 12; x += 1) terrain[ROW * SIZE + x] = ROAD;
  const buildings = [null,
    { id: 1, state: BuildingState.InUse, buildingType: BuildingType.ClayPit, x: 2, y: ROW,
      resourceId: ResourceId.Clay, subtype: 0, storedAmount: 0, secondaryResourceModel: 0,
      secondaryInputStock: 0, farmProgress: 0, numWorkers: 5, hasRoadAccess: 1, walkerId: 0, housesCovered: 1 },
    { id: 2, state: BuildingState.InUse, buildingType: BuildingType.Potter, x: 8, y: ROW,
      resourceId: ResourceId.Pottery, subtype: CLAY_MODEL, storedAmount: 0, secondaryResourceModel: 0,
      secondaryInputStock: 0, hasRoadAccess: 1, walkerId: 0 },
    { id: 3, state: BuildingState.InUse, buildingType: BuildingType.StorageRoom, x: 12, y: ROW, resourceId: 0,
      storedAmount: 0, hasRoadAccess: 1, distanceFromEntry: 1, walkerId: 0 },
  ];
  const walkers = [null, ...Array.from({ length: 9 }, () => ({ state: WalkerState.Unused }))];
  /* The native destination search walks the routing grid and reads the road access and road network of the buildings. */
  const citizenRouting = new Int8Array(SIZE * SIZE).fill(-1);
  for (let x = 2; x <= 12; x += 1) citizenRouting[ROW * SIZE + x] = 0;
  for (const building of buildings.slice(1)) {
    Object.assign(building, { roadAccessX: building.x, roadAccessY: building.y, roadNetworkId: 0, distanceFromEntry: 1 });
  }
  return { buildings, walkers, highestBuildingId: 3, grids: { terrain, citizenRouting }, gridStart: 0, orientation: 0 };
}

test("resources map to the workshop input models", () => {
  assert.equal(workshopInputModel(ResourceId.Clay), CLAY_MODEL);
  assert.equal(workshopInputModel(ResourceId.Grain), -1);
  assert.equal(workshopTypeAcceptsInput(BuildingType.Potter), true);
  assert.equal(workshopTypeAcceptsInput(BuildingType.ClayPit), false);
});

test("a workshop takes its input up to the capacity and cuts the last load", () => {
  const state = makeCity();
  assert.equal(workshopHasInput(state.buildings[2], ResourceId.Clay), true);
  assert.equal(workshopHasInput(state.buildings[2], ResourceId.Grain), false);
  assert.equal(addWorkshopInput(state, 2, 100, ResourceId.Clay), 100);
  assert.equal(state.buildings[2].storedAmount, 100);
  assert.equal(addWorkshopInput(state, 2, 150, ResourceId.Clay), 100);
  assert.equal(state.buildings[2].storedAmount, 200);
  assert.equal(addWorkshopInput(state, 2, 100, ResourceId.Clay), 0);
  assert.equal(addWorkshopInput(state, 3, 100, ResourceId.Clay), 0);
});

test("findWorkshopDestination picks a workshop with room and ignores full ones", () => {
  const state = makeCity();
  const walker = { x: 2, y: ROW };
  assert.equal(findWorkshopDestination(state, walker, ResourceId.Clay), 2);
  state.buildings[2].storedAmount = 200;
  assert.equal(findWorkshopDestination(state, walker, ResourceId.Clay), 0);
  assert.equal(findWorkshopDestination(state, walker, ResourceId.Grain), 0);
});

test("a producer that finished a cycle sends one load to a workshop", () => {
  const state = makeCity();
  state.buildings[1].farmProgress = 200;
  spawnIndustry(state, state.buildings[1]);
  const walkerId = state.buildings[1].walkerId;
  assert.notEqual(walkerId, 0);
  const walker = state.walkers[walkerId];
  assert.equal(walker.type, WalkerTypeNumber.cartPusher);
  assert.equal(walker.carriedAmount, 100);
  assert.equal(state.buildings[1].farmProgress, 0);
  spawnIndustry(state, state.buildings[1]);
  assert.equal(state.buildings[1].walkerId, walkerId);
});

test("a cart pusher at its producer chooses the workshop and unloads the load into it", () => {
  const state = makeCity();
  state.buildings[1].farmProgress = 200;
  spawnIndustry(state, state.buildings[1]);
  const walker = state.walkers[state.buildings[1].walkerId];
  walker.waitTicks = 31;
  updateCartPusher(state, walker);
  assert.equal(walker.actionState, CartPusherAction.toWorkshop);
  assert.equal(walker.entertainmentBuildingId, 2);
  walker.actionState = CartPusherAction.atWorkshop;
  walker.waitTicks = 0;
  for (let tick = 0; tick < 6; tick += 1) updateCartPusher(state, walker);
  assert.equal(state.buildings[2].storedAmount, 100);
  assert.equal(walker.actionState, CartPusherAction.returning);
  assert.equal(walker.carriedAmount, 0);
});
