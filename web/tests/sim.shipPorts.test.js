// Tests for the ship and legion ports: the water line and free water tile (js/sim/shipWaterLine.js), the legion citizen
// route and march (js/sim/legionRoute.js), the boat evade and escape (js/sim/warships.js), the shipyard repair queue
// (js/sim/shipyardQueue.js) and the flood move of a walker to a dry tile (js/sim/floodWalkers.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { waterFarthestOnLine, waterFindFreeTile } from "../js/sim/shipWaterLine.js";
import { legionCitizenRouteNoFerry, legionMoveTo } from "../js/sim/legionRoute.js";
import { boatEvade, pickEscapePoint, BoatOrder } from "../js/sim/warships.js";
import { enqueueRepair, removeRepair, dockOrderRank } from "../js/sim/shipyardQueue.js";
import { floodMoveWalkerToDryTile } from "../js/sim/floodWalkers.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Water flag of a sea tile (TerrainFlags.h). */
const WATER = 4;
/** Rubble flag of a tile (TerrainFlags.h). */
const RUBBLE = 4096;
/** Citizen routing class of a blocked tile. */
const BLOCKED = -2;
/** Citizen routing class of an open tile. */
const OPEN = 0;

/**
 * Builds a city state with an empty map: no water, open citizen routing, no walkers.
 * @returns {Object} the state
 */
function makeState() {
  const cells = MAP_SIDE * MAP_SIDE;
  return {
    grids: {
      terrain: new Int32Array(cells),
      citizenRouting: new Int8Array(cells).fill(OPEN),
    },
    walkers: [null],
    buildings: [null],
    formations: [null],
  };
}

/**
 * Paints a rectangle of sea onto the terrain grid.
 * @param {Object} state city state
 * @param {number} x1 first column
 * @param {number} y1 first row
 * @param {number} x2 last column
 * @param {number} y2 last row
 * @returns {void}
 */
function paintSea(state, x1, y1, x2, y2) {
  for (let y = y1; y <= y2; y += 1) {
    for (let x = x1; x <= x2; x += 1) state.grids.terrain[gridIndex(x, y)] = WATER;
  }
}

test("waterFarthestOnLine returns the farthest reachable sea tile on the line", () => {
  const state = makeState();
  paintSea(state, 10, 10, 40, 20);
  const point = waterFarthestOnLine(state, 12, 15, 38, 15);
  assert.deepEqual({ x: point.x, y: point.y }, { x: 38, y: 15 });
  assert.equal(point.distance, 26 * 26);
});

test("waterFarthestOnLine keeps the start when the line has no sea", () => {
  const state = makeState();
  const point = waterFarthestOnLine(state, 50, 50, 60, 50);
  assert.deepEqual({ x: point.x, y: point.y, distance: point.distance }, { x: 50, y: 50, distance: 0 });
});

test("waterFindFreeTile takes the first free sea tile in the native ring order", () => {
  const state = makeState();
  paintSea(state, 10, 10, 40, 20);
  state.walkers.push({ x: 12, y: 15 });
  assert.deepEqual(waterFindFreeTile(state, 12, 15), { x: 11, y: 14 });
  assert.deepEqual(waterFindFreeTile(state, 20, 15), { x: 20, y: 15 });
});

test("legionCitizenRouteNoFerry follows passable tiles and stops at a wall", () => {
  const state = makeState();
  assert.equal(legionCitizenRouteNoFerry(state, 5, 5, 9, 9), true);
  for (let y = 0; y < MAP_SIDE; y += 1) state.grids.citizenRouting[gridIndex(7, y)] = BLOCKED;
  assert.equal(legionCitizenRouteNoFerry(state, 5, 5, 9, 9), false);
  state.grids.citizenRouting[gridIndex(7, 50)] = OPEN;
  assert.equal(legionCitizenRouteNoFerry(state, 5, 5, 9, 9), true);
});

test("legionCitizenRouteNoFerry refuses a tile where a friendly soldier fights", () => {
  const state = makeState();
  for (let y = 0; y < MAP_SIDE; y += 1) state.grids.citizenRouting[gridIndex(7, y)] = BLOCKED;
  state.grids.citizenRouting[gridIndex(7, 50)] = OPEN;
  state.walkers.push({ x: 7, y: 50, isFriendly: 1, actionState: 5 });
  assert.equal(legionCitizenRouteNoFerry(state, 5, 5, 9, 9), false);
});

