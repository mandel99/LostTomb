/** Tests of the unit panel orders and keys (sim/military/unitCommandOrders.js), the ship panel selection
 * (ui/buildingInfo/pages/warshipPage.js) and the warning strip measures (ui/city/warningStrip.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { TERRAIN_WATER } from "../js/sim/constructionRequirements.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { TRANSPORT_SHIP_TYPE, WARSHIP_TYPE, TransportShipAction, WarshipAction } from "../js/sim/warships.js";
import { WarshipOrder } from "../js/sim/warshipOrders.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { LegionCommandMode } from "../js/sim/military/legionTarget.js";
import { UnitWindow, warshipTargetInput } from "../js/sim/military/shipCommands.js";
import { TransportOrder, giveTransportOrder, giveWarshipOrder, legionCommandKey, legionPanelKey, shipKey } from "../js/sim/military/unitCommandOrders.js";
import { litOrder, orderGreyed, transportHullEntry, transportTitleEntry } from "../js/ui/buildingInfo/pages/warshipPage.js";
import { warningBoxWidth, warningLabelPart } from "../js/ui/city/warningStrip.js";

/** City state with a wharf at (10, 10), a transport at id 1, a warship at id 2 and an infantry legion at index 1. */
function makeState(extra = {}) {
  const ship = (id, type) => ({
    id, type, state: WalkerState.Alive, actionState: TransportShipAction.moving, x: 10, y: 14, hitPoints: 80,
    maximumHitPoints: 100, buildingId: 1, requestEventId: -1, hasLegionAboard: 0,
  });
  return {
    walkers: [null, ship(1, TRANSPORT_SHIP_TYPE), ship(2, WARSHIP_TYPE)],
    grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE).fill(TERRAIN_WATER) },
    gridStart: 0,
    buildings: [null, { id: 1, x: 10, y: 10, size: 3, state: BuildingState.InUse, boatWalkerId: 0 }],
    formations: [{}, {
      walkerType: SOLDIER_TYPES.infantry, memberIds: [0], layout: FormationLayout.TightLine, layoutToggled: 0, previousLayout: 0,
      moveOrderActive: 0, requestEventId: -1, isAtFort: 0,
    }],
    ...extra,
  };
}

test("the transport buttons set the action and name the window that follows", () => {
  const state = makeState();
  const ship = state.walkers[1];
  assert.deepEqual(giveTransportOrder(state, 1, TransportOrder.hold), { window: UnitWindow.transport, id: 1, active: true });
  assert.equal(ship.actionState, TransportShipAction.holdingPosition);
  assert.equal(giveTransportOrder(state, 1, TransportOrder.evade).window, null);
  assert.deepEqual([ship.actionState, ship.waitTicks, ship.shipOrder], [TransportShipAction.evading, 75, 16]);
  giveTransportOrder(state, 1, TransportOrder.carry);
  assert.equal(ship.actionState, TransportShipAction.sailingToLegion);
  ship.hasLegionAboard = 1;
  giveTransportOrder(state, 1, TransportOrder.carry);
  assert.equal(ship.actionState, TransportShipAction.sailingToLanding);
  assert.equal(giveTransportOrder(state, 1, TransportOrder.dock).window, null);
  assert.equal(ship.actionState, TransportShipAction.moving);
});

test("a wrecked transport on its way to repair, a sound one and a paused game refuse orders", () => {
  const state = makeState();
  const ship = state.walkers[1];
  ship.hitPoints = 100;
  assert.equal(giveTransportOrder(state, 1, TransportOrder.repair), null);
  ship.hitPoints = 15;
  ship.actionState = TransportShipAction.sailingToDock;
  assert.equal(giveTransportOrder(state, 1, TransportOrder.hold), null);
  ship.hitPoints = 80;
  state.gamePaused = true;
  assert.equal(giveTransportOrder(state, 1, TransportOrder.hold), null);
  assert.notEqual(giveTransportOrder(state, 1, TransportOrder.dock), null);
});

