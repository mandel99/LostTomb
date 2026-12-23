// Tests for the plagued citizen walker (js/sim/walkerTypes/plagueCitizen.js), the tutorial flags of the city
// (js/sim/tutorialFlags.js and the warehouse checks of js/sim/cityPhasesB.js) and the legion warnings of
// js/sim/legionRoute.js.
import { test } from "node:test";
import assert from "node:assert/strict";
import { updatePlagueCitizen, PlagueCitizenAction, PLAGUED_CITIZEN_TYPE } from "../js/sim/walkerTypes/plagueCitizen.js";
import { checkStoredTutorial, tutorialIsDue, updateTutorialMissionMessages, TUTORIAL_BRICKS_STORED, TUTORIAL_SCRIBE } from "../js/sim/tutorialFlags.js";
import { ResourceId } from "../js/sim/buildMenu.js";
import { legionMoveTo } from "../js/sim/legionRoute.js";
import { WalkerState } from "../js/sim/cityState.js";

const GRID_SIDE = 228;
/** Terrain flag of a road tile (the walkers.js ROAD_FLAG value). */
const ROAD_FLAG = 64;
/** Routing class that blocks a legion (native class 1). */
const ROUTE_BLOCKED = 1;

/** Grids of an empty map with the given road tiles. */
function gridsWithRoads(roads = []) {
  const size = GRID_SIDE * GRID_SIDE;
  const terrain = new Uint32Array(size);
  for (const [x, y] of roads) terrain[y * GRID_SIDE + x] = ROAD_FLAG;
  return {
    terrain, images: new Uint32Array(size), buildingIds: new Uint16Array(size),
    footprints: new Uint8Array(size), edges: new Uint8Array(size), random: new Uint8Array(size),
  };
}

/** A plagued citizen record at its home building 1. */
function citizen(actionState) {
  return {
    id: 1, type: PLAGUED_CITIZEN_TYPE, state: WalkerState.Alive, actionState, buildingId: 1, waitTicks: 500,
    x: 10, y: 10, gridOffset: 10 * GRID_SIDE + 10, direction: 0, previousDirection: 0, animationFrame: 0,
    roamLength: 0, destinationGridOffset: 0, useCrossCountry: 0, isGhost: 0,
  };
}

test("a plagued citizen with a road near its home walks cross-country to the road and then roams", () => {
  const state = {
    buildings: [null, { x: 10, y: 10, size: 2 }], grids: gridsWithRoads([[10, 9]]), orientation: 0,
  };
  const walker = citizen(PlagueCitizenAction.created);
  walker.crossCountryX = 10 * 15;
  walker.crossCountryY = 10 * 15;
  updatePlagueCitizen(state, walker);
  assert.equal(walker.actionState, PlagueCitizenAction.goingToRoad);
  assert.equal(walker.destinationX, 10);
  assert.equal(walker.destinationY, 9);
  // One pixel a tick (native SpearAdvance with one step): fifteen steps to the next tile, then the arrival tick.
  let ticks = 0;
  while (walker.actionState === PlagueCitizenAction.goingToRoad && ticks < 40) {
    updatePlagueCitizen(state, walker);
    ticks += 1;
  }
  assert.equal(ticks, 16);
  assert.equal(walker.actionState, PlagueCitizenAction.roaming);
  assert.equal(walker.x, 10);
  assert.equal(walker.y, 9);
});

test("a plagued citizen with no road near its home dies at once", () => {
  const state = { buildings: [null, { x: 10, y: 10, size: 2 }], grids: gridsWithRoads([]), orientation: 0 };
  const walker = citizen(PlagueCitizenAction.created);
  updatePlagueCitizen(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("a roaming plagued citizen dies when its roam length reaches the wait ticks", () => {
  const state = { buildings: [null, { x: 10, y: 10, size: 2 }], grids: gridsWithRoads([[10, 9]]), orientation: 0 };
  const walker = citizen(PlagueCitizenAction.roaming);
  walker.roamLength = 499;
  updatePlagueCitizen(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("the warehouse tutorial for bricks needs the scribe flag and 800 stock at the right mission", () => {
  const stored = [];
  stored[ResourceId.Bricks] = 800;
  const state = { missionId: 4, scenarioMode: 0, tutorialFlags: [] };
  assert.equal(checkStoredTutorial(state, TUTORIAL_BRICKS_STORED, TUTORIAL_SCRIBE, stored, ResourceId.Bricks, 800), false);
  state.tutorialFlags[TUTORIAL_SCRIBE] = 1;
  assert.equal(checkStoredTutorial(state, TUTORIAL_BRICKS_STORED, TUTORIAL_SCRIBE, stored, ResourceId.Bricks, 800), true);
  assert.equal(state.tutorialFlags[TUTORIAL_BRICKS_STORED], 1);
});

test("tutorial flags are not due at another mission or in a custom scenario", () => {
  assert.equal(tutorialIsDue({ missionId: 3, scenarioMode: 0, tutorialFlags: [] }, 13), false);
  assert.equal(tutorialIsDue({ missionId: 4, scenarioMode: 1, tutorialFlags: [] }, 13), false);
  assert.equal(tutorialIsDue({ missionId: 4, scenarioMode: 0, tutorialFlags: [] }, 13), true);
});

/** A legion state: one formation whose standard soldier stands at (5, 5) on a grid whose routing class blocks or not. */
function legionState(blocked) {
  const size = GRID_SIDE * GRID_SIDE;
  const citizenRouting = new Int8Array(size).fill(blocked ? ROUTE_BLOCKED : 0);
  return {
    formations: [null, {
      x: 5, y: 5, homeX: 5, homeY: 5, shipWalkerId: 0, standardWalkerId: 1, memberIds: [1], morale: 10,
      cursedBySeth: 0, isAtFort: 0, walkerType: 0, monthsLowMorale: 0,
    }],
    walkers: [null, { id: 1, x: 5, y: 5, actionState: 0 }],
    grids: { ...gridsWithRoads([]), citizenRouting },
  };
}

test("a legion order that no route reaches posts the unreachable warning", () => {
  const state = legionState(true);
  assert.equal(legionMoveTo(state, 9, 9, 1, 0), 0);
  assert.equal(state.cityWarnings[0].warningId, 211);
});

test("a low-morale legion that marches posts the morale warning", () => {
  const state = legionState(false);
  assert.equal(legionMoveTo(state, 9, 9, 1, 0), 1);
  assert.equal(state.cityWarnings[0].warningId, 51);
});

test("the mission message of the current tutorial mission is set once and the legion message is marked posted", () => {
  const state = { missionId: 2, tutorialFlags: new Array(26).fill(0), finishedLegions: [], allowedBuildings: [] };
  updateTutorialMissionMessages(state);
  // Rule 17 belongs to the third tutorial mission (mission id 2); the other mission rules wait for their mission.
  assert.equal(state.tutorialFlags[17], 1);
  assert.equal(state.tutorialFlags.reduce((sum, flag) => sum + flag, 0), 1);
  assert.equal(state.tutorialLegionsMessagePosted, 1);
  const custom = { missionId: 2, scenarioMode: true, tutorialFlags: new Array(26).fill(0) };
  updateTutorialMissionMessages(custom);
  assert.equal(custom.tutorialFlags[17], 0);
});
