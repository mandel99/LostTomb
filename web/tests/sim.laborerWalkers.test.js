// Tests for the monument laborers (js/sim/laborerWalkers.js): the site search, the camp leave, the haul and rest
// steps, the death rules and the image group per action.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { LABORER_TYPE, LaborerAction, WALKER_UPDATES, findLaborerWork, haulActionFor, updateLaborer } from "../js/sim/laborerWalkers.js";
import { LaborerImageGroup } from "../js/sim/walkerImages.js";
import { MonumentKind, createMonumentSite } from "../js/sim/monuments.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/**
 * Builds a city state with one work camp (building 1) and a pyramid site (building 2) that still needs stone.
 * @param {Object} [options] overrides: site stone needed and the camp state
 * @returns {Object} city state
 */
function makeState({ stoneNeeded = 1000, campState = BuildingState.InUse, kind = MonumentKind.pyramid } = {}) {
  const buildings = [null,
    { id: 1, state: campState, x: 5, y: 5, roadAccessX: 5, roadAccessY: 6, gridOffset: 0, assignedWalkerCount: 1 },
    { id: 2, state: BuildingState.InUse, x: 20, y: 20, roadAccessX: 20, roadAccessY: 21, gridOffset: 0 },
  ];
  return {
    buildings,
    walkers: [null],
    monumentSites: [createMonumentSite(2, kind, stoneNeeded)],
    orientation: 0,
  };
}

/**
 * Builds a laborer walker record for a camp (building 1).
 * @param {Object} [fields] fields to override
 * @returns {Object} walker record
 */
function makeLaborer(fields = {}) {
  return {
    id: 1, type: LABORER_TYPE, state: WalkerState.Alive, buildingId: 1, x: 5, y: 6,
    direction: 0, previousDirection: 0, animationFrame: 0, laborerCycle: 0, waitTicks: 0, roamLength: 0,
    maxRoamLength: 0, actionState: LaborerAction.idle, leadingWalkerId: 0, entertainmentBuildingId: 0,
    destinationX: 0, destinationY: 0, destinationGridOffset: 0, laborerSiteId: 0, retryCount: 0,
    ...fields,
  };
}

test("the laborer update is registered for the laborer walker type", () => {
  assert.equal(LABORER_TYPE, 85);
  assert.equal(WALKER_UPDATES[85], updateLaborer);
});

test("the search picks the nearest monument site that needs stone", () => {
  const state = makeState();
  state.monumentSites.push(createMonumentSite(3, MonumentKind.pyramid, 50));
  state.buildings[3] = { id: 3, state: BuildingState.InUse, x: 8, y: 8, roadAccessX: 8, roadAccessY: 9, gridOffset: 0 };
  const walker = makeLaborer();
  assert.equal(findLaborerWork(state, walker), true);
  assert.equal(walker.entertainmentBuildingId, 3);
  assert.equal(walker.actionState, LaborerAction.haulingToPyramid);
  assert.equal(walker.destinationX, 8);
});

test("a finished, ready or unsupported site is not a candidate", () => {
  const state = makeState({ kind: MonumentKind.obelisk });
  const walker = makeLaborer();
  assert.equal(findLaborerWork(state, walker), false);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(haulActionFor(MonumentKind.obelisk), null);
  /* The sun temple has no stone counter: its laborers fetch for the waiting mason (sunTempleWorkers.js). */
  assert.equal(haulActionFor(MonumentKind.sunTemple), null);
});

test("a laborer leaves its camp, then finds work, when the camp is on the road", () => {
  const state = makeState();
  const walker = makeLaborer();
  state.walkers.push(walker);
  updateLaborer(state, walker);
  assert.equal(walker.actionState, LaborerAction.leavingCamp);
  updateLaborer(state, walker);
  assert.equal(walker.actionState, LaborerAction.haulingToPyramid);
  assert.equal(walker.entertainmentBuildingId, 2);
});

