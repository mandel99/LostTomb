// Tests for the enemy soldier tick (js/sim/military/soldierTick.js) on synthetic records: the holding, regrouping,
// marching, retreating, attacking and dying states, the volley timer and the 16-bit landing wrap.
import { test } from "node:test";
import assert from "node:assert/strict";
import { enemySoldierTick, EnemyAction } from "../js/sim/military/soldierTick.js";
import { WalkerAction } from "../js/sim/military/combat.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { WalkerState } from "../js/sim/cityState.js";

/**
 * Builds a city state with one formation and one enemy infantry soldier at walker id 1.
 * @param {Object} [walkerFields] fields merged into the soldier record
 * @param {Object} [hooks] soldier hooks merged into state.soldierHooks
 * @returns {{state: Object, walker: Object}} the state and the soldier
 */
function setUp(walkerFields = {}, hooks = {}) {
  const walker = {
    id: 1, type: 44, state: WalkerState.Alive, actionState: EnemyAction.idle, x: 5, y: 5, destinationX: 5,
    destinationY: 5, sourceX: 3, sourceY: 3, direction: 0, waitTicks: 10, formationIndex: 1, indexInFormation: 0,
    animationFrame: 3, targetWalkerId: 0, attackTimer: 0, combatDelay: 0,
    ...walkerFields,
  };
  const formation = {
    layout: 0, destinationX: 9, destinationY: 9, destinationBuildingId: 0, recentFight: 0, missileFired: 0,
  };
  const state = {
    walkers: [{ id: 0, state: WalkerState.Unused }, walker],
    formations: [null, formation],
    walkerTypes: {},
    figureSpeeds: { 44: 1 },
    grids: { terrain: [] },
    soldierHooks: {
      move: (_state, w) => { w.direction = WalkerDirection.top; },
      ...hooks,
    },
  };
  return { state, walker };
}

test("holding clears the wait and keeps the soldier in place", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.holding, waitTicks: 7 });
  enemySoldierTick(state, walker);
  assert.equal(walker.waitTicks, 0);
  assert.equal(walker.actionState, EnemyAction.holding);
});

test("regrouping starts the attack when the formation is in a fight", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.regrouping, waitTicks: 1 });
  state.formations[1].recentFight = 1;
  enemySoldierTick(state, walker);
  assert.equal(walker.actionState, EnemyAction.attacking);
  assert.equal(walker.waitTicks, 50);
});

test("regrouping marches toward the formation destination when the route is open", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.regrouping, waitTicks: 1, x: 5, y: 5 });
  enemySoldierTick(state, walker);
  assert.equal(walker.destinationX, 9);
  assert.equal(walker.destinationY, 9);
  assert.equal(walker.actionState, EnemyAction.marching);
});

test("marching regroups when the route step reports a stop direction", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.marching, waitTicks: 10, destinationX: 9, destinationY: 9 },
    { move: (_s, w) => { w.direction = WalkerDirection.arrived; } });
  state.formations[1].destinationX = 9;
  state.formations[1].destinationY = 9;
  enemySoldierTick(state, walker);
  assert.equal(walker.actionState, EnemyAction.regrouping);
});

test("marching counts the wait down by one per tick", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.marching, waitTicks: 10, destinationX: 9, destinationY: 9 });
  state.formations[1].destinationX = 9;
  state.formations[1].destinationY = 9;
  enemySoldierTick(state, walker);
  assert.equal(walker.waitTicks, 9);
});

test("retreating removes the soldier when it reaches the source tile", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.retreating, direction: WalkerDirection.arrived },
    { move: (_s, w) => { w.direction = WalkerDirection.arrived; } });
  enemySoldierTick(state, walker);
  assert.equal(walker.destinationX, 3);
  assert.equal(walker.destinationY, 3);
  assert.equal(walker.state, WalkerState.Dead);
});