test("rubble lets a legion pass a tile of class minus one only", () => {
  const state = makeState();
  for (let y = 0; y < MAP_SIDE; y += 1) state.grids.citizenRouting[gridIndex(7, y)] = BLOCKED;
  state.grids.citizenRouting[gridIndex(7, 50)] = -1;
  assert.equal(legionCitizenRouteNoFerry(state, 5, 5, 9, 9), false);
  state.grids.terrain[gridIndex(7, 50)] = RUBBLE;
  assert.equal(legionCitizenRouteNoFerry(state, 5, 5, 9, 9), true);
});

test("legionMoveTo sets the formation order when the target is reachable", () => {
  const state = makeState();
  state.walkers.push({ x: 5, y: 5 });
  state.formations.push({ x: 5, y: 5, orderX: 0, orderY: 0, isAtFort: 1, shipWalkerId: 0, standardWalkerId: 1,
    cursedBySeth: 0 });
  assert.equal(legionMoveTo(state, 9, 9, 1, 0), 1);
  assert.deepEqual([state.formations[1].orderX, state.formations[1].orderY, state.formations[1].isAtFort], [9, 9, 0]);
  for (let y = 0; y < MAP_SIDE; y += 1) state.grids.citizenRouting[gridIndex(7, y)] = BLOCKED;
  assert.equal(legionMoveTo(state, 12, 12, 1, 0), 0);
  assert.equal(legionMoveTo(state, 5, 5, 1, 0), 0);
});

test("pickEscapePoint returns a free sea tile", () => {
  const state = makeState();
  paintSea(state, 10, 10, 40, 20);
  state.walkers.push({ x: 20, y: 15 });
  const point = pickEscapePoint(state, state.walkers[1], [0, -10, 10, -10, -10, -10]);
  assert.equal(state.grids.terrain[gridIndex(point.x, point.y)] & WATER, WATER);
});

test("boatEvade waits the native tick count before it looks for an enemy", () => {
  const state = makeState();
  const boat = { id: 1, x: 20, y: 15, destinationX: 20, destinationY: 15, shipOrder: BoatOrder.evadeWait,
    waitTicks: 73, direction: 0 };
  state.walkers.push(boat);
  boatEvade(state, boat, true);
  assert.equal(boat.waitTicks, 74);
  assert.equal(boat.shipOrder, BoatOrder.evadeWait);
  boatEvade(state, boat, true);
  assert.equal(boat.waitTicks, 0);
  assert.equal(boat.shipOrder, BoatOrder.evadeWait);
});

test("the shipyard repair queue gives ten slots and frees them on removal", () => {
  const state = makeState();
  for (let id = 1; id <= 11; id += 1) {
    state.buildings.push({ buildingType: BuildingType.Shipwright, state: BuildingState.InUse, repairQueueId: 0 });
  }
  for (let id = 1; id <= 10; id += 1) assert.equal(enqueueRepair(state, id), true);
  assert.equal(enqueueRepair(state, 11), false);
  assert.equal(state.buildings[3].repairQueueId, 3);
  state.shipOrders[3].rank = 7;
  assert.equal(dockOrderRank(state, 3), 7);
  removeRepair(state, 3);
  assert.equal(state.repairQueue[2].active, 0);
  assert.equal(dockOrderRank(state, 3), -1);
  assert.equal(enqueueRepair(state, 11), true);
  assert.equal(state.buildings[11].repairQueueId, 3);
});

test("dockOrderRank refuses a building that is not an in-use shipyard", () => {
  const state = makeState();
  state.buildings.push({ buildingType: BuildingType.Dock, state: BuildingState.InUse, repairQueueId: 0 });
  assert.equal(dockOrderRank(state, 1), -1);
});

test("floodMoveWalkerToDryTile moves a walker off a flooded tile to the nearest dry tile", () => {
  const state = makeState();
  state.grids.floodDepth = new Int8Array(MAP_SIDE * MAP_SIDE);
  state.grids.floodDepth[gridIndex(20, 20)] = -1;
  const walker = { id: 1, x: 20, y: 20, gridOffset: gridIndex(20, 20), crossCountryX: 0, crossCountryY: 0 };
  state.walkers.push(walker);
  assert.equal(floodMoveWalkerToDryTile(state, 1), true);
  assert.deepEqual([walker.x, walker.y], [19, 19]);
  assert.equal(walker.gridOffset, gridIndex(19, 19));
  assert.equal(walker.crossCountryX, -16);
  assert.equal(floodMoveWalkerToDryTile(state, 1), false);
});

test("floodMoveWalkerToDryTile does nothing without a flood depth grid", () => {
  const state = makeState();
  const walker = { id: 1, x: 20, y: 20, gridOffset: gridIndex(20, 20) };
  state.walkers.push(walker);
  assert.equal(floodMoveWalkerToDryTile(state, 1), false);
  assert.deepEqual([walker.x, walker.y], [20, 20]);
});
