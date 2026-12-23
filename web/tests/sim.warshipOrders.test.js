/** Tests of the warship commands (sim/warshipOrders.js): the order gating, hold, patrol and hunt, the dock sail, and the
 * kingdom service toggle with its sea and land request routes. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { WarshipAction, WARSHIP_TYPE } from "../js/sim/warships.js";
import {
  WarshipOrder, ServicePopup, setWarshipOrder, warshipOrderEnabled, toggleWarshipKingdomService, requestRoutes, hullPercent, detachCurrentWalkerRoute,
} from "../js/sim/warshipOrders.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { EventType } from "../js/sim/events.js";
import { RequestState, RequestItem } from "../js/sim/requests.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { TERRAIN_WATER } from "../js/sim/constructionRequirements.js";

/**
 * Builds a city state with water everywhere, one wharf at (10, 10) and a warship docked at no building.
 * @returns {Object} city state with a warship at id 1
 */
function makeState() {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE).fill(TERRAIN_WATER);
  const walkers = Array.from({ length: 4 }, () => ({ state: WalkerState.Unused }));
  walkers[1] = {
    id: 1, type: WARSHIP_TYPE, state: WalkerState.Alive, actionState: WarshipAction.waitingAtWharf,
    x: 10, y: 12, hitPoints: 100, maximumHitPoints: 100, buildingId: 1, requestEventId: -1, kingdomService: 0,
  };
  return {
    walkers,
    grids: { terrain },
    gridStart: 0,
    buildings: [null, { id: 1, x: 10, y: 10, size: 3, state: BuildingState.InUse, boatWalkerId: 0 }],
    scenarioEvents: [],
    eventHooks: { isSeaRoute: (state, route) => route === 1 },
  };
}

/**
 * A pending troop request on the given route.
 * @param {number} route route runtime value
 * @returns {Object} request event record
 */
function troopsRequest(route) {
  return {
    type: EventType.request, isActive: 1, state: RequestState.normal,
    itemRuntimeValue: RequestItem.troops, routeRuntimeValue: route,
  };
}

test("hull percent scales the hit points and is zero without a maximum", () => {
  assert.equal(hullPercent({ hitPoints: 45, maximumHitPoints: 60 }), 75);
  assert.equal(hullPercent({ hitPoints: 5 }), 0);
});

test("hold, patrol and hunt set the action and the secondary order", () => {
  const state = makeState();
  const ship = state.walkers[1];
  assert.equal(setWarshipOrder(state, ship, WarshipOrder.patrol), true);
  assert.equal(ship.actionState, WarshipAction.patrolling);
  assert.equal(ship.shipOrder, 22);
  assert.equal(setWarshipOrder(state, ship, WarshipOrder.hunt), true);
  assert.equal(ship.actionState, WarshipAction.hunting);
  assert.equal(ship.shipOrder, 16);
  assert.equal(setWarshipOrder(state, ship, WarshipOrder.hold), true);
  assert.equal(ship.actionState, WarshipAction.holdingPosition);
});

test("a ship on a request takes no order and a dead ship takes none either", () => {
  const state = makeState();
  const ship = state.walkers[1];
  ship.requestEventId = 3;
  assert.equal(warshipOrderEnabled(state, ship, WarshipOrder.hold), false);
  assert.equal(setWarshipOrder(state, ship, WarshipOrder.patrol), false);
  assert.equal(ship.actionState, WarshipAction.waitingAtWharf);
  ship.requestEventId = -1;
  ship.state = WalkerState.Dead;
  assert.equal(setWarshipOrder(state, ship, WarshipOrder.hunt), false);
});

test("repair is refused at full hull and allowed when damaged", () => {
  const state = makeState();
  const ship = state.walkers[1];
  assert.equal(warshipOrderEnabled(state, ship, WarshipOrder.repair), false);
  ship.hitPoints = 50;
  assert.equal(warshipOrderEnabled(state, ship, WarshipOrder.repair), true);
});

test("the dock button sails the ship to the water beside its building", () => {
  const state = makeState();
  const ship = state.walkers[1];
  assert.equal(setWarshipOrder(state, ship, WarshipOrder.dock), true);
  assert.equal(ship.actionState, WarshipAction.sailing);
  assert.ok(ship.destinationX !== undefined && ship.destinationY !== undefined);
});

test("the kingdom service needs a pending sea request; without one a popup says why", () => {
  const state = makeState();
  const ship = state.walkers[1];
  assert.equal(toggleWarshipKingdomService(state, ship), ServicePopup.noRequest);
  assert.equal(ship.kingdomService, 0);
  state.scenarioEvents = [troopsRequest(2)];
  assert.equal(toggleWarshipKingdomService(state, ship), ServicePopup.needsLand);
  assert.deepEqual(requestRoutes(state), { anyLand: true, anySea: false });
  state.scenarioEvents = [troopsRequest(1)];
  assert.equal(toggleWarshipKingdomService(state, ship), null);
  assert.equal(ship.kingdomService, 1);
  assert.equal(toggleWarshipKingdomService(state, ship), null);
  assert.equal(ship.kingdomService, 0);
});

test("the dock button drops the route slot of the current walker and keeps the one of the ship", () => {
  const state = makeState();
  state.routeOwners = new Int16Array(8);
  state.routeOwners[3] = 1;
  state.routeOwners[4] = 2;
  Object.assign(state.walkers[1], { slotLinkId: 3, actionState: WarshipAction.holdingPosition });
  Object.assign(state.walkers[2], { id: 2, state: WalkerState.Alive, slotLinkId: 4 });
  state.currentWalkerId = 2;
  assert.equal(setWarshipOrder(state, state.walkers[1], WarshipOrder.dock), true);
  assert.deepEqual([state.walkers[1].slotLinkId, state.walkers[2].slotLinkId], [3, 0]);
  assert.deepEqual([state.routeOwners[3], state.routeOwners[4]], [1, 0]);
});

test("between two ticks no walker is current and nothing is dropped", () => {
  const state = makeState();
  state.currentWalkerId = 2000;
  assert.doesNotThrow(() => detachCurrentWalkerRoute(state));
});
