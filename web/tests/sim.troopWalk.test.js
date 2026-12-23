// Tests for the soldiers' walk to the kingdom exit and back (js/sim/military/soldiers.js), the empire map marker of a
// marching troop request (js/sim/legionRequests.js) and the recruiter road access by ring rank
// (js/sim/military/recruiterSpawn.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateSoldier, SoldierAction, SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { RequestState, RequestItem } from "../js/sim/requests.js";
import { troopMarkerPlacement, KingdomAction } from "../js/sim/legionRequests.js";
import { recruiterRoadAccess } from "../js/sim/military/recruiterSpawn.js";
import { EmpireRouteKind } from "../js/sim/empire.js";
import { TERRAIN_ROAD, TERRAIN_WATER, TERRAIN_BUILDING } from "../js/sim/constructionRequirements.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const MAP_SIDE = 228;

/**
 * Builds a city state with one soldier formation and the given walkers.
 * @param {Object[]} walkers soldier walker records (index 1 onward)
 * @returns {Object} city state for updateSoldier
 */
function soldierState(walkers) {
  return {
    city: { soldiers: 0, kingdomExitX: 5, kingdomExitY: 6 },
    grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE) },
    formations: [null, {
      state: 1, layout: FormationLayout.Column, homeX: 10, homeY: 10, orderX: 20, orderY: 20, morale: 50,
      walkerType: SOLDIER_TYPES.infantry, moveOrderActive: 0, moveOrderTicks: 0, shipWalkerId: 0, isAtFort: 0,
      allMembersInPlace: 1,
    }],
    walkers: [null, ...walkers],
    figureSpeeds: { [SOLDIER_TYPES.infantry]: 4 },
    orientation: 0,
    imageGroupBases: {},
    gridStart: 0,
  };
}

/**
 * Builds a soldier walker record in the given action.
 * @param {number} actionState soldier action state
 * @returns {Object} walker record
 */
function soldierIn(actionState) {
  return {
    type: SOLDIER_TYPES.infantry, state: 1, formationIndex: 1, indexInFormation: 0, actionState, x: 10, y: 10,
    gridOffset: 0, direction: 0, previousDirection: 0, animationFrame: 0, alternativeLocationIndex: 0,
    formationAtRest: 1, waitTicks: 0, sourceX: 1, sourceY: 1, destinationX: 0, destinationY: 0, destinationGridOffset: 0,
    marchLastX: 0, marchLastY: 0, marchTilesMoved: 0, targetWalkerId: 0, isGhost: 0,
  };
}

test("a leaving soldier walks to the kingdom exit and turns away on arrival", () => {
  const walker = soldierIn(KingdomAction.leavingForKingdom);
  const state = soldierState([walker]);
  let steps = 0;
  state.soldierHooks = { move: (_s, w) => { steps += 1; w.direction = steps < 2 ? WalkerDirection.top : WalkerDirection.arrived; } };
  updateSoldier(state, walker);
  assert.equal(walker.actionState, SoldierAction.leavingForKingdom);
  assert.equal(walker.destinationX, 5);
  assert.equal(walker.destinationY, 6);
  updateSoldier(state, walker);
  assert.equal(walker.actionState, SoldierAction.awayInKingdom);
});

test("an away soldier is a ghost until it returns, then walks back and rests", () => {
  const walker = soldierIn(SoldierAction.awayInKingdom);
  const state = soldierState([walker]);
  state.soldierHooks = { move: (_s, w) => { w.direction = WalkerDirection.arrived; } };
  updateSoldier(state, walker);
  assert.equal(walker.isGhost, 1);
  assert.equal(walker.actionState, SoldierAction.awayInKingdom);
  walker.actionState = KingdomAction.returningFromKingdom;
  updateSoldier(state, walker);
  assert.equal(walker.isGhost, 0);
  assert.equal(walker.actionState, SoldierAction.atRest);
});

