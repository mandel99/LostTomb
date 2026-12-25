// Tests for the route to the closest of several targets (js/sim/routeClosest.js and closestTargetRoute of
// js/sim/routeSearch.js): the chosen target, the destination, the route slot taken at once and the counted searches.
import { test } from "node:test";
import assert from "node:assert/strict";
import { routeToClosest } from "../js/sim/routeClosest.js";
import { TerrainUsage, nativeLandRoute } from "../js/sim/routeSearch.js";
import { ROUTE_STEP_LIMIT, routeBytes, routeOwners } from "../js/sim/routeSlotTable.js";
import { bindRouteStatistics } from "../js/sim/routeStatistics.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { WalkerState } from "../js/sim/cityState.js";

const SIZE = 228;
const ROW = 5;
/** Citizen routing classes: a road tile, an open land tile and a blocked tile. */
const ROAD = 0;
const LAND = 4;
const BLOCKED = -1;

/**
 * Builds a city with a road row from x=2 to x=20 on row 5, open land on row 6 from x=2 to x=20, and one walker on the
 * road at x=2.
 * @param {number} usage TerrainUsage of the walker
 * @returns {{state: Object, walker: Object}} the city state and its walker
 */
function makeCity(usage) {
  const routing = new Int8Array(SIZE * SIZE).fill(BLOCKED);
  for (let x = 2; x <= 20; x += 1) {
    routing[ROW * SIZE + x] = ROAD;
    routing[(ROW + 1) * SIZE + x] = LAND;
  }
  const walker = {
    id: 1, state: WalkerState.Alive, x: 2, y: ROW, terrainUsage: usage, slotLinkId: 0, routeProgress: 0, routeLength: 0,
    destinationX: 0, destinationY: 0,
  };
  const state = {
    mapOrigin: 0,
    grids: { citizenRouting: routing, terrain: new Uint32Array(SIZE * SIZE), buildingIds: new Int16Array(SIZE * SIZE) },
    walkers: [null, walker],
    routeSearchCount: 0,
    weightedRouteCount: 0,
  };
  bindRouteStatistics(state);
  return { state, walker };
}

test("the closest road target becomes the destination and its route is stored in a slot at once", () => {
  const { state, walker } = makeCity(TerrainUsage.roads);
  const near = ROW * SIZE + 6;
  const far = ROW * SIZE + 15;
  assert.equal(routeToClosest(state, walker, [far, near]), 2);
  assert.deepEqual([walker.destinationX, walker.destinationY], [6, ROW]);
  assert.equal(walker.slotLinkId, 1);
  assert.equal(walker.routeLength, 4);
  assert.equal(walker.routeProgress, 0);
  assert.equal(routeOwners(state)[1], 1);
  const steps = Array.from(routeBytes(state).subarray(ROUTE_STEP_LIMIT, ROUTE_STEP_LIMIT + 4));
  assert.deepEqual(steps, [WalkerDirection.right, WalkerDirection.right, WalkerDirection.right, WalkerDirection.right]);
  assert.equal(state.routeSearchCount, 1);
});

test("of several targets on one tile the last listed wins", () => {
  const { state, walker } = makeCity(TerrainUsage.roads);
  const tile = ROW * SIZE + 6;
  assert.equal(routeToClosest(state, walker, [tile, tile]), 2);
});

test("a search without a target is counted, clears the route fields and takes no slot", () => {
  const { state, walker } = makeCity(TerrainUsage.roads);
  Object.assign(walker, { slotLinkId: 7, routeProgress: 3, routeLength: 9 });
  assert.equal(routeToClosest(state, walker, []), 0);
  assert.deepEqual([walker.slotLinkId, walker.routeProgress, walker.routeLength], [0, 0, 0]);
  assert.equal(state.routeSearchCount, 1);
  assert.equal(routeOwners(state)[1], 0);
});

test("a road walker does not reach a target off the roads; a walker that prefers roads falls back to the land", () => {
  const offRoad = (ROW + 1) * SIZE + 9;
  const roads = makeCity(TerrainUsage.roads);
  assert.equal(routeToClosest(roads.state, roads.walker, [offRoad]), 0);
  assert.equal(roads.state.routeSearchCount, 1);
  assert.equal(roads.walker.slotLinkId, 0);
  const prefer = makeCity(TerrainUsage.preferRoads);
  assert.equal(routeToClosest(prefer.state, prefer.walker, [offRoad]), 1);
  /* The road search and the land fallback are one search each. */
  assert.equal(prefer.state.routeSearchCount, 2);
  assert.deepEqual([prefer.walker.destinationX, prefer.walker.destinationY], [9, ROW + 1]);
  assert.equal(prefer.walker.slotLinkId, 1);
  assert.ok(prefer.walker.routeLength > 0);
});

test("the land fallback is not counted without a target", () => {
  const { state, walker } = makeCity(TerrainUsage.preferRoads);
  assert.equal(routeToClosest(state, walker, []), 0);
  assert.equal(state.routeSearchCount, 1);
});

test("a walker that is no record of the city's table gets the destination and no slot", () => {
  const { state } = makeCity(TerrainUsage.roads);
  const visitor = { x: 2, y: ROW, terrainUsage: TerrainUsage.roads };
  assert.equal(routeToClosest(state, visitor, [ROW * SIZE + 6]), 1);
  assert.deepEqual([visitor.destinationX, visitor.destinationY], [6, ROW]);
  assert.equal(visitor.slotLinkId, 0);
  assert.equal(routeOwners(state)[1], 0);
});

test("a usage without a closest-target search chooses nothing and counts nothing", () => {
  const { state, walker } = makeCity(TerrainUsage.unrestricted);
  assert.equal(routeToClosest(state, walker, [ROW * SIZE + 6]), 0);
  assert.equal(state.routeSearchCount, 0);
});

test("a route search from the destination tile itself is counted and gives no route", () => {
  const { state } = makeCity(TerrainUsage.roads);
  const tile = ROW * SIZE + 4;
  assert.equal(nativeLandRoute(state.grids, tile, tile, TerrainUsage.roads, state), null);
  assert.equal(state.routeSearchCount, 1);
});
