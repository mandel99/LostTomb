// Tests for the pyramid supply chain: laborers claim a ramp part and deliver their load to the site, sled trips bring
// stone from a storage yard to the site stock, and a mason lays a block only while the site holds stone. A small
// pyramid completes when the stock and the laborer loads are there, and waits when the yard is empty.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { PyramidStyle } from "../js/sim/pyramidPlacement.js";
import { LABORER_TYPE, LaborerAction, updateLaborer } from "../js/sim/laborerWalkers.js";
import { MasonWalkerType, stepMonumentWork, updateMason } from "../js/sim/monumentWorkers.js";
import { MonumentKind, createMonumentSite, stepMonuments } from "../js/sim/monuments.js";
import { PyramidWorkPhase } from "../js/sim/pyramidCrew.js";
import { SLED_LOAD_AMOUNT, STONE_PER_BLOCK, updateSledPuller, updateSledWalker } from "../js/sim/pyramidStoneSleds.js";
import { SledWalkerType } from "../js/sim/sledWalkers.js";
import { WalkerDirection } from "../js/sim/walkers.js";

/** Parts of a size-0 pyramid (native pyramidPartCounts[0]); part k sits at building id k + 1. */
const PART_COUNT = 16;
/** Building id of the pyramid root (its part 0). */
const ROOT = 1;
/** Building id of the bricklayer guild. */
const GUILD = PART_COUNT + 1;
/** Building id of the storage yard. */
const YARD = PART_COUNT + 2;
/** Building id of the laborers' work camp. */
const CAMP = PART_COUNT + 3;
/** Blocks the small pyramid still has to lay. */
const BLOCKS = 2;
/** Stone the monument needs to be finished: two laborer loads. */
const STONE_NEEDED = 800;
/** Stone the storage yard holds at the start. */
const YARD_STONE = 1000;
/** Upper bound on the ticks a scenario may take. */
const MAX_TICKS = 2000;
/** Ticks run after the pyramid completes, so each walker's next tick releases its claim (native next-tick release). */
const SETTLE_TICKS = 2;
/** Ticks the empty-yard scenario runs (several sled round trips). */
const EMPTY_TICKS = 600;
/** Grid row length of the city grid. */
const GRID_SIZE = 228;
/** Road flag bit of the terrain grid (native terrain road flag). */
const ROAD_FLAG = 64;
/** Walker slots the scenario keeps free for sleds and pullers. */
const FREE_SLOTS = 20;

/**
 * Builds a city state with a two-block pyramid (root and parts), a bricklayer guild, a stocked or empty storage yard,
 * a work camp, two laborers and one bricklayer. The pyramid is a registered site that needs STONE_NEEDED stone.
 * @param {number} yardStone stone the yard holds
 * @returns {Object} city state
 */
function makeState(yardStone) {
  const buildings = [null];
  for (let k = 0; k < PART_COUNT; k++) {
    buildings.push({
      id: k + 1, state: BuildingState.InUse, buildingType: BuildingType.Pyramid, subtype: k,
      pyramidSizeVariant: 0, pyramidWorkPhase: 2, pyramidWorkRow: 0, pyramidWorkColumn: 0,
      pyramidTargetLayers: 2, pyramidRamp1Height: 0, pyramidRamp2Height: 0, pyramidWorkerId: 0,
      monumentRemainingBlocks: k === 0 ? BLOCKS : 0, x: 20 + k, y: 20, gridOffset: 0,
      roadAccessX: 20 + k, roadAccessY: 21,
    });
  }
  buildings.push({
    id: GUILD, state: BuildingState.InUse, buildingType: BuildingType.BricklayersGuild,
    x: 10, y: 10, assignedWalkerCount: 1,
  });
  buildings.push({
    id: YARD, state: BuildingState.InUse, buildingType: BuildingType.StorageYard, x: 5, y: 15, gridOffset: 0,
    roadAccessX: 5, roadAccessY: 21,
    prevPartBuildingId: 0, nextPartBuildingId: 0, resourceId: yardStone > 0 ? ResourceId.PlainStone : 0,
    storedAmount: yardStone,
  });
  buildings.push({
    id: CAMP, state: BuildingState.InUse, x: 5, y: 5, roadAccessX: 5, roadAccessY: 6, gridOffset: 0,
    assignedWalkerCount: 2,
  });
  const laborer = (id) => ({
    id, type: LABORER_TYPE, state: WalkerState.Alive, buildingId: CAMP, actionState: LaborerAction.idle,
    direction: WalkerDirection.arrived, previousDirection: 0, animationFrame: 0, laborerCycle: 0, waitTicks: 0,
    roamLength: 0, targetBuildingId: 0, entertainmentBuildingId: 0, leadingWalkerId: 0, x: 5, y: 5,
    destinationX: 0, destinationY: 0, destinationGridOffset: 0,
  });
  const mason = {
    id: 201, type: MasonWalkerType.bricklayer, state: WalkerState.Alive, buildingId: GUILD, targetBuildingId: 0,
    actionState: 0, waitTicks: 0, x: 10, y: 10, direction: 0,
  };
  const walkers = [{ state: WalkerState.Unused }, laborer(101), laborer(102), mason];
  for (let k = 0; k < FREE_SLOTS; k++) walkers.push({ state: WalkerState.Unused });
  const terrain = new Uint32Array(GRID_SIZE * GRID_SIZE);
  for (let x = 5; x <= 20; x++) terrain[21 * GRID_SIZE + x] = ROAD_FLAG;
  return {
    pyramidStyle: PyramidStyle.pyramid,
    buildings,
    grids: { terrain },
    walkers,
    monumentSites: [createMonumentSite(ROOT, MonumentKind.pyramid, STONE_NEEDED)],
    orientation: 0,
  };
}

