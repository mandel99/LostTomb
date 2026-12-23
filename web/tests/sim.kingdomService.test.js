/** Tests of the kingdom service of the military overseer (sim/military/kingdomService.js): the company and warship
 * toggles with their popups, the service button states, the footer dispatch chooser, the request scan and the dock tests. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { SoldierAction } from "../js/sim/military/soldiers.js";
import { EventType } from "../js/sim/events.js";
import { RequestState, RequestItem } from "../js/sim/requests.js";
import { WARSHIP_TYPE } from "../js/sim/warships.js";
import { militaryRequestScan } from "../js/sim/warshipOrders.js";
import {
  toggleLegionKingdomService, dispatchKingdomRequests, serviceButtonState, shipIsDockedBeside, returnShipToDock,
  ServiceButton, ServicePopup, legionRecallShown,
} from "../js/sim/military/kingdomService.js";

/**
 * A pending troop request on a route.
 * @param {number} id event id
 * @param {number} route route runtime value
 * @returns {Object} request event record
 */
function troopsRequest(id, route) {
  return {
    id, type: EventType.request, isActive: 1, state: RequestState.normal,
    itemRuntimeValue: RequestItem.troops, routeRuntimeValue: route,
  };
}

/**
 * City state with one company (formation 1) on land, a second company (formation 2) on a ship (soldier walker 2), and
 * the request events given. Route 1 is a sea route; other routes are land routes.
 * @param {Object[]} events scenario events
 * @returns {Object} city state
 */
function makeState(events = []) {
  const walkers = Array.from({ length: 4 }, () => ({ state: WalkerState.Unused }));
  walkers[2] = { id: 2, state: WalkerState.Alive, actionState: SoldierAction.onShip };
  const formations = [
    {},
    { id: 1, state: BuildingState.InUse, isLegion: 1, memberCount: 1, memberIds: [1, 0], requestEventId: -1, empireService: 0, isAtFort: 1, legionId: 0, morale: 0, strength: 0 },
    { id: 2, state: BuildingState.InUse, isLegion: 1, memberCount: 1, memberIds: [2, 0], requestEventId: -1, empireService: 0, isAtFort: 1, legionId: 1, morale: 0, strength: 0 },
  ];
  walkers[1] = { id: 1, state: WalkerState.Alive, actionState: 0 };
  return {
    walkers, formations, scenarioEvents: events, currentCity: 0,
    city: { militaryCounts: [0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] },
    eventHooks: { isSeaRoute: (state, route) => route === 1 },
    grids: {}, buildings: [],
  };
}

test("a land company with no land request gets the no-request popup and no service", () => {
  const state = makeState();
  assert.equal(toggleLegionKingdomService(state, 1), ServicePopup.noRequest);
  assert.equal(state.formations[1].empireService, 0);
});

test("a land company toggles its service while a land request is pending", () => {
  const state = makeState([troopsRequest(0, 0)]);
  assert.equal(toggleLegionKingdomService(state, 1), null);
  assert.equal(state.formations[1].empireService, 1);
  assert.equal(toggleLegionKingdomService(state, 1), null);
  assert.equal(state.formations[1].empireService, 0);
});

test("a company on a ship asks for a land request when only land requests are pending", () => {
  const state = makeState([troopsRequest(0, 0)]);
  assert.equal(toggleLegionKingdomService(state, 2), ServicePopup.needsLand);
  assert.equal(state.formations[2].empireService, 0);
});

test("a company on a request is left alone", () => {
  const state = makeState([troopsRequest(0, 0)]);
  state.formations[1].requestEventId = 0;
  assert.equal(toggleLegionKingdomService(state, 1), null);
  assert.equal(state.formations[1].empireService, 0);
});

test("the request scan skips routes outside 0..49 and counts the first request of each kind", () => {
  const state = makeState([troopsRequest(3, 0), troopsRequest(4, 1), troopsRequest(5, 60), troopsRequest(6, 0)]);
  assert.deepEqual(militaryRequestScan(state), { firstLand: 3, firstSea: 4, landCount: 2, seaCount: 1 });
});

test("the service button is unavailable without a request of its kind and clears the flag", () => {
  const record = { empireService: 1 };
  assert.equal(serviceButtonState(record, "empireService", false), ServiceButton.unavailable);
  assert.equal(record.empireService, 0);
  assert.equal(serviceButtonState(record, "empireService", true), ServiceButton.off);
  record.empireService = 1;
  assert.equal(serviceButtonState(record, "empireService", true), ServiceButton.on);
});

test("the dispatch chooser opens when two land requests and ready legions exist", () => {
  const state = makeState([troopsRequest(0, 0), troopsRequest(1, 0)]);
  assert.deepEqual(dispatchKingdomRequests(state, true), { chooseRequest: true, dispatched: [] });
});

test("the dispatch does nothing while no recall button is shown", () => {
  const state = makeState([troopsRequest(0, 0), troopsRequest(1, 0)]);
  assert.deepEqual(dispatchKingdomRequests(state, false), { chooseRequest: false, dispatched: [] });
});

test("a warship on a request is not sent back to its dock", () => {
  const state = makeState();
  const ship = { id: 3, type: WARSHIP_TYPE, requestEventId: 0 };
  assert.equal(returnShipToDock(state, ship), false);
});

test("a warship is docked only when its destination is the water tile beside its building", () => {
  const state = makeState();
  const ship = { id: 3, buildingId: 1, destinationX: 5, destinationY: 5 };
  assert.equal(shipIsDockedBeside(state, ship), false);
});

test("the recall flags need a company or warship on the kingdom service", () => {
  assert.equal(legionRecallShown([{ requestEventId: -1, empireService: 1 }]), true);
  assert.equal(legionRecallShown([{ requestEventId: 0, empireService: 1 }]), false);
});
