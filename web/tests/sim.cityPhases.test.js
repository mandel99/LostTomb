// Tests for the ported city tick phases (js/sim/cityPhases.js) on small hand-built states.
import { test } from "node:test";
import assert from "node:assert/strict";
import * as phases from "../js/sim/cityPhases.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Builds a state with plain building and walker tables and a city record with the mood arrays. */
function makeState(overrides = {}) {
  const buildings = Array.from({ length: 12 }, () => ({
    state: BuildingState.Unused, buildingType: 0, housesCovered: 0, taxCollectorService: 0,
    houseSize: 0, housePopulation: 0, houseCrimeRisk: 0, subtype: 0, walkerId: 0, x: 0, y: 0, size: 1,
    player: 0, spawnWaitRandom: 0, serialNumber: 0, moneyValue: 0,
  }));
  const walkers = Array.from({ length: 6 }, () => ({
    state: WalkerState.Unused, type: 0, buildingId: 0, actionState: 0, waitTicks: 0,
  }));
  const city = {
    population: 0, resourcesStored: new Array(36).fill(0), templeComplexPlaced: 1, templeComplexBuildingId: 0,
    godMoods: [0, 0, 0, 0, 0], godDisplayedMoods: [0, 0, 0, 0, 0], godWrathBolts: [0, 0, 0, 0, 0],
    godHappyAnkhs: [0, 0, 0, 0, 0], godMonthsSinceFestival: [0, 0, 0, 0, 0], godLowMoodDelay: 0,
  };
  return {
    city, buildings, walkers, day: 1,
    rng: { advance: () => ({ random1_15Bit: 0 }) },
    ...overrides,
  };
}

test("module exports one function per ported step", () => {
  for (const name of ["stepGodsMood", "stepFlagReset", "stepHousesCovered", "stepResetCounters",
    "stepTaxCollectorDecay", "stepCriminals", "stepMoneyValues"]) {
    assert.equal(typeof phases[name], "function", name);
  }
});

test("flag reset clears the tick flag", () => {
  const state = makeState({ unusedTickFlag: 7 });
  phases.stepFlagReset(state);
  assert.equal(state.unusedTickFlag, 0);
});

test("covered houses drop by one and small counts to zero, skipping towers and unused buildings", () => {
  const state = makeState({ highestBuildingId: 5 });
  state.buildings[1] = { ...state.buildings[1], state: BuildingState.InUse, housesCovered: 5 };
  state.buildings[2] = { ...state.buildings[2], state: BuildingState.InUse, housesCovered: 1 };
  state.buildings[3] = { ...state.buildings[3], state: BuildingState.InUse, housesCovered: 4,
    buildingType: BuildingType.Tower };
  state.buildings[4] = { ...state.buildings[4], state: BuildingState.Unused, housesCovered: 4 };
  phases.stepHousesCovered(state);
  assert.deepEqual(state.buildings.slice(1, 5).map((b) => b.housesCovered), [4, 0, 4, 4]);
});

test("tax collector service decays only for buildings in use", () => {
  const state = makeState({ highestBuildingId: 2 });
  state.buildings[1] = { ...state.buildings[1], state: BuildingState.InUse, taxCollectorService: 3 };
  state.buildings[2] = { ...state.buildings[2], state: BuildingState.Unused, taxCollectorService: 3 };
  phases.stepTaxCollectorDecay(state);
  assert.equal(state.buildings[1].taxCollectorService, 2);
  assert.equal(state.buildings[2].taxCollectorService, 3);
});

test("maintenance counters are reset", () => {
  const state = makeState();
  phases.stepResetCounters(state);
  assert.deepEqual(state.maintenanceCounters, { first: 0, second: 0, third: 0, fourth: 0 });
});

