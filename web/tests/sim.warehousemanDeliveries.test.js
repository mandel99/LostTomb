// Tests for the loaded warehouseman (js/sim/warehousemanDeliveries.js): the closest-route search, the destination
// choice, the unload end and the monument recruiter branch of the yard dispatch.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  routeToClosest, industryDestination, storageDestination, monumentDestination, finishUnload,
  granaryAddResource, recruiterAddInput, destinationResult,
} from "../js/sim/warehousemanDeliveries.js";
import { yardResourceToSend } from "../js/sim/storageWalkerSpawn.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";

const SIZE = 228;
const ROW = 5;
/** Citizen routing cost of a road tile (cost class 0 to 2 is walkable). */
const ROAD_COST = 0;
const BLOCKED = -1;

/**
 * Builds a city with a road row from x=2 to x=20 and a citizen routing grid that only enters the road row.
 * @returns {Object} city state with grids, buildings and storages
 */
function makeCity() {
  const routing = new Int8Array(SIZE * SIZE).fill(BLOCKED);
  for (let x = 2; x <= 20; x += 1) routing[ROW * SIZE + x] = ROAD_COST;
  const resourceState = new Array(37).fill(1);
  return {
    mapOrigin: 0,
    grids: { citizenRouting: routing, terrain: new Uint32Array(SIZE * SIZE) },
    buildings: [null],
    storages: [{ resourceState: resourceState.slice(), acceptAmount: new Array(37).fill(400), getAmount: new Array(37).fill(400), inUse: 1 }],
    city: { resourceStockpiled: new Array(37).fill(0), resourcePermissions: new Array(37).fill(0), workshopSpace: new Array(30).fill(0) },
    laborConfig: { laborersOf: () => 10 },
    formations: [],
  };
}

/**
 * Adds a building to the city.
 * @param {Object} state city state
 * @param {Object} fields building fields
 * @returns {Object} the building record
 */
function add(state, fields) {
  const id = state.buildings.length;
  const b = { id, state: BuildingState.InUse, hasRoadAccess: 1, distanceFromEntry: 1, roadNetworkId: 1, numWorkers: 10, ...fields };
  state.buildings.push(b);
  return b;
}

test("routeToClosest returns the candidate the road search reaches first and the last of equal tiles", () => {
  const state = makeCity();
  const walker = { x: 2, y: ROW };
  const near = ROW * SIZE + 6;
  const far = ROW * SIZE + 15;
  assert.equal(routeToClosest(state, walker, [far, near]), 2);
  assert.equal(routeToClosest(state, walker, [near, near]), 2);
  assert.equal(routeToClosest(state, walker, [ROW * SIZE + 100]), 0);
});

test("a workshop destination takes the reachable workshop with the least stock and counts a pending load", () => {
  const state = makeCity();
  add(state, { buildingType: BuildingType.Brickworks, subtype: 5, storedAmount: 0, x: 8, y: ROW + 1,
    roadAccessX: 8, roadAccessY: ROW, secondaryResourceModel: 0 });
  const walker = { x: 2, y: ROW, carriedAmount: 100 };
  const result = destinationResult(state);
  const id = industryDestination(state, walker, ResourceId.Clay, 1, result);
  assert.equal(id, 1);
  assert.deepEqual([result.x, result.y], [8, ROW]);
  assert.equal(state.buildings[1].destinationWalkerCount, 1);
});

test("a workshop search that chooses nothing writes the result pair from building record zero", () => {
  const state = makeCity();
  state.buildings[0] = { roadAccessX: 0, roadAccessY: 0 };
  add(state, { buildingType: BuildingType.Brickworks, subtype: 5, storedAmount: 0, x: 8, y: ROW + 1,
    roadAccessX: 8, roadAccessY: ROW, secondaryResourceModel: 0, roadNetworkId: 2 });
  const result = destinationResult(state);
  result.x = 77;
  result.y = 78;
  assert.equal(industryDestination(state, { x: 2, y: ROW, carriedAmount: 100 }, ResourceId.Clay, 1, result), 0);
  assert.deepEqual([result.x, result.y], [0, 0]);
  assert.equal(state.buildings[1].destinationWalkerCount, undefined);
});

test("a storage destination finds a staffed storage room and reports its yard road access", () => {
  const state = makeCity();
  state.storages[0].resourceState[ResourceId.Grain] = 0;
  const root = add(state, { buildingType: BuildingType.StorageRoom, x: 10, y: ROW + 1, roadAccessX: 10, roadAccessY: ROW,
    storageId: 0, resourceId: 0, storedAmount: 0, nextPartBuildingId: 0, prevPartBuildingId: 0 });
  const result = destinationResult(state);
  const id = storageDestination(state, 0, { x: 2, y: ROW }, ResourceId.Grain, 1, result);
  assert.equal(id, root.id);
  assert.deepEqual([result.x, result.y], [10, ROW]);
});

