// Tests for the migration port (js/sim/migration.js and js/sim/migrantWalkers.js) on synthetic states.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  addToCensus, removeFromCensus, stepHousingCapacity, stepMigration, stepOvercrowding,
  createImmigrantWalker, createEmigrantWalker, MigrantWalkerType,
} from "../js/sim/migration.js";
import { updateImmigrant, updateEmigrant, updateHomeless } from "../js/sim/migrantWalkers.js";
import { createMessageQueue } from "../js/sim/cityMessages.js";
import { createRandomGenerator, fillRandomPool } from "../js/sim/random.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { listedBuildingIds } from "../js/sim/buildingList.js";

const WALKER_TABLE_SIZE = 20;
const AGE_COUNT = 100;
const WORKING_AGE_BUCKET = 30;
const KINGDOM_EXIT_X = 3;
const KINGDOM_EXIT_Y = 4;
const ACTION_START = 8;
const ACTION_ENTERING = 10;
const ACTION_LEAVING = 11;

/**
 * Builds a city record with people of working age.
 * @param {number} people people in the working-age bucket
 * @returns {Object} city record
 */
function makeCity(people) {
  const peopleAtAge = new Array(AGE_COUNT).fill(0);
  peopleAtAge[WORKING_AGE_BUCKET] = people;
  return {
    peopleAtAge, population: people, highestPopulation: people, happiness: 50,
    kingdomEntryX: 0, kingdomEntryY: 0, kingdomExitX: KINGDOM_EXIT_X, kingdomExitY: KINGDOM_EXIT_Y,
  };
}

/**
 * Builds a house record.
 * @param {number} x map x
 * @param {number} y map y
 * @param {Object} fields house overrides
 * @returns {Object} building record
 */
function makeHouse(x, y, fields) {
  return {
    state: BuildingState.InUse, buildingType: BuildingType.HouseCrudeHut, x, y, size: 1, houseSize: 1,
    subtype: 0, housePopulation: 0, distanceFromEntry: 1, spawnWaitRandom: 0, houseDiseaseState: 0,
    immigrantWalkerId: 0, houseIsMerged: 0, ...fields,
  };
}

/**
 * Builds a city state with one city and a walker table; the random pool is filled from fixed seeds.
 * @param {{city?: Object, buildings?: Array<Object>}} options overrides
 * @returns {Object} city state
 */
function makeState({ city = makeCity(10), buildings = [undefined] } = {}) {
  const rng = createRandomGenerator(1234, 5678);
  fillRandomPool(rng);
  return {
    cities: [city, makeCity(0)],
    currentCity: 0,
    buildings,
    walkers: Array.from({ length: WALKER_TABLE_SIZE }, () => ({ state: WalkerState.Unused })),
    houseModels: [{ maxPeople: 5 }, { maxPeople: 10 }],
    rng,
    grids: null,
  };
}

/**
 * Sums an array of age buckets.
 * @param {number[]} ages age buckets
 * @returns {number} the total
 */
function sumAges(ages) {
  return ages.reduce((total, value) => total + value, 0);
}

/**
 * Lists the live walkers of a state with a given type.
 * @param {Object} state city state
 * @param {number} type walker type
 * @returns {Object[]} walker records
 */
function walkersOfType(state, type) {
  return state.walkers.filter((walker) => walker.state === WalkerState.Alive && walker.type === type);
}

test("housing capacity counts the room of each house with a distance from the entry", () => {
  const state = makeState({ buildings: [undefined, makeHouse(5, 5, { housePopulation: 3, houseHighestPopulation: 1 })] });
  stepHousingCapacity(state);
  const house = state.buildings[1];
  assert.equal(state.cities[0].totalCapacity, 5);
  assert.equal(state.cities[0].roomInHouses, 2);
  assert.equal(house.housePopulationRoom, 2);
  assert.equal(house.houseHighestPopulation, 3);
});

test("census add and remove keep the total and stop when no people are left", () => {
  const state = makeState();
  const ages = new Array(AGE_COUNT).fill(0);
  addToCensus(state, ages, 6);
  assert.equal(sumAges(ages), 6);
  removeFromCensus(state, ages, 4);
  assert.equal(sumAges(ages), 2);
  removeFromCensus(state, ages, 10);
  assert.equal(sumAges(ages), 0);
});

