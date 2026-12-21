import test from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { SUN_TEMPLE_PARTS } from "../js/sim/monumentPlacement.js";
import {
  SunTempleFlag, sunTempleAdvanceStage, sunTempleCheckWork, sunTempleFindWork, sunTempleWork, sunTempleWorkerActive,
  resetSunTempleSpots,
} from "../js/sim/sunTempleWorkers.js";

const LABORER = 85;
const CARPENTER = 79;
const STONEMASON = 81;

/**
 * Builds a state with one sun temple at records 1 to 100 and three walkers (1 laborer, 2 stone mason, 3 carpenter).
 * @returns {Object} state with buildings, walkers and a two-spot monument registry
 */
function makeState() {
  const buildings = [null];
  SUN_TEMPLE_PARTS.forEach((row, index) => buildings.push({
    id: index + 1, state: BuildingState.InUse, buildingType: BuildingType.SunTemple, subtype: index, monumentStage: 0,
    monumentWorkerId: 0, complexProgressFlags: 0, x: 10 + index, y: 10, roadAccessX: 10 + index, roadAccessY: 9, gridOffset: 500 + index,
  }));
  const walker = (id, type, fields = {}) => ({ id, type, state: WalkerState.Alive, actionState: 8, waitTicks: 0, leadingWalkerId: 0, ...fields });
  const spot = (extra) => ({ walkerId: 0, walkerAction: 0, workRemaining: 0, script: -1, sequence: -1, frame: 0, mode: 3, reverse: 0, ...extra });
  return {
    buildings,
    walkers: [null, walker(1, LABORER), walker(2, STONEMASON), walker(3, CARPENTER)],
    monumentAnimation: {
      scripts: [],
      sunTemple: [
        { spot: spot(), tag: 0, aux: CARPENTER, initialWorkRemaining: 2 },
        { spot: spot(), tag: 1, aux: STONEMASON, initialWorkRemaining: 1 },
      ],
    },
  };
}

test("a laborer raises a cornerstone once the complete flag allows it, and the part is claimed", () => {
  const state = makeState();
  const laborer = state.walkers[1];
  assert.equal(sunTempleCheckWork(state, 2, laborer, false), true);
  assert.equal(sunTempleCheckWork(state, 2, laborer, true), true);
  assert.equal(state.buildings[2].monumentWorkerId, 1);
  assert.equal(laborer.actionState, 24);
  assert.equal(laborer.destinationX, 11);
  assert.equal(sunTempleWorkerActive(state, 2), true);
  laborer.actionState = 29;
  assert.equal(sunTempleWorkerActive(state, 2), false);
  assert.equal(state.buildings[2].monumentWorkerId, 0);
  laborer.actionState = 25;
  state.buildings[2].monumentWorkerId = 1;
  assert.equal(sunTempleWorkerActive(state, 2), true);
  assert.equal(sunTempleCheckWork(state, 2, state.walkers[2], false), false);
});

test("the work step advances the part after fifty ticks, sets the root flag and releases the claim", () => {
  const state = makeState();
  const laborer = state.walkers[1];
  state.buildings[2].monumentWorkerId = 1;
  laborer.actionState = 25;
  for (let tick = 0; tick < 49; tick += 1) sunTempleWork(state, 2, laborer, 8);
  assert.equal(state.buildings[2].monumentStage, 0);
  sunTempleWork(state, 2, laborer, 8);
  assert.equal(state.buildings[2].monumentStage, 1);
  assert.equal(state.buildings[2].monumentWorkerId, 0);
  assert.equal(laborer.actionState, 8);
  state.buildings[2].monumentStage = 1;
  laborer.waitTicks = 49;
  sunTempleWork(state, 2, laborer, 8);
  assert.equal(state.buildings[2].monumentStage, 2);
});

