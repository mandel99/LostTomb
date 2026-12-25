// End-to-end test of the native pyramid construction: a bricklayer waits at its piece, a laborer is paired with it, fetches a
// load from the storage yard, leads five pullers and a sled over the roads, walks the ramp and hands the load to the mason,
// which then lays the block. A small pyramid completes from the stone of the yard through laborers and masons only; an empty
// yard leaves it unfinished.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { LABORER_TYPE, LaborerAction, updateLaborer } from "../js/sim/laborerWalkers.js";
import { MasonWalkerType, updateMason } from "../js/sim/monumentWorkers.js";
import { spawnWalkers as stepMonumentWork } from "../js/sim/walkerSpawn.js";
import { SLED_TEAM_SIZE, updateSledPuller, updateSledWalker } from "../js/sim/pyramidStoneSleds.js";
import { SledWalkerType } from "../js/sim/sledWalkers.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { detachFromTile } from "../js/sim/tileChain.js";

/** Parts of a size-0 pyramid (native pyramidPartCounts[0]); part k sits at building id k + 1. */
const PART_COUNT = 16;
/** Columns of the part block. */
const BLOCK_SIDE = 4;
/** Building id of the pyramid root (its part 0). */
const ROOT = 1;
/** Building id of the bricklayer guild. */
const GUILD = PART_COUNT + 1;
/** Building id of the storage yard. */
const YARD = PART_COUNT + 3;
/** Building id of the stonemasons' guild. */
const MASON_GUILD = PART_COUNT + 2;
/** Building id of the laborers' work camp. */
const CAMP = PART_COUNT + 4;
/** Building id of the first bay of the yard. */
const BAY = PART_COUNT + 5;
/** Bays of the yard that hold stone. */
const BAY_COUNT = 4;
/** Blocks the small pyramid still has to lay. */
const BLOCKS = 2;
/** Stone one bay holds at the start (a full load). */
const BAY_STONE = 400;
/** Upper bound on the ticks a scenario may take. */
const MAX_TICKS = 6000;
/** Ticks the empty-yard scenario runs. */
const EMPTY_TICKS = 800;
/** Grid row length of the city grid. */
const GRID_SIZE = 228;
/** Road flag bit of the terrain grid. */
const ROAD_FLAG = 64;
/** Walker slots the scenario keeps free for the guild walker and sled teams. */
const FREE_SLOTS = 40;
/** Row of the road the laborers walk on, and the column where they start. */
const ROAD_ROW = 24;
const LABORER_START_COLUMN = 8;
/** Ticks between the camp's spawn checks. */
const CAMP_PERIOD = 20;
/** Laborers of the camp. */
const LABORER_COUNT = 2;

/**
 * Builds a city state with a pyramid on a 4 by 4 block, a bricklayer guild, a storage yard whose bays hold limestone and
 * plain stone (or nothing), a work camp and idle laborers on the road.
 * @param {number} bayStone stone each yard bay holds
 * @returns {Object} city state
 */
function makeState(bayStone) {
  const terrain = new Int32Array(GRID_SIZE * GRID_SIZE);
  for (let x = 5; x <= 30; x++) {
    terrain[19 * GRID_SIZE + x] = ROAD_FLAG;
    terrain[ROAD_ROW * GRID_SIZE + x] = ROAD_FLAG;
  }
  for (let y = 19; y <= ROAD_ROW; y++) terrain[y * GRID_SIZE + 30] = ROAD_FLAG;
  const buildingIds = new Uint16Array(GRID_SIZE * GRID_SIZE);
  const buildings = [null];
  for (let k = 0; k < PART_COUNT; k++) {
    const x = 20 + (k % BLOCK_SIDE);
    const y = 20 + Math.floor(k / BLOCK_SIDE);
    buildings.push({
      id: k + 1, state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype: k, pyramidSizeVariant: 0,
      pyramidWorkPhase: 0, pyramidWorkRow: 0, pyramidWorkColumn: 0, monumentStage: 2,
      pyramidTargetLayers: 2, pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0, walkerId: 0,
      monumentRemainingBlocks: k === 0 ? BLOCKS : 0, x, y, gridOffset: y * GRID_SIZE + x, roadAccessX: x, roadAccessY: ROAD_ROW,
      size: 1,
    });
    buildingIds[y * GRID_SIZE + x] = k + 1;
  }
  buildings.push({
    id: GUILD, state: BuildingState.InUse, buildingType: BuildingType.BricklayersGuild, x: 10, y: 16, size: 3, player: 0,
    assignedWalkerCount: 0, walkerSpawnDelay: 0, numWorkers: 3, housesCovered: 1, gridOffset: 16 * GRID_SIZE + 10,
  });
  buildings.push({
    id: MASON_GUILD, state: BuildingState.InUse, buildingType: BuildingType.StonemasonsGuild, x: 14, y: 16, size: 3, player: 0,
    assignedWalkerCount: 0, walkerSpawnDelay: 0, numWorkers: 3, housesCovered: 1, gridOffset: 16 * GRID_SIZE + 14,
  });
  buildings.push({
    id: YARD, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, x: 12, y: 22, gridOffset: 22 * GRID_SIZE + 12,
    roadAccessX: 12, roadAccessY: ROAD_ROW, nextPartBuildingId: BAY, prevPartBuildingId: 0, player: 0,
  });
  buildings.push({
    id: CAMP, state: BuildingState.InUse, x: LABORER_START_COLUMN, y: ROAD_ROW - 3, size: 2, roadAccessX: LABORER_START_COLUMN, roadAccessY: ROAD_ROW, gridOffset: 0,
    assignedWalkerCount: LABORER_COUNT,
  });
  const stones = [ResourceId.Limestone, ResourceId.PlainStone, ResourceId.Limestone, ResourceId.PlainStone];
  for (let k = 0; k < BAY_COUNT; k++) {
    buildings.push({
      id: BAY + k, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, x: 12, y: 22, gridOffset: 0,
      subtype: bayStone > 0 ? stones[k] : 0, storedAmount: bayStone, nextPartBuildingId: k + 1 < BAY_COUNT ? BAY + k + 1 : 0,
      prevPartBuildingId: k === 0 ? YARD : BAY + k - 1,
    });
  }
  const walkers = [{ state: WalkerState.Unused }];
  for (let k = 0; k < FREE_SLOTS; k++) walkers.push({ state: WalkerState.Unused });
  let seed = 0;
  return {
    pyramidStyle: PyramidStyle.pyramid,
    buildings,
    grids: { terrain, buildingIds },
    storages: [{ id: 0, buildingId: 0, inUse: 0, resourceState: [] }, { id: 1, buildingId: YARD, inUse: 1, resourceState: [] }],
    walkers,
    mapOrigin: 0,
    gridStart: 0,
    orientation: 0,
    laborConfig: { laborersOf: () => 10 },
    rng: { advance: () => { seed = (seed * 7 + 13) % 32768; return { random1_15Bit: seed, random1_3Bit: seed & 7 }; } },
  };
}