test("a negative count empties the census, as the unsigned native count does", () => {
  const state = makeState();
  const ages = new Array(AGE_COUNT).fill(0);
  addToCensus(state, ages, 25);
  removeFromCensus(state, ages, 0);
  assert.equal(sumAges(ages), 25);
  removeFromCensus(state, ages, -1);
  assert.equal(sumAges(ages), 0);
});

test("overcrowding sends the excess out as a homeless walker", () => {
  const state = makeState({ buildings: [undefined, makeHouse(5, 5, { housePopulation: 6, subtype: 0 })] });
  stepHousingCapacity(state);
  stepOvercrowding(state);
  const [walker] = walkersOfType(state, MigrantWalkerType.homeless);
  assert.ok(walker, "a homeless walker is created");
  assert.equal(walker.displacedPeople, 1);
  assert.equal(walker.actionState, ACTION_START);
  assert.equal(state.buildings[1].housePopulation, 5);
  assert.equal(state.cities[0].displacedPopulation, 1);
});

test("immigrants come in for a house with room and are counted as newcomers", () => {
  const state = makeState({ city: { ...makeCity(10), happiness: 80 } });
  state.buildings = [undefined, makeHouse(5, 5, { subtype: 1 })];
  stepHousingCapacity(state);
  stepMigration(state);
  const [walker] = walkersOfType(state, MigrantWalkerType.immigrant);
  assert.ok(walker, "an immigrant walker is created");
  assert.equal(walker.targetBuildingId, 1);
  assert.equal(walker.displacedPeople, 4);
  assert.equal(walker.waitTicks, 10);
  assert.equal(state.buildings[1].immigrantWalkerId, walker.id);
  assert.equal(state.cities[0].immigratedToday, 4);
  assert.equal(state.cities[0].migrationNewcomers, 4);
});

test("emigrants leave a house when sentiment is low and the city is big enough", () => {
  const state = makeState({ city: { ...makeCity(150), happiness: 10 } });
  state.buildings = [undefined, makeHouse(5, 5, { housePopulation: 5, subtype: 0 })];
  stepHousingCapacity(state);
  stepMigration(state);
  const [walker] = walkersOfType(state, MigrantWalkerType.emigrant);
  assert.ok(walker, "an emigrant walker is created");
  assert.equal(walker.displacedPeople, 4);
  assert.equal(state.buildings[1].housePopulation, 1);
  assert.equal(state.cities[0].emigratedToday, 4);
  assert.equal(state.cities[0].population, 146);
});

