/** Tests of the invasion transports and warships (sim/military/enemyShips.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  WALKER_UPDATES, EnemyShipType, InvaderTransportAction, InvaderWarshipAction, unloadTransport,
} from "../js/sim/military/enemyShips.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { TERRAIN_WATER } from "../js/sim/constructionRequirements.js";

/**
 * Builds a water city with the river entry at (2, 2) and the exit at (60, 60).
 * @returns {Object} city state
 */
function makeState() {
  return {
    walkers: Array.from({ length: 80 }, () => ({ state: WalkerState.Unused })),
    formations: Array.from({ length: 51 }, () => ({ state: BuildingState.Unused, herdKind: 0 })),
    grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE).fill(TERRAIN_WATER) },
    gridStart: 0,
    city: { riverEntryX: 2, riverEntryY: 2, riverExitX: 60, riverExitY: 60, enemiesInCity: 0 },
    walkerTypes: { 44: { invasionPercentage: 0 }, 43: { invasionPercentage: 25 }, 45: { invasionPercentage: 25 } },
    rng: { values: { random1_7Bit: 2 } },
    crtSeed: 1,
    month: 3,
    orientation: 0,
    seaPoints: [{ x: 30, y: 30 }, { x: -1, y: -1 }, { x: -1, y: -1 }],
  };
}

/**
 * Places a living ship on a tile.
 * @param {Object} state city state
 * @param {number} id walker id
 * @param {number} type walker type
 * @param {Object} fields extra fields
 * @returns {Object} the walker record
 */
function place(state, id, type, fields = {}) {
  state.walkers[id] = {
    id, state: WalkerState.Alive, type, x: 5, y: 5, gridOffset: gridIndex(5, 5), direction: 2, previousDirection: 2,
    actionState: 8, waitTicks: 1, hitPoints: 100, maximumHitPoints: 100, shipOrder: 0, animationFrame: 0,
    destinationX: 5, destinationY: 5, waitTicksNextTarget: 0, ...fields,
  };
  return state.walkers[id];
}

test("a loaded enemy transport ends its wait and sails to the landing water; it counts as an enemy", () => {
  const state = makeState();
  const ship = place(state, 1, EnemyShipType.enemyTransport, { hasLegionAboard: 1, shipLandingX: 30, shipLandingY: 30 });
  WALKER_UPDATES[EnemyShipType.enemyTransport](state, ship);
  assert.equal(ship.actionState, InvaderTransportAction.landing);
  assert.equal(state.city.enemiesInCity, 1);
  assert.equal(ship.isBoat, 1);
  assert.equal(ship.imageGroup, 262);
});

test("an invasion warship ends its wait and patrols to the river entry", () => {
  const state = makeState();
  const ship = place(state, 1, EnemyShipType.egyptianWarship);
  WALKER_UPDATES[EnemyShipType.egyptianWarship](state, ship);
  assert.equal(ship.actionState, InvaderWarshipAction.patrolling);
  assert.equal(ship.destinationX, 2);
  assert.equal(state.city.enemiesInCity, 0);
  assert.equal(ship.imageGroup, 644);
});

test("a warship leaves four months after its arrival month", () => {
  const state = makeState();
  const ship = place(state, 1, EnemyShipType.enemyWarship, { actionState: InvaderWarshipAction.attacking, waitTicksNextTarget: 11 });
  WALKER_UPDATES[EnemyShipType.enemyWarship](state, ship);
  assert.equal(ship.actionState, InvaderWarshipAction.leaving);
  assert.equal(ship.destinationX, 60);
});

test("a ship without hit points sinks and is removed after 127 ticks", () => {
  const state = makeState();
  const ship = place(state, 1, EnemyShipType.enemyTransport, { hitPoints: 0, waitTicks: 126 });
  WALKER_UPDATES[EnemyShipType.enemyTransport](state, ship);
  assert.equal(ship.state, WalkerState.Alive);
  WALKER_UPDATES[EnemyShipType.enemyTransport](state, ship);
  assert.equal(ship.state, WalkerState.Dead);
  assert.equal(ship.imageGroup, 588);
});

test("unloading splits twenty foreign soldiers into infantry, archers and chariots", () => {
  const state = makeState();
  const ship = place(state, 1, EnemyShipType.enemyTransport, {
    invasionNation: 1, invasionSoldiers: 20, invasionFormationParam: 3, invasionEventId: 140, hasLegionAboard: 1,
  });
  unloadTransport(state, ship, 10, 10);
  const alive = state.walkers.filter((w) => w.state === WalkerState.Alive && w.id !== 1);
  assert.equal(alive.length, 20);
  assert.equal(alive.filter((w) => w.type === 43).length, 5);
  assert.equal(alive.filter((w) => w.type === 45).length, 5);
  assert.equal(alive.filter((w) => w.type === 44).length, 10);
  assert.equal(alive[0].actionState, 9);
  assert.equal(ship.hasLegionAboard, 0);
  assert.equal(ship.actionState, InvaderTransportAction.waiting);
  assert.equal(state.invasionCounter, 1);
});
