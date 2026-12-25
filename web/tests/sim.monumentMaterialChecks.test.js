// Tests for the library, Caesareum and lighthouse work (js/sim/monumentMaterialChecks.js, monumentStageWork.js): worker
// claims, the laborer's material fetch, the carrier test, the counted haul, the stage work and the part records.
import test from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import {
  caesareumCheckWork, caesareumFindWork, caesareumWorkerActive, libraryCheckWork, libraryFindWork, libraryWorkerActive,
  lighthouseCheckWork, lighthouseWorkerActive,
} from "../js/sim/monumentMaterialChecks.js";
import {
  caesareumWork, handCountedBlock, libraryAdvanceStage, libraryWork, lighthouseAdvanceStage, lighthouseWork, resetMonumentSpots,
} from "../js/sim/monumentStageWork.js";
import { writeSeededMonumentPart } from "../js/sim/seededMonumentRecords.js";
import { writeChainedParts } from "./monumentRecordFixture.js";
import { monumentFootprint } from "../js/sim/monumentPlacement.js";

const LABORER = 85;
const CARPENTER = 79;
const STONEMASON = 81;

/**
 * Builds a state with `count` parts of one monument type at records 1.. and walkers 1 laborer, 2 stone mason, 3 carpenter.
 * @param {number} type BuildingType value
 * @param {number} count part count
 * @param {number} stage starting stage of every part
 * @returns {Object} state
 */
function makeState(type, count, stage = 0) {
  const buildings = [null];
  for (let k = 0; k < count; k++) {
    buildings.push({ id: k + 1, state: BuildingState.InUse, buildingType: type, subtype: k, monumentStage: stage, monumentWorkerId: 0,
      complexProgressFlags: 0, x: 10 + k, y: 10, roadAccessX: 10, roadAccessY: 9, gridOffset: 500 + k });
  }
  const walker = (id, kind, fields = {}) => ({ id, type: kind, state: WalkerState.Alive, actionState: 8, waitTicks: 0, leadingWalkerId: 0, ...fields });
  const spot = (extra = {}) => ({ walkerId: 0, walkerAction: 0, workRemaining: 0, script: -1, sequence: -1, frame: 0, mode: 3, reverse: 0, ...extra });
  const group = (tag) => [
    { spot: spot({ workRemaining: 2 }), tag, aux: CARPENTER, initialWorkRemaining: 2 },
    { spot: spot({ workRemaining: 1 }), tag, aux: STONEMASON, initialWorkRemaining: 1 },
  ];
  return {
    buildings,
    walkers: [null, walker(1, LABORER), walker(2, STONEMASON), walker(3, CARPENTER)],
    monumentAnimation: { scripts: [], library: group(stage), caesareum: group(stage), lighthouse: group(stage), abuSimbel: [] },
  };
}

test("the Caesareum claim is active for a working builder and released for a stranger or a gone walker", () => {
  const state = makeState(BuildingType.Caesareum, 9);
  state.buildings[1].monumentWorkerId = 3;
  state.walkers[3].actionState = 10;
  assert.equal(caesareumWorkerActive(state, 1), true);
  state.walkers[3].actionState = 11;
  assert.equal(caesareumWorkerActive(state, 1), false);
  assert.equal(state.buildings[1].monumentWorkerId, 3);
  state.walkers[3].state = WalkerState.Unused;
  assert.equal(caesareumWorkerActive(state, 1), false);
  assert.equal(state.buildings[1].monumentWorkerId, 0);
  state.buildings[1].monumentWorkerId = 1;
  state.walkers[1].actionState = 34;
  assert.equal(caesareumWorkerActive(state, 1), true);
  state.walkers[1].actionState = 29;
  assert.equal(caesareumWorkerActive(state, 1), false);
});