test("money values use the host callback for buildings in use and keep houses at zero", () => {
  const state = makeState({ highestBuildingId: 2 });
  state.buildings[1] = { ...state.buildings[1], state: BuildingState.InUse, houseSize: 0 };
  state.buildings[2] = { ...state.buildings[2], state: BuildingState.InUse, houseSize: 2 };
  state.moneyConfig = { moneyValueForBuilding: (_s, id) => id * 10 };
  phases.stepMoneyValues(state);
  assert.equal(state.buildings[1].moneyValue, 10);
  assert.equal(state.buildings[2].moneyValue, 0);
});

test("gods mood without scenario or tutorial sets every mood to the default", () => {
  const state = makeState();
  state.godConfig = {
    scenarioMode: false, tutorialFlags: [0, 0], warningText: 0, warningMode: 0,
    godStatus: [0, 0, 0, 0, 0], godCoverage: [0, 0, 0, 0, 0], difficulty: 0, effectsEnabled: false,
    templeComplexTypeForGod: () => 0, applyEffect: () => {},
  };
  phases.stepGodsMood(state);
  assert.deepEqual(state.city.godMoods, [30, 30, 30, 30, 30]);
  assert.deepEqual(state.city.godDisplayedMoods, [30, 30, 30, 30, 30]);
});

test("gods mood without advance only sets the moods from the coverage", () => {
  const state = makeState();
  state.city.population = 1000;
  state.godConfig = {
    scenarioMode: true, tutorialFlags: [0, 0], warningText: 0, warningMode: 0,
    godStatus: [1, 0, 0, 0, 0], godCoverage: [40, 0, 0, 0, 0], difficulty: 0, effectsEnabled: false,
    templeComplexTypeForGod: () => 0, applyEffect: () => {},
  };
  phases.stepGodsMood(state, 0);
  assert.deepEqual(state.city.godMoods, [52, 0, 0, 0, 0]);
  assert.deepEqual(state.city.godDisplayedMoods, [0, 0, 0, 0, 0]);
});

test("gods mood does nothing without host hooks", () => {
  const state = makeState();
  phases.stepGodsMood(state);
  assert.deepEqual(state.city.godMoods, [0, 0, 0, 0, 0]);
});

test("criminal check runs every tenth tick and spawns a thief at a full-risk house", () => {
  const state = makeState({ highestBuildingId: 3, houseModels: [{ crimeBase: 40 }] });
  state.city.population = 1000;
  state.buildings[2] = { ...state.buildings[2], state: BuildingState.InUse, houseSize: 1, housePopulation: 5,
    houseCrimeRisk: 1000, subtype: 0, x: 4, y: 4, size: 1, spawnWaitRandom: 3, player: 0 };
  const created = [];
  state.criminalConfig = {
    scenarioName: "", robberWarning: 0,
    roadWithin: () => true,
    roadEntry: () => ({ x: 9, y: 9 }),
    createWalker: (_s, owner, type, x, y, direction) => {
      created.push({ owner, type, x, y, direction });
      return 1;
    },
  };
  for (let tick = 0; tick < 9; tick += 1) phases.stepCriminals(state);
  assert.equal(created.length, 0);
  phases.stepCriminals(state);
  assert.deepEqual(created, [{ owner: 0, type: 23, x: 9, y: 9, direction: 4 }]);
  assert.equal(state.buildings[2].walkerId, 1);
  assert.equal(state.buildings[2].houseCrimeRisk, 40);
  assert.equal(state.walkers[1].buildingId, 2);
  assert.equal(state.walkers[1].actionState, 8);
  assert.equal(state.walkers[1].waitTicks, 13);
});

test("criminal check spawns nothing when the budget is zero", () => {
  const state = makeState({ highestBuildingId: 2, houseModels: [{ crimeBase: 40 }] });
  state.buildings[1] = { ...state.buildings[1], state: BuildingState.InUse, houseSize: 1, housePopulation: 5,
    houseCrimeRisk: 1000 };
  state.criminalTick = 9;
  let calls = 0;
  state.criminalConfig = {
    scenarioName: "", robberWarning: 0, roadWithin: () => true, roadEntry: () => ({ x: 0, y: 0 }),
    createWalker: () => { calls += 1; return 1; },
  };
  phases.stepCriminals(state);
  assert.equal(calls, 0);
});
