// Tests for the player legion update (legionUpdate in js/sim/military/armyUpdate.js, native FormationLegionUpdate):
// the timers, the fight flag, the mop-up and the retreat of the members.
import { test } from "node:test";
import assert from "node:assert/strict";
import { healRestingSoldiers, legionUpdate, setLegionMaximumWalkers, updateFormationDirections } from "../js/sim/military/armyUpdate.js";
import { SoldierAction } from "../js/sim/military/soldiers.js";
import { WalkerAction } from "../js/sim/military/combat.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { LEGION_WALKER_COUNT } from "../js/sim/military/formations.js";

const NO_THREATS = Object.freeze({ enemies: 0, rioters: 0, attackingNatives: 0, enemyFormations: 0 });

/**
 * Builds a legion (formation 1) with the given members and a state with the walker records.
 * @param {Object} legion overrides of the legion record
 * @param {Object[]} walkers walker records, at ids 1 and up
 * @returns {{formations: Object[], walkers: Object[], detached: Object[], soldierHooks: Object}} city state
 */
function legionState(legion, walkers) {
  const memberIds = Array.from({ length: LEGION_WALKER_COUNT }, (_, i) => (i < walkers.length ? i + 1 : 0));
  const state = {
    formations: [null, { state: 1, isLegion: 1, memberIds, layout: FormationLayout.Column, previousLayout: 3,
      cursedBySeth: 0, missileFired: 0, missileAttackTimeout: 0, recentFight: 0, monthsLowMorale: 0,
      monthsVeryLowMorale: 0, ...legion }],
    walkers: [null, ...walkers],
    detached: [],
  };
  state.soldierHooks = { detachSlot: (_s, walker) => { state.detached.push(walker); } };
  return state;
}

test("the timers count down and a fighting member keeps the recent fight running", () => {
  const state = legionState({ cursedBySeth: 2, recentFight: 1 },
    [{ actionState: WalkerAction.fighting }, { actionState: 0 }]);
  legionUpdate(state, { ...NO_THREATS, enemies: 1 });
  assert.equal(state.formations[1].cursedBySeth, 1);
  assert.equal(state.formations[1].recentFight, 6);
});

test("with no enemies the fight and missile timers are cleared", () => {
  const state = legionState({ missileFired: 3, missileAttackTimeout: 4, recentFight: 5 }, [{ actionState: 0 }]);
  legionUpdate(state, NO_THREATS);
  assert.equal(state.formations[1].missileFired, 0);
  assert.equal(state.formations[1].missileAttackTimeout, 0);
  assert.equal(state.formations[1].recentFight, 0);
});

test("a mop-up with nothing left to mop up returns to the previous layout", () => {
  const state = legionState({ layout: FormationLayout.MopUp, previousLayout: 3 }, [{ actionState: 0 }]);
  legionUpdate(state, NO_THREATS);
  assert.equal(state.formations[1].layout, 3);
  assert.equal(state.walkers[1].actionState, 0);
});

test("a mop-up with threats sends the members that are not fighting or dying to mop up", () => {
  const state = legionState({ layout: FormationLayout.MopUp },
    [{ actionState: WalkerAction.fighting }, { actionState: 0 }, { actionState: WalkerAction.dying }]);
  legionUpdate(state, { ...NO_THREATS, rioters: 2 });
  assert.equal(state.formations[1].layout, FormationLayout.MopUp);
  assert.equal(state.walkers[1].actionState, WalkerAction.fighting);
  assert.equal(state.walkers[2].actionState, SoldierAction.moppingUp);
  assert.equal(state.walkers[3].actionState, WalkerAction.dying);
});

test("a legion with low morale retreats its idle members and detaches them from their slot", () => {
  const state = legionState({ monthsLowMorale: 1 },
    [{ actionState: WalkerAction.fighting }, { actionState: SoldierAction.atRest }, { actionState: SoldierAction.retreating }]);
  legionUpdate(state, NO_THREATS);
  assert.equal(state.walkers[1].actionState, WalkerAction.fighting);
  assert.equal(state.walkers[2].actionState, SoldierAction.retreating);
  assert.equal(state.walkers[3].actionState, SoldierAction.retreating);
  assert.deepEqual(state.detached, [state.walkers[2]]);
});

test("records that are not player legions are left alone", () => {
  const state = legionState({ isLegion: 0, cursedBySeth: 2 }, [{ actionState: 0 }]);
  legionUpdate(state, NO_THREATS);
  assert.equal(state.formations[1].cursedBySeth, 2);
});

test("the facing pass follows the movement and the layout, and keeps the place", () => {
  const f = { state: 1, isLegion: 1, herdKind: 0, x: 5, y: 9, previousX: 3, previousY: 8, directionDelay: 0, missileFired: 0,
    layout: FormationLayout.Column, direction: 0, memberIds: [0] };
  const state = { formations: [null, f], walkers: [null] };
  updateFormationDirections(state);
  assert.deepEqual([f.direction, f.previousX, f.previousY], [2, 5, 9]);
  Object.assign(f, { layout: FormationLayout.TightLine, y: 4, x: 1 });
  updateFormationDirections(state);
  assert.equal(f.direction, 0);
  Object.assign(f, { layout: FormationLayout.MopUp, y: 20 });
  updateFormationDirections(state);
  assert.equal(f.direction, 0);
});

test("legions get sixteen places and only soldiers at rest heal", () => {
  const formations = [null, { state: 1, isLegion: 1, maximumWalkers: 0 }, { state: 1, isLegion: 0, maximumWalkers: 3 }];
  setLegionMaximumWalkers(formations);
  assert.deepEqual([formations[1].maximumWalkers, formations[2].maximumWalkers], [16, 3]);
  const walkers = [null, { state: 1, type: 11, actionState: SoldierAction.atRest, damage: 4 },
    { state: 1, type: 11, actionState: SoldierAction.deployed, damage: 4 }, { state: 1, type: 11, actionState: SoldierAction.atRest, damage: 0 }];
  healRestingSoldiers({ walkers });
  assert.deepEqual(walkers.slice(1).map((w) => w.damage), [3, 4, 0]);
});
