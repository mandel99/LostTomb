// Tests for the guild builders on a pyramid (js/sim/monumentWorkers.js and monumentBuilders.js): the guild spawns, the job
// finder, the walk to the monument and over its ramp, the block steps over game time, the carpenter's ghost and dispatch,
// and the guild's walker count.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { updateWalkers } from "../js/sim/walkers.js";
import { MasonWalkerType } from "../js/sim/monumentWorkers.js";
import { spawnWalkers as stepMonumentWork } from "../js/sim/walkerSpawn.js";
import {
  assignPyramidWorker, updateBricklayerWalker, updateCarpenterWalker, updateStonemasonWalker,
} from "../js/sim/monumentBuilders.js";
import { BricklayerAction, CarpenterAction, StonemasonAction } from "../js/sim/pyramidWorkerSelection.js";

/** Grid side used by the road search (the map grid is 228 tiles wide). */
const GRID_SIDE = 228;
/** Terrain flag of a road tile. */
const ROAD = 64;
/** Parts of a size-0 pyramid (native pyramidPartCounts[0]). */
const PART_COUNT = 16;
/** Columns of the part block of the fixture. */
const BLOCK_SIDE = 4;
/** Ticks the fixture runs for a whole pyramid of twelve blocks. */
const RUN_TICKS = 2000;
/** Id of the guild in the fixture. */
const GUILD_ID = PART_COUNT + 1;
/** Native carpenter guild stock that sends a carpenter. */
const CARPENTER_STOCK = 400;

/**
 * Builds a city state with one pyramid (root id 1, parts ids 1 to 16 on a 4 by 4 block) that has the given blocks left,
 * roads around it, one guild of the given type, and a walker table with free slots.
 * @param {number} blocks monumentRemainingBlocks of the root
 * @param {number} guildType building type of the guild
 * @param {{row?: number}} [options] row: work row and column of every part (a high value opens the ramp slots)
 * @returns {Object} city state
 */
function makeState(blocks, guildType, options = {}) {
  const terrain = new Int32Array(GRID_SIDE * GRID_SIDE);
  for (let x = 5; x <= 30; x++) {
    terrain[19 * GRID_SIDE + x] = ROAD;
    terrain[24 * GRID_SIDE + x] = ROAD;
  }
  for (let y = 19; y <= 24; y++) terrain[y * GRID_SIDE + 30] = ROAD;
  const buildingIds = new Uint16Array(GRID_SIDE * GRID_SIDE);
  const buildings = [null];
  for (let k = 0; k < PART_COUNT; k++) {
    const x = 20 + (k % BLOCK_SIDE);
    const y = 20 + Math.floor(k / BLOCK_SIDE);
    buildings.push({
      id: k + 1, state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype: k, pyramidSizeVariant: 0,
      pyramidWorkPhase: 0, pyramidWorkRow: options.row ?? 0, pyramidWorkColumn: options.row ?? 0, monumentStage: 2,
      pyramidTargetLayers: 2, pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0, walkerId: 0,
      monumentRemainingBlocks: k === 0 ? blocks : 0, x, y, gridOffset: y * GRID_SIDE + x, roadAccessX: x, roadAccessY: 24, size: 1,
    });
    buildingIds[y * GRID_SIDE + x] = k + 1;
  }
  buildings.push({
    id: GUILD_ID, state: BuildingState.InUse, buildingType: guildType, x: 10, y: 16, size: 3, player: 0,
    assignedWalkerCount: 0, walkerSpawnDelay: 0, numWorkers: 3, housesCovered: 1, gridOffset: 16 * GRID_SIDE + 10,
  });
  let seed = 0;
  return {
    pyramidStyle: PyramidStyle.pyramid,
    buildings,
    walkers: Array.from({ length: 10 }, () => ({ state: WalkerState.Unused })),
    grids: { terrain, buildingIds },
    mapOrigin: 0,
    gridStart: 0,
    orientation: 0,
    /* 3 of 10 laborers is 30 percent, which allows one walker (GuildSpawners.c AllowedWalkers). */
    laborConfig: { laborersOf: () => 10 },
    rng: { advance: () => { seed = (seed * 7 + 13) % 32768; return { random1_15Bit: seed, random1_3Bit: seed & 7 }; } },
  };
}

/**
 * Runs game ticks: the guild step and the walker update.
 * @param {Object} state city state
 * @param {number} ticks number of ticks
 * @returns {void}
 */
function runTicks(state, ticks) {
  for (let t = 0; t < ticks; t++) {
    stepMonumentWork(state);
    updateWalkers(state);
  }
}

