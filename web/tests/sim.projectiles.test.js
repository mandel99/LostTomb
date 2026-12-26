/** Tests of the projectiles and the ranged targeting (sim/military/projectiles.js) and the enemy sheet images (walkerImages.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  ProjectileType, createProjectile, createProjectileHooks, crossCountryAdvance, findNearestUnassigned,
  findRangedTarget, projectileAngle, projectileDirection, projectilePathClear, setCrossCountry, unitTargetDirection,
} from "../js/sim/military/projectiles.js";
import { gridOffsetOf, updateSoldier } from "../js/sim/military/soldiers.js";
import { updateWalkers, WalkerDirection } from "../js/sim/walkers.js";
import { WalkerState } from "../js/sim/cityState.js";
import {
  dyingSoldierImage, fightSoldierImage, sheetArcherImage, sheetHeavyArcherImage, sheetHeavyInfantryImage,
  volleySoldierImage,
} from "../js/sim/walkerImages.js";

/** Builds a small city state: an empty walker table, a terrain grid and the type rows that the projectiles read. */
function makeState(extra = {}) {
  const walkers = Array.from({ length: 40 }, () => ({ state: WalkerState.Unused }));
  walkers[0] = { state: WalkerState.Unused, formationIndex: 0 };
  return {
    walkers,
    grids: { terrain: new Uint32Array(400 * 400) },
    formations: [{}, { strength: 0, allMembersInPlace: 0, walkerType: 0, direction: 0, layout: 0 }],
    walkerTypes: {
      71: { missileAttack: 10, missileDefense: 0, maximumDamage: 0 },
      12: { missileAttack: 0, missileDefense: 0, maximumDamage: 100 },
      11: { missileAttack: 0, missileDefense: 0, maximumDamage: 100 },
      46: { missileAttack: 0, missileDefense: 0, maximumDamage: 100 },
    },
    currentPlayer: 0,
    orientation: 0,
    ...extra,
  };
}

/** Action of a transport that keeps its position (TransportShipAction.holdingPosition). */
const SHIP_HOLDING = 20;

/** Places a living walker of a type on a tile. */
function placeWalker(state, type, x, y, fields = {}) {
  const id = state.walkers.findIndex((walker, index) => index > 0 && walker.state === WalkerState.Unused);
  state.walkers[id] = {
    id, state: WalkerState.Alive, type, x, y, owner: 0, damage: 0, actionState: 0, waitTicks: 0,
    formationIndex: 1, targetedByWalkerId: 0, animationFrame: 0, combatDelay: 0, direction: 0,
    attackDirection: 0, crossCountryX: x * 15 + 7, crossCountryY: y * 15 + 7, progressOnTile: 0,
    destinationGridOffset: 0, gridOffset: gridOffsetOf(state, x, y), ...fields,
  };
  return id;
}

test("projectileDirection gives the cardinal sixteen-way directions", () => {
  assert.equal(projectileDirection(0, 0, 5, 0), 4);
  assert.equal(projectileDirection(0, 0, -5, 0), 12);
  assert.equal(projectileDirection(0, 0, 0, 5), 8);
  assert.equal(projectileDirection(0, 0, 0, -5), 0);
  assert.equal(projectileDirection(3, 3, 3, 3), 0);
});

test("unitTargetDirection gives the eight-way facing of a walker", () => {
  assert.deepEqual(unitTargetDirection(0, 0, 5, 0), { status: 0, direction: WalkerDirection.right });
  assert.deepEqual(unitTargetDirection(0, 0, -5, 0), { status: 0, direction: WalkerDirection.left });
  assert.deepEqual(unitTargetDirection(0, 0, 0, 5), { status: 0, direction: WalkerDirection.bottom });
  assert.deepEqual(unitTargetDirection(0, 0, 5, 5), { status: 0, direction: WalkerDirection.bottomRight });
});

