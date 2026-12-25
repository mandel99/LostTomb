// Tests for the mausoleum work of the native walkers (js/sim/mausoleumWorkers.js): the finder claims parts like the native
// MausoleumCheckWorkForWalker, a stonemason's block work needs a laborer's sandstone load, and the work step releases the walker.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { MAUSOLEUM_PART_COUNT, MAUSOLEUM_PART_ROWS } from "../js/sim/mausoleumParts.js";
import { MausoleumFlag, mausoleumBlockOffset, mausoleumNextSubtile, mausoleumPartKind } from "../js/sim/mausoleumProgress.js";
import {
  mausoleumCheckWork, mausoleumFindWork, mausoleumWork, mausoleumWorkerActive,
} from "../js/sim/mausoleumWorkers.js";
import { SledWalkerType } from "../js/sim/sledWalkers.js";
import { addNativeYard } from "./storageFixture.js";

const ROOT = 1;
const CAMP = 118;
const YARD = 119;
const LABORER = SledWalkerType.laborer;
const CARPENTER = 79;
const STONEMASON = 81;
const GOING_TO_SITE = 9;
const MASON_WAITING = 10;
const LABORER_GOING_TO_STORAGE = 15;
const LABORER_RETURNING_TO_MAUSOLEUM = 27;

/**
 * Builds a city with one placed mausoleum (116 part records from ROOT, each on its own tile), a work camp and a yard that
 * holds one load of sandstone.
 * @returns {{buildings: Array<Object>, walkers: Array<Object>}} the fixture state
 */
function mausoleumCity() {
  const buildings = [{ id: 0, state: BuildingState.Unused }];
  for (let k = 0; k < MAUSOLEUM_PART_COUNT; k++) {
    buildings[ROOT + k] = {
      id: ROOT + k, state: BuildingState.InUse, buildingType: BuildingType.Mausoleum, subtype: k,
      monumentStage: 0, complexProgressFlags: 0, x: 10 + k, y: 20, gridOffset: 1000 + k,
      /* The road access a part gets from the building access pass: a tile of its own here, so a wrong source shows. */
      roadAccessX: 40 + k, roadAccessY: 21,
      nextPartBuildingId: k + 1 < MAUSOLEUM_PART_COUNT ? ROOT + k + 1 : 0,
    };
  }
  buildings[CAMP] = { id: CAMP, state: BuildingState.InUse, buildingType: BuildingType.WorkCamp };
  const state = { buildings, walkers: [null], gridStart: 0, city: { resourcesStored: new Array(36).fill(0), storageSpace: new Array(36).fill(0) } };
  addNativeYard(state, YARD, { x: 5, y: 5, roadAccessX: 5, roadAccessY: 6 }, [{ resource: ResourceId.Sandstone, amount: 800 }]);
  state.storages = [null, { buildingId: YARD, inUse: true, resourceState: {} }];
  return state;
}

/**
 * Adds a walker of the given type that belongs to a home.
 * @param {{walkers: Array<Object>}} state fixture state
 * @param {number} type walker type id
 * @returns {Object} the walker record
 */
function addWalker(state, type) {
  const walker = { id: state.walkers.length, type, state: WalkerState.Alive, buildingId: CAMP, actionState: 8, waitTicks: 0, leadingWalkerId: 0 };
  state.walkers.push(walker);
  return walker;
}

/**
 * First single part (kinds 4 to 10) of the table, as a part index.
 * @returns {number} part index
 */
function singlePartIndex() {
  for (let part = 0; part < MAUSOLEUM_PART_COUNT; part++) {
    const kind = mausoleumPartKind(part);
    if (kind >= 4 && kind <= 10 && (MAUSOLEUM_PART_ROWS[part][3] & 3840) === 0) return part;
  }
  return -1;
}

/**
 * First part that carries a block with a free subtile, as a part index.
 * @returns {number} part index, or -1 when the table has none
 */
function blockPartIndex() {
  for (let part = 4; part < MAUSOLEUM_PART_COUNT; part++) {
    const kind = MAUSOLEUM_PART_ROWS[part][3];
    if (mausoleumBlockOffset(kind) >= 0 && mausoleumNextSubtile(kind, 0) !== 0 && (kind & 255) > 3) return part;
  }
  return -1;
}