/**
 * Runs game ticks of the pyramid supply chain in game order: the sled step and guild step, the monument completion,
 * then one update of every laborer and bricklayer.
 * @param {Object} state city state
 * @param {number} ticks number of ticks to run
 * @returns {void}
 */
function runTicks(state, ticks) {
  for (let tick = 0; tick < ticks; tick++) {
    stepMonumentWork(state);
    stepMonuments(state);
    for (const walker of state.walkers) {
      if (walker.state !== WalkerState.Alive) continue;
      if (walker.type === LABORER_TYPE) updateLaborer(state, walker);
      else if (walker.type === MasonWalkerType.bricklayer) updateMason(state, walker);
      else if (walker.type === SledWalkerType.sled) updateSledWalker(state, walker);
      else if (walker.type === SledWalkerType.sledPuller) updateSledPuller(state, walker);
    }
  }
}

/**
 * Tells whether the pyramid is finished: its site is complete and no blocks remain.
 * @param {Object} state city state
 * @returns {boolean} true when the site is complete and the root has no blocks left
 */
function pyramidDone(state) {
  return state.monumentSites[0].complete && state.buildings[ROOT].monumentRemainingBlocks === 0;
}

test("laborers and a stocked storage yard complete a small pyramid", () => {
  const state = makeState(YARD_STONE);
  let ticks = 0;
  while (!pyramidDone(state) && ticks < MAX_TICKS) {
    runTicks(state, 1);
    ticks += 1;
  }
  assert.ok(pyramidDone(state), `pyramid finished within ${MAX_TICKS} ticks`);
  runTicks(state, SETTLE_TICKS);
  const site = state.monumentSites[0];
  assert.equal(site.stoneDelivered, STONE_NEEDED, "two laborer loads reach the site");
  assert.ok(state.completedMonuments.includes(ROOT), "the completed monument is recorded");
  const taken = YARD_STONE - state.buildings[YARD].storedAmount;
  assert.ok(taken >= BLOCKS * STONE_PER_BLOCK && taken % SLED_LOAD_AMOUNT === 0, "sleds withdraw whole loads");
  assert.ok(taken - BLOCKS * STONE_PER_BLOCK >= site.stoneOnSite, "the stone left on site is at most the loads withdrawn");
  for (const building of state.buildings.slice(1, PART_COUNT + 1)) {
    assert.equal(building.pyramidWorkerId, 0, "no part stays claimed after the pyramid is done");
  }
});

test("an empty storage yard leaves the pyramid unfinished", () => {
  const state = makeState(0);
  runTicks(state, EMPTY_TICKS);
  assert.equal(state.buildings[ROOT].monumentRemainingBlocks, BLOCKS, "no block is laid without stone");
  assert.equal(state.monumentSites[0].stoneOnSite, 0, "no stone reaches the site");
  assert.equal(state.buildings[YARD].storedAmount, 0);
});
