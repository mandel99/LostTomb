// Tests for the combat set-up of a new warship (js/sim/shipwrightBoats.js boatInitCombat, native WalkerInitCombat fields).
import { test } from "node:test";
import assert from "node:assert/strict";
import { boatInitCombat } from "../js/sim/shipwrightBoats.js";

test("a new warship takes its hit points, speed and frame timing from its type model", () => {
  const state = { walkers: [null, { type: 3, hunterBuildingId: 7, hasLegionAboard: 1, marchTilesMoved: 4 }],
    walkerTypes: { 3: { maximumDamage: 80, speed: 2, fastRunTileLimit: 12, modelColumnM: 5, modelColumnN: 6, attack: 10 } } };
  boatInitCombat(state, 1);
  const w = state.walkers[1];
  assert.equal(w.hitPoints, 80);
  assert.equal(w.maximumHitPoints, 80);
  assert.equal(w.movementSpeed, 2);
  assert.equal(w.fastRunTileLimit, 12);
  assert.equal(w.framesPerImage, 5);
  assert.equal(w.frameTick, 6);
  assert.equal(w.combatAttack, 10);
  assert.equal(w.combatAttackBonus, 2);
  assert.equal(w.hunterBuildingId, 0);
  assert.equal(w.hasLegionAboard, 0);
  assert.equal(w.marchTilesMoved, 0);
  assert.equal(w.movementPhase, 0);
});
