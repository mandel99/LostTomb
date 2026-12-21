/** Tests of the warship ram, evade and attack-ship states and of the passenger followers of the unload (sim/warships.js),
 * and of the shipyard repair of the ship queues (sim/shipyardRepair.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  updateWarship, unloadTransportPassengers, WarshipAction, WARSHIP_TYPE, TRANSPORT_SHIP_TYPE,
} from "../js/sim/warships.js";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { TERRAIN_WATER, TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";
import { SHIP_IMAGE_GROUPS } from "../js/sim/walkerImages.js";
import { popShipOrder, repairRate, serveShipQueue } from "../js/sim/shipyardRepair.js";
import { enqueueShip } from "../js/sim/shipyardQueue.js";

/**
 * Builds a water city state with a wharf at tile (10, 10) and a random generator that holds the given 7-bit value.
 * @param {number} random the current 7-bit random value
 * @returns {Object} city state
 */
function makeState(random = 2) {
  return {
    walkers: Array.from({ length: 40 }, () => ({ state: WalkerState.Unused })),
    grids: { terrain: new Uint32Array(MAP_SIDE * MAP_SIDE).fill(TERRAIN_WATER) },
    gridStart: 0,
    buildings: [null, { id: 1, x: 10, y: 10, size: 3, state: BuildingState.InUse, boatWalkerId: 0 }],
    walkerTypes: {
      [WARSHIP_TYPE]: { speed: 2, missileRange: 3, missileDelay: 5, maximumDamage: 100, attack: 100, fastRunTileLimit: 99 },
    },
    rng: { values: { random1_7Bit: random } },
    orientation: 0,
    imageGroupBases: Object.fromEntries(SHIP_IMAGE_GROUPS.map((group) => [group, 1000])),
  };
}

/**
 * Places a living ship or walker on a tile with its grid offset.
 * @param {Object} state city state
 * @param {number} id walker id
 * @param {number} type walker type
 * @param {number} x column
 * @param {number} y row
 * @param {Object} fields extra fields
 * @returns {Object} the walker record
 */
function place(state, id, type, x, y, fields = {}) {
  state.walkers[id] = {
    id, state: WalkerState.Alive, type, x, y, gridOffset: gridIndex(x, y), direction: 2, previousDirection: 2,
    actionState: 0, waitTicks: 0, hitPoints: 100, maximumHitPoints: 100, buildingId: 0, requestEventId: -1,
    shipOrder: 0, animationFrame: 0, attackTimer: 0, combatDelay: 0, formationIndex: 0, destinationX: x + 20,
    destinationY: y, ...fields,
  };
  return state.walkers[id];
}

test("a warship that moves to attack rams the enemy ship on its tile: damage by the facing divisor, turn, cooldown", () => {
  const state = makeState(2);
  const ship = place(state, 1, WARSHIP_TYPE, 5, 5, { buildingId: 1, actionState: WarshipAction.movingToAttack });
  const enemy = place(state, 2, 93, 5, 5, { direction: 2, hitPoints: 200 });
  updateWarship(state, ship);
  /* bonus attack 20 (20 percent of 100, native AdjustByPercentage) over the divisor 5 of two equal facings */
  assert.equal(enemy.hitPoints, 200 - 4);
  assert.equal(ship.ramCooldownTicks, 15);
  assert.equal(ship.actionState, WarshipAction.attackingShip);
  assert.equal(ship.direction, 3);
  assert.equal(enemy.direction, 1);
  assert.equal(ship.targetWalkerId, 0);
});

test("a rammed ship that has just rammed rests for the cooldown instead of ramming again", () => {
  const state = makeState(2);
  const ship = place(state, 1, WARSHIP_TYPE, 5, 5, { buildingId: 1, actionState: WarshipAction.movingToAttack, ramCooldownTicks: 3 });
  const enemy = place(state, 2, 93, 5, 5, { hitPoints: 200 });
  updateWarship(state, ship);
  assert.equal(enemy.hitPoints, 200);
  assert.equal(ship.ramCooldownTicks, 2);
});

test("an evading warship waits 75 ticks, then sails away from the closest enemy ship", () => {
  const state = makeState();
  const ship = place(state, 1, WARSHIP_TYPE, 20, 20, { buildingId: 1, actionState: WarshipAction.evading, shipOrder: 16 });
  place(state, 2, 93, 24, 20);
  for (let tick = 0; tick < 74; tick += 1) updateWarship(state, ship);
  assert.equal(ship.shipOrder, 16);
  updateWarship(state, ship);
  assert.equal(ship.shipOrder, 11);
  assert.ok(ship.destinationX < 20, "the escape point lies away from the enemy");
});

