// Tests for the Abu Simbel and Caesareum completion percent (seededProgressPercent), the Caesareum spot callback
// (a walker holding a spot of another stage ends its work) and the guild line of the info page (guildLineEntry).
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { seededProgressPercent, seededSpotTick, SeededWalkerType } from "../js/sim/seededMonumentWork.js";
import { guildLineEntry, SEEDED_PAGE } from "../js/ui/buildingInfo/pages/seededMonumentPage.js";

test("Abu Simbel percent scales its 56 stages and is 100 when complete", () => {
  const root = (abuSimbelStage) => ({ buildingType: BuildingType.AbuSimbel, abuSimbelStage });
  assert.equal(seededProgressPercent(root(0)), 0);
  assert.equal(seededProgressPercent(root(28)), 50);
  assert.equal(seededProgressPercent(root(14)), 25);
  assert.equal(seededProgressPercent(root(1)), 1);
  assert.equal(seededProgressPercent(root(56)), 100);
});

test("Caesareum percent is five per stage plus five, and 100 when complete", () => {
  const root = (monumentStage) => ({ buildingType: BuildingType.Caesareum, monumentStage });
  assert.equal(seededProgressPercent(root(0)), 5);
  assert.equal(seededProgressPercent(root(3)), 20);
  assert.equal(seededProgressPercent(root(18)), 95);
  assert.equal(seededProgressPercent(root(19)), 100);
});

test("Caesareum walker holding a spot of another stage ends its work", () => {
  const spot = { walkerId: 7, walkerAction: 0, workRemaining: 5, mode: 0 };
  const bindings = [{ spot, tag: 1, aux: SeededWalkerType.stoneMason, initialWorkRemaining: 5 }];
  const buildings = [null, { buildingType: BuildingType.Caesareum, state: BuildingState.InUse, monumentStage: 0 }];
  const walker = { id: 7, type: SeededWalkerType.stoneMason, actionState: 3 };
  assert.equal(seededSpotTick({ buildings }, 1, bindings, walker), false);
  assert.equal(walker.actionState, 0);
  assert.equal(spot.workRemaining, 5);
});

test("Caesareum walker on a spot of the current stage works one step", () => {
  const spot = { walkerId: 7, walkerAction: 0, workRemaining: 5, mode: 0 };
  const bindings = [{ spot, tag: 0, aux: SeededWalkerType.stoneMason, initialWorkRemaining: 5 }];
  const buildings = [null, { buildingType: BuildingType.Caesareum, state: BuildingState.InUse, monumentStage: 0 }];
  const walker = { id: 7, type: SeededWalkerType.stoneMason, actionState: 3 };
  assert.equal(seededSpotTick({ buildings }, 1, bindings, walker), true);
  assert.equal(spot.workRemaining, 4);
});

test("guild line names a missing guild first, then a guild that does not come", () => {
  const buildings = [null];
  const need = { stonemasonsWanted: true, carpentersWanted: false, stonemasons: 0, carpenters: 0 };
  const active = [];
  assert.equal(guildLineEntry(buildings, need, active), SEEDED_PAGE.noStonemasons);
  buildings.push({ state: BuildingState.InUse, buildingType: BuildingType.StonemasonsGuild, numWorkers: 0 });
  assert.equal(guildLineEntry(buildings, need, active), SEEDED_PAGE.stonemasonsNotComing);
  active[BuildingType.StonemasonsGuild] = 1;
  assert.equal(guildLineEntry(buildings, need, active), 0);
});