test("a carpenter or stone mason is sent to the Caesareum part of kind 0 only while a spot is free", () => {
  const state = makeState(BuildingType.Caesareum, 9);
  assert.equal(caesareumCheckWork(state, 2, state.walkers[3], true), false);
  assert.equal(caesareumCheckWork(state, 1, state.walkers[3], false), true);
  assert.equal(state.buildings[1].monumentWorkerId, 0);
  assert.equal(caesareumFindWork(state, state.walkers[3]), 1);
  assert.equal(state.buildings[1].monumentWorkerId, 3);
  assert.equal(state.walkers[3].actionState, 9);
  assert.equal(state.walkers[3].destinationGridOffset, 500);
  assert.equal(caesareumFindWork(state, state.walkers[2]), 0);
  state.buildings[1].monumentWorkerId = 0;
  state.monumentAnimation.caesareum[1].spot.workRemaining = 0;
  assert.equal(caesareumCheckWork(state, 1, state.walkers[2], false), false);
});

test("a laborer fetches for the waiting Caesareum mason: marble, granite at stage 18, counted haul restarts the mason", () => {
  const state = makeState(BuildingType.Caesareum, 9);
  state.buildings[1].monumentWorkerId = 2;
  const laborer = state.walkers[1];
  assert.equal(caesareumCheckWork(state, 1, laborer, false), false);
  state.walkers[2].actionState = 10;
  assert.equal(caesareumCheckWork(state, 1, laborer, false), true);
  state.storages = [];
  caesareumCheckWork(state, 1, laborer, true);
  assert.equal(laborer.state, WalkerState.Dead);
  laborer.state = WalkerState.Alive;
  state.walkers[2].leadingWalkerId = 1;
  laborer.leadingWalkerId = 2;
  laborer.actionState = 34;
  assert.equal(caesareumCheckWork(state, 1, laborer, false), false);
  laborer.actionState = 29;
  assert.equal(caesareumCheckWork(state, 1, laborer, false), true);
  assert.equal(state.walkers[2].leadingWalkerId, 0);
  state.walkers[2].leadingWalkerId = 1;
  handCountedBlock(state, laborer, "caesareum");
  assert.equal(state.walkers[2].actionState, 10);
  handCountedBlock(state, laborer, "caesareum");
  assert.equal(state.walkers[2].actionState, 11);
  assert.equal(laborer.actionState, 29);
});

test("the Caesareum work step advances the stage with the last spot step and clears the claim", () => {
  const state = makeState(BuildingType.Caesareum, 9);
  const mason = state.walkers[2];
  state.buildings[1].monumentWorkerId = 2;
  state.monumentAnimation.caesareum[0].spot.workRemaining = 0;
  caesareumWork(state, 2, mason, 12);
  assert.equal(state.buildings[1].monumentStage, 0);
  caesareumWork(state, 1, mason, 12);
  assert.equal(state.buildings[1].monumentStage, 1);
  assert.equal(state.buildings[1].monumentWorkerId, 0);
  assert.equal(mason.actionState, 12);
});

test("the lighthouse works its tower part, always fetches marble and completes at stage nine", () => {
  const state = makeState(BuildingType.Lighthouse, 2);
  assert.equal(lighthouseCheckWork(state, 2, state.walkers[3], false), false);
  assert.equal(lighthouseCheckWork(state, 1, state.walkers[3], true), true);
  assert.equal(lighthouseWorkerActive(state, 1), true);
  state.walkers[3].actionState = 12;
  assert.equal(lighthouseWorkerActive(state, 1), false);
  lighthouseWork(state, 2, state.walkers[3], 11);
  state.buildings[1].monumentStage = 8;
  state.monumentAnimation.lighthouse.forEach((e) => { e.tag = 8; e.spot.workRemaining = 1; });
  state.walkers[3].actionState = 10;
  lighthouseWork(state, 1, state.walkers[3], 11);
  lighthouseWork(state, 1, state.walkers[2], 11);
  assert.equal(state.buildings[1].monumentStage, 9);
  assert.equal(state.buildings[1].complexProgressFlags & 1, 1);
  assert.equal(lighthouseAdvanceStage(state.buildings, 1), false);
});

