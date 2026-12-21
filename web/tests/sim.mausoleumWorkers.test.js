// Tests for the mausoleum walkers (js/sim/mausoleumWorkers.js): a laborer raises a single part from stage 0 to ground,
// and a stonemason lays a block subtile only after a sandstone load is stored in a yard (native MausoleumWalkerWorkTick
// with the material taken from the storage yards).
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { MAUSOLEUM_PART_COUNT, MAUSOLEUM_PART_ROWS } from "../js/sim/mausoleumParts.js";
import { mausoleumBlockOffset, mausoleumNextSubtile, mausoleumPartKind } from "../js/sim/mausoleumProgress.js";
import { updateMausoleumWalker, mausoleumWorkNeeds } from "../js/sim/mausoleumWorkers.js";
import { SledWalkerType } from "../js/sim/sledWalkers.js";
import { addNativeYard } from "./storageFixture.js";

const ROOT = 1;
const CAMP = 118;
const YARD = 119;
const LABORER = SledWalkerType.laborer;
const STONEMASON = 81;

/**
 * Builds a city with one placed mausoleum (116 part records from ROOT), a work camp, a stonemason guild and a yard.
 * @returns {{buildings: Array<Object>, walkers: Array<Object>}} the fixture state
 */
function mausoleumCity() {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  for (let k = 0; k < MAUSOLEUM_PART_COUNT; k++) {
    buildings[ROOT + k] = {
      id: ROOT + k, state: BuildingState.InUse, buildingType: BuildingType.Mausoleum, subtype: k,
      monumentStage: 0, complexProgressFlags: 0, nextPartBuildingId: k + 1 < MAUSOLEUM_PART_COUNT ? ROOT + k + 1 : 0,
    };
  }
  buildings[CAMP] = { id: CAMP, state: BuildingState.InUse, buildingType: BuildingType.WorkCamp };
  const state = { buildings, walkers: [null], city: { resourcesStored: new Array(36).fill(0), storageSpace: new Array(36).fill(0) } };
  addNativeYard(state, YARD, {}, [{ resource: ResourceId.Sandstone, amount: 0 }]);
  return state;
}

/**
 * Creates a walker record of the given type that belongs to a home and works the mausoleum root.
 * @param {{walkers: Array<Object>}} state fixture state
 * @param {number} type walker type id
 * @param {number} home home building id
 * @returns {Object} the walker record
 */
function addWalker(state, type, home) {
  const walker = {
    id: state.walkers.length, type, state: WalkerState.Alive, buildingId: home, mausoleumRoot: ROOT,
    targetBuildingId: 0, travelling: false, waitTicks: 0, stoneLoaded: false, actionState: 0,
  };
  state.walkers.push(walker);
  return walker;
}

/**
 * Runs walker ticks, skipping the route: the walker is treated as arrived after its claim.
 * @param {{buildings: Array<Object>, walkers: Array<Object>}} state fixture state
 * @param {Object} walker walker record
 * @param {number} ticks number of ticks to run
 * @returns {void}
 */
function runWork(state, walker, ticks) {
  for (let t = 0; t < ticks; t++) {
    if (walker.state !== WalkerState.Alive) return;
    if (walker.targetBuildingId !== 0) walker.travelling = false;
    updateMausoleumWalker(state, walker);
  }
}

/**
 * First single part (kinds 4 to 10 or 12) of the table, as a part index.
 * @returns {number} part index
 */
function singlePartIndex() {
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    const kind = mausoleumPartKind(part);
    if (kind >= 4 && kind <= 10) return part;
  }
  return -1;
}

/**
 * First part that carries a block with a free subtile (block bits in its kind), as a part index.
 * @returns {number} part index, or -1 when the table has none
 */
function blockPartIndex() {
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    const kind = MAUSOLEUM_PART_ROWS[part][3];
    if (mausoleumBlockOffset(kind) >= 0 && mausoleumNextSubtile(kind, 0) !== 0) return part;
  }
  return -1;
}

test("a laborer raises a single part from stage 0 to ground after its work ticks", () => {
  const state = mausoleumCity();
  const part = singlePartIndex();
  assert.ok(part >= 0, "table has a single part");
  const laborer = addWalker(state, LABORER, CAMP);
  runWork(state, laborer, 1);
  assert.equal(laborer.targetBuildingId, ROOT + part, "laborer claims a free single part");
  runWork(state, laborer, 60);
  assert.equal(state.buildings[ROOT + part].monumentStage, 1, "the part rises to ground");
  assert.equal(laborer.state, WalkerState.Dead, "the laborer ends after its step");
  assert.equal(state.buildings[ROOT + part].monumentWorkerId ?? 0, 0, "the part is released");
});

test("mausoleumWorkNeeds reports laborers, masons and carpenters for a fresh mausoleum", () => {
  const state = mausoleumCity();
  const needs = mausoleumWorkNeeds(state.buildings, ROOT);
  assert.equal(needs.laborer, true);
  assert.equal(needs.carpenter, true);
  assert.equal(needs.stoneMason, blockPartIndex() >= 0);
});

test("a stonemason waits without stored sandstone and advances its block once a load is in the yard", () => {
  const state = mausoleumCity();
  const part = blockPartIndex();
  assert.ok(part >= 0, "table has a block part with a free subtile");
  const block = ROOT + mausoleumBlockOffset(MAUSOLEUM_PART_ROWS[part][3]);
  const mason = addWalker(state, STONEMASON, CAMP);
  runWork(state, mason, 1);
  assert.equal(mason.targetBuildingId, ROOT + part, "mason claims a block part");
  runWork(state, mason, 60);
  assert.equal(state.buildings[block].monumentStage, 0, "no sandstone: the block does not advance");
  assert.equal(mason.state, WalkerState.Alive, "the mason keeps waiting");
  state.buildings[YARD + 1].storedAmount = 400;
  state.city.resourcesStored[ResourceId.Sandstone] = 400;
  runWork(state, mason, 60);
  assert.notEqual(state.buildings[block].monumentStage, 0, "with sandstone the block subtile is laid");
  assert.equal(state.buildings[YARD + 1].storedAmount, 0, "one load of sandstone is taken from the yard");
  assert.equal(mason.state, WalkerState.Dead, "the mason ends after its step");
});