/**
 * The work camp sends an idle laborer onto the road when fewer than LABORER_COUNT live (the camp spawn itself is not part of
 * the walker code under test); a laborer that finds no waiting mason dies, as in the native search.
 * @param {Object} state city state
 * @returns {void}
 */
function campSpawn(state) {
  const alive = state.walkers.filter((w) => w.state === WalkerState.Alive && w.type === LABORER_TYPE).length;
  const slot = state.walkers.findIndex((w, id) => id > 0 && w.state === WalkerState.Unused);
  if (alive >= LABORER_COUNT || slot < 0) return;
  state.walkers[slot] = {
    id: slot, type: LABORER_TYPE, state: WalkerState.Alive, buildingId: CAMP, actionState: LaborerAction.idle,
    direction: WalkerDirection.arrived, previousDirection: 0, progressOnTile: 0, animationFrame: 0, laborerCycle: 0, waitTicks: 0,
    roamLength: 0, targetBuildingId: 0, entertainmentBuildingId: 0, leadingWalkerId: 0, x: LABORER_START_COLUMN,
    y: ROAD_ROW, gridOffset: ROAD_ROW * GRID_SIZE + LABORER_START_COLUMN,
    crossCountryX: LABORER_START_COLUMN * 15, crossCountryY: ROAD_ROW * 15,
    destinationX: 0, destinationY: 0, destinationGridOffset: 0,
  };
  state.buildings[CAMP].assignedWalkerCount = alive + 1;
}

/**
 * Runs game ticks of the pyramid supply chain in game order: the guild step, then one update of every laborer, mason and
 * sled team walker.
 * @param {Object} state city state
 * @param {number} ticks number of ticks to run
 * @returns {void}
 */
function runTicks(state, ticks) {
  for (let tick = 0; tick < ticks; tick++) {
    state.tick = (state.tick ?? 0) + 1;
    if (state.tick % CAMP_PERIOD === 0) campSpawn(state);
    stepMonumentWork(state);
    for (const walker of state.walkers) {
      if (walker.state !== WalkerState.Alive) continue;
      if (walker.type === LABORER_TYPE) updateLaborer(state, walker);
      else if (walker.type === MasonWalkerType.bricklayer || walker.type === MasonWalkerType.stoneMason) updateMason(state, walker);
      else if (walker.type === SledWalkerType.sled) updateSledWalker(state, walker);
      else if (walker.type === SledWalkerType.sledPuller) updateSledPuller(state, walker);
      if (walker.state === WalkerState.Dead && walker.type !== LABORER_TYPE) {
        if (state.grids.tileChain) detachFromTile(state.grids.tileChain, walker);
        walker.state = WalkerState.Unused;
      }
    }
  }
}

test("a small pyramid completes from the stone of the yard through laborer teams and masons", () => {
  const state = makeState(BAY_STONE);
  let ticks = 0;
  let sawTeam = false;
  while (state.buildings[ROOT].monumentRemainingBlocks > 0 && ticks < MAX_TICKS) {
    runTicks(state, 1);
    ticks += 1;
    if (!sawTeam) {
      const sled = state.walkers.find((w) => w.state === WalkerState.Alive && w.type === SledWalkerType.sled);
      if (sled) {
        sawTeam = true;
        const pullers = [];
        let id = sled.leadingWalkerId;
        while (state.walkers[id].type === SledWalkerType.sledPuller) {
          pullers.push(state.walkers[id]);
          id = state.walkers[id].leadingWalkerId;
        }
        assert.equal(pullers.length, SLED_TEAM_SIZE, "five pullers stand between the sled and the laborer");
        assert.equal(state.walkers[id].type, LABORER_TYPE);
      }
    }
  }
  assert.ok(sawTeam, "a laborer led a sled team");
  assert.equal(state.buildings[ROOT].monumentRemainingBlocks, 0, "the masons laid every block");
  assert.equal(state.sharedIds[0], ROOT, "the work search listed the pyramid in the shared id list");
  const stored = state.buildings.slice(BAY, BAY + BAY_COUNT).reduce((sum, bay) => sum + bay.storedAmount, 0);
  assert.ok(stored < BAY_STONE * BAY_COUNT, "the laborers took stone from the yard");
});

test("an empty storage yard leaves the pyramid unfinished", () => {
  const state = makeState(0);
  runTicks(state, EMPTY_TICKS);
  assert.equal(state.buildings[ROOT].monumentRemainingBlocks, BLOCKS, "no block is laid without stone");
});
