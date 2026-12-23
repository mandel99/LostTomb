// Tests for the charioteer charge and the order rules of a legion (js/sim/legionRoute.js, native FormationLegionMoveToNative,
// FormationLegionReturnToFortNative and WalkerIgnoresOrders), and the face-enemy turn of a docked transport ship
// (js/sim/warships.js, native TransportDocked).
import { test } from "node:test";
import assert from "node:assert/strict";
import { legionMoveTo, legionReturnToFort, walkerIgnoresOrders } from "../js/sim/legionRoute.js";
import { updateTransportShip, TransportShipAction } from "../js/sim/warships.js";
import { unitTargetDirection } from "../js/sim/military/projectiles.js";
import { SoldierAction, SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { TERRAIN_WATER } from "../js/sim/constructionRequirements.js";

/** Walker action states of the ignored orders (WalkerMotionIds.h) and of a marching soldier. */
const ON_FERRY = 6;
const WAITING_FOR_FERRY = 7;
const JOINING_LEGION = 22;
const JOINING_FROM_ACADEMY = 23;
/** Enemy warship (native EnemyWarship): the only walker a holding transport turns to (TransportDocked). */
const ENEMY_WARSHIP_TYPE = 93;
const TRANSPORT_SHIP_TYPE = 96;
const COLUMN_LAYOUT = FormationLayout.Column;

/**
 * Builds a charioteer company (formation 1) on a clear grid with the given member walkers at ids 1 and up.
 * @param {Object} formation overrides of the formation record
 * @param {Object[]} walkers member walker records
 * @returns {{formations: Object[], walkers: Object[], grids: Object, detached: Object[], soldierHooks: Object}} city state
 */
function charioteerState(formation, walkers) {
  const memberIds = Array.from({ length: 16 }, (_, i) => (i < walkers.length ? i + 1 : 0));
  const cells = MAP_SIDE * MAP_SIDE;
  const state = {
    formations: [null, {
      state: 1, isLegion: 1, walkerType: SOLDIER_TYPES.charioteer, memberIds, standardWalkerId: 1, shipWalkerId: 0,
      x: 2, y: 2, layout: COLUMN_LAYOUT, cursedBySeth: 0, monthsLowMorale: 0, monthsVeryLowMorale: 0, morale: 80,
      moveOrderActive: 0, moveOrderTicks: 0, isAtFort: 0, orderX: 0, orderY: 0, ...formation,
    }],
    walkers: [null, ...walkers],
    grids: { citizenRouting: new Int8Array(cells), terrain: new Uint32Array(cells) },
    detached: [],
  };
  state.soldierHooks = { detachSlot: (_s, walker) => { state.detached.push(walker); } };
  return state;
}

/**
 * Places a soldier record.
 * @param {number} x column
 * @param {number} y row
 * @param {number} actionState walker action state
 * @returns {Object} walker record
 */
function soldier(x, y, actionState) {
  return { x, y, actionState, alternativeLocationIndex: 5, marchTilesMoved: 7, animationFrame: 3,
    marchLastX: -1, marchLastY: -1 };
}

test("walkers on a ferry, waiting for one or joining a legion ignore orders, a marching soldier does not", () => {
  for (const action of [ON_FERRY, WAITING_FOR_FERRY, JOINING_LEGION, JOINING_FROM_ACADEMY]) {
    assert.equal(walkerIgnoresOrders({ actionState: action }), true, `action ${action}`);
  }
  assert.equal(walkerIgnoresOrders({ actionState: SoldierAction.marching }), false);
});

test("a charging leader sends a charioteer company into the charge layout and restarts the selected frame", () => {
  const state = charioteerState({}, [soldier(4, 4, SoldierAction.charging), soldier(5, 4, SoldierAction.deployed)]);
  assert.equal(legionMoveTo(state, 10, 10, 1, 0, { selectedWalkerId: 1 }), 1);
  assert.equal(state.formations[1].orderX, 10);
  assert.equal(state.formations[1].layout, FormationLayout.Charge);
  assert.equal(state.walkers[1].animationFrame, 0);
  assert.equal(state.walkers[1].marchTilesMoved, 0);
  assert.equal(state.walkers[1].alternativeLocationIndex, 0);
  assert.equal(state.walkers[1].marchLastX, 4);
});

test("a button parameter of 1 keeps the charging company on its march, without the charge layout", () => {
  const state = charioteerState({}, [soldier(4, 4, SoldierAction.charging), soldier(5, 4, SoldierAction.deployed)]);
  assert.equal(legionMoveTo(state, 10, 10, 1, 0, { buttonParameter: 1, selectedWalkerId: 1 }), 1);
  assert.equal(state.formations[1].layout, COLUMN_LAYOUT);
  assert.equal(state.walkers[1].marchTilesMoved, 7);
  assert.equal(state.walkers[1].animationFrame, 3);
});

test("a company whose first member is not charging gets no charge", () => {
  const state = charioteerState({}, [soldier(4, 4, SoldierAction.deployed)]);
  assert.equal(legionMoveTo(state, 10, 10, 1, 0), 1);
  assert.equal(state.formations[1].layout, COLUMN_LAYOUT);
});

test("a member that ignores orders keeps its ferry action when the company marches", () => {
  const state = charioteerState({}, [soldier(4, 4, SoldierAction.deployed), soldier(5, 4, ON_FERRY)]);
  assert.equal(legionMoveTo(state, 10, 10, 1, 0), 1);
  assert.equal(state.walkers[1].actionState, SoldierAction.marching);
  assert.equal(state.walkers[2].actionState, ON_FERRY);
  assert.deepEqual(state.detached, [state.walkers[1]]);
});

test("the return to the fort marches every eligible member in the column layout as charging walkers", () => {
  const state = charioteerState({ x: 2, y: 2, layout: FormationLayout.Charge },
    [soldier(4, 4, SoldierAction.deployed), soldier(5, 4, WAITING_FOR_FERRY)]);
  assert.equal(legionReturnToFort(state, 3, 3, 1), 1);
  const formation = state.formations[1];
  assert.equal(formation.orderX, 3);
  assert.equal(formation.orderY, 3);
  assert.equal(formation.moveOrderActive, 1);
  assert.equal(formation.layout, COLUMN_LAYOUT);
  assert.equal(state.walkers[1].actionState, SoldierAction.charging);
  assert.equal(state.walkers[2].actionState, WAITING_FOR_FERRY);
});

test("a transport that holds its position turns to the nearest enemy only every twenty ticks", () => {
  const cells = MAP_SIDE * MAP_SIDE;
  const walkers = Array.from({ length: 6 }, () => ({ state: WalkerState.Unused }));
  const state = {
    walkers,
    grids: { terrain: new Uint32Array(cells).fill(TERRAIN_WATER) },
    gridStart: 0,
    buildings: [null, { id: 1, x: 10, y: 10, size: 3, state: BuildingState.InUse, boatWalkerId: 1 }],
    walkerTypes: { [TRANSPORT_SHIP_TYPE]: { speed: 2, missileRange: 0, missileDelay: 0, maximumDamage: 100 } },
    orientation: 0,
    currentPlayer: 0,
    imageGroupBases: {},
  };
  const base = { state: WalkerState.Alive, direction: 0, previousDirection: 0, waitTicks: 0, hitPoints: 100,
    maximumHitPoints: 100, buildingId: 1, requestEventId: -1, shipOrder: 0, animationFrame: 0, attackTimer: 0,
    combatDelay: 0, damage: 0, formationIndex: 0, actionState: TransportShipAction.holdingPosition,
    destinationX: 9, destinationY: 9 };
  walkers[1] = { ...base, id: 1, type: TRANSPORT_SHIP_TYPE, x: 9, y: 9 };
  walkers[2] = { state: WalkerState.Alive, id: 2, type: ENEMY_WARSHIP_TYPE, x: 9, y: 12, actionState: 0,
    hitPoints: 100, maximumHitPoints: 100, direction: 0, previousDirection: 0, waitTicks: 0 };
  const expected = unitTargetDirection(9, 9, 9, 12).direction;
  for (let tick = 0; tick < 19; tick += 1) updateTransportShip(state, walkers[1]);
  assert.equal(walkers[1].previousDirection, 0);
  updateTransportShip(state, walkers[1]);
  assert.equal(walkers[1].previousDirection, expected);
  assert.equal(walkers[1].actionState, TransportShipAction.holdingPosition);
});