test("the monument branch needs staffed recruiters and legions and counts a pending weapons load", () => {
  const state = makeCity();
  const recruiter = add(state, { buildingType: BuildingType.Recruiter, subtype: 8, storedAmount: 0, secondaryResourceModel: 14,
    secondaryInputStock: 0, x: 12, y: ROW + 1, size: 1, roadAccessX: 12, roadAccessY: ROW });
  state.grids.terrain[ROW * SIZE + 12] = 64;
  const result = destinationResult(state);
  assert.equal(monumentDestination(state, ResourceId.Weapons, 1, result), 0);
  state.formations = [null, { state: BuildingState.InUse, isLegion: 1 }];
  assert.equal(monumentDestination(state, ResourceId.Weapons, 1, result), recruiter.id);
  assert.equal(recruiter.destinationWalkerCount, 1);
  assert.equal(monumentDestination(state, ResourceId.Grain, 1, result), 0);
});

test("a yard sends the weapons the recruiter is short of before its generic kinds", () => {
  const state = makeCity();
  state.formations = [null, { state: BuildingState.InUse, isLegion: 1 }];
  const yard = add(state, { buildingType: BuildingType.StorageYard, storageId: 0, nextPartBuildingId: 2, x: 4, y: ROW + 1 });
  add(state, { buildingType: BuildingType.StorageRoom, subtype: ResourceId.Weapons, storedAmount: 100, nextPartBuildingId: 0 });
  add(state, { buildingType: BuildingType.Recruiter, subtype: 8, storedAmount: 0, secondaryResourceModel: 14, secondaryInputStock: 0 });
  assert.equal(yardResourceToSend(state, yard, 0), ResourceId.Weapons);
  state.city.resourceStockpiled[ResourceId.Weapons] = 1;
  assert.equal(yardResourceToSend(state, yard, 0), -1);
});

test("a gather of the dispatch writes state.gatherResource", () => {
  const state = makeCity();
  const yard = add(state, { buildingType: BuildingType.StorageYard, storageId: 0, nextPartBuildingId: 0, x: 4, y: ROW + 1 });
  state.storages[0].resourceState[ResourceId.Wood] = 2;
  state.storages[0].getAmount[ResourceId.Wood] = 400;
  assert.equal(yardResourceToSend(state, yard, ResourceId.Wood), 0);
  assert.equal(state.gatherResource, ResourceId.Wood);
});

test("finishUnload ends a full delivery and keeps the rest of a partial one", () => {
  const state = makeCity();
  const hooks = { leaveAction: 11, deliverAction: 9, idleAction: 8, setRoute: (w, x, y) => { w.destinationX = x; w.destinationY = y; } };
  const site = add(state, { buildingType: BuildingType.Brickworks, destinationWalkerCount: 1, secondaryResourceModel: 0 });
  const full = { state: 1, entertainmentBuildingId: site.id, carriedAmount: 100, resourceId: ResourceId.Clay, sourceX: 3, sourceY: ROW };
  finishUnload(state, full, 100, 1, false, hooks);
  assert.equal(full.actionState, 11);
  assert.equal(full.carriedAmount, 0);
  assert.equal(site.destinationWalkerCount, 0);
  const done = { state: 1, entertainmentBuildingId: site.id, carriedAmount: 100, resourceId: ResourceId.Clay };
  site.destinationWalkerCount = 1;
  finishUnload(state, done, 100, 1, true, hooks);
  assert.equal(done.state, WalkerState.Dead);
  const part = { state: 1, entertainmentBuildingId: site.id, carriedAmount: 300, resourceId: ResourceId.Clay };
  site.destinationWalkerCount = 1;
  finishUnload(state, part, 100, 1, false, hooks);
  assert.equal(part.carriedAmount, 200);
  assert.equal(part.actionState, 8);
  assert.equal(part.waitReason, 2);
});

test("granary and recruiter inputs follow the native add rules", () => {
  const state = makeCity();
  const granary = add(state, { buildingType: BuildingType.Granary, storageId: 0, granaryResourceStored: new Array(10).fill(0) });
  granary.granaryResourceStored[0] = 300;
  state.storages[0].resourceState[ResourceId.Grain] = 0;
  assert.equal(granaryAddResource(state, granary.id, ResourceId.Grain, 100), 100);
  assert.equal(granary.granaryResourceStored[0], 200);
  assert.equal(granaryAddResource(state, granary.id, ResourceId.Grain, 500), 200);
  assert.equal(granary.granaryResourceStored[0], 0);
  const recruiter = add(state, { buildingType: BuildingType.Recruiter, storedAmount: 150, destinationWalkerCount: 1 });
  assert.equal(recruiterAddInput(state, recruiter.id, 100, ResourceId.Weapons), 50);
  assert.equal(recruiter.destinationWalkerCount, 0);
});
