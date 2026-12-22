/** Tests of the locust event (sim/locusts.js): flood month start, farm swarm, eating, leaving and the countdown. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  COUNTDOWN_ARMED, COUNTDOWN_START, LOCUSTS_PER_FARM, LOCUST_TYPE, LocustAction, floodPreviousMonth, startLocusts,
  stepLocusts, tickSoundCountdowns, updateLocust,
} from "../js/sim/locusts.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { LOCUST_IMAGE_GROUPS } from "../js/sim/walkerImages.js";
import { TERRAIN_ROAD } from "../js/sim/roadNetworks.js";

const SIDE = 228;

/**
 * Builds a city state with one barley farm, an unused walker table, a counting random generator and a flood month.
 * @param {Object} [overrides] fields set after the defaults
 * @returns {Object} city state
 */
function locustState(overrides = {}) {
  const terrain = new Uint32Array(SIDE * SIDE);
  for (let x = 0; x < 40; x += 1) terrain[30 * SIDE + x] = TERRAIN_ROAD;
  let seed = 0;
  const farm = {
    state: BuildingState.InUse, buildingType: BuildingType.BarleyFarm, x: 20, y: 30, size: 2, gridOffset: 30 * SIDE + 20,
    farmProgress: 0, numWorkers: 0, farmLaborDays: 0, farmLaborerId: 0, immigrantWalkerId: 0, distanceFromEntry: 0,
  };
  return {
    grids: { terrain }, mapOrigin: 0, mapWidth: 228, mapHeight: 228, month: 5,
    imageGroupBases: { [LOCUST_IMAGE_GROUPS.swarm]: 5000, [LOCUST_IMAGE_GROUPS.eat]: 6000 },
    flood: { seasonMonth: 8 }, locustCountdown: COUNTDOWN_ARMED, currentPlayer: 0,
    buildings: [null, farm], highestBuildingId: 1,
    walkers: Array.from({ length: 300 }, () => ({ state: WalkerState.Unused })),
    rng: { advance: () => { seed += 1; return { random1_15Bit: seed * 7 }; } },
    ...overrides,
  };
}

test("the previous flood month wraps from January to December", () => {
  assert.equal(floodPreviousMonth(0), 11);
  assert.equal(floodPreviousMonth(5), 4);
});

test("the swarm starts two months after the flood month and sets the countdown", () => {
  const state = locustState();
  assert.equal(startLocusts(state), true);
  assert.equal(state.locustCountdown, COUNTDOWN_START);
  const swarm = state.walkers.filter((w) => w.state === WalkerState.Alive && w.type === LOCUST_TYPE);
  assert.equal(swarm.length, LOCUSTS_PER_FARM);
  assert.ok(swarm.every((w) => w.actionState === LocustAction.approach && w.targetBuildingId === 1));
  assert.equal(state.buildings[1].immigrantWalkerId, swarm[swarm.length - 1].id);
});

test("no swarm starts outside the eligible months or when not armed", () => {
  const wrongMonth = locustState({ flood: { seasonMonth: 3 } });
  assert.equal(startLocusts(wrongMonth), false);
  assert.equal(wrongMonth.locustCountdown, COUNTDOWN_ARMED);
  const idle = locustState({ locustCountdown: 0 });
  stepLocusts(idle);
  assert.equal(idle.locustCountdown, 0);
});

test("the countdown falls by one per tick and stops at zero", () => {
  const state = locustState({ locustCountdown: 2 });
  tickSoundCountdowns(state);
  assert.equal(state.locustCountdown, 1);
  tickSoundCountdowns(state);
  tickSoundCountdowns(state);
  assert.equal(state.locustCountdown, 0);
});

test("a locust whose farm is gone dies", () => {
  const state = locustState();
  startLocusts(state);
  const walker = state.walkers.find((w) => w.type === LOCUST_TYPE);
  state.buildings[1].state = BuildingState.Undo;
  updateLocust(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("an eating locust sets the swarm image while the countdown is above the eat limit", () => {
  const state = locustState();
  assert.equal(startLocusts(state), true);
  state.locustCountdown = 2000;
  const walker = state.walkers.find((w) => w.type === LOCUST_TYPE);
  walker.actionState = LocustAction.eat;
  updateLocust(state, walker);
  assert.equal(walker.actionState, LocustAction.eat);
  assert.equal(walker.imageId, 6000 + walker.animationFrame);
  assert.ok(state.buildings[1].farmProgress <= 1000);
});

test("an eating locust leaves once the countdown is at the eat limit", () => {
  const state = locustState({ locustCountdown: 900 });
  const walker = {
    id: 1, type: LOCUST_TYPE, state: WalkerState.Alive, actionState: LocustAction.eat, targetBuildingId: 1,
    animationFrame: 0, waitTicks: 0, roamLength: 5, destinationGridOffset: 0,
  };
  state.walkers[1] = walker;
  updateLocust(state, walker);
  assert.equal(walker.actionState, LocustAction.leave);
  assert.equal(walker.roamLength, 0);
  assert.equal(walker.imageId, 5000 + walker.animationFrame);
});

test("the frogs and hailstorm sound countdowns close the ambient sound at zero; hailstorm runs only in the city window", () => {
  const state = { frogsCountdown: 2, hailstormCountdown: 1, ambientPlaying: 1, locustSound: { track: "x" }, currentWindowId: 5 };
  tickSoundCountdowns(state);
  assert.equal(state.frogsCountdown, 1);
  assert.equal(state.hailstormCountdown, 1, "the hailstorm countdown waits outside the city window");
  state.currentWindowId = 1;
  tickSoundCountdowns(state);
  assert.equal(state.frogsCountdown, 0);
  assert.equal(state.hailstormCountdown, 0);
  assert.equal(state.ambientPlaying, 0);
  assert.equal(state.locustSound, null);
});

test("a locust plague announcement arms the countdown and lowers house sentiment (CityLocustsStart)", async () => {
  const { cityLocustsStart } = await import("../js/sim/godCurses.js");
  const state = { locustCountdown: 0, buildings: [null, { state: 1, houseSize: 1, houseSentiment: 10 }, { state: 1, houseSize: 1, houseSentiment: 60 }, { state: 1, houseSize: 0, houseSentiment: 60 }] };
  cityLocustsStart(state);
  assert.equal(state.locustCountdown, COUNTDOWN_ARMED);
  assert.deepEqual(state.buildings.slice(1).map((b) => b.houseSentiment), [0, 45, 60]);
});