test("dying runs the corpse wait hook and fighting runs the melee hook", () => {
  const calls = [];
  const { state, walker } = setUp({ actionState: WalkerAction.dying },
    { corpseTick: (_s, w) => calls.push(["corpse", w.id]), melee: (_s, w) => calls.push(["melee", w.id]) });
  enemySoldierTick(state, walker);
  walker.actionState = WalkerAction.fighting;
  enemySoldierTick(state, walker);
  assert.deepEqual(calls, [["corpse", 1], ["melee", 1]]);
});

test("attacking without a free soldier to chase returns to regrouping with a full wait", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.attacking, waitTicks: 3 });
  state.formations[1].recentFight = 1;
  enemySoldierTick(state, walker);
  assert.equal(walker.actionState, EnemyAction.regrouping);
  assert.equal(walker.waitTicks, 50);
});

test("attacking takes the nearest free soldier and records the chase", () => {
  const victim = { id: 2, state: WalkerState.Alive, actionState: 0, x: 7, y: 8, createdSequence: 4 };
  const { state, walker } = setUp({ actionState: EnemyAction.attacking },
    { findNearestUnassigned: () => 2 });
  state.walkers.push(victim);
  state.formations[1].recentFight = 1;
  enemySoldierTick(state, walker);
  assert.equal(walker.targetWalkerId, 2);
  assert.equal(victim.targetedByWalkerId, 1);
  assert.equal(walker.targetWalkerCreatedSequence, 4);
  assert.equal(walker.destinationX, 7);
  assert.equal(walker.destinationY, 8);
});

test("an attacking invader counts a battle sound timer of the city, the heavy infantry the second one", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.attacking });
  state.city = { enemiesInCity: 0, soundTimerA: 90, soundTimerB: 0 };
  enemySoldierTick(state, walker);
  assert.deepEqual([state.city.soundTimerA, state.city.soundTimerB], [89, 0]);
  // The timer restarts from 200 at zero and in its upper half, so a counted timer of one or of zero ends at 200.
  state.city.soundTimerA = 1;
  walker.actionState = EnemyAction.attacking;
  enemySoldierTick(state, walker);
  assert.equal(state.city.soundTimerA, 200);
  walker.actionState = EnemyAction.attacking;
  enemySoldierTick(state, walker);
  assert.equal(state.city.soundTimerA, 200);
  const heavyInfantry = 48;
  const heavyArcher = 47;
  walker.type = heavyInfantry;
  walker.actionState = EnemyAction.attacking;
  enemySoldierTick(state, walker);
  assert.deepEqual([state.city.soundTimerA, state.city.soundTimerB], [200, 200]);
  state.city.soundTimerA = 50;
  state.city.soundTimerB = 50;
  walker.type = heavyArcher;
  walker.actionState = EnemyAction.attacking;
  enemySoldierTick(state, walker);
  assert.deepEqual([state.city.soundTimerA, state.city.soundTimerB], [50, 50]);
});

test("the formation destination plus the landing offset wraps to the signed 16-bit range", () => {
  const { state, walker } = setUp({ actionState: EnemyAction.regrouping, waitTicks: 1, indexInFormation: 1 });
  state.formations[1].destinationX = 32767;
  state.formations[1].destinationY = 0;
  enemySoldierTick(state, walker);
  assert.equal(walker.shipLandingX, 1);
  assert.equal(walker.destinationX, -32768);
});

test("a volley fires in the tick its timer passes the missile delay and marks the formation", () => {
  const launches = [];
  const { state, walker } = setUp({ type: 43, actionState: EnemyAction.regrouping, attackTimer: 0, waitTicks: 9 },
    {
      findRangedTarget: () => ({ x: 6, y: 6 }),
      projectileCreate: (_s, w, x, y, tx, ty) => launches.push([w.id, x, y, tx, ty]),
    });
  state.walkerTypes = { 43: { missileDelay: 0, missileRange: 4 } };
  enemySoldierTick(state, walker);
  assert.deepEqual(launches, [[1, 5, 5, 6, 6]]);
  assert.equal(walker.combatDelay, 2);
  assert.equal(state.formations[1].missileFired, 6);
});