test("a laborer whose camp is no longer in use dies and frees no slot", () => {
  const state = makeState({ campState: BuildingState.Rubble });
  const walker = makeLaborer();
  updateLaborer(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(state.buildings[1].assignedWalkerCount, 1);
});

test("arrival at the sun temple hands the load to the waiting mason and the laborer rests, then goes idle", () => {
  const state = makeState({ stoneNeeded: 1000, kind: MonumentKind.sunTemple });
  state.walkers.push(null, { id: 2, type: 81, state: WalkerState.Alive, actionState: 10, waitTicks: 5 });
  const walker = makeLaborer({
    actionState: LaborerAction.haulingToSunTemple, entertainmentBuildingId: 2, leadingWalkerId: 2,
    direction: WalkerDirection.arrived,
  });
  updateLaborer(state, walker);
  assert.equal(state.monumentSites[0].stoneDelivered, 0);
  assert.equal(state.walkers[2].actionState, 11);
  assert.equal(state.walkers[2].waitTicks, 0);
  assert.equal(walker.actionState, LaborerAction.resting);
  for (let tick = 0; tick < 43; tick += 1) updateLaborer(state, walker);
  assert.equal(walker.actionState, LaborerAction.idle);
});

test("a blocked haul calls the detach hook and keeps the laborer", () => {
  const state = makeState();
  let detached = 0;
  state.laborerHooks = { detachSlot: () => { detached += 1; } };
  const walker = makeLaborer({
    actionState: LaborerAction.haulingToPyramid, entertainmentBuildingId: 2,
    direction: WalkerDirection.reroute,
  });
  updateLaborer(state, walker);
  assert.equal(detached, 1);
  assert.equal(walker.state, WalkerState.Alive);
  assert.equal(state.monumentSites[0].stoneDelivered, 0);
});

test("a lost haul sends the laborer idle", () => {
  const state = makeState();
  const walker = makeLaborer({
    actionState: LaborerAction.haulingToSunTemple, entertainmentBuildingId: 2,
    direction: WalkerDirection.lost,
  });
  updateLaborer(state, walker);
  assert.equal(walker.actionState, LaborerAction.idle);
});

test("the haul image uses the haul group and the facing offset", () => {
  const state = makeState();
  const walker = makeLaborer({
    actionState: LaborerAction.haulingToSunTemple, animationFrame: 3, direction: WalkerDirection.right,
  });
  updateLaborer(state, walker);
  assert.equal(walker.imageGroup, LaborerImageGroup.haul);
  assert.equal(walker.imageOffset, 4 * 8 + 2);
});

test("a farm walk whose farm is gone looks for monument work", () => {
  const state = makeState();
  const walker = makeLaborer({ actionState: LaborerAction.goingToFarm, laborerSiteId: 9 });
  updateLaborer(state, walker);
  assert.equal(walker.actionState, LaborerAction.haulingToPyramid);
});

test("a laborer keeps waiting for a mason that moved on to a complex with blocks left, and idles at a mausoleum", () => {
  for (const [buildingType, action] of [[BuildingType.AlexandriaLibrary, LaborerAction.waitingForTeam], [BuildingType.Mausoleum, LaborerAction.idle]]) {
    const state = makeState();
    Object.assign(state.buildings[2], { buildingType, subtype: 0, pyramidWorkerId: 0, monumentRemainingBlocks: 5 });
    const cells = 228 * 228;
    state.grids = { terrain: new Uint32Array(cells), buildingIds: new Int16Array(cells) };
    state.grids.buildingIds[500] = 2;
    state.walkers.push(makeLaborer({ actionState: LaborerAction.waitingForTeam, leadingWalkerId: 2 }),
      { id: 2, type: 82, state: WalkerState.Alive, actionState: 8, destinationGridOffset: 500 });
    updateLaborer(state, state.walkers[1]);
    assert.equal(state.walkers[1].actionState, action);
  }
});