test("troop marker sits on the route path by the months walked out", () => {
  const route = {
    kind: EmpireRouteKind.Land, pathLength: 400, step: 4,
    path: [{ x: 0, y: 0 }, { x: 10, y: 0 }, { x: 20, y: 0 }, { x: 30, y: 0 }],
  };
  const state = { empire: { routes: [route] } };
  const event = {
    type: 1, itemRuntimeValue: RequestItem.troops, isActive: 1, state: RequestState.received, monthsLeft: 2, routeRuntimeValue: 0,
  };
  assert.deepEqual(troopMarkerPlacement(state, event), { x: 20, y: 0, land: true });
  event.state = RequestState.troopsReturn;
  assert.deepEqual(troopMarkerPlacement(state, event), { x: 20, y: 0, land: true });
  event.state = RequestState.finished;
  assert.equal(troopMarkerPlacement(state, event), null);
});

test("a decoded route without pathLength uses its path samples for the travel months", () => {
  const route = {
    kind: EmpireRouteKind.Land, step: 4, path: [{ x: 0, y: 0 }, { x: 10, y: 0 }, { x: 20, y: 0 }, { x: 30, y: 0 }],
  };
  const event = {
    itemRuntimeValue: RequestItem.troops, isActive: 1, state: RequestState.received, monthsLeft: 2, routeRuntimeValue: 0,
  };
  const marker = troopMarkerPlacement({ empire: { routes: [route] } }, event);
  assert.ok(marker !== null && Number.isFinite(marker.x) && Number.isFinite(marker.y));
});

test("sea routes give the ship marker", () => {
  const route = { kind: EmpireRouteKind.Sea, pathLength: 400, step: 4, path: [{ x: 1, y: 1 }, { x: 2, y: 2 }] };
  const event = {
    itemRuntimeValue: RequestItem.troops, isActive: 1, state: RequestState.received, monthsLeft: 4, routeRuntimeValue: 0,
  };
  const marker = troopMarkerPlacement({ empire: { routes: [route] } }, event);
  assert.equal(marker.land, false);
  assert.deepEqual([marker.x, marker.y], [1, 1]);
});

/**
 * Builds a city state with a flat grid for the recruiter road search.
 * @returns {Object} city state with grids, buildings and ranked networks
 */
function roadState() {
  return {
    grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE), roadNetwork: new Uint8Array(MAP_SIDE * MAP_SIDE) },
    buildings: [null],
    mapOrigin: 0,
    largestRoadNetworks: [],
  };
}

test("recruiter takes the first usable road of its 1x1 ring", () => {
  const state = roadState();
  state.grids.terrain[4 * MAP_SIDE + 5] = TERRAIN_ROAD;
  assert.deepEqual(recruiterRoadAccess(state, 5, 5, 1), { x: 5, y: 4 });
});

test("water and roadblocks are not road access", () => {
  const state = roadState();
  state.grids.terrain[4 * MAP_SIDE + 5] = TERRAIN_ROAD | TERRAIN_WATER;
  state.grids.terrain[5 * MAP_SIDE + 6] = TERRAIN_ROAD;
  assert.deepEqual(recruiterRoadAccess(state, 5, 5, 1), { x: 6, y: 5 });
  state.grids.terrain[5 * MAP_SIDE + 6] = TERRAIN_ROAD | TERRAIN_BUILDING;
  state.grids.roadNetwork[5 * MAP_SIDE + 6] = 0;
  state.buildings = [null, { buildingType: BuildingType.Roadblock }];
  state.grids.buildingIds = new Uint16Array(MAP_SIDE * MAP_SIDE);
  state.grids.buildingIds[5 * MAP_SIDE + 6] = 1;
  assert.equal(recruiterRoadAccess(state, 5, 5, 1), null);
});

test("the best ranked road network wins over the ring order", () => {
  const state = roadState();
  state.grids.terrain[4 * MAP_SIDE + 5] = TERRAIN_ROAD;
  state.grids.roadNetwork[4 * MAP_SIDE + 5] = 9;
  state.grids.terrain[5 * MAP_SIDE + 6] = TERRAIN_ROAD;
  state.grids.roadNetwork[5 * MAP_SIDE + 6] = 7;
  state.largestRoadNetworks = [{ id: 7, size: 3 }];
  assert.deepEqual(recruiterRoadAccess(state, 5, 5, 1), { x: 6, y: 5 });
});
