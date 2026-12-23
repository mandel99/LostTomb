import test from "node:test";
import assert from "node:assert/strict";
import { legionOrderButton, legionOrderToggle, repeatLegionOrder, LegionOrderButton, LegionSidebarUpdate } from "../js/sim/military/legionOrders.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { SOLDIER_TYPES, SoldierAction } from "../js/sim/military/soldiers.js";

/** Builds a state with one legion of the given soldier type and one member. */
function stateWith(walkerType, extra = {}) {
  const formation = {
    walkerType, memberIds: [1, 0], layout: FormationLayout.TightLine, previousLayout: 0, resumeLayout: 0, moveOrderActive: 0,
    requestEventId: -1, monthsLowMorale: 0, monthsVeryLowMorale: 0, layoutToggled: 0, targetFormationId: 5, morale: 50,
    hasMilitaryTraining: 0, enemyType: 0, ...extra,
  };
  return { formations: [{}, formation], walkers: [{}, { actionState: SoldierAction.deployed, x: 4, y: 6, animationFrame: 3 }], currentWalkerId: 1 };
}

test("the loose line button gives infantry the loose or the turned loose line", () => {
  const state = stateWith(SOLDIER_TYPES.infantry);
  legionOrderButton(state, 1, LegionOrderButton.looseLine);
  assert.equal(state.formations[1].layout, FormationLayout.LooseLine);
  state.formations[1].layoutToggled = 1;
  legionOrderButton(state, 1, LegionOrderButton.looseLine);
  assert.equal(state.formations[1].layout, FormationLayout.LooseLineTurned);
  assert.equal(state.formations[1].targetFormationId, -1);
  assert.equal(state.activeFormationId, 1);
});

test("the loose line button puts charioteers in the column and remembers the layout", () => {
  const state = stateWith(SOLDIER_TYPES.charioteer);
  const code = legionOrderButton(state, 1, LegionOrderButton.looseLine);
  assert.equal(state.formations[1].layout, FormationLayout.Column);
  assert.equal(state.formations[1].resumeLayout, FormationLayout.TightLine);
  assert.equal(code, LegionSidebarUpdate.column);
});

test("mop-up keeps the previous layout, and a pending request blocks every order", () => {
  const state = stateWith(SOLDIER_TYPES.archer);
  assert.equal(legionOrderButton(state, 1, LegionOrderButton.mopUp), LegionSidebarUpdate.mopUp);
  assert.equal(state.formations[1].previousLayout, FormationLayout.TightLine);
  state.formations[1].requestEventId = 2;
  assert.equal(legionOrderButton(state, 1, LegionOrderButton.charge), null);
  assert.equal(state.formations[1].layout, FormationLayout.MopUp);
});

test("an order stops a charging chariot company", () => {
  const state = stateWith(SOLDIER_TYPES.charioteer);
  state.walkers[1].actionState = SoldierAction.charging;
  legionOrderButton(state, 1, LegionOrderButton.tightLine);
  assert.equal(state.walkers[1].actionState, SoldierAction.deployed);
  assert.equal(state.walkers[1].marchLastX, 4);
  assert.equal(state.walkers[1].animationFrame, 0);
  assert.equal(state.formations[1].layout, FormationLayout.TightLine);
});

test("the turned line flag flips at once and the layout follows with the repeated order", () => {
  const formation = { requestEventId: -1, layoutToggled: 0, layout: FormationLayout.TightLine, walkerType: 12, memberIds: [0],
    moveOrderActive: 0 };
  const state = { formations: [null, formation], walkers: [null] };
  assert.equal(legionOrderToggle(state, 1), true);
  assert.deepEqual([formation.layoutToggled, formation.layout], [1, FormationLayout.TightLine]);
  repeatLegionOrder(state, 1);
  assert.equal(formation.layout, FormationLayout.TightLineTurned);
  legionOrderToggle(state, 1, { repeatOrder: true });
  assert.deepEqual([formation.layoutToggled, formation.layout], [0, FormationLayout.TightLine]);
  state.gamePaused = true;
  assert.equal(legionOrderToggle(state, 1), false);
});
