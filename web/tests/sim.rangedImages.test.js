// Tests of the enemy sheet, dying and volley images (military/enemySoldiers.js) and of the spear sprite
// (military/projectiles.js) on synthetic records.
import { test } from "node:test";
import assert from "node:assert/strict";
import { ENEMY_SOLDIER_UPDATES } from "../js/sim/military/enemySoldiers.js";
import { ProjectileType, createProjectile } from "../js/sim/military/projectiles.js";
import { updateWalkers } from "../js/sim/walkers.js";
import { WalkerState } from "../js/sim/cityState.js";

/**
 * Builds a city state with one soldier at walker id 1 on formation 1 and the image group bases of the soldier groups.
 * @param {Object} walker soldier fields merged into the record
 * @param {Object} bases image group bases by group number
 * @returns {Object} city state
 */
function soldierState(walker, bases) {
  return {
    walkers: [{ state: WalkerState.Unused }, { id: 1, state: WalkerState.Alive, x: 0, y: 0, gridOffset: 0, ...walker }],
    grids: { terrain: new Uint32Array(16) },
    formations: [{}, { missileFired: 0, direction: 0, layout: 0, walkerType: 0, allMembersInPlace: 0 }],
    imageGroupBases: bases,
    orientation: 0,
    openPlay: true,
    imageDirection: 0,
  };
}

/** Soldier fields shared by the tests: facing 2, walk frame 3, standing, no combat. */
const BASE_WALKER = Object.freeze({
  type: 46, direction: 2, previousDirection: 0, attackDirection: 0, animationFrame: 3, actionState: 0,
  combatDelay: 0, waitTicks: 0, formationIndex: 1,
});

test("a skirmisher draws its sheet walk image of the advanced frame", () => {
  const state = soldierState({ ...BASE_WALKER }, { 257: 1000 });
  ENEMY_SOLDIER_UPDATES[46](state, state.walkers[1]);
  assert.equal(state.walkers[1].imageId, 1000 + 4 * 8 + 2);
});

test("a dying heavy archer draws the short sheet corpse at its wait step", () => {
  const state = soldierState({ ...BASE_WALKER, type: 47, actionState: 4, waitTicks: 4 }, { 257: 1000 });
  ENEMY_SOLDIER_UPDATES[47](state, state.walkers[1]);
  assert.equal(state.walkers[1].imageId, 2 + 1000 + 104);
});

test("a regrouping enemy archer draws the volley image of its combat step on the fight group", () => {
  const state = soldierState({ ...BASE_WALKER, type: 43, actionState: 9, combatDelay: 4 },
    { 100: 5000, 101: 6000, 102: 7000 });
  ENEMY_SOLDIER_UPDATES[43](state, state.walkers[1]);
  assert.equal(state.walkers[1].imageId, 2 + 2 * 8 + 7000);
});

test("a dying enemy infantryman draws the death group plus the corpse offset", () => {
  const state = soldierState({ ...BASE_WALKER, type: 44, actionState: 4, waitTicks: 6 }, { 104: 8000 });
  ENEMY_SOLDIER_UPDATES[44](state, state.walkers[1]);
  assert.equal(state.walkers[1].imageId, 8000 + 3);
});

test("a spear sprite uses the hunter spear group and its flight direction", () => {
  const walkers = Array.from({ length: 40 }, () => ({ state: WalkerState.Unused }));
  const state = {
    walkers,
    grids: { terrain: new Uint32Array(400 * 400) },
    formations: [{}, { strength: 0, allMembersInPlace: 0, walkerType: 0, direction: 0, layout: 0 }],
    walkerTypes: { 71: { missileAttack: 10, missileDefense: 0, maximumDamage: 0 } },
    currentPlayer: 0,
    orientation: 0,
    imageGroupBases: { 39: 300, 40: 400, 620: 500, 621: 600 },
  };
  walkers[0] = { state: WalkerState.Unused, formationIndex: 0 };
  const id = createProjectile(state, 0, 5, 5, 9, 5, ProjectileType.spear);
  updateWalkers(state);
  const spear = state.walkers[id];
  assert.equal(spear.imageId, 300 + spear.direction);
  assert.equal(spear.cartImageId, 400 + spear.direction);
});
