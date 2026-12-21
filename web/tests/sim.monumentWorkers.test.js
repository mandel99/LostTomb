// Tests for the monument workers (js/sim/monumentWorkers.js): the bricklayer guild spawn, the block steps of a claimed
// pyramid part over game time, the unprepared part phase and the end of a mason when its monument has no blocks left.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { PyramidWorkPhase } from "../js/sim/pyramidCrew.js";
import { MasonWalkerType, stepMonumentWork, updateMason } from "../js/sim/monumentWorkers.js";

/** Grid side used by the road search (the map grid is 228 tiles wide). */
const GRID_SIDE = 228;
/** Ticks one stone block takes to lay: the two build delays of a pyramid part (native guildBuildDelays). */
const LAYING_DELAY = 41 + 69;
/** Parts of a size-0 pyramid (native pyramidPartCounts[0]). */
const PART_COUNT = 16;

/**
 * Builds a city state with one pyramid (root id 1, parts ids 1 to 16) that has the given blocks left, a bricklayer
 * guild (id 17) with road access everywhere, and a walker table with free slots.
 * @param {number} blocks monumentRemainingBlocks of the root
 * @returns {Object} city state
 */
function makeState(blocks) {
  const buildings = [null];
  for (let k = 0; k < PART_COUNT; k++) {
    buildings.push({
      id: k + 1, state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype: k,
      pyramidSizeVariant: 0, pyramidWorkPhase: 2, pyramidWorkRow: 0, pyramidWorkColumn: 0,
      pyramidTargetLayers: 2, pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0,
      monumentRemainingBlocks: k === 0 ? blocks : 0, x: 20 + k, y: 20, gridOffset: 0,
    });
  }
  buildings.push({
    id: PART_COUNT + 1, state: BuildingState.InUse, buildingType: BuildingType.BricklayersGuild,
    x: 10, y: 10, size: 3, player: 0, assignedWalkerCount: 0, walkerSpawnDelay: 0,
    /* 3 of 10 laborers is 30 percent, which allows one walker (GuildSpawners.c AllowedWalkers). */
    numWorkers: 3, housesCovered: 1,
  });
  return {
    pyramidStyle: PyramidStyle.pyramid,
    buildings,
    walkers: Array.from({ length: 4 }, () => ({ state: WalkerState.Unused })),
    grids: { terrain: new Int32Array(GRID_SIDE * GRID_SIDE).fill(64) },
    mapOrigin: 0,
    laborConfig: { laborersOf: () => 10 },
  };
}

/**
 * Finds the one mason of a state, the bricklayer spawned by the guild.
 * @param {Object} state city state
 * @returns {Object} the walker record of type bricklayer
 */
function masonOf(state) {
  return state.walkers.find((w) => w.type === MasonWalkerType.bricklayer);
}

/**
 * Runs game ticks of the monument workers: the guild step, then one update of the mason.
 * @param {Object} state city state
 * @param {number} ticks number of ticks
 * @returns {void}
 */
function runTicks(state, ticks) {
  for (let t = 0; t < ticks; t++) {
    stepMonumentWork(state);
    const mason = masonOf(state);
    if (mason) updateMason(state, mason);
  }
}

test("a bricklayer guild spawns one walker while the pyramid still has blocks", () => {
  const state = makeState(12);
  assert.equal(stepMonumentWork(state), 1);
  assert.equal(stepMonumentWork(state), 0);
  assert.equal(state.buildings[PART_COUNT + 1].assignedWalkerCount, 1);
  assert.equal(masonOf(state).type, MasonWalkerType.bricklayer);
});

test("no walker spawns without pyramid blocks or road grids", () => {
  const done = makeState(0);
  assert.equal(stepMonumentWork(done), 0);
  const noRoads = makeState(12);
  delete noRoads.grids;
  assert.equal(stepMonumentWork(noRoads), 0);
});

test("the claimed part is prepared for laying and the first block takes the laying delay", () => {
  const state = makeState(12);
  stepMonumentWork(state);
  const mason = masonOf(state);
  updateMason(state, mason);
  assert.equal(mason.targetBuildingId, 1);
  assert.equal(state.buildings[1].pyramidWorkPhase, PyramidWorkPhase.laying);
  assert.equal(state.buildings[1].pyramidWorkerId, mason.id, "the part is claimed by the mason");
});

test("a pyramid progresses one block per laying delay over game time", () => {
  const state = makeState(12);
  runTicks(state, 1 + LAYING_DELAY - 1);
  assert.equal(state.buildings[1].monumentRemainingBlocks, 12);
  runTicks(state, 1);
  assert.equal(state.buildings[1].monumentRemainingBlocks, 11);
  runTicks(state, 2 * LAYING_DELAY);
  assert.equal(state.buildings[1].monumentRemainingBlocks, 9);
});

test("a mason ends its work and frees its guild when the monument has no blocks left", () => {
  const state = makeState(1);
  stepMonumentWork(state);
  const mason = masonOf(state);
  runTicks(state, 1 + LAYING_DELAY + 1);
  assert.equal(state.buildings[1].monumentRemainingBlocks, 0);
  assert.equal(mason.state, WalkerState.Dead);
  assert.equal(state.buildings[PART_COUNT + 1].assignedWalkerCount, 0);
  assert.equal(stepMonumentWork(state), 0, "a finished monument spawns no more masons");
});

test("a guild with its full laborer share keeps up to four walkers and clears its material stock", () => {
  const state = makeState(12);
  const guild = state.buildings[PART_COUNT + 1];
  guild.numWorkers = 10;
  guild.guildMaterialStock = 99;
  state.walkers = Array.from({ length: 8 }, () => ({ state: WalkerState.Unused }));
  for (let tick = 0; tick < 6; tick++) stepMonumentWork(state);
  assert.equal(guild.assignedWalkerCount, 4);
  assert.equal(guild.guildMaterialStock, 0);
});
