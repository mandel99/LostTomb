// Tests for the Abu Simbel work (js/sim/abuSimbelWorkers.js): the root worker claim, the assignment check with its two
// modes, the finder and the spot work step with its stage advance.
import test from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import {
  abuSimbelCheckAssignment, abuSimbelFindWork, abuSimbelWork, abuSimbelWorkerActive,
} from "../js/sim/abuSimbelWorkers.js";

const CARPENTER = 79;
const STONEMASON = 81;
const LABORER = 85;

/**
 * Builds an Abu Simbel of 16 parts at records 1 to 16, a carpenter, a stone mason and a laborer, and two spots of stage 0.
 * @returns {Object} state
 */
function makeState() {
  const buildings = [null];
  for (let k = 0; k < 16; k++) {
    buildings.push({ id: k + 1, state: BuildingState.InUse, buildingType: BuildingType.AbuSimbel, subtype: k, abuSimbelStage: 0,
      monumentStage: 0, monumentWorkerId: 0, x: 10, y: 10, roadAccessX: 8, roadAccessY: 9, gridOffset: 700 + k });
  }
  const walker = (id, type) => ({ id, type, state: WalkerState.Alive, actionState: 11, waitTicks: 0 });
  const spot = (workRemaining) => ({ walkerId: 0, walkerAction: 0, workRemaining, script: -1, sequence: -1, frame: 0, mode: 3, reverse: 0 });
  return {
    buildings,
    walkers: [null, walker(1, CARPENTER), walker(2, STONEMASON), walker(3, LABORER)],
    monumentAnimation: {
      scripts: [],
      abuSimbel: [
        { spot: spot(1), tag: 0, aux: CARPENTER, initialWorkRemaining: 1 },
        { spot: spot(2), tag: 0, aux: STONEMASON, initialWorkRemaining: 2 },
        { spot: spot(1), tag: 1, aux: CARPENTER, initialWorkRemaining: 1 },
      ],
    },
  };
}

test("the claim of Abu Simbel is asked at the root and kept only by a carpenter or mason", () => {
  const state = makeState();
  state.buildings[1].monumentWorkerId = 3;
  assert.equal(abuSimbelWorkerActive(state, 6), false);
  assert.equal(state.buildings[1].monumentWorkerId, 0);
  state.buildings[1].monumentWorkerId = 2;
  state.walkers[2].actionState = 11;
  assert.equal(abuSimbelWorkerActive(state, 6), true);
  state.walkers[2].actionState = 10;
  assert.equal(abuSimbelWorkerActive(state, 6), false);
});

test("a carpenter is sent to the root in mode 0 and keeps working in place in mode 1", () => {
  const state = makeState();
  const carpenter = state.walkers[1];
  assert.equal(abuSimbelCheckAssignment(state, 5, carpenter, false, 0), true);
  assert.equal(state.buildings[1].monumentWorkerId, 0);
  assert.equal(abuSimbelFindWork(state, carpenter), 1);
  assert.equal(carpenter.actionState, 9);
  assert.equal(carpenter.entertainmentBuildingId, 1);
  assert.equal(carpenter.destinationGridOffset, 700);
  assert.equal(state.buildings[1].monumentWorkerId, 1);
  state.buildings[1].monumentWorkerId = 0;
  carpenter.destinationGridOffset = 0;
  assert.equal(abuSimbelFindWork(state, carpenter, 1), 1);
  assert.equal(carpenter.actionState, 10);
  assert.equal(carpenter.destinationGridOffset, 0);
});

test("a stone mason is sent to the root; a laborer has no Abu Simbel work", () => {
  const state = makeState();
  assert.equal(abuSimbelFindWork(state, state.walkers[3]), 0);
  assert.equal(abuSimbelFindWork(state, state.walkers[2]), 1);
  assert.equal(state.walkers[2].actionState, 9);
  assert.equal(abuSimbelCheckAssignment(state, 2, state.walkers[1], false, 0), false);
});

test("the work step counts a spot down, advances the stage with the last spot and ends the work", () => {
  const state = makeState();
  const carpenter = state.walkers[1];
  const mason = state.walkers[2];
  abuSimbelWork(state, 3, carpenter, 11);
  assert.equal(carpenter.isGhost, 1);
  assert.equal(carpenter.actionState, 11);
  assert.equal(state.buildings[1].abuSimbelStage, 0);
  carpenter.actionState = 10;
  abuSimbelWork(state, 3, mason, 11);
  assert.equal(state.monumentAnimation.abuSimbel[1].spot.walkerId, 2);
  assert.equal(state.monumentAnimation.abuSimbel[1].spot.workRemaining, 1);
  abuSimbelWork(state, 3, mason, 11);
  assert.equal(state.buildings[1].abuSimbelStage, 1);
  assert.equal(mason.actionState, 11);
});