test("a cornerstone at stage one waits for the stone mason and then for a fetching laborer", () => {
  const state = makeState();
  state.buildings[1].complexProgressFlags = SunTempleFlag.complete;
  state.buildings[2].monumentStage = 1;
  const mason = state.walkers[2];
  const laborer = state.walkers[1];
  assert.equal(sunTempleCheckWork(state, 2, laborer, false), false);
  assert.equal(sunTempleCheckWork(state, 2, mason, true), true);
  assert.equal(mason.actionState, 9);
  assert.equal(state.buildings[2].monumentWorkerId, 2);
  mason.actionState = 10;
  assert.equal(sunTempleCheckWork(state, 2, state.walkers[3], false), false);
  assert.equal(sunTempleCheckWork(state, 2, laborer, false), true);
  /* No storage yard holds sandstone: the assigned laborer dies, as the native fetch does. */
  assert.equal(sunTempleCheckWork(state, 2, laborer, true), true);
  assert.equal(laborer.state, WalkerState.Dead);
});

test("a carrier that already has an active paired laborer needs no second one", () => {
  const state = makeState();
  state.buildings[1].complexProgressFlags = SunTempleFlag.complete;
  state.buildings[2].monumentStage = 1;
  state.buildings[2].monumentWorkerId = 2;
  state.walkers[2].actionState = 10;
  state.walkers[2].leadingWalkerId = 4;
  state.walkers.push({ id: 4, type: LABORER, state: WalkerState.Alive, actionState: 15, leadingWalkerId: 2 });
  assert.equal(sunTempleCheckWork(state, 2, state.walkers[1], false), false);
  state.walkers[4].actionState = 29;
  assert.equal(sunTempleCheckWork(state, 2, state.walkers[1], false), true);
  assert.equal(state.walkers[2].leadingWalkerId, 0);
});

test("the main part gives a carpenter a spot of the stage and the carpenter's spot work advances the stage", () => {
  const state = makeState();
  const carpenter = state.walkers[3];
  assert.equal(sunTempleCheckWork(state, 1, state.walkers[2], false), false);
  assert.equal(sunTempleFindWork(state, carpenter), 0);
  resetSunTempleSpots(state);
  assert.equal(state.monumentAnimation.sunTemple[0].spot.workRemaining, 2);
  assert.equal(sunTempleFindWork(state, carpenter), 1);
  assert.equal(carpenter.actionState, 10);
  assert.equal(state.buildings[1].monumentWorkerId, 3);
  sunTempleWork(state, 1, carpenter, 11);
  assert.equal(state.monumentAnimation.sunTemple[0].spot.walkerId, 3);
  assert.equal(carpenter.actionState, 10);
  sunTempleWork(state, 1, carpenter, 11);
  assert.equal(state.buildings[1].monumentStage, 1);
  assert.equal(carpenter.actionState, 11);
});

test("the last wall part sets the walls flag and the last column part the column flags", () => {
  const state = makeState();
  const laborer = state.walkers[1];
  SUN_TEMPLE_PARTS.forEach((row, index) => {
    if (row.kind >= 2 && row.kind <= 7) state.buildings[index + 1].monumentStage = 2;
    if (row.kind >= 8 && row.kind <= 11) state.buildings[index + 1].monumentStage = 2;
  });
  const wall = SUN_TEMPLE_PARTS.findIndex((row) => row.kind === 7);
  state.buildings[wall + 1].monumentStage = 1;
  laborer.waitTicks = 49;
  sunTempleWork(state, wall + 1, laborer, 8);
  assert.equal(state.buildings[1].complexProgressFlags & SunTempleFlag.wallsDone, SunTempleFlag.wallsDone);
  const column = SUN_TEMPLE_PARTS.findIndex((row) => row.kind === 8);
  state.buildings[column + 1].monumentStage = 1;
  laborer.waitTicks = 49;
  sunTempleWork(state, column + 1, laborer, 8);
  assert.equal(state.buildings[1].complexProgressFlags & SunTempleFlag.columnsDone, SunTempleFlag.columnsDone);
  assert.equal(state.buildings[1].complexProgressFlags & SunTempleFlag.columnsStarted, SunTempleFlag.columnsStarted);
});

test("the main part stage 13 sets the complete flag and stops", () => {
  const state = makeState();
  state.buildings[1].monumentStage = 12;
  sunTempleAdvanceStage(state.buildings, 1);
  assert.equal(state.buildings[1].monumentStage, 13);
  assert.equal(state.buildings[1].complexProgressFlags & SunTempleFlag.complete, SunTempleFlag.complete);
  sunTempleAdvanceStage(state.buildings, 1);
  assert.equal(state.buildings[1].monumentStage, 13);
});