test("projectileAngle is a byte, zero for the same tile, and differs between opposite targets", () => {
  assert.equal(projectileAngle(4, 4, 4, 4), 0);
  const north = projectileAngle(0, 0, 0, -9);
  const south = projectileAngle(0, 0, 0, 9);
  assert.ok(Number.isInteger(north) && north >= 0 && north < 256);
  assert.notEqual(north, south);
  /* The half turn follows the sign of the horizontal delta (the native status of the x compare), so the eight
     neighbours give eight distinct bytes that turn round the circle. */
  const ring = [[1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1], [0, -1], [1, -1]].map(([x, y]) => projectileAngle(0, 0, x, y));
  assert.deepEqual(ring, [28, 31, 4, 8, 12, 15, 19, 24]);
});

test("setCrossCountry picks the major axis and advances towards the target", () => {
  const walker = { crossCountryX: 7, crossCountryY: 7 };
  setCrossCountry(walker, 7, 7, 37, 22, false);
  assert.equal(walker.crossCountrySetup.axis, 1);
  assert.equal(walker.crossCountrySetup.deltaX, 30);
  assert.equal(walker.crossCountrySetup.deltaY, 15);
  const arrived = crossCountryAdvance(walker, 4);
  assert.equal(arrived, 0);
  assert.equal(walker.crossCountryX, 11);
  assert.equal(walker.x, 0);
});

test("projectilePathClear is clear on open ground and blocked by a tree on the path", () => {
  const state = makeState();
  assert.equal(projectilePathClear(state, 0, 0, 6, 0), 1);
  state.grids.terrain[gridOffsetOf(state, 3, 0)] = 1;
  assert.equal(projectilePathClear(state, 0, 0, 6, 0), 0);
});

test("findNearestUnassigned skips targeted soldiers and falls back to any soldier", () => {
  const state = makeState();
  const shooter = placeWalker(state, 46, 10, 10);
  const far = placeWalker(state, 11, 15, 10);
  placeWalker(state, 11, 12, 10, { targetedByWalkerId: 9 });
  assert.equal(findNearestUnassigned(state, state.walkers[shooter]), far);
  state.walkers[far].targetedByWalkerId = 9;
  assert.equal(findNearestUnassigned(state, state.walkers[shooter]), far);
});

test("findRangedTarget picks a player soldier in range over a clear path, and nothing out of range", () => {
  const state = makeState({ city: { soldiers: 0 } });
  const archer = placeWalker(state, 46, 10, 10);
  placeWalker(state, 11, 13, 10);
  assert.deepEqual(findRangedTarget(state, state.walkers[archer], 8), { x: 13, y: 10 });
  assert.equal(findRangedTarget(state, state.walkers[archer], 2), null);
});

test("createProjectile launches a spear with its shooter, damage and cross-country setup", () => {
  const state = makeState();
  const shooter = placeWalker(state, 46, 5, 5);
  const hooks = createProjectileHooks();
  const id = hooks.projectileCreate(state, state.walkers[shooter], 5, 5, 9, 5);
  const spear = state.walkers[id];
  assert.equal(spear.type, ProjectileType.spear);
  assert.equal(spear.ownerWalkerId, shooter);
  assert.equal(spear.missileDamage, 10);
  assert.equal(spear.crossCountrySetup.axis, 1);
  assert.equal(spear.state, WalkerState.Alive);
});

test("a spear that reaches a soldier on its tile damages it and flags the formation", () => {
  const state = makeState();
  const shooter = placeWalker(state, 46, 5, 5);
  const victim = placeWalker(state, 12, 5, 5);
  const id = createProjectile(state, shooter, 5, 5, 5 + 3, 5, ProjectileType.spear);
  state.walkers[id].crossCountryX = 5 * 15 + 7;
  updateWalkers(state);
  assert.equal(state.walkers[victim].damage, 10);
  assert.notEqual(state.walkers[id].state, WalkerState.Alive);
  assert.equal(state.formations[1].missileAttackTimeout, 6);
});

test("an enemy arrow (type 59) on the tile of a player soldier hits it and flags the formation", () => {
  const state = makeState();
  state.walkerTypes[59] = { missileAttack: 10, missileDefense: 0, maximumDamage: 0 };
  const victim = placeWalker(state, 12, 5, 5);
  const arrow = placeWalker(state, 59, 5, 5, { ownerWalkerId: 0, progressOnTile: 0 });
  updateWalkers(state);
  assert.equal(state.walkers[victim].damage, 10);
  assert.notEqual(state.walkers[arrow].state, WalkerState.Alive);
  assert.equal(state.formations[1].missileAttackTimeout, 6);
  assert.equal(state.imageDirection, state.walkers[arrow].direction);
});