test("a laborer is sent to a single part and raises it from stage 0 to ground after its work ticks", () => {
  const state = mausoleumCity();
  const part = ROOT + singlePartIndex();
  assert.ok(part > ROOT, "table has a single part");
  const laborer = addWalker(state, LABORER);
  assert.equal(mausoleumCheckWork(state, part, laborer, false), true);
  assert.equal(laborer.actionState, 8, "a check without assign changes nothing");
  assert.equal(mausoleumFindWork(state, laborer) > 0, true, "the finder claims a part");
  const claimed = state.buildings.findIndex((b) => b && b.monumentWorkerId === laborer.id);
  assert.ok(claimed > 0);
  assert.equal(laborer.actionState, LABORER_RETURNING_TO_MAUSOLEUM);
  assert.equal(laborer.destinationX, state.buildings[claimed].roadAccessX);
  assert.equal(laborer.destinationY, state.buildings[claimed].roadAccessY);
  assert.equal(laborer.destinationGridOffset, state.buildings[claimed].gridOffset);
  for (let t = 0; t < 49; t++) mausoleumWork(state, claimed, laborer, 8);
  assert.equal(state.buildings[claimed].monumentStage, 0, "the part waits for the work ticks");
  mausoleumWork(state, claimed, laborer, 8);
  assert.equal(state.buildings[claimed].monumentStage, 1, "the part rises to ground");
  assert.equal(state.buildings[claimed].monumentWorkerId, 0, "the part is released");
  assert.equal(laborer.actionState, 8, "the laborer takes the done action");
});

test("a held part is released when its walker is gone and the walker kind decides the claim", () => {
  const state = mausoleumCity();
  const part = ROOT + singlePartIndex();
  const mason = addWalker(state, STONEMASON);
  state.buildings[part].monumentWorkerId = mason.id;
  mason.actionState = 8;
  assert.equal(mausoleumWorkerActive(state, part), false, "a roaming mason does not hold a part");
  assert.equal(state.buildings[part].monumentWorkerId, 0);
  mason.actionState = GOING_TO_SITE;
  state.buildings[part].monumentWorkerId = mason.id;
  assert.equal(mausoleumWorkerActive(state, part), true);
});

test("a carpenter needs the low blocks done and a stonemason needs a ground-stage block part", () => {
  const state = mausoleumCity();
  const index = blockPartIndex();
  assert.ok(index >= 0);
  const part = ROOT + index;
  const carpenter = addWalker(state, CARPENTER);
  const mason = addWalker(state, STONEMASON);
  assert.equal(mausoleumCheckWork(state, part, carpenter, true), false, "no carpenter work before the low blocks are done");
  assert.equal(mausoleumCheckWork(state, part, mason, true), false, "no mason work on a part that is not at ground");
  state.buildings[part].monumentStage = 1;
  assert.equal(mausoleumCheckWork(state, part, mason, true), true);
  assert.equal(mason.actionState, GOING_TO_SITE);
  assert.equal(state.buildings[part].monumentWorkerId, mason.id);
  state.buildings[ROOT].complexProgressFlags = MausoleumFlag.lowDone;
  state.buildings[part].monumentWorkerId = 0;
  assert.equal(mausoleumCheckWork(state, part, carpenter, true), true);
  assert.equal(carpenter.actionState, GOING_TO_SITE);
});

test("a laborer fetches sandstone for a waiting stonemason and links to it", () => {
  const state = mausoleumCity();
  const index = blockPartIndex();
  const part = ROOT + index;
  state.buildings[part].monumentStage = 1;
  const mason = addWalker(state, STONEMASON);
  mason.actionState = MASON_WAITING;
  state.buildings[part].monumentWorkerId = mason.id;
  const laborer = addWalker(state, LABORER);
  laborer.destinationGridOffset = 4321;
  assert.equal(mausoleumCheckWork(state, part, laborer, true), true);
  assert.equal(laborer.actionState, LABORER_GOING_TO_STORAGE);
  /* The fetch writes the yard's road access tile only; the destination offset keeps its old value. */
  assert.deepEqual([laborer.destinationX, laborer.destinationY, laborer.destinationGridOffset], [5, 6, 4321]);
  assert.equal(laborer.carrierStockIndex, ResourceId.Sandstone);
  assert.equal(laborer.entertainmentBuildingId, YARD);
  assert.equal(laborer.leadingWalkerId, mason.id);
  assert.equal(mason.leadingWalkerId, laborer.id);
  const second = addWalker(state, LABORER);
  assert.equal(mausoleumCheckWork(state, part, second, false), false, "with a partner on its way the final check applies: a ground part waits for the started run");
  state.buildings[ROOT].complexProgressFlags = MausoleumFlag.started | MausoleumFlag.fullDone;
  assert.equal(mausoleumCheckWork(state, part, second, false), false, "the part is held by the mason");
});

test("a stonemason's block step adds a subtile after its work ticks and releases the part", () => {
  const state = mausoleumCity();
  const index = blockPartIndex();
  const part = ROOT + index;
  const block = ROOT + mausoleumBlockOffset(MAUSOLEUM_PART_ROWS[index][3]);
  state.buildings[part].monumentStage = 1;
  const mason = addWalker(state, STONEMASON);
  state.buildings[part].monumentWorkerId = mason.id;
  mason.actionState = 11;
  for (let t = 0; t < 49; t++) mausoleumWork(state, part, mason, 12);
  assert.equal(mason.actionState, 11, "the step is still running");
  mausoleumWork(state, part, mason, 12);
  assert.equal(mason.actionState, 12, "the mason goes home after its step");
  assert.notEqual(state.buildings[block].monumentStage & 255, 0, "a subtile is laid");
  assert.equal(state.buildings[part].monumentWorkerId, 0);
});
