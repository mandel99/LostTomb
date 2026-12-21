// Tests for the military wiring of the city tick (simulationTick.js): the phase 5 monthly morale, the legion threats,
// the live morale of the day step and the fort recruit types of the walker generation.
import { test } from "node:test";
import assert from "node:assert/strict";
import { stepArmies, updateFortRecruitTypes } from "../js/sim/simulationTick.js";
import { updateMoraleLive } from "../js/sim/military/formationMorale.js";
import { LegionRecruit } from "../js/sim/military/recruitment.js";
import { SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/**
 * Builds a player legion record with the fields the military passes read.
 * @param {Object} over field overrides
 * @returns {Object} formation record
 */
function legion(over = {}) {
  return {
    state: BuildingState.InUse, herdKind: 0, isLegion: 1, isAtFort: 0, requestEventId: -1, morale: 50,
    monthsLowMorale: 0, monthsVeryLowMorale: 0, monthsFromHome: 0, recentFight: 0, layout: FormationLayout.Column,
    previousLayout: FormationLayout.TightLine, walkerType: SOLDIER_TYPES.infantry, enemyType: 0,
    hasMilitaryTraining: 0, memberCount: 3, maximumWalkers: 6, memberIds: [1, 2, 3], strength: 50, buildingId: 1,
    recruitType: 0, shipWalkerId: 0, cursedBySeth: 0, ...over,
  };
}

/**
 * Builds a minimal city state for the military steps.
 * @param {Object[]} formations formation records, index 0 unused
 * @returns {Object} state with formations, walkers, buildings and city threat fields
 */
function stateWith(formations) {
  return {
    formations, walkers: [], buildings: [], city: { enemiesInCity: 0, rioters: 0, attackingNatives: 0 },
  };
}

test("phase 5 runs the monthly morale, phase 29 does not", () => {
  const formations = [null, legion({ morale: 15 })];
  const state = stateWith(formations);
  // The recount of every army step rebuilds the roster from the walkers, so the three members exist as living soldiers.
  state.walkers = [null, ...[1, 2, 3].map(() => ({ type: SOLDIER_TYPES.infantry, state: 1, actionState: 0, damage: 0, formationIndex: 1, direction: 0 }))];
  stepArmies(state, 1);
  assert.equal(formations[1].monthsVeryLowMorale, 0);
  stepArmies(state, 0);
  assert.ok(formations[1].morale < 15);
  assert.equal(formations[1].monthsVeryLowMorale, 1);
});

test("the live morale pass lowers a legion away from its fort after the grace months", () => {
  const formations = [null, legion({ morale: 50, monthsFromHome: 3 })];
  updateMoraleLive(formations);
  assert.equal(formations[1].monthsFromHome, 4);
  assert.ok(formations[1].morale < 50);
});

test("the fight timer clears without enemies and counts down with an enemy in the city", () => {
  const formations = [null, legion({ recentFight: 4 })];
  const state = stateWith(formations);
  stepArmies(state, 1);
  assert.equal(formations[1].recentFight, 0);
  state.city.enemiesInCity = 1;
  formations[1].recentFight = 4;
  stepArmies(state, 1);
  assert.equal(formations[1].recentFight, 3);
});

test("a fort sets the recruit type of its legion when the legion is at the fort", () => {
  const formations = [null, legion({ isAtFort: 1 })];
  const state = stateWith(formations);
  state.buildings = [null, { buildingType: BuildingType.Fort, formationIndex: 1, subtype: SOLDIER_TYPES.archer }];
  updateFortRecruitTypes(state);
  assert.equal(formations[1].recruitType, LegionRecruit.Archers);
});

test("a fort does not recruit for a legion away from the fort", () => {
  const formations = [null, legion({ isAtFort: 0, recruitType: LegionRecruit.Infantry })];
  const state = stateWith(formations);
  state.buildings = [null, { buildingType: BuildingType.Fort, formationIndex: 1, subtype: SOLDIER_TYPES.archer }];
  updateFortRecruitTypes(state);
  assert.equal(formations[1].recruitType, LegionRecruit.None);
});