test("an immigrant enters its house on arrival and adds its group", () => {
  const calls = [];
  const state = makeState({ buildings: [undefined, makeHouse(5, 5, { housePopulation: 0, subtype: 0 })] });
  state.migrationHooks = { changeHouseType: (s, id, type) => calls.push([id, type]) };
  state.buildings[1].immigrantWalkerId = 1;
  createImmigrantWalker(state, 0, 1, 4);
  const walker = walkersOfType(state, MigrantWalkerType.immigrant)[0];
  walker.actionState = ACTION_ENTERING;
  updateImmigrant(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(state.buildings[1].housePopulation, 4);
  assert.equal(state.buildings[1].immigrantWalkerId, 0);
  assert.equal(state.cities[0].population, 14);
  assert.deepEqual(calls, [[1, BuildingType.HouseCrudeHut]]);
});

test("an immigrant whose house is gone dies", () => {
  const state = makeState({ buildings: [undefined, makeHouse(5, 5, { subtype: 0 })] });
  createImmigrantWalker(state, 0, 1, 4);
  const walker = walkersOfType(state, MigrantWalkerType.immigrant)[0];
  state.buildings[1].state = BuildingState.Rubble;
  updateImmigrant(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("an emigrant without a road in reach dies after its wait", () => {
  const state = makeState({ buildings: [undefined, makeHouse(5, 5, { housePopulation: 5 })] });
  createEmigrantWalker(state, 0, 1, 2);
  const walker = walkersOfType(state, MigrantWalkerType.emigrant)[0];
  for (let tick = 0; tick < 5; tick += 1) updateEmigrant(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
});

test("a homeless walker with no house to join leaves by the kingdom exit", () => {
  const state = makeState({ buildings: [undefined] });
  stepOvercrowding(state);
  const walker = {
    id: 1, state: WalkerState.Alive, type: MigrantWalkerType.homeless, x: 5, y: 5, actionState: ACTION_START,
    waitTicks: 51, targetBuildingId: 0, destinationGridOffset: 0, direction: 0, progressOnTile: 0,
  };
  state.walkers[1] = walker;
  updateHomeless(state, walker);
  assert.equal(walker.actionState, ACTION_LEAVING);
  assert.equal(walker.waitTicks, 0);
  assert.deepEqual([walker.destinationX, walker.destinationY], [KINGDOM_EXIT_X, KINGDOM_EXIT_Y]);
  assert.equal(walker.destinationGridOffset, 0);
});

test("a homeless walker skips houses without entry distance, room or a free walker slot", () => {
  const buildings = [
    undefined,
    makeHouse(6, 5, { housePopulationRoom: 3, distanceFromEntry: 0 }),
    makeHouse(7, 5, { housePopulationRoom: 0 }),
    makeHouse(8, 5, { housePopulationRoom: 3, immigrantWalkerId: 9 }),
    makeHouse(30, 5, { housePopulationRoom: 3 }),
    makeHouse(12, 12, { housePopulationRoom: 3 }),
  ];
  const state = makeState({ buildings });
  const walker = {
    id: 1, state: WalkerState.Alive, type: MigrantWalkerType.homeless, x: 5, y: 5, actionState: ACTION_START,
    waitTicks: 51, targetBuildingId: 0, destinationGridOffset: 0, direction: 0, progressOnTile: 0,
  };
  state.walkers[1] = walker;
  updateHomeless(state, walker);
  // The only qualifying house is the one at (12, 12) and (30, 5) is farther; the map has no road, so the walker dies.
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(buildings[5].immigrantWalkerId, 0);
  for (const id of [1, 2, 3, 4]) assert.equal(buildings[id].immigrantWalkerId, id === 3 ? 9 : 0);
});

test("the workforce reads the house list of the last rebuild: a city that has had none finds no houses", () => {
  const state = makeState({ city: makeCity(100), buildings: [undefined, makeHouse(5, 5, { housePopulation: 40 })] });
  // No house rebuild has run yet, as in a game loaded after the rebuild of its day: the list is empty.
  stepMigration(state);
  assert.equal(state.cities[0].lowerClassPercentage, 0);
  assert.equal(state.cities[0].laborAvailable, 0);
  stepHousingCapacity(state);
  assert.deepEqual([...listedBuildingIds(state)], [1]);
  stepMigration(state);
  assert.equal(state.cities[0].lowerClassPercentage, 100);
  assert.equal(state.cities[0].laborAvailable, 60);
});

test("a listed id that is no house any more reads as its record and moves nobody", () => {
  const state = makeState({ city: makeCity(100), buildings: [undefined, makeHouse(5, 5, { housePopulation: 40 })] });
  stepHousingCapacity(state);
  // The list keeps the id of a house that is gone, and an id the table does not hold.
  state.buildings[1] = { state: BuildingState.Unused };
  state.buildingListIds[1] = 3;
  state.buildingListCells.count = 2;
  stepMigration(state);
  stepOvercrowding(state);
  assert.equal(state.cities[0].laborAvailable, 0);
  assert.equal(state.walkers.filter((walker) => walker.state !== WalkerState.Unused).length, 0);
});

test("a population milestone posts the message of its own population: 101 at 500 people, 102 at 1000", () => {
  const state = makeState({ city: makeCity(1000) });
  state.cityMessages = createMessageQueue();
  stepMigration(state);
  const types = state.cityMessages.records.map((record) => record.type).filter((type) => type >= 100 && type < 110);
  assert.deepEqual(types.sort(), [101, 102]);
  assert.deepEqual(state.populationMilestones.slice(0, 3), [1, 1, 0]);
});
