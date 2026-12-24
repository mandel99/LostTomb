// Tests for the legion state of the kingdom troop requests (js/sim/legionRequests.js).
import { createMessageQueue } from "../js/sim/cityMessages.js";
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { SOLDIER_TYPES, SoldierAction } from "../js/sim/military/soldiers.js";
import { RequestState, RequestItem, dispatchRequest, processRequest } from "../js/sim/requests.js";
import { TransportShipAction, WarshipAction, WARSHIP_TYPE, TRANSPORT_SHIP_TYPE } from "../js/sim/warships.js";
import {
  requestStrength, applyRequestLosses, resolveTroopsRequest, dispatchLegionsToRequest, recallLegions,
  troopTravelMonths, troopsRequestStatus, TroopsStatus, KingdomAction, eventMonthsRemaining,
} from "../js/sim/legionRequests.js";

/**
 * Builds a legion record with living soldiers.
 * @param {Object} walkers walker table to add the soldiers to
 * @param {number} firstWalker id of the first soldier
 * @param {number} count number of soldiers
 * @param {Object} [overrides] fields replaced on the legion
 * @returns {Object} formation record
 */
function makeLegion(walkers, firstWalker, count, overrides = {}) {
  const memberIds = [];
  for (let i = 0; i < count; i += 1) {
    const id = firstWalker + i;
    walkers[id] = { id, state: WalkerState.Alive, actionState: 0 };
    memberIds.push(id);
  }
  return {
    state: BuildingState.InUse, isLegion: 1, empireService: 1, memberCount: count, memberIds,
    walkerType: SOLDIER_TYPES.infantry, strength: 0, requestEventId: -1, isAtFort: 1,
    orderX: 0, orderY: 0, ...overrides,
  };
}

/**
 * Builds a city state with one troop request and one legion.
 * @param {number} [legionMembers] soldiers in the legion
 * @param {Object} [legionOverrides] fields of the legion
 * @returns {Object} city state
 */
function makeState(legionMembers = 4, legionOverrides = {}) {
  const walkers = [{ id: 0, state: WalkerState.Unused }];
  const formations = [{ state: 0 }, makeLegion(walkers, 1, legionMembers, legionOverrides)];
  const event = {
    id: 0, type: 1, flags: 0, itemRuntimeValue: RequestItem.troops, amountRuntimeValue: 1, routeRuntimeValue: 0,
    state: RequestState.normal, isActive: 0, monthsInitial: 12, monthsLeft: 0, onCompleted: -1, onRefusal: -1,
    onTooLate: -1, onDefeat: -1, yearRuntimeValue: 0, month: 3,
  };
  return {
    year: 10, month: 3, scenario: { startYear: 0 }, scenarioEvents: [event], walkers, formations,
    city: { treasury: 0, kingdomExitX: 5, kingdomExitY: 6, forceRequestResolution: 0, resourcesStored: [] },
    empire: { routes: [{ step: 1, pathLength: 800 }] },
    rng: { advance: () => ({ seed1: 0 }) },
  };
}

test("requestStrength counts the base strength, the company strength and its members", () => {
  const state = makeState(4, { strength: 10, requestEventId: 0 });
  assert.equal(requestStrength(state, 0), 4);
  state.formations[1].walkerType = SOLDIER_TYPES.charioteer;
  state.formations[1].strength = 50;
  state.formations[1].memberCount = 2;
  assert.equal(requestStrength(state, 0), 5);
  assert.equal(requestStrength(state, -1), 0);
});

test("dispatchLegionsToRequest sends the ready legions and their soldiers march to the kingdom exit", () => {
  const state = makeState(3);
  assert.equal(dispatchLegionsToRequest(state, 0), 1);
  assert.equal(state.formations[1].requestEventId, 0);
  assert.equal(state.formations[1].isAtFort, 0);
  assert.equal(state.formations[1].orderX, 5);
  assert.equal(state.formations[1].orderY, 6);
  assert.equal(state.walkers[1].actionState, KingdomAction.leavingForKingdom);
  assert.equal(dispatchLegionsToRequest(state, 0), 0);
  assert.equal(dispatchLegionsToRequest(makeState(3), 0, true), 0);
});

test("applyRequestLosses kills the casualty share, and a beaten legion returns to the fort", () => {
  const state = makeState(4, { requestEventId: 0, isAtFort: 0 });
  applyRequestLosses(state, 50, 0);
  const dead = state.walkers.filter((w) => w.state === WalkerState.Dead).length;
  assert.equal(dead, 2);
  assert.equal(state.formations[1].requestEventId, 0);
  applyRequestLosses(state, 100, 0);
  assert.equal(state.formations[1].isAtFort, 1);
  assert.equal(state.formations[1].requestEventId, -1);
});