test("a library part is raised by one laborer in a hundred ticks and the last part advances every part", () => {
  const state = makeState(BuildingType.AlexandriaLibrary, 25, 1);
  const laborer = state.walkers[1];
  assert.equal(libraryCheckWork(state, 4, state.walkers[3], false), false);
  assert.equal(libraryCheckWork(state, 4, laborer, true), true);
  assert.equal(laborer.actionState, 32);
  assert.equal(laborer.entertainmentBuildingId, 4);
  assert.equal(libraryCheckWork(state, 4, state.walkers[2], false), false);
  state.buildings.slice(1).forEach((part) => { if (part.id !== 4) part.monumentStage = 2; });
  laborer.waitTicks = 0;
  for (let tick = 0; tick < 100; tick += 1) libraryWork(state, 4, laborer, 8);
  assert.equal(state.buildings[4].monumentStage, 1);
  libraryWork(state, 4, laborer, 8);
  assert.equal(laborer.actionState, 8);
  assert.equal(state.buildings.slice(1).every((part) => part.monumentStage === 3), true);
  assert.deepEqual([state.buildings[7].roadAccessX, state.buildings[7].roadAccessY], [13, 21]);
});

test("a built library sends builders to the main part and fetches copper at stage 16, marble otherwise", () => {
  const state = makeState(BuildingType.AlexandriaLibrary, 25, 3);
  state.monumentAnimation.library.forEach((e) => { e.tag = 3; });
  assert.equal(libraryFindWork(state, state.walkers[2]), 1);
  assert.equal(state.buildings[1].monumentWorkerId, 2);
  assert.equal(state.walkers[2].entertainmentBuildingId, 16);
  assert.equal(state.walkers[2].actionState, 9);
  state.walkers[2].actionState = 10;
  assert.equal(libraryWorkerActive(state, 5), true);
  assert.equal(libraryCheckWork(state, 5, state.walkers[3], false), false);
  assert.equal(libraryCheckWork(state, 5, state.walkers[1], false), true);
  assert.equal(libraryAdvanceStage(state.buildings, 9), true);
  assert.equal(state.buildings[25].monumentStage, 4);
});

test("placement writes the library and lighthouse part records and resets the spots", () => {
  const state = { buildings: [null], gridStart: 0, monumentAnimation: makeState(BuildingType.Lighthouse, 2).monumentAnimation };
  for (let id = 1; id <= 40; id++) state.buildings.push({ id, state: BuildingState.Unused });
  state.buildings[1].state = BuildingState.InUse;
  const library = monumentFootprint(BuildingType.AlexandriaLibrary, 40, 40);
  assert.equal(library.length, 25);
  writeChainedParts(state, 1, library.length, (id, part) => writeSeededMonumentPart(state, BuildingType.AlexandriaLibrary, id, part, library[part], 0));
  assert.equal(state.buildings[25].subtype, 24);
  assert.equal(state.buildings[3].monumentStage, 1);
  assert.equal(state.buildings[3].monumentIsRoot, 1);
  const lighthouse = monumentFootprint(BuildingType.Lighthouse, 80, 80);
  state.buildings[30].state = BuildingState.InUse;
  writeChainedParts(state, 30, lighthouse.length, (id, part) => writeSeededMonumentPart(state, BuildingType.Lighthouse, id, part, lighthouse[part], 0));
  assert.equal(state.buildings[31].prevPartBuildingId, 30);
  assert.equal(state.buildings[31].monumentIsRoot, 0);
  state.monumentAnimation.lighthouse[0].spot.workRemaining = 0;
  resetMonumentSpots(state, "lighthouse");
  assert.equal(state.monumentAnimation.lighthouse[0].spot.workRemaining, 2);
  assert.equal(state.monumentHaulPending.lighthouse, 0);
});
