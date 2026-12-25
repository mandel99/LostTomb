/** Tests of the player warships and transport ships (sim/warships.js): the wharf claim, the enemy choice, the sink, the
 * sprites and the passenger unload. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  assignDock, findWarshipEnemy, findNearestEnemyWarship, updateWarship, updateTransportShip, unloadTransportPassengers, WarshipAction,
  TransportShipAction, WARSHIP_TYPE, TRANSPORT_SHIP_TYPE,
} from "../js/sim/warships.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { SHIP_IMAGE_GROUPS } from "../js/sim/walkerImages.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { waterTileNextTo } from "../js/sim/ferryLanding.js";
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
  assert.equal(state.transportPassengers[3][0], -1);
});

test("a transport at the boat cadence crosses water tiles over several ticks, not one tile per tick", () => {
  const state = makeState();
  state.walkerTypes[TRANSPORT_SHIP_TYPE].speed = 18;
  const ship = placeShip(state, 1, TRANSPORT_SHIP_TYPE, 2, 2, {
    buildingId: 1, actionState: TransportShipAction.moving, destinationX: 30, destinationY: 2, progressOnTile: 15,
  });
  for (let tick = 0; tick < 10; tick += 1) updateTransportShip(state, state.walkers[ship]);
  const moved = state.walkers[ship].x - 2;
  assert.ok(moved > 0 && moved < 10, `moved ${moved} tiles in 10 ticks`);
  assert.equal(state.walkers[ship].y, 2);
});

test("a sailing ship moves like every walker: it remembers the tile it left, moves its pixel position and visits its tiles", () => {
  const state = makeState();
  const tilePixels = 15;
  state.grids.serviceVisits = new Uint32Array(MAP_SIDE * MAP_SIDE);
  state.walkerTypes[TRANSPORT_SHIP_TYPE].speed = 18;
  const ship = placeShip(state, 1, TRANSPORT_SHIP_TYPE, 2, 2, {
    buildingId: 1, actionState: TransportShipAction.moving, destinationX: 30, destinationY: 2, progressOnTile: 15,
    gridOffset: 2 * MAP_SIDE + 2, crossCountryX: 2 * tilePixels, crossCountryY: 2 * tilePixels,
  });
  for (let tick = 0; tick < 10; tick += 1) updateTransportShip(state, state.walkers[ship]);
  const walker = state.walkers[ship];
  assert.ok(walker.x > 2, "the ship left its start tile");
  assert.equal(walker.previousX, walker.x - 1);
  assert.equal(walker.previousY, 2);
  assert.equal(walker.gridOffset, 2 * MAP_SIDE + walker.x);
  assert.ok(walker.crossCountryX > 2 * tilePixels && Math.abs(walker.crossCountryX - walker.x * tilePixels) <= tilePixels,
    `pixel position ${walker.crossCountryX} at tile ${walker.x}`);
  assert.equal(walker.crossCountryY, 2 * tilePixels);
  assert.notEqual(state.grids.serviceVisits[2 * MAP_SIDE + 2], 0, "the start tile was visited at its end");
});

test("a warship that reaches its berth starts to patrol from it (native WarshipSailToDestination)", () => {
  const state = makeState();
  const berth = waterTileNextTo(state.grids, 10, 10, 3);
  const ship = placeShip(state, 1, WARSHIP_TYPE, berth.x, berth.y, {
    buildingId: 1, actionState: WarshipAction.sailing, destinationX: berth.x, destinationY: berth.y,
  });
  state.buildings[1].boatWalkerId = ship;
  updateWarship(state, state.walkers[ship]);
  assert.equal(state.walkers[ship].actionState, WarshipAction.patrolling);
  assert.equal(state.walkers[ship].shipOrder, 22);
  assert.equal(state.walkers[ship].savedSourceX, berth.x);
});

test("a warship draws the carpenter groups that the native host binds, and a transport the swept sink group", () => {
  const state = makeState();
  const bases = {};
  for (const group of SHIP_IMAGE_GROUPS) bases[group] = 1000 + group * 10;
  state.imageGroupBases = bases;
  const ship = placeShip(state, 1, WARSHIP_TYPE, 9, 9, { buildingId: 1, actionState: WarshipAction.docked });
  updateWarship(state, state.walkers[ship]);
  const idle = bases[182];
  assert.ok(state.walkers[ship].imageId >= idle && state.walkers[ship].imageId < idle + 8);
  state.shipHooks = { swept: () => true };
  const dying = placeShip(state, 2, TRANSPORT_SHIP_TYPE, 9, 9, {
    buildingId: 1, actionState: TransportShipAction.dying, waitTicks: 0,
  });
  updateTransportShip(state, state.walkers[dying]);
  assert.ok(state.walkers[dying].imageId >= bases[703] && state.walkers[dying].imageId < bases[703] + 8);
});

test("a damaged warship sails to the best shipyard and joins its queue on arrival", () => {
  const state = makeState();
  state.buildings[2] = { id: 2, x: 20, y: 20, size: 3, buildingType: BuildingType.Shipwright, state: BuildingState.InUse, numWorkers: 5, repairQueueId: 1 };
  state.shipOrders = [{ rank: 0 }, { rank: 1 }];
  const ship = placeShip(state, 1, WARSHIP_TYPE, 9, 9, { buildingId: 1, hitPoints: 10, maximumHitPoints: 100, previousDirection: 3 });
  assignDock(state, state.walkers[ship], WarshipAction.returningToDock);
  assert.equal(state.walkers[ship].actionState, WarshipAction.returningToDock);
  assert.equal(state.walkers[ship].entertainmentBuildingId, 2);
  Object.assign(state.walkers[ship], {
    x: state.walkers[ship].destinationX, y: state.walkers[ship].destinationY, direction: 8,
  });
  updateWarship(state, state.walkers[ship]);
  assert.equal(state.walkers[ship].actionState, WarshipAction.docked);
  assert.deepEqual(state.shipQueues[1], [ship]);
});

test("without a shipyard the damaged ship waits at its wharf", () => {
  const state = makeState();
  const ship = placeShip(state, 1, WARSHIP_TYPE, 9, 9, { buildingId: 1, actionState: WarshipAction.sailing });
  assignDock(state, state.walkers[ship], WarshipAction.returningToDock);
  assert.equal(state.walkers[ship].actionState, WarshipAction.waitingAtWharf);
});

test("the nearest enemy warship search takes only enemy warships nearer than the range", () => {
  const state = makeState();
  const ship = placeShip(state, 1, WARSHIP_TYPE, 5, 5);
  placeShip(state, 2, 92, 6, 5);
  placeShip(state, 3, 100, 6, 6);
  const far = placeShip(state, 4, 93, 9, 5);
  assert.equal(findNearestEnemyWarship(state, state.walkers[ship], 5), far);
  assert.equal(findNearestEnemyWarship(state, state.walkers[ship], 4), 0);
  const near = placeShip(state, 5, 93, 7, 7);
  assert.equal(findNearestEnemyWarship(state, state.walkers[ship], 5), near);
});

test("findWarshipEnemy scores an enemy archer in missile range as the other soldiers", () => {
  const state = makeState();
  const ship = placeShip(state, 1, WARSHIP_TYPE, 5, 5);
  const archer = placeShip(state, 2, 43, 7, 5);
  assert.equal(findWarshipEnemy(state, state.walkers[ship], 10).id, archer);
  state.walkers[archer].x = 16;
  assert.equal(findWarshipEnemy(state, state.walkers[ship], 20), null);
});