test("resolveTroopsRequest fails below the required strength and succeeds with a forced resolution", () => {
  const state = makeState(2, { requestEventId: 0, isAtFort: 0 });
  assert.equal(resolveTroopsRequest(state, 0, 50), 0);
  assert.equal(state.formations[1].requestEventId, -1);
  const forced = makeState(2, { requestEventId: 0 });
  forced.city.forceRequestResolution = 10;
  assert.equal(resolveTroopsRequest(forced, 0, 50), 1);
  assert.equal(forced.city.forceRequestResolution, 0);
});

test("troop requests dispatch, travel, are met and return, then the legions are recalled", () => {
  const state = makeState(4);
  state.cityMessages = createMessageQueue();
  const event = state.scenarioEvents[0];
  assert.equal(troopTravelMonths(state, event), 2);
  assert.equal(troopsRequestStatus(state, event), TroopsStatus.ready);
  assert.equal(dispatchRequest(state, 0), true);
  assert.equal(event.state, RequestState.received);
  assert.equal(event.monthsLeft, 2);
  assert.equal(state.formations[1].requestEventId, 0);
  event.isActive = 1;
  event.monthsInitial = 2;
  event.yearRuntimeValue = 10;
  state.month += 1;
  processRequest(state, event);
  state.month += 1;
  processRequest(state, event);
  assert.equal(event.state, RequestState.troopsReturn);
  assert.equal(event.monthsLeft, 2);
  // The months run on: the due month is behind, so the return counts down (native months != 0).
  state.month += 1;
  processRequest(state, event);
  state.month += 1;
  processRequest(state, event);
  assert.equal(event.state, RequestState.finished);
  assert.equal(state.formations[1].requestEventId, -1);
  // TroopsReturning posts "Heroes return!" (message 288) when the legions come home.
  assert.ok(state.cityMessages.records.some((r) => r.type === 288));
});

test("a troop request without any legion reports no legions and is still received", () => {
  const state = makeState(2);
  state.formations[1].state = 0;
  assert.equal(troopsRequestStatus(state, state.scenarioEvents[0]), TroopsStatus.noLegionsOnLand);
  assert.equal(dispatchRequest(state, 0), true);
  recallLegions(state, 0);
  assert.equal(state.walkers[1].actionState, 0);
});

test("a troop request with a route outside the route table sends nobody", () => {
  const state = makeState(2);
  state.scenarioEvents[0].routeRuntimeValue = 50;
  assert.equal(dispatchRequest(state, 0), true);
  assert.equal(state.formations[1].requestEventId, -1);
  assert.equal(state.walkers[1].actionState, 0);
});

test("the due months of a troop request follow the calendar and count down month by month", () => {
  const state = makeState(4);
  const event = state.scenarioEvents[0];
  event.monthsInitial = 6;
  event.yearRuntimeValue = 10;
  event.month = 3;
  assert.equal(eventMonthsRemaining(state, event), 6);
  state.month = 5;
  assert.equal(eventMonthsRemaining(state, event), 4);
  state.year = 11;
  assert.equal(eventMonthsRemaining(state, event), -8);
});

test("a land request detaches each leaving soldier from its slot", () => {
  const walkers = [null];
  const formations = [null, makeLegion(walkers, 1, 2, { isAtFort: 1 })];
  const detached = [];
  const state = { formations, walkers, city: { kingdomExitX: 5, kingdomExitY: 6 },
    soldierHooks: { detachSlot: (_s, w) => detached.push(w.id) } };
  assert.equal(dispatchLegionsToRequest(state, 3, false), 1);
  assert.deepEqual(detached, [1, 2]);
  assert.equal(walkers[1].actionState, KingdomAction.leavingForKingdom);
});

test("a sea request sends the legion aboard a transport and the kingdom warships", () => {
  const walkers = [null];
  const formations = [null, makeLegion(walkers, 1, 1, { shipWalkerId: 9 })];
  walkers[1].actionState = SoldierAction.onShip;
  walkers[9] = { id: 9, state: WalkerState.Alive, type: TRANSPORT_SHIP_TYPE, shipFormationId: 1, actionState: 0 };
  walkers[10] = { id: 10, state: WalkerState.Alive, type: WARSHIP_TYPE, kingdomService: 1, requestEventId: -1, actionState: 0 };
  walkers[11] = { id: 11, state: WalkerState.Alive, type: WARSHIP_TYPE, kingdomService: 0, requestEventId: -1, actionState: 0 };
  const state = { formations, walkers, city: { kingdomExitX: 5, kingdomExitY: 6 } };
  assert.equal(dispatchLegionsToRequest(state, 4, true), 1);
  assert.equal(formations[1].requestEventId, 4);
  assert.equal(walkers[9].actionState, TransportShipAction.leaving);
  assert.equal(walkers[10].requestEventId, 4);
  assert.equal(walkers[10].actionState, WarshipAction.leaving);
  assert.equal(walkers[11].requestEventId, -1);
  assert.equal(walkers[1].actionState, SoldierAction.onShip);
});

