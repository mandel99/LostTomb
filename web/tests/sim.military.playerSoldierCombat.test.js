// Tests for the combat states of the player soldiers (js/sim/military/playerSoldierCombat.js, native
// WalkerSoldierActionLive) and the walker contact (js/sim/military/contact.js, native Contact.c).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  playerSoldierCombatTick, findNearestEnemy, findCombatTarget, createPlayerSoldierHooks, isQueuedForFerry,
} from "../js/sim/military/playerSoldierCombat.js";
import { scanNeighborContacts } from "../js/sim/military/contact.js";
import { SoldierAction, SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { WalkerState } from "../js/sim/cityState.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";

/** Walker type ids of the enemies and the action of a dying walker. */
const ENEMY_INFANTRY = 44;
const ENEMY_ARCHER = 43;
const DYING = 4;
const FIGHTING = 5;
const CELLS = MAP_SIDE * MAP_SIDE;

/**
 * Builds a city state with one player formation (id 1) and the given walkers from id 1.
 * @param {Object[]} walkers walker records
 * @param {Object} formation formation overrides
 * @returns {Object} city state
 */
function makeState(walkers, formation = {}) {
  const state = {
    walkers: [null, ...walkers],
    formations: [null, {
      state: 1, layout: FormationLayout.Charge, orderX: 10, orderY: 10, targetFormationId: 0, missileFired: 0,
      recentFight: 0, missileAttackTimeout: 0, hasMilitaryTraining: 0, strength: 0, ...formation,
    }],
    walkerTypes: {
      11: { category: 2, missileRange: 6, missileDelay: 2, attack: 3, defense: 0, maximumDamage: 10 },
      12: { category: 2, missileRange: 0, missileDelay: 0, attack: 3, defense: 0, maximumDamage: 10 },
      13: { category: 2, missileRange: 8, missileDelay: 1, attack: 3, defense: 0, maximumDamage: 10 },
      43: { category: 3, missileRange: 0, missileDelay: 0, attack: 2, defense: 0, maximumDamage: 4 },
      44: { category: 3, missileRange: 0, missileDelay: 0, attack: 2, defense: 0, maximumDamage: 4 },
    },
    figureSpeeds: {},
    grids: { terrain: new Uint32Array(CELLS), bitfields: new Uint8Array(CELLS), walkerIds: new Int16Array(CELLS) },
    thrown: [],
    detached: [],
  };
  state.soldierHooks = {
    ...createPlayerSoldierHooks(),
    detachSlot: (_s, walker) => state.detached.push(walker),
    move: () => {},
    fire: (_s, walker, x, y, tx, ty) => state.thrown.push([x, y, tx, ty]),
  };
  return state;
}

/**
 * Builds a soldier record of the first formation.
 * @param {number} type soldier type
 * @param {number} x tile x
 * @param {number} y tile y
 * @param {number} actionState action
 * @returns {Object} walker record
 */
function soldier(type, x, y, actionState) {
  return {
    type, x, y, actionState, state: WalkerState.Alive, formationIndex: 1, indexInFormation: 0,
    alternativeLocationIndex: 0, targetWalkerId: 0, attackTimer: 0, attackImageOffset: 0, direction: 0,
    animationFrame: 3, owner: 0, createdSequence: 7, targetedByWalkerId: 0,
  };
}

/**
 * Builds an enemy walker record.
 * @param {number} type enemy type
 * @param {number} x tile x
 * @param {number} y tile y
 * @returns {Object} walker record
 */
function enemy(type, x, y) {
  return {
    type, x, y, actionState: 0, state: WalkerState.Alive, formationIndex: 2, owner: 1, createdSequence: 9,
    targetedByWalkerId: 0,
  };
}

test("the nearest enemy is the closest in range, a walker that is already targeted counts twice as far", () => {
  const state = makeState([soldier(12, 10, 10, SoldierAction.chargeEngaging), enemy(ENEMY_INFANTRY, 13, 10), enemy(ENEMY_INFANTRY, 12, 10)]);
  assert.equal(findNearestEnemy(state, 10, 10, 6, 1), 3);
  state.walkers[3].targetedByWalkerId = 1;
  assert.equal(findNearestEnemy(state, 10, 10, 6, 1), 2);
  assert.equal(findNearestEnemy(state, 10, 10, 1, 1), 0);
  state.walkers[2].actionState = DYING;
  state.walkers[3].targetedByWalkerId = 0;
  assert.equal(findNearestEnemy(state, 10, 10, 6, 1), 3);
});

test("the nearest enemy honours the target formation of the legion", () => {
  const state = makeState([soldier(12, 10, 10, SoldierAction.attacking), enemy(ENEMY_INFANTRY, 11, 10), enemy(ENEMY_INFANTRY, 14, 10)],
    { targetFormationId: 5 });
  state.walkers[3].formationIndex = 5;
  assert.equal(findNearestEnemy(state, 10, 10, 20, 1), 3);
});

test("the combat target prefers the highest priority within the distance", () => {
  const state = makeState([soldier(11, 10, 10, SoldierAction.attacking), enemy(ENEMY_INFANTRY, 14, 10), enemy(103, 11, 10)]);
  assert.equal(findCombatTarget(state, state.walkers[1], 20), 2);
  assert.equal(findCombatTarget(state, state.walkers[1], 3), 3);
  assert.equal(findCombatTarget(state, state.walkers[1], 1), 0);
});

test("charge engaging: an infantryman takes the enemy near its spot as target and detaches", () => {
  const state = makeState([soldier(12, 10, 10, SoldierAction.chargeEngaging), enemy(ENEMY_INFANTRY, 12, 10)]);
  playerSoldierCombatTick(state, state.walkers[1]);
  assert.equal(state.walkers[1].targetWalkerId, 2);
  assert.equal(state.walkers[1].destinationX, 12);
  assert.equal(state.walkers[2].targetedByWalkerId, 1);
  assert.equal(state.walkers[1].targetWalkerCreatedSequence, 9);
  assert.ok(state.detached.length >= 1);
});

test("charge engaging: with no enemy a soldier off its spot goes back to deployed, on its spot it keeps still", () => {
  const away = makeState([soldier(12, 10, 12, SoldierAction.chargeEngaging)]);
  playerSoldierCombatTick(away, away.walkers[1]);
  assert.equal(away.walkers[1].actionState, SoldierAction.deployed);
  const onSpot = makeState([soldier(12, 10, 10, SoldierAction.chargeEngaging)]);
  playerSoldierCombatTick(onSpot, onSpot.walkers[1]);
  assert.equal(onSpot.walkers[1].actionState, SoldierAction.chargeEngaging);
  assert.equal(onSpot.walkers[1].animationFrame, 0);
});

test("charge engaging: an archer without a target reads the range to walker record 0, as the native does", () => {
  const corner = makeState([soldier(SOLDIER_TYPES.archer, 3, 3, SoldierAction.chargeEngaging)], { orderX: 3, orderY: 3 });
  assert.equal(playerSoldierCombatTick(corner, corner.walkers[1]), true, "tile (0, 0) is within the missile range");
  assert.equal(corner.walkers[1].actionState, SoldierAction.chargeEngaging);
  assert.equal(corner.thrown.length, 0, "nothing is thrown without a target");
  const inland = makeState([soldier(SOLDIER_TYPES.archer, 10, 10, SoldierAction.chargeEngaging)]);
  assert.equal(playerSoldierCombatTick(inland, inland.walkers[1]), false);
  const infantry = makeState([soldier(SOLDIER_TYPES.infantry, 3, 3, SoldierAction.chargeEngaging)], { orderX: 3, orderY: 3 });
  assert.equal(playerSoldierCombatTick(infantry, infantry.walkers[1]), false, "only the ranged types measure a range");
});

test("charge engaging: a soldier far from its spot returns to deployed and drops its target", () => {
  const state = makeState([soldier(12, 30, 30, SoldierAction.chargeEngaging)]);
  state.walkers[1].targetWalkerId = 0;
  playerSoldierCombatTick(state, state.walkers[1]);
  assert.equal(state.walkers[1].actionState, SoldierAction.deployed);
  assert.equal(state.walkers[1].targetWalkerId, 0);
});

test("deployed: a quiet legion off its spot resumes the march, an archer in range throws at offset seven", () => {
  const march = makeState([soldier(12, 20, 20, SoldierAction.deployed)], { layout: FormationLayout.Column });
  playerSoldierCombatTick(march, march.walkers[1]);
  assert.equal(march.walkers[1].actionState, SoldierAction.marching);
  const state = makeState([soldier(SOLDIER_TYPES.archer, 10, 10, SoldierAction.deployed), enemy(ENEMY_INFANTRY, 13, 10)],
    { recentFight: 5, layout: FormationLayout.Column });
  const archer = state.walkers[1];
  archer.targetWalkerId = 2;
  archer.attackImageOffset = 7;
  playerSoldierCombatTick(state, archer);
  assert.equal(state.thrown.length, 1);
  assert.deepEqual(state.thrown[0], [10, 10, 13, 10]);
  assert.equal(state.formations[1].missileFired, 6);
  assert.equal(archer.attackImageOffset, 8);
});

test("deployed charioteer scans for contacts while it has no attack image", () => {
  const state = makeState([soldier(SOLDIER_TYPES.charioteer, 10, 10, SoldierAction.deployed)], { recentFight: 5, layout: FormationLayout.Column });
  let scanned = 0;
  state.soldierHooks.scanContacts = () => { scanned += 1; };
  playerSoldierCombatTick(state, state.walkers[1]);
  assert.equal(scanned, 1);
});

test("mopping up: with no enemy left the soldier goes back to deployed", () => {
  const state = makeState([soldier(12, 10, 10, SoldierAction.moppingUp)]);
  playerSoldierCombatTick(state, state.walkers[1]);
  assert.equal(state.walkers[1].actionState, SoldierAction.deployed);
  assert.equal(state.detached.length, 1);
});

test("attacking: without a target formation the formation target is cleared and the soldier marches", () => {
  const state = makeState([soldier(12, 10, 10, SoldierAction.attacking)], { targetFormationId: -1 });
  playerSoldierCombatTick(state, state.walkers[1]);
  assert.equal(state.formations[1].targetFormationId, -1);
  assert.equal(state.walkers[1].actionState, SoldierAction.marching);
});

test("attacking: an infantryman walks at the nearest enemy of the target formation", () => {
  const state = makeState([soldier(12, 10, 10, SoldierAction.attacking), enemy(ENEMY_ARCHER, 20, 10)], { targetFormationId: 2 });
  playerSoldierCombatTick(state, state.walkers[1]);
  assert.equal(state.walkers[1].targetWalkerId, 2);
  assert.equal(state.walkers[1].actionState, SoldierAction.attacking);
});

test("a soldier that waits for a ferry asks the queue after a hundred ticks and dies when it is not listed", () => {
  const state = makeState([soldier(12, 10, 10, 7)]);
  state.ferryQueues = [{ buildingId: 0, passengers: [] }];
  state.walkers[1].waitTicks = 100;
  playerSoldierCombatTick(state, state.walkers[1]);
  assert.equal(state.walkers[1].state, WalkerState.Dead);
  state.ferryQueues[0].passengers.push(1);
  assert.equal(isQueuedForFerry(state, { id: 1, actionState: 7 }), true);
});

test("the contact scan pairs an armed soldier with an enemy on a neighbour tile", () => {
  const state = makeState([soldier(12, 10, 10, SoldierAction.deployed), enemy(ENEMY_INFANTRY, 11, 10)]);
  const [fighter, foe] = [state.walkers[1], state.walkers[2]];
  fighter.id = 1;
  fighter.gridOffset = 10 * MAP_SIDE + 10;
  foe.id = 2;
  foe.gridOffset = 10 * MAP_SIDE + 11;
  fighter.previousX = 10; fighter.previousY = 10; foe.previousX = 11; foe.previousY = 10;
  foe.destinationX = 0; foe.destinationY = 0; foe.attackerCount = 0;
  state.grids.walkerIds[foe.gridOffset] = 2;
  scanNeighborContacts(state, fighter);
  assert.equal(fighter.actionState, FIGHTING);
  assert.equal(foe.actionState, FIGHTING);
  assert.equal(fighter.opponentId, 2);
  assert.equal(foe.opponentId, 1);
  assert.equal(foe.attackerCount, 1);
});

test("a soldier that joins its legion stores the tile pair of its rest spot and its grid offset", () => {
  const walker = { ...soldier(12, 3, 4, SoldierAction.joiningLegion), formationPositionX: 14, formationPositionY: 9, destinationGridOffset: 4321 };
  const state = makeState([walker]);
  state.gridStart = 1000;
  playerSoldierCombatTick(state, walker);
  assert.deepEqual([walker.destinationX, walker.destinationY], [14, 9]);
  assert.equal(walker.destinationGridOffset, 1000 + 14 + 9 * MAP_SIDE);
});
