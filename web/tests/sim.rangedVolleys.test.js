/** Tests of the javelin and bolt updates, the naval volley and the second target class (sim/military/projectiles.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { ProjectileType, createProjectile, findRangedTarget, rangedAttackTick } from "../js/sim/military/projectiles.js";
import { updateWalkers } from "../js/sim/walkers.js";
import { WalkerState } from "../js/sim/cityState.js";

/** Builds a city state with an empty walker table, a terrain grid and the type rows that the ranged code reads. */
function makeState() {
  const walkers = Array.from({ length: 40 }, () => ({ state: WalkerState.Unused }));
  walkers[0] = { state: WalkerState.Unused, formationIndex: 0 };
  return {
    walkers,
    grids: { terrain: new Uint32Array(400 * 400) },
    formations: [{}, { strength: 0, allMembersInPlace: 0, walkerType: 11, direction: 0, layout: 0 }],
    walkerTypes: {
      11: { missileAttack: 10, missileDefense: 0, maximumDamage: 100, missileDelay: 0, missileRange: 10 },
      12: { missileAttack: 0, missileDefense: 0, maximumDamage: 100, missileDelay: 0, missileRange: 10 },
      43: { missileAttack: 0, missileDefense: 0, maximumDamage: 100 },
      93: { missileAttack: 0, missileDefense: 0, maximumDamage: 0 },
    },
    currentPlayer: 0,
    orientation: 0,
  };
}

/** Places a living walker of a type on a tile and returns its id. */
function placeWalker(state, type, x, y, fields = {}) {
  const id = state.walkers.findIndex((walker, index) => index > 0 && walker.state === WalkerState.Unused);
  state.walkers[id] = {
    id, state: WalkerState.Alive, type, x, y, owner: 0, damage: 0, actionState: 0, waitTicks: 0,
    formationIndex: 1, targetedByWalkerId: 0, animationFrame: 0, combatDelay: 0, direction: 0,
    attackDirection: 0, crossCountryX: x * 15 + 7, crossCountryY: y * 15 + 7, progressOnTile: 0,
    destinationGridOffset: 0, attackTimer: 0, gridOffset: x + y * 228, ...fields,
  };
  return id;
}

test("a javelin on an enemy tile hits it for the archer attack and flags its formation", () => {
  const state = makeState();
  const shooter = placeWalker(state, 11, 2, 2, { formationIndex: 1, owner: 0 });
  const enemy = placeWalker(state, 43, 5, 5, { formationIndex: 1, owner: 1 });
  const javelin = createProjectile(state, shooter, 5, 5, 5, 5, ProjectileType.javelin);
  updateWalkers(state);
  assert.equal(state.walkers[enemy].damage, 10);
  assert.notEqual(state.walkers[javelin].state, WalkerState.Alive);
  assert.equal(state.formations[1].missileAttackTimeout, 6);
});

test("a javelin hit on a warship lowers its hit points instead of its damage", () => {
  const state = makeState();
  const shooter = placeWalker(state, 11, 2, 2, { formationIndex: 1, owner: 0 });
  const ship = placeWalker(state, 93, 6, 6, { formationIndex: 0, owner: 1, hitPoints: 50, maximumHitPoints: 60 });
  createProjectile(state, shooter, 6, 6, 6, 6, ProjectileType.javelin);
  updateWalkers(state);
  assert.equal(state.walkers[ship].hitPoints, 40);
  assert.equal(state.walkers[ship].damage, 0);
});

test("a naval volley launches a spear on the step after its reload and then cycles", () => {
  const state = makeState();
  const shooter = placeWalker(state, 12, 0, 0, { formationIndex: 1 });
  placeWalker(state, 42, 3, 0, { formationIndex: 1, owner: 1 });
  rangedAttackTick(state, state.walkers[shooter]);
  const spears = state.walkers.filter((walker) => walker.type === ProjectileType.spear && walker.state === WalkerState.Alive);
  assert.equal(spears.length, 1);
  assert.equal(spears[0].ownerWalkerId, shooter);
  assert.equal(state.walkers[shooter].combatDelay, 2);
});

test("a target of the second class ranks 40 when it carries a legion and 20 otherwise", () => {
  const state = makeState();
  placeWalker(state, 77, 5, 0, { formationIndex: 1, owner: 1, hasLegionAboard: 0 });
  const legion = placeWalker(state, 77, 3, 0, { formationIndex: 1, owner: 1, hasLegionAboard: 1 });
  const target = findRangedTarget(state, { x: 0, y: 0, id: 0 }, 10);
  assert.deepEqual(target, { x: 3, y: 0 });
  assert.equal(state.walkers[legion].hasLegionAboard, 1);
});
