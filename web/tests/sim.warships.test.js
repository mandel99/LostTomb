/** Tests of the player warships and transport ships (sim/warships.js): the wharf claim, the enemy choice, the sink, the
 * sprites and the passenger unload. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  findWarshipEnemy, updateWarship, updateTransportShip, unloadTransportPassengers, WarshipAction,
  TransportShipAction, WARSHIP_TYPE, TRANSPORT_SHIP_TYPE,
} from "../js/sim/warships.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { SHIP_IMAGE_GROUPS } from "../js/sim/walkerImages.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { TERRAIN_WATER } from "../js/sim/constructionRequirements.js";

/**
 * Builds a city state with an all-water terrain, one wharf at tile (10, 10), and the type rows of the ships.
 * @returns {Object} city state
 */
function makeState() {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE).fill(TERRAIN_WATER);
  const walkers = Array.from({ length: 30 }, () => ({ state: WalkerState.Unused }));
  return {
    walkers,
    grids: { terrain },
    gridStart: 0,
    buildings: [null, { id: 1, x: 10, y: 10, size: 3, state: BuildingState.InUse, boatWalkerId: 0 }],
    walkerTypes: {
      [WARSHIP_TYPE]: { speed: 2, missileRange: 10, missileDelay: 5, maximumDamage: 100 },
      [TRANSPORT_SHIP_TYPE]: { speed: 2, missileRange: 0, missileDelay: 0, maximumDamage: 100 },
    },
    orientation: 0,
    currentPlayer: 0,
    imageGroupBases: Object.fromEntries(SHIP_IMAGE_GROUPS.map((group) => [group, 1000])),
  };
}

/**
 * Places a living walker on a tile.
 * @param {Object} state city state
 * @param {number} id walker id, also its slot
 * @param {number} type walker type
 * @param {number} x column
 * @param {number} y row
 * @param {Object} fields extra fields
 * @returns {number} the walker id
 */
function placeShip(state, id, type, x, y, fields = {}) {
  state.walkers[id] = {
    id, state: WalkerState.Alive, type, x, y, direction: 0, previousDirection: 0, actionState: 0, waitTicks: 0,
    hitPoints: 100, maximumHitPoints: 100, buildingId: 0, requestEventId: -1, shipOrder: 0, animationFrame: 0,
    attackTimer: 0, combatDelay: 0, damage: 0, formationIndex: 0, ...fields,
  };
  return id;
}

test("a warship that waits 50 ticks at its wharf claims it and sails to the water beside it", () => {
  const state = makeState();
  const ship = placeShip(state, 1, WARSHIP_TYPE, 9, 9, { buildingId: 1, actionState: WarshipAction.waitingAtWharf });
  for (let tick = 0; tick < 49; tick += 1) updateWarship(state, state.walkers[ship]);
  assert.equal(state.walkers[ship].actionState, WarshipAction.waitingAtWharf);
  updateWarship(state, state.walkers[ship]);
  assert.equal(state.walkers[ship].actionState, WarshipAction.sailing);
  assert.equal(state.buildings[1].boatWalkerId, ship);
  assert.equal(state.walkers[ship].sourceX, 9);
});

test("a hunting warship picks the enemy transport in reach and sets its patrol target", () => {
  const state = makeState();
  const ship = placeShip(state, 1, WARSHIP_TYPE, 5, 5, { buildingId: 1, actionState: WarshipAction.hunting, shipOrder: 16 });
  const enemy = placeShip(state, 2, 92, 8, 5);
  updateWarship(state, state.walkers[ship]);
  assert.equal(state.walkers[ship].shipOrder, 9);
  assert.equal(state.walkers[ship].targetWalkerId, enemy);
});

test("findWarshipEnemy prefers a transport with a legion aboard over an empty one at the same distance", () => {
  const state = makeState();
  const ship = placeShip(state, 1, WARSHIP_TYPE, 5, 5);
  placeShip(state, 2, 92, 7, 5);
  const loaded = placeShip(state, 3, 101, 7, 5, { hasLegionAboard: 1 });
  const found = findWarshipEnemy(state, state.walkers[ship], 20);
  assert.equal(found.id, loaded);
});

test("a damaged-out warship sinks, and its sprite moves to the sink frames", () => {
  const state = makeState();
  const ship = placeShip(state, 1, WARSHIP_TYPE, 9, 9, { buildingId: 1, actionState: WarshipAction.docked, hitPoints: 0 });
  updateWarship(state, state.walkers[ship]);
  assert.equal(state.walkers[ship].actionState, WarshipAction.dying);
  assert.ok(state.walkers[ship].imageId >= 1000);
});

test("a transport ship with no wharf sinks; a docked one with its building keeps afloat", () => {
  const state = makeState();
  const lost = placeShip(state, 1, TRANSPORT_SHIP_TYPE, 9, 9, { buildingId: 0, actionState: TransportShipAction.docked });
  updateTransportShip(state, state.walkers[lost]);
  assert.equal(state.walkers[lost].actionState, TransportShipAction.dying);
  const kept = placeShip(state, 2, TRANSPORT_SHIP_TYPE, 9, 9, { buildingId: 1, actionState: TransportShipAction.docked });
  updateTransportShip(state, state.walkers[kept]);
  assert.equal(state.walkers[kept].actionState, TransportShipAction.docked);
});

test("unloading a transport releases its passengers into their resumed action", () => {
  const state = makeState();
  const ship = placeShip(state, 1, TRANSPORT_SHIP_TYPE, 9, 9, { formationId: 3 });
  const passenger = placeShip(state, 2, 12, 9, 9, { actionState: 6, actionStateBeforeWait: 1, progressOnTile: 0 });
  state.transportPassengers = { 3: [passenger, 0] };
  unloadTransportPassengers(state, ship, 1);
  assert.equal(state.walkers[passenger].actionState, 1);
  assert.equal(state.walkers[passenger].progressOnTile, 15);
  assert.equal(state.transportPassengers[3][0], 0);
});
