// Tests for the melee of a fighting soldier, the corpse wait and the formation morale loss (js/sim/military/combat.js),
// and the host wiring of the walker type table and the soldier hooks (js/sim/hostConfig.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  meleeTick, corpseWaitTick, directionIsSameOrAdjacent, formationContactLoss, createSoldierCombatHooks, WalkerAction,
} from "../js/sim/military/combat.js";
import { walkerTypesOf, imageGroupBasesOf } from "../js/sim/hostConfig.js";
import { WalkerState } from "../js/sim/cityState.js";
import { SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { BEDOUIN_IMAGE_GROUPS, SoldierImageGroup, StandardBearerImageGroup } from "../js/sim/walkerImages.js";

/** Walker type table with one infantry row (attack 4, defense 1) and the given maximum damage. */
function infantryTable(maximumDamage) {
  return { [SOLDIER_TYPES.infantry]: { category: 2, maximumDamage, attack: 4, defense: 1, speed: 6 } };
}

/**
 * Builds a fight between an attacking infantry (walker 1, formation 1) and a victim (walker 2, formation 2).
 * @param {number} maximumDamage the victim's damage limit
 * @returns {Object} city state
 */
function fightState(maximumDamage) {
  const attacker = {
    type: SOLDIER_TYPES.infantry, owner: 0, state: WalkerState.Alive, actionState: WalkerAction.fighting,
    attackerCount: 1, opponentId: 2, combatDelay: 23, progressOnTile: 6, formationIndex: 1, attackDirection: 0,
    direction: 0, crossCountryX: 0, crossCountryY: 0, actionStateBeforeWait: 0, damage: 0,
  };
  const victim = {
    type: SOLDIER_TYPES.infantry, owner: 1, state: WalkerState.Alive, actionState: WalkerAction.fighting,
    attackerCount: 0, opponentId: 0, combatDelay: 0, formationIndex: 2, attackDirection: 0, damage: 0, waitTicks: 9,
  };
  const formation = (walkerType, memberCount) => ({
    state: 1, walkerType, strength: 0, allMembersInPlace: 0, direction: 0, layout: FormationLayout.Column,
    memberCount, morale: 50, hasMilitaryTraining: 0, enemyType: 0,
  });
  return {
    walkers: [null, attacker, victim],
    formations: [null, formation(SOLDIER_TYPES.infantry, 3), formation(SOLDIER_TYPES.infantry, 10)],
    walkerTypes: infantryTable(maximumDamage),
    currentPlayer: 0,
  };
}

test("directionIsSameOrAdjacent accepts the facing and its two neighbours on the circle", () => {
  assert.equal(directionIsSameOrAdjacent(3, 3), true);
  assert.equal(directionIsSameOrAdjacent(2, 3), true);
  assert.equal(directionIsSameOrAdjacent(4, 3), true);
  assert.equal(directionIsSameOrAdjacent(0, 7), true);
  assert.equal(directionIsSameOrAdjacent(5, 3), false);
});

test("a strike that exceeds the victim's limit kills it, sets its wait and costs its formation morale", () => {
  const state = fightState(5);
  const hooks = createSoldierCombatHooks();
  hooks.melee(state, state.walkers[1]);
  const victim = state.walkers[2];
  assert.equal(victim.damage, 7);
  assert.equal(victim.actionState, WalkerAction.dying);
  assert.equal(victim.waitTicks, 0);
  assert.equal(state.formations[1].strength, 1);
  assert.equal(state.formations[2].morale, 40);
  assert.equal(state.walkers[1].combatDelay, 0);
});

test("a strike that stays within the limit only adds the damage", () => {
  const state = fightState(10);
  meleeTick(state, state.walkers[1]);
  assert.equal(state.walkers[2].damage, 7);
  assert.equal(state.walkers[2].actionState, WalkerAction.fighting);
  assert.equal(state.formations[1].strength, 0);
});

test("the strike waits for its delay before the first blow", () => {
  const state = fightState(10);
  state.walkers[1].combatDelay = 10;
  meleeTick(state, state.walkers[1]);
  assert.equal(state.walkers[1].combatDelay, 11);
  assert.equal(state.walkers[2].damage, 0);
});

test("without attackers the melee ends and the walker returns to the activity it had before the wait", () => {
  const state = fightState(10);
  const attacker = state.walkers[1];
  attacker.attackerCount = 0;
  attacker.actionStateBeforeWait = 8;
  meleeTick(state, attacker);
  assert.equal(attacker.actionState, 8);
  assert.equal(attacker.opponentId, 0);
});

test("a second attacker takes over when the first opponent is out of the fight", () => {
  const state = fightState(10);
  const attacker = state.walkers[1];
  state.walkers[2].state = WalkerState.Dead;
  state.walkers[3] = { ...state.walkers[2], state: WalkerState.Alive, actionState: WalkerAction.fighting };
  attacker.attackerCount = 2;
  attacker.combatDelay = 0;
  attacker.firstAttackerId = 2;
  attacker.secondAttackerId = 3;
  meleeTick(state, attacker);
  assert.equal(attacker.opponentId, 3);
  assert.equal(attacker.attackerCount, 1);
  assert.equal(attacker.firstAttackerId, 3);
  assert.equal(attacker.secondAttackerId, 0);
  assert.equal(attacker.combatDelay, 1);
});

test("the corpse wait rises to its cap and then the walker is dead", () => {
  const walker = { state: WalkerState.Alive, waitTicks: 126 };
  corpseWaitTick(null, walker);
  assert.equal(walker.waitTicks, 127);
  assert.equal(walker.state, WalkerState.Alive);
  corpseWaitTick(null, walker);
  assert.equal(walker.waitTicks, 127);
  assert.equal(walker.state, WalkerState.Dead);
});

test("formation morale loss follows the share of members left and never passes the kind's maximum", () => {
  const lastOne = { formations: [null, { walkerType: SOLDIER_TYPES.infantry, hasMilitaryTraining: 1, morale: 10, memberCount: 1 }] };
  formationContactLoss(lastOne, 1);
  assert.equal(lastOne.formations[1].morale, 0);
  const half = { formations: [null, { walkerType: SOLDIER_TYPES.infantry, hasMilitaryTraining: 1, morale: 79, memberCount: 2 }] };
  formationContactLoss(half, 1);
  assert.equal(half.formations[1].morale, 59);
  const large = { formations: [null, { walkerType: SOLDIER_TYPES.infantry, hasMilitaryTraining: 1, morale: 79, memberCount: 100 }] };
  formationContactLoss(large, 1);
  assert.equal(large.formations[1].morale, 74);
});

test("walkerTypesOf reads the eleven figure columns and the speed of each typed row", () => {
  const row = (typeId, fields) => ({ typeId, name: "x", labels: [], fields });
  const types = walkerTypesOf({
    figures: [row(null, [1]), row(12, [2, 80, 4, 0, 1, 5, 10, 100, 6, 0, 0, 0, 0, 0])],
  });
  assert.deepEqual(Object.keys(types), ["12"]);
  assert.equal(types[12].category, 2);
  assert.equal(types[12].maximumDamage, 80);
  assert.equal(types[12].speed, 6);
});

test("imageGroupBasesOf resolves soldier groups lazily and reads undefined when unknown", () => {
  const calls = [];
  const bases = imageGroupBasesOf((group) => { calls.push(group); return group === StandardBearerImageGroup.flag ? 500 : null; });
  assert.equal(bases[StandardBearerImageGroup.flag], 500);
  assert.equal(bases[StandardBearerImageGroup.flag], 500);
  assert.equal(calls.filter((g) => g === StandardBearerImageGroup.flag).length, 1);
  assert.equal(bases[SoldierImageGroup.walk.infantry], undefined);
});

test("the image group bases hold the Bedouin infantry groups", () => {
  const bases = imageGroupBasesOf((group) => group * 10);
  for (const group of Object.values(BEDOUIN_IMAGE_GROUPS)) assert.equal(bases[group], group * 10);
});
