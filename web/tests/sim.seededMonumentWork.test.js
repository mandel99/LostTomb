// Tests for the Abu Simbel and Caesareum work (js/sim/seededMonumentWork.js): the stage table and the part stages of
// Abu Simbel, the Caesareum stage count, the spot walker's work steps and stage advance, the free-spot search and the
// per-tick spawn and end of spot walkers.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { createMonumentRegistry } from "../js/sim/monumentRegistry.js";
import {
  ABU_SIMBEL_COMPLETE, ABU_SIMBEL_PARTS, ABU_SIMBEL_STAGE_TABLE, CAESAREUM_COMPLETE, SeededWalkerType,
  abuSimbelAdvanceStage, caesareumAdvanceStage, checkSeededStageDone, seededHasFreeSpot, seededSpotTick, stepSeededWork,
} from "../js/sim/seededMonumentWork.js";

/** Grid side of the map (228 tiles), the size of the road search grid. */
const GRID_SIDE = 228;
const ROOT = 1;
const HOME = 40;
const CARPENTER = SeededWalkerType.carpenter;
const STONEMASON = SeededWalkerType.stoneMason;

/**
 * Builds a city with an in-use seeded monument whose parts are ids ROOT to ROOT + count - 1, and a carpenters' guild.
 * @param {number} buildingType BuildingType value, AbuSimbel or Caesareum
 * @param {number} count part count of the monument
 * @returns {Object} city state with buildings, walkers and the monument registry
 */
function makeCity(buildingType, count) {
  const buildings = [null];
  for (let k = 0; k < count; k++) {
    buildings.push({ id: ROOT + k, state: BuildingState.InUse, buildingType, subtype: k, abuSimbelStage: 0, monumentStage: 0,
      complexProgressFlags: 0, x: 10 + k, y: 10 });
  }
  while (buildings.length < HOME) buildings.push({ state: BuildingState.Unused });
  buildings.push({ id: HOME, state: BuildingState.InUse, buildingType: BuildingType.CarpentersGuild, x: 5, y: 5,
    roadAccessX: 5, roadAccessY: 6, seededWalkerId: 0 });
  const state = { buildings, walkers: [], grids: null, gridStart: 0, random: { seed: 1 }, scripts: [] };
  state.monumentAnimation = createMonumentRegistry(state);
  return state;
}

/**
 * Starts every Abu Simbel spot at its scene table work, as the tick does the first time it sees the monument.
 * @param {Object} state city state with the monument registry
 * @returns {void}
 */
function startSpots(state) {
  for (const b of state.monumentAnimation.abuSimbel) b.spot.workRemaining = b.initialWorkRemaining;
}

/**
 * Builds a spot walker of the given type bound to the monument root.
 * @param {number} id walker id
 * @param {number} type walker type id
 * @returns {Object} walker record
 */
function spotWalker(id, type) {
  return { id, type, state: WalkerState.Alive, buildingId: HOME, actionState: 0, seededRoot: ROOT, isGhost: 0 };
}

test("the Abu Simbel stage table has 56 rows and completes at 56 stages", () => {
  assert.equal(ABU_SIMBEL_STAGE_TABLE.length, ABU_SIMBEL_COMPLETE);
  assert.deepEqual(ABU_SIMBEL_STAGE_TABLE[0], [3, 0, 0, 1]);
  assert.deepEqual(ABU_SIMBEL_STAGE_TABLE[12], [4, 1, 1, 1]);
});

test("an Abu Simbel stage row with select 0 records a built part, then every part moves on one stage", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  assert.equal(abuSimbelAdvanceStage(state.buildings, ROOT), true);
  assert.equal(state.buildings[ROOT].abuSimbelBuiltParts[0], true);
  for (let k = 0; k < ABU_SIMBEL_PARTS; k++) assert.equal(state.buildings[ROOT + k].abuSimbelStage, 1);
});