test("a land request skips legions aboard a transport", () => {
  const walkers = [null];
  const formations = [null, makeLegion(walkers, 1, 1, { shipWalkerId: 9 })];
  walkers[1].actionState = SoldierAction.onShip;
  const state = { formations, walkers, city: { kingdomExitX: 5, kingdomExitY: 6 } };
  assert.equal(dispatchLegionsToRequest(state, 4, false), 0);
  assert.equal(formations[1].requestEventId, -1);
});

test("the strength of a request counts its warships and a defeat sinks them with the transport", () => {
  const walkers = [null];
  const formations = [null, makeLegion(walkers, 1, 1, { requestEventId: 4 })];
  walkers[1].actionState = SoldierAction.onShip;
  walkers[9] = { id: 9, state: WalkerState.Alive, type: TRANSPORT_SHIP_TYPE, shipFormationId: 1, hitPoints: 50, requestEventId: 4 };
  walkers[10] = { id: 10, state: WalkerState.Alive, type: WARSHIP_TYPE, owner: 0, hitPoints: 200, requestEventId: 4 };
  const state = { formations, walkers, currentCity: 0 };
  assert.equal(requestStrength(state, 4), 1 + 20);
  applyRequestLosses(state, 100, 4);
  assert.equal(walkers[9].state, 4);
  assert.equal(walkers[9].requestEventId, -1);
  assert.equal(walkers[10].hitPoints, 0);
  assert.equal(walkers[10].state, 4);
  assert.equal(formations[1].requestEventId, -1);
});

test("a victory leaves the surplus hit points on the last warship", () => {
  const walkers = [null];
  walkers[10] = { id: 10, state: WalkerState.Alive, type: WARSHIP_TYPE, owner: 0, hitPoints: 200, requestEventId: 4 };
  const state = { formations: [null], walkers, currentCity: 0 };
  applyRequestLosses(state, 50, 4);
  assert.equal(walkers[10].hitPoints, 100);
});

test("the sea status reads the warship and the ready counters", () => {
  const walkers = [null, null];
  const state = { formations: [null], walkers, currentCity: 0, eventHooks: { isSeaRoute: () => true } };
  const event = { routeRuntimeValue: 1 };
  assert.equal(troopsRequestStatus(state, event), TroopsStatus.noWarships);
  walkers[1] = { id: 1, state: WalkerState.Alive, type: WARSHIP_TYPE, owner: 0, kingdomService: 0 };
  assert.equal(troopsRequestStatus(state, event), TroopsStatus.noneReadyAtSea);
  walkers[1].kingdomService = 1;
  assert.equal(troopsRequestStatus(state, event), TroopsStatus.ready);
});

test("a recall sends a warship back to its dock and the transport of a legion at sea to relanding", () => {
  const walkers = [null];
  const formations = [null, makeLegion(walkers, 1, 1, { requestEventId: 4, x: 7, y: 8 })];
  walkers[1].actionState = SoldierAction.onShip;
  walkers[9] = { id: 9, state: WalkerState.Alive, type: TRANSPORT_SHIP_TYPE, shipFormationId: 1, x: 30, y: 30, actionState: 0 };
  walkers[10] = { id: 10, state: WalkerState.Alive, type: WARSHIP_TYPE, owner: 0, requestEventId: 4, x: 20, y: 21, buildingId: 1 };
  const terrain = new Uint32Array(228 * 228);
  const state = { formations, walkers, currentCity: 0, buildings: [null, { x: 5, y: 5, size: 1 }], grids: { terrain } };
  recallLegions(state, 4);
  assert.equal(formations[1].requestEventId, -1);
  assert.equal(walkers[9].actionState, TransportShipAction.relanding);
  assert.equal(walkers[9].shipLandingX, 7);
  assert.equal(walkers[10].actionState, WarshipAction.returning);
  assert.equal(walkers[10].requestEventId, -1);
});

test("a troop request needs the amount of its event as strength", () => {
  const state = makeState(4);
  const event = state.scenarioEvents[0];
  event.amountRuntimeValue = 500;
  assert.equal(dispatchRequest(state, 0), true);
  event.isActive = 1;
  event.monthsInitial = 2;
  event.yearRuntimeValue = 10;
  state.month += 1;
  processRequest(state, event);
  state.month += 1;
  processRequest(state, event);
  assert.notEqual(event.state, RequestState.troopsReturn);
});