/**
 * The living walkers of a type.
 * @param {Object} state city state
 * @param {number} type walker type id
 * @returns {Array<Object>} walker records
 */
function walkersOf(state, type) {
  return state.walkers.filter((w) => w.state === WalkerState.Alive && w.type === type);
}

test("a bricklayer guild spawns one roaming walker at its road access and keeps to its labor share", () => {
  const state = makeState(12, BuildingType.BricklayersGuild);
  assert.equal(stepMonumentWork(state), 1);
  assert.equal(stepMonumentWork(state), 0);
  const guild = state.buildings[GUILD_ID];
  assert.equal(guild.assignedWalkerCount, 1);
  const walker = walkersOf(state, MasonWalkerType.bricklayer)[0];
  assert.equal(walker.actionState, BricklayerAction.roaming);
  assert.equal(walker.buildingId, GUILD_ID);
});

test("a guild spawns also when no pyramid has blocks left, but nothing spawns without road grids", () => {
  assert.equal(stepMonumentWork(makeState(0, BuildingType.StonemasonsGuild)), 1);
  const noRoads = makeState(12, BuildingType.BricklayersGuild);
  delete noRoads.grids;
  assert.equal(stepMonumentWork(noRoads), 0);
});

test("the job finder claims the first frontier part and sends the walker to the monument entry", () => {
  const state = makeState(12, BuildingType.BricklayersGuild);
  stepMonumentWork(state);
  const walker = walkersOf(state, MasonWalkerType.bricklayer)[0];
  const part = assignPyramidWorker(state, walker, 0);
  assert.equal(part, 1);
  assert.equal(state.buildings[1].pyramidWorkerId, walker.id);
  const entry = state.buildings[1 + 13];
  assert.equal(walker.destinationX, entry.roadAccessX);
  assert.equal(walker.destinationY, entry.roadAccessY);
  assert.equal(walker.destinationGridOffset, entry.gridOffset);
});

test("a monument without blocks left gives the finder no job", () => {
  const state = makeState(0, BuildingType.BricklayersGuild);
  stepMonumentWork(state);
  assert.equal(assignPyramidWorker(state, walkersOf(state, MasonWalkerType.bricklayer)[0], 0), 0);
});

test("a bricklayer reaches the pyramid, walks its ramp and travels to a piece", () => {
  const state = makeState(12, BuildingType.BricklayersGuild);
  runTicks(state, 600);
  const walker = walkersOf(state, MasonWalkerType.bricklayer)[0];
  assert.ok([BricklayerAction.travelling, BricklayerAction.waiting, BricklayerAction.working].includes(walker.actionState),
    `walker action ${walker.actionState}`);
  assert.ok(walker.monumentToBuilding >= 1 && walker.monumentToBuilding <= PART_COUNT);
  assert.equal(state.buildings[walker.monumentToBuilding].pyramidWorkerId, walker.id, "the walker holds its piece");
});

test("bricklayers wait at their pieces for a laborer's load and lay no block without one", () => {
  const state = makeState(12, BuildingType.BricklayersGuild);
  state.buildings[GUILD_ID].numWorkers = 10;
  runTicks(state, RUN_TICKS);
  assert.equal(state.buildings[1].monumentRemainingBlocks, 12);
  assert.ok(walkersOf(state, MasonWalkerType.bricklayer).some((w) => w.actionState === BricklayerAction.waiting));
});

test("stone masons also hold their pieces and wait for a laborer's load (the laying is tested with the laborer chain)", () => {
  const state = makeState(12, BuildingType.StonemasonsGuild);
  state.buildings[GUILD_ID].numWorkers = 10;
  runTicks(state, RUN_TICKS);
  assert.equal(state.buildings[1].monumentRemainingBlocks, 12);
  assert.ok(walkersOf(state, MasonWalkerType.stoneMason).some((w) => w.actionState === StonemasonAction.waiting));
});

test("a guild with its full laborer share keeps up to four walkers and clears its stock", () => {
  const state = makeState(12, BuildingType.BricklayersGuild);
  const guild = state.buildings[GUILD_ID];
  guild.numWorkers = 10;
  guild.farmProgress = 99;
  for (let tick = 0; tick < 6; tick++) stepMonumentWork(state);
  assert.equal(guild.assignedWalkerCount, 4);
  assert.equal(guild.farmProgress, 0);
});