test("sheet, dying and volley images use the native offsets", () => {
  assert.equal(fightSoldierImage(14, 2, 300), 310);
  assert.equal(dyingSoldierImage(6, 500), 503);
  assert.equal(volleySoldierImage(10, 1, 200), 233);
  assert.equal(sheetArcherImage({ direction: 2, actionState: 11, animationFrame: 3 }, 5, 1000), 1029);
  assert.equal(sheetArcherImage({ direction: 2, actionState: 4, animationFrame: 0, waitTicks: 0 }, 5, 1000), 1144);
  assert.equal(sheetArcherImage({ direction: 2, actionState: 9, animationFrame: 0, combatDelay: 4 }, 5, 1000), 1117);
  assert.equal(sheetHeavyInfantryImage({ direction: 2, actionState: 5, animationFrame: 2 }, 3, 1000), 1107);
  assert.equal(sheetHeavyArcherImage({ direction: 2, actionState: 4, waitTicks: 0 }, 5, 1000), 1104);
});

test("a spear takes a transport's hit points by the shooter's attack, and a dead shooter's spear then does nothing", () => {
  const state = makeState({
    walkerTypes: { ...makeState().walkerTypes, 43: { missileAttack: 10, missileDefense: 0, maximumDamage: 100 },
      77: { missileAttack: 0, missileDefense: 0, maximumDamage: 100 } },
    /* The home of the transport: a transport without a working wharf sinks by itself. */
    buildings: [null, { state: 1, buildingType: 0, x: 1, y: 1, size: 1 }],
  });
  const shooter = placeWalker(state, 43, 5, 5);
  const ship = placeWalker(state, 77, 5, 5, {
    hitPoints: 15, maximumHitPoints: 50, formationIndex: 0, buildingId: 1, actionState: SHIP_HOLDING,
  });
  const id = createProjectile(state, shooter, 5, 5, 5 + 3, 5, ProjectileType.spear);
  state.walkers[id].crossCountryX = 5 * 15 + 7;
  updateWalkers(state);
  assert.equal(state.walkers[ship].hitPoints, 5);
  assert.equal(state.walkers[ship].actionState, SHIP_HOLDING);
  /* A shooter that died in this cycle after the spear's slot still has its dead record. */
  const second = createProjectile(state, shooter, 5, 5, 5 + 3, 5, ProjectileType.spear);
  state.walkers[second].crossCountryX = 5 * 15 + 7;
  state.walkers[second].ownerWalkerId = placeWalker(state, 43, 5, 5, { state: WalkerState.Dead });
  updateWalkers(state);
  assert.equal(state.walkers[ship].hitPoints, 5);
});

test("a dead shooter's spear does not hit a transport", () => {
  const state = makeState({
    walkerTypes: { ...makeState().walkerTypes, 43: { missileAttack: 10, missileDefense: 0, maximumDamage: 100 },
      77: { missileAttack: 0, missileDefense: 0, maximumDamage: 100 } },
  });
  const ship = placeWalker(state, 77, 5, 5, { hitPoints: 15, maximumHitPoints: 50, formationIndex: 0 });
  const id = createProjectile(state, 0, 5, 5, 5 + 3, 5, ProjectileType.spear);
  state.walkers[id].ownerWalkerId = placeWalker(state, 43, 5, 5, { state: WalkerState.Dead });
  state.walkers[id].crossCountryX = 5 * 15 + 7;
  updateWalkers(state);
  assert.equal(state.walkers[ship].hitPoints, 15);
});

test("a soldier on a ferry tile is removed (native SoldierRemove)", () => {
  const terrain = new Uint32Array(400 * 400);
  terrain[7] = 65540;
  const walker = { type: 12, state: WalkerState.Alive, gridOffset: 7, formationIndex: 1 };
  updateSoldier({ walkers: [{}, walker], grids: { terrain }, formations: [{}, {}], city: { soldiers: 0 } }, walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(walker.terrainUsage, undefined);
});
