/** Tests of the tower sentry (sim/military/towerSentry.js): patrol, wall check, shooting and the tower spawn. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateTowerSentry, spawnTowerSentry, findUnmarkedTile, SentryAction } from "../js/sim/military/towerSentry.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { TERRAIN_WALL } from "../js/sim/constructionRequirements.js";
const SENTRY_WALKER_TYPE = 42;

const CELLS = 228 * 228;

/**
 * Builds a city with a tower at (20, 20) and a wall along row 20 from column 20 to 40, and one sentry on the tower.
 * @returns {{state: Object, tower: Object, sentry: Object}} the city, the tower and the sentry
 */
function makeCity() {
  const terrain = new Array(CELLS).fill(0);
  const wallRouting = new Int8Array(CELLS).fill(-1);
  for (let x = 20; x <= 40; x += 1) {
    terrain[20 * 228 + x] = TERRAIN_WALL;
    wallRouting[20 * 228 + x] = 0;
  }
  const tower = { id: 1, state: BuildingState.InUse, buildingType: BuildingType.Tower, x: 20, y: 20, size: 2, numWorkers: 5, walkerId: 1, walkerRoamDirection: 2 };
  const sentry = {
    id: 1, state: WalkerState.Alive, type: SENTRY_WALKER_TYPE, buildingId: 1, x: 20, y: 20, gridOffset: 20 * 228 + 20, direction: 0,
    previousDirection: 0, formationIndex: 0, actionState: SentryAction.patrolling, animationFrame: 0, waitTicks: 0, sourceX: 20, sourceY: 20,
    destinationX: 20, destinationY: 20, destinationGridOffset: 0,
  };
  const state = {
    buildings: [{ state: BuildingState.Unused }, tower], walkers: [null, sentry], gridStart: 0, orientation: 0, formations: [{}],
    grids: { terrain, wallRouting }, walkerTypes: { [SENTRY_WALKER_TYPE]: { missileRange: 10, missileDelay: 3 } },
    imageGroupBases: { 93: 1000, 94: 2000, 95: 3000 }, formationTotals: [0, 0, 0, 0],
  };
  return { state, tower, sentry };
}

test("a sentry off the walls dies", () => {
  const { state, sentry } = makeCity();
  state.grids.terrain[sentry.gridOffset] = 0;
  updateTowerSentry(state, sentry);
  assert.equal(sentry.state, WalkerState.Dead);
});

test("a sentry whose tower slot holds another walker dies", () => {
  const { state, sentry, tower } = makeCity();
  tower.walkerId = 0;
  updateTowerSentry(state, sentry);
  assert.equal(sentry.state, WalkerState.Dead);
});

test("a patrolling sentry picks a wall tile after its wait and walks", () => {
  const { state, sentry, tower } = makeCity();
  for (let i = 0; i < 41; i += 1) updateTowerSentry(state, sentry);
  assert.equal(sentry.actionState, SentryAction.walking);
  assert.equal(sentry.destinationY, 20);
  assert.ok(sentry.destinationX > 20);
  assert.equal(tower.walkerRoamDirection, 4);
  assert.equal(sentry.currentHeight, 18);
  assert.equal(sentry.imageId, 1000 + 0 * 8 + 0 + 0);
});

test("findUnmarkedTile scans the square around a tile by radius", () => {
  const { state } = makeCity();
  assert.deepEqual(findUnmarkedTile(state, 28, 22, 1), null);
  assert.deepEqual(findUnmarkedTile(state, 28, 22, 2), { x: 26, y: 20 });
});

test("a sentry shoots a javelin at an enemy in range", () => {
  const { state, sentry } = makeCity();
  state.formationTotals[3] = 1;
  state.walkers.push({ id: 2, state: WalkerState.Alive, type: 43, x: 20, y: 26, actionState: 0, formationIndex: 0, gridOffset: 26 * 228 + 20 });
  state.projectileCount = 0;
  sentry.waitTicksNextTarget = 39;
  updateTowerSentry(state, sentry);
  assert.equal(sentry.actionState, SentryAction.shooting);
});

test("the tower spawn asks the recruiter for a sentry only without one", () => {
  const { state, tower } = makeCity();
  spawnTowerSentry(state, tower, true);
  assert.equal(state.soldiersAvailable, undefined);
  tower.walkerId = 0;
  spawnTowerSentry(state, tower, true);
  assert.equal(state.soldiersAvailable, 2);
});