test("the guild count is taken again from the living walkers and a fifth walker dies as a ghost", () => {
  const state = makeState(12, BuildingType.BricklayersGuild);
  const guild = state.buildings[GUILD_ID];
  guild.numWorkers = 10;
  for (let tick = 0; tick < 6; tick++) stepMonumentWork(state);
  const id = state.walkers.length;
  state.walkers.push({ id, state: WalkerState.Alive, type: MasonWalkerType.bricklayer, buildingId: GUILD_ID, actionState: BricklayerAction.roaming });
  guild.assignedWalkerCount = 0;
  stepMonumentWork(state);
  assert.equal(guild.assignedWalkerCount, 5);
  assert.equal(state.walkers[id].actionState, 4);
  assert.equal(state.walkers[id].isGhost, 1);
});

test("a carpenter needs the guild stock, takes a ramp job when one exists and becomes a ghost otherwise", () => {
  const poor = makeState(12, BuildingType.CarpentersGuild, { row: 5 });
  assert.equal(stepMonumentWork(poor), 0, "no carpenter without the guild stock");
  const jobless = makeState(0, BuildingType.CarpentersGuild);
  jobless.buildings[GUILD_ID].farmProgress = CARPENTER_STOCK;
  jobless.buildings[GUILD_ID].storedAmount = 300;
  assert.equal(stepMonumentWork(jobless), 1);
  const ghost = walkersOf(jobless, MasonWalkerType.carpenter)[0];
  assert.equal(ghost.isGhost, 1);
  assert.equal(ghost.actionState, 4);
  assert.equal(jobless.buildings[GUILD_ID].farmProgress, CARPENTER_STOCK, "the stock stays when no job was found");
  const state = makeState(12, BuildingType.CarpentersGuild, { row: 5 });
  const guild = state.buildings[GUILD_ID];
  guild.farmProgress = CARPENTER_STOCK;
  guild.storedAmount = 300;
  assert.equal(stepMonumentWork(state), 1);
  const carpenter = walkersOf(state, MasonWalkerType.carpenter)[0];
  assert.equal(carpenter.actionState, CarpenterAction.goingToSite);
  assert.equal(guild.farmProgress, 0);
  assert.equal(guild.storedAmount, 200);
});

test("a dispatched carpenter walks to the pyramid, builds the ramp of its part and goes home", () => {
  const state = makeState(12, BuildingType.CarpentersGuild, { row: 5 });
  const guild = state.buildings[GUILD_ID];
  guild.farmProgress = CARPENTER_STOCK;
  guild.storedAmount = 300;
  stepMonumentWork(state);
  const carpenter = walkersOf(state, MasonWalkerType.carpenter)[0];
  const part = state.buildings[1 + 13];
  assert.equal(part.pyramidWorkerId, carpenter.id);
  runTicks(state, 800);
  assert.ok(part.pyramidRamp1Height > 0 || part.pyramidRamp2Height > 0, "a ramp height is set");
  assert.equal(part.pyramidWorkerId, 0, "the claim is released");
});

test("a bricklayer and a stone mason start their tick without a negative wait, the carpenter keeps it (native)", () => {
  const ON_FERRY = 6;
  const ROADS_ONLY = 1;
  const cases = [
    [BuildingType.BricklayersGuild, MasonWalkerType.bricklayer, updateBricklayerWalker, 0],
    [BuildingType.StonemasonsGuild, MasonWalkerType.stoneMason, updateStonemasonWalker, 0],
    [BuildingType.CarpentersGuild, MasonWalkerType.carpenter, updateCarpenterWalker, -5],
  ];
  for (const [guildType, type, update, wait] of cases) {
    const state = makeState(0, guildType);
    const walker = {
      id: 1, state: WalkerState.Alive, type, buildingId: GUILD_ID, actionState: ON_FERRY, waitTicks: -5, animationFrame: 0,
      direction: 0, monumentWalkMode: 0, terrainUsage: 0, isGhost: 0,
    };
    state.walkers[1] = walker;
    update(state, walker);
    assert.equal(walker.waitTicks, wait);
    assert.equal(walker.terrainUsage, ROADS_ONLY);
    assert.equal(walker.animationFrame, 1);
  }
});

test("a guild below its walker count clears its spawn delay, also when the carpenter lacks its stock", () => {
  for (const type of [BuildingType.BricklayersGuild, BuildingType.CarpentersGuild]) {
    const state = makeState(12, type);
    const guild = state.buildings[GUILD_ID];
    guild.walkerSpawnDelay = 9;
    stepMonumentWork(state);
    assert.equal(guild.walkerSpawnDelay, 0);
  }
  const full = makeState(12, BuildingType.BricklayersGuild);
  stepMonumentWork(full);
  full.buildings[GUILD_ID].walkerSpawnDelay = 9;
  stepMonumentWork(full);
  assert.equal(full.buildings[GUILD_ID].walkerSpawnDelay, 9);
});