test("an Abu Simbel stage row with select 1 sets the stage of one offset part", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  state.buildings[ROOT].abuSimbelStage = 12;
  abuSimbelAdvanceStage(state.buildings, ROOT);
  assert.equal(state.buildings[ROOT + 14].monumentStage, 1);
  assert.equal(state.buildings[ROOT + 1].abuSimbelStage, 13);
});

test("Abu Simbel does not advance past its completed stage", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  state.buildings[ROOT].abuSimbelStage = ABU_SIMBEL_COMPLETE;
  assert.equal(abuSimbelAdvanceStage(state.buildings, ROOT), false);
});

test("Caesareum counts its stages and sets the work-complete flag at the last one", () => {
  const state = makeCity(BuildingType.Caesareum, 9);
  state.buildings[ROOT].monumentStage = CAESAREUM_COMPLETE - 1;
  assert.equal(caesareumAdvanceStage(state.buildings, ROOT), true);
  assert.equal(state.buildings[ROOT].monumentStage, CAESAREUM_COMPLETE);
  assert.equal(state.buildings[ROOT].complexProgressFlags & 1, 1);
  assert.equal(caesareumAdvanceStage(state.buildings, ROOT), false);
});

test("a carpenter works the stage's spot, and the stage advances when that spot is done", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  const walker = spotWalker(5, CARPENTER);
  state.walkers[5] = walker;
  startSpots(state);
  const bindings = state.monumentAnimation.abuSimbel;
  const binding = bindings.find((b) => b.tag === 0);
  const context = { buildings: state.buildings, walkers: state.walkers, scripts: [], random: { seed: 1 } };
  assert.equal(seededSpotTick(context, ROOT, bindings, walker), true);
  assert.equal(binding.spot.walkerId, 5);
  assert.equal(binding.spot.workRemaining, binding.initialWorkRemaining - 1);
  binding.spot.workRemaining = 1;
  assert.equal(seededSpotTick(context, ROOT, bindings, walker), true);
  assert.equal(state.buildings[ROOT].abuSimbelStage, 1);
  assert.equal(walker.actionState, 0);
  assert.equal(binding.spot.mode, 3);
});

test("a stonemason finds no spot at stage 0, where the spot is bound to carpenters", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  startSpots(state);
  const bindings = state.monumentAnimation.abuSimbel;
  assert.equal(seededHasFreeSpot(state.buildings, ROOT, bindings, CARPENTER), true);
  assert.equal(seededHasFreeSpot(state.buildings, ROOT, bindings, STONEMASON), false);
  const walker = spotWalker(6, STONEMASON);
  const context = { buildings: state.buildings, walkers: state.walkers, scripts: [], random: { seed: 1 } };
  assert.equal(seededSpotTick(context, ROOT, bindings, walker), false);
  assert.equal(walker.actionState, 0);
});

test("a stage does not advance while one of its spots still has work", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  startSpots(state);
  assert.equal(checkSeededStageDone(state.buildings, ROOT, state.monumentAnimation.abuSimbel), false);
  assert.equal(state.buildings[ROOT].abuSimbelStage, 0);
});

test("the tick starts the spots once and ends a spot walker when its monument has no spot for it", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  const walker = spotWalker(7, STONEMASON);
  state.walkers[7] = walker;
  stepSeededWork(state);
  assert.equal(state.buildings[ROOT].seededWorkStarted, true);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(walker.seededRoot, 0);
});

test("with road grids the guild spawns a carpenter for a monument that has a free carpenter spot", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  state.grids = { terrain: new Int32Array(GRID_SIDE * GRID_SIDE).fill(-1) };
  state.walkers = Array.from({ length: 4 }, () => ({ state: WalkerState.Unused }));
  stepSeededWork(state);
  const home = state.buildings[HOME];
  assert.equal(home.seededWalkerId > 0, true);
  assert.equal(state.walkers[home.seededWalkerId].seededRoot, ROOT);
});

test("without road grids no spot walker spawns", () => {
  const state = makeCity(BuildingType.AbuSimbel, ABU_SIMBEL_PARTS);
  assert.equal(stepSeededWork(state), 0);
  assert.equal(state.buildings[HOME].seededWalkerId, 0);
});