test("the warship orders lead to the command window or the city, and the keys give the same orders", () => {
  const state = makeState();
  assert.deepEqual(giveWarshipOrder(state, 2, WarshipOrder.patrol), { window: UnitWindow.warship, id: 2, active: true });
  assert.equal(shipKey(state, UnitWindow.warship, 2, "a").window, null);
  assert.equal(state.walkers[2].actionState, WarshipAction.hunting);
  assert.equal(shipKey(state, UnitWindow.warship, 2, "k"), null);
  state.gamePaused = true;
  assert.equal(giveWarshipOrder(state, 2, WarshipOrder.hold), null);
});

test("a map press for a warship gives way to the city off the map and stays for a patrol", () => {
  const state = makeState();
  const command = { window: UnitWindow.warship, id: 2, active: true };
  state.walkers[2].actionState = WarshipAction.patrolling;
  assert.equal(warshipTargetInput(state, command, null), true);
  assert.equal(warshipTargetInput(state, command, { x: 20, y: 14 }), false);
});

test("the legion panel keys press the orders and leave for their window", () => {
  const state = makeState();
  assert.deepEqual(legionPanelKey(state, 1, "l").next, { city: false, legion: { formationId: 1, mode: LegionCommandMode.target } });
  assert.equal(state.formations[1].layout, FormationLayout.LooseLine);
  assert.deepEqual(legionPanelKey(state, 1, "M").next, { city: true, legion: null });
  assert.deepEqual(legionPanelKey(state, 1, "c"), { changed: false, next: null });
  assert.deepEqual(legionPanelKey(state, 1, "r"), { changed: true, next: null });
  assert.equal(state.formations[1].layoutToggled, 1);
});

test("the legion command keys write the layout also while the game is paused", () => {
  const state = makeState({ gamePaused: true });
  const legion = state.formations[1];
  legionCommandKey(state, 1, "n");
  assert.equal(legion.layout, FormationLayout.Charge);
  legionCommandKey(state, 1, "m");
  assert.deepEqual([legion.previousLayout, legion.layout], [FormationLayout.Charge, FormationLayout.MopUp]);
  legion.walkerType = SOLDIER_TYPES.charioteer;
  assert.equal(legionCommandKey(state, 1, "l").mode, LegionCommandMode.target);
  assert.equal(legion.layout, FormationLayout.MopUp);
  assert.equal(legionCommandKey(state, 1, "c").mode, LegionCommandMode.fort);
});

test("the ship panel lights the button under the pointer unless it has no effect", () => {
  const ship = { current: 1, repairing: false, percent: 100, docked: true };
  assert.equal(litOrder({ focus: 0, ...ship }), 1);
  assert.equal(litOrder({ focus: 3, ...ship }), 2);
  assert.equal(litOrder({ focus: 4, ...ship }), 1);
  assert.equal(litOrder({ focus: 5, ...ship }), 1);
  assert.equal(litOrder({ focus: 3, current: 3, repairing: true, percent: 15, docked: false }), 1);
  assert.deepEqual([0, 3, 4].map((index) => orderGreyed(index, ship)), [false, true, true]);
  assert.deepEqual([0, 1, 30, 31, 90, 91].map(transportHullEntry), [8, 7, 7, 6, 4, 3]);
  assert.equal(transportTitleEntry(TransportShipAction.sailingToLanding), 25);
  assert.equal(transportTitleEntry(TransportShipAction.docked), 17);
});

test("the warning strip takes its width from the text and opens from its middle", () => {
  assert.deepEqual([100, 101, 300, 301].map(warningBoxWidth), [200, 300, 400, 460]);
  assert.equal(warningLabelPart(16, 200), null);
  assert.deepEqual(warningLabelPart(20, 200), { blocks: 2, shift: 88 });
  assert.deepEqual(warningLabelPart(60, 200), { blocks: 13, shift: 0 });
});