test("an attacking-ship warship without a target returns to the state it had before", () => {
  const state = makeState();
  const ship = place(state, 1, WARSHIP_TYPE, 20, 20, {
    buildingId: 1, actionState: WarshipAction.attackingShip, shipOrder: 16, actionStateBeforeWait: WarshipAction.patrolling,
  });
  updateWarship(state, ship);
  assert.equal(ship.actionState, WarshipAction.patrolling);
  assert.equal(ship.shipOrder, 22);
  assert.equal(ship.destinationX, 20);
  assert.equal(ship.targetWalkerId, 0);
});

test("an attacking-ship warship with an enemy in reach follows it", () => {
  const state = makeState();
  const ship = place(state, 1, WARSHIP_TYPE, 20, 20, { buildingId: 1, actionState: WarshipAction.attackingShip, shipOrder: 16 });
  place(state, 2, 93, 30, 20);
  updateWarship(state, ship);
  assert.equal(ship.shipOrder, 9);
  assert.equal(ship.targetWalkerId, 2);
  assert.equal(ship.destinationX, 30);
});

test("an unloaded passenger brings the caravan donkey that follows it to its tile", () => {
  const state = makeState();
  state.buildings[2] = { id: 2, x: 15, y: 15, size: 2, state: BuildingState.InUse };
  place(state, 3, TRANSPORT_SHIP_TYPE, 1, 1, { formationId: 0 });
  place(state, 4, 19, 1, 1, { actionState: 6, actionStateBeforeWait: 9 });
  place(state, 5, 21, 1, 1, { leadingWalkerId: 4 });
  place(state, 6, 21, 1, 1, { leadingWalkerId: 7 });
  state.transportPassengers = [[4]];
  state.grids.terrain.fill(0);
  unloadTransportPassengers(state, 3, 2);
  assert.equal(state.walkers[4].actionState, 9);
  assert.equal(state.walkers[5].x, state.walkers[4].x);
  assert.equal(state.walkers[5].gridOffset, state.walkers[4].gridOffset);
  assert.equal(state.walkers[6].x, 1);
});

/**
 * Builds a state with a shipyard, a damaged ship and the labor rules.
 * @returns {Object} city state
 */
function makeYard() {
  const state = makeState();
  state.buildings[2] = {
    id: 2, x: 15, y: 15, size: 2, state: BuildingState.InUse, buildingType: BuildingType.Shipwright, repairQueueId: 1,
    numWorkers: 10, storedAmount: 20, boatWalkerId: 0, housesCovered: 100, hasRoadAccess: 1,
  };
  state.laborConfig = { laborersOf: () => 10 };
  state.grids.terrain.fill(TERRAIN_ROAD);
  state.largestRoadNetworks = [{ id: 0 }];
  place(state, 3, WARSHIP_TYPE, 14, 14, { hitPoints: 10, actionState: WarshipAction.docked });
  return state;
}

test("the shipyard heals rates by staffing: 10, 8, 6, 4 and 2 hit points, none without staff", () => {
  assert.deepEqual([100, 75, 50, 25, 1, 0].map(repairRate), [10, 8, 6, 4, 2, 0]);
});

test("popShipOrder takes the ships of the queue in arrival order and 0 when it is empty", () => {
  const state = makeYard();
  enqueueShip(state, state.walkers[3], 2);
  enqueueShip(state, place(state, 4, WARSHIP_TYPE, 1, 1), 2);
  assert.equal(popShipOrder(state, state.buildings[2]), 3);
  assert.equal(popShipOrder(state, state.buildings[2]), 4);
  assert.equal(popShipOrder(state, state.buildings[2]), 0);
  assert.equal(popShipOrder(state, { repairQueueId: 0 }), 0);
});

test("an idle shipyard takes the next ship as its order, then heals it and releases it when whole", () => {
  const state = makeYard();
  const yard = state.buildings[2];
  const ship = state.walkers[3];
  enqueueShip(state, ship, 2);
  serveShipQueue(state, yard);
  assert.equal(yard.boatWalkerId, 3 | 8192);
  serveShipQueue(state, yard);
  assert.equal(ship.hitPoints, 20);
  assert.equal(yard.storedAmount, 19);
  for (let day = 0; day < 8; day += 1) serveShipQueue(state, yard);
  assert.equal(ship.hitPoints, 100);
  assert.equal(yard.boatWalkerId, 0);
  assert.equal(ship.actionState, 8);
});

test("a shipyard without stored goods does not heal, and a lost ship clears the order", () => {
  const state = makeYard();
  const yard = state.buildings[2];
  yard.storedAmount = 0;
  yard.boatWalkerId = 3 | 8192;
  serveShipQueue(state, yard);
  assert.equal(state.walkers[3].hitPoints, 10);
  state.walkers[3].state = WalkerState.Dead;
  serveShipQueue(state, yard);
  assert.equal(yard.boatWalkerId, 0);
});
