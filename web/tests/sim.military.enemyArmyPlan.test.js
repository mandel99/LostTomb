// Tests for the planning and update of invading companies (military/enemyArmyPlan.js, ArmyUpdate.c PlanArmy and UpdateEnemy).
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateEnemyArmies, setEnemyTargetBuilding, maximumSoldierStrength, resetEnemyWalkers } from "../js/sim/military/enemyArmyPlan.js";
import { weightedDistancesFrom } from "../js/sim/routeSearch.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";

const GRID = 228;
const SIDE = 60;

/**
 * Builds a small open map with one invasion event, one invading company of three walkers at (5, 5) and one target building.
 * @param {Object} over state overrides
 * @returns {Object} city state
 */
function planState(over = {}) {
  const cells = GRID * GRID;
  const walkers = [null];
  for (let id = 1; id <= 3; id += 1) {
    walkers.push({ id, state: WalkerState.Alive, type: 44, x: 5, y: 5, actionState: 9, waitTicks: 0, opponentId: 0 });
  }
  const formations = [null];
  for (let id = 1; id < 50; id += 1) {
    formations.push({
      state: BuildingState.Unused, isLegion: 0, herdKind: 0, memberIds: new Array(16).fill(0), memberCount: 0, x: 0, y: 0,
      destinationX: 0, destinationY: 0, destinationBuildingId: 0, layout: FormationLayout.TightLine, orientation: 0,
      attackType: 0, walkerType: 44, invasionEventId: 0, monthsLowMorale: 0, monthsVeryLowMorale: 0, ticksWithoutTarget: 0,
      waitTicks: 0, missileFired: 0, missileAttackTimeout: 0, missileAttackFormationId: 0, recentFight: 0, enemyLegionIndex: 0,
      durationAdvance: 0, durationRegroup: 0, durationHalt: 0,
    });
  }
  Object.assign(formations[10], { state: BuildingState.InUse, memberIds: [1, 2, 3, ...new Array(13).fill(0)], memberCount: 3, x: 5, y: 5 });
  const buildings = [null];
  for (let id = 1; id < 3; id += 1) buildings.push({ state: BuildingState.Unused });
  buildings[1] = { state: BuildingState.InUse, buildingType: 71, x: 30, y: 20, gridOffset: 20 * GRID + 30 };
  return {
    grids: { terrain: new Uint32Array(cells), noncitizenRouting: new Int8Array(cells).fill(-1), buildingIds: new Uint16Array(cells) },
    mapWidth: SIDE, mapHeight: SIDE, mapOrigin: 0, walkers, formations, buildings, city: { soldiers: 5 },
    formationTotals: [0, 0, 0, 3], soldierStrength: new Uint8Array(51984),
    scenarioEvents: [{ type: 2, invasionFirstFormationId: 0, invasionFormationCount: 0, invasionIgnoreSoldiers: 0 }],
    ...over,
  };
}

/**
 * Opens a square of the map in the noncitizen routing grid.
 * @param {Object} state city state
 * @returns {void}
 */
function openMap(state) {
  for (let y = 0; y < SIDE; y += 1) for (let x = 0; x < SIDE; x += 1) state.grids.noncitizenRouting[y * GRID + x] = 0;
}

test("the first company plans the army destination at the nearest listed building", () => {
  const state = planState();
  openMap(state);
  updateEnemyArmies(state);
  const f = state.formations[10];
  const event = state.scenarioEvents[0];
  assert.equal(event.invasionFirstFormationId, 10);
  assert.deepEqual([event.invasionHomeX, event.invasionHomeY], [5, 5]);
  assert.deepEqual([event.invasionDestinationX, event.invasionDestinationY, event.invasionDestinationBuildingId], [30, 20, 1]);
  assert.equal(f.destinationBuildingId, 1);
  assert.equal(event.invasionFormationCount, 1);
  assert.equal(f.waitTicks, 1);
});

test("a storage yard target is entered one column east with the next building id", () => {
  const state = planState();
  openMap(state);
  state.buildings[1].buildingType = 72;
  assert.equal(setEnemyTargetBuilding(state, 10), true);
  const f = state.formations[10];
  assert.deepEqual([f.destinationX, f.destinationY, f.destinationBuildingId], [31, 20, 2]);
});

test("a company that finds no target loses its morale after forty-nine ticks", () => {
  const state = planState();
  state.buildings[1].buildingType = 5;
  openMap(state);
  for (let tick = 0; tick < 49; tick += 1) updateEnemyArmies(state);
  assert.equal(state.formations[10].ticksWithoutTarget, 49);
  assert.equal(state.formations[10].monthsLowMorale, 1);
  updateEnemyArmies(state);
  assert.ok(state.walkers.slice(1).every((w) => w.actionState === 3));
});

test("Roman soldier strength near the company becomes the army destination", () => {
  const state = planState();
  openMap(state);
  state.soldierStrength[8 * GRID + 9] = 4;
  updateEnemyArmies(state);
  const event = state.scenarioEvents[0];
  assert.deepEqual([event.invasionDestinationX, event.invasionDestinationY, event.invasionDestinationBuildingId], [9, 8, 0]);
});

test("the strongest reached tile wins and ties keep the first in row order", () => {
  const state = planState();
  openMap(state);
  const reach = weightedDistancesFrom(state.grids, 5 * GRID + 5, 100000, state);
  state.soldierStrength[6 * GRID + 7] = 3;
  state.soldierStrength[6 * GRID + 9] = 3;
  state.soldierStrength[9 * GRID + 5] = 2;
  assert.deepEqual(maximumSoldierStrength(state, reach, 5, 5, 16), { x: 7, y: 6 });
  assert.equal(maximumSoldierStrength(state, reach, 50, 50, 2), null);
});

test("an army that outnumbers the player ignores the Roman soldiers", () => {
  const state = planState({ formationTotals: [1, 0, 5, 3] });
  openMap(state);
  state.soldierStrength[8 * GRID + 9] = 4;
  updateEnemyArmies(state);
  assert.equal(state.scenarioEvents[0].invasionIgnoreSoldiers, 1);
  assert.equal(state.scenarioEvents[0].invasionDestinationBuildingId, 1);
});

test("without enemy figures the soldiers are no longer ignored and nothing runs", () => {
  const state = planState({ formationTotals: [0, 0, 0, 0] });
  state.scenarioEvents[0].invasionIgnoreSoldiers = 1;
  updateEnemyArmies(state);
  assert.equal(state.scenarioEvents[0].invasionIgnoreSoldiers, 0);
  assert.equal(state.formations[10].waitTicks, 0);
});

test("a company walks to its regroup spot while it waits", () => {
  const state = planState();
  openMap(state);
  updateEnemyArmies(state);
  const f = state.formations[10];
  assert.equal(f.durationAdvance, 4);
  assert.ok(f.destinationX !== 30 || f.destinationY !== 20);
});

test("resetEnemyWalkers regroups every member that does not fight or lie dead", () => {
  const state = planState();
  state.walkers[1].actionState = 11;
  state.walkers[2].actionState = 5;
  state.walkers[3].actionState = 4;
  state.walkers[1].waitTicks = 30;
  resetEnemyWalkers(state, 10);
  assert.deepEqual(state.walkers.slice(1).map((w) => w.actionState), [9, 5, 4]);
  assert.equal(state.walkers[1].waitTicks, 0);
});
