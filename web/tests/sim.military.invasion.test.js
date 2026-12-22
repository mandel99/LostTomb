// Tests for the invasion launch (military/invasionLaunch.js), the enemy soldier actions (military/enemySoldiers.js)
// and the recruit creation of a fort (military/recruitment.js createRecruitSoldier).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  splitInvasionGroup, entryDirection, launchInvasion, launchBySea, processInvasionEvent, runInvasionEvents, InvaderType,
} from "../js/sim/military/invasionLaunch.js";
import { createMessageQueue } from "../js/sim/cityMessages.js";
import { ENEMY_SOLDIER_UPDATES, updateEnemyInfantry, soldierPrepare } from "../js/sim/military/enemySoldiers.js";
import { createRecruitSoldier } from "../js/sim/military/recruitment.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { SoldierAction } from "../js/sim/military/soldiers.js";

const GRID = 228;
const WATER_FLOODPLAIN = 4 | 65536;

/**
 * Builds a city state for the launch tests with empty walker and formation tables.
 * @param {Object} over field overrides
 * @returns {Object} state
 */
function launchState(over = {}) {
  const walkers = [null];
  for (let i = 1; i < 200; i += 1) walkers.push({ id: i, state: WalkerState.Unused });
  const formations = [null];
  for (let i = 1; i < 50; i += 1) formations.push({ state: BuildingState.Unused, herdKind: 0 });
  const points = Array.from({ length: 16 }, () => null);
  points[0] = { x: 0, y: 10 };
  return {
    grids: { terrain: new Array(GRID * GRID).fill(0) }, mapWidth: 100, mapHeight: 100, mapOrigin: 0,
    invasionCounter: 1, invasionPoints: points, seaPoints: [null, null, null], entry: { x: 0, y: 0 },
    exit: { x: -1, y: -1 }, difficulty: 0, difficultyPercent: [100], month: 3,
    walkerTypes: {
      [InvaderType.enemyInfantry]: { invasionPercentage: 50 }, [InvaderType.enemyArcher]: { invasionPercentage: 25 },
      [InvaderType.enemyChariot]: { invasionPercentage: 25 }, [InvaderType.egyptianInfantry]: { invasionPercentage: 50 },
      [InvaderType.egyptianArcher]: { invasionPercentage: 25 }, [InvaderType.egyptianChariot]: { invasionPercentage: 25 },
    },
    walkers, formations, scenarioEvents: [], enemyKind: 0,
    rng: { values: { random1_7Bit: 0 }, advance: () => ({ random1_15Bit: 0, random1_7Bit: 0 }) },
    ...over,
  };
}

test("splitInvasionGroup splits into one, two or three formations", () => {
  assert.deepEqual(splitInvasionGroup(0), []);
  assert.deepEqual(splitInvasionGroup(10), [10]);
  assert.deepEqual(splitInvasionGroup(21), [11, 10]);
  assert.deepEqual(splitInvasionGroup(32), [16, 16]);
  assert.deepEqual(splitInvasionGroup(33), [11, 11, 11]);
});

test("entryDirection faces the walker into the map from each edge", () => {
  const state = { mapWidth: 100, mapHeight: 100 };
  assert.equal(entryDirection(state, 5, 0), 4);
  assert.equal(entryDirection(state, 5, 99), 0);
  assert.equal(entryDirection(state, 0, 50), 2);
  assert.equal(entryDirection(state, 50, 50), 4);
  assert.equal(entryDirection(state, 99, 50), 6);
});

test("a land invasion creates one company per group with its walkers", () => {
  const state = launchState();
  const tile = launchInvasion(state, 0, 20, 1, 0, -1);
  assert.equal(tile, 10 * GRID);
  const companies = state.formations.filter((f) => f && f.state === BuildingState.InUse);
  assert.deepEqual(companies.map((f) => f.walkerType), [InvaderType.enemyInfantry, InvaderType.enemyArcher,
    InvaderType.enemyChariot]);
  const soldiers = state.walkers.filter((w) => w && w.state === WalkerState.Alive);
  assert.equal(soldiers.length, 20);
  assert.ok(soldiers.every((w) => w.actionState === SoldierAction.regrouping || w.actionState === 9));
  assert.equal(state.invasionCounter, 2);
});

test("an impassable land entry launches nothing", () => {
  const state = launchState();
  state.grids.terrain[10 * GRID] = 2;
  assert.equal(launchInvasion(state, 0, 20, 1, 0, -1), -1);
  assert.equal(state.walkers.filter((w) => w && w.state === WalkerState.Alive).length, 0);
});

test("a sea invasion sends one warship per four soldiers and transports the rest", () => {
  const state = launchState();
  state.invasionPoints[8] = { x: 0, y: 20 };
  state.seaPoints = [{ x: 50, y: 10 }, null, null];
  launchInvasion(state, 0, 20, 9, 0, 140);
  const types = state.walkers.filter((w) => w && w.state === WalkerState.Alive).map((w) => w.type);
  assert.equal(types.filter((t) => t === InvaderType.enemyWarship).length, 5);
  assert.equal(types.filter((t) => t === InvaderType.enemyTransport).length, 2);
});

test("a due invasion event launches once and then carries the fired flag", () => {
  const state = launchState({ walkerTypes: {
    [InvaderType.egyptianInfantry]: { invasionPercentage: 50 }, [InvaderType.egyptianArcher]: { invasionPercentage: 25 },
    [InvaderType.egyptianChariot]: { invasionPercentage: 25 },
  } });
  const event = dueInvasion();
  state.scenarioEvents = [event];
  state.year = 3; state.month = 5; state.scenario = { startYear: 0 };
  assert.equal(processInvasionEvent(state, event), 10 * GRID);
  assert.equal(event.flags & 4, 4);
  assert.equal(processInvasionEvent(state, event), 0);
});

/** An invasion event of the Egyptian troops (item 2) due in year 3, month 5, with no months of warning range left. */
function dueInvasion(over = {}) {
  return { id: 0, flags: 0, type: 2, itemRuntimeValue: 2, amountRuntimeValue: 20, routeRuntimeValue: 1, attackTarget: 0,
    phraseVariant: 0, isActive: 0, monthsInitial: 0, yearRuntimeValue: 3, month: 5, parentId: -1, parentPhrase: -1,
    parentCity: 0, parentAmount: 0, parentItem: 0, parentPhraseVariant: 0, invasionWarningsShown: 0, onCompleted: -1, ...over };
}

test("an invasion event warns once per stage with its payload and message", () => {
  const state = launchState();
  const event = dueInvasion({ monthsInitial: 12 });
  state.scenarioEvents = [event];
  state.year = 3; state.month = 5; state.scenario = { startYear: 0 };
  state.cityMessages = createMessageQueue();
  assert.equal(processInvasionEvent(state, event), 0);
  const queue = state.cityMessages;
  assert.equal(queue.messagesUsed, 1);
  const record = queue.records[queue.newestIndex];
  assert.equal(record.type, 128);
  assert.equal(record.phrases[0], 175);
  assert.equal(record.phrases[1], 172);
  assert.equal(record.phrases[7], 12);
  assert.equal(event.invasionWarningsShown, 4);
  processInvasionEvent(state, event);
  assert.equal(queue.messagesUsed, 1);
});

test("a favour invasion is called off at kingdom rating fifteen", () => {
  const state = launchState();
  const parent = dueInvasion({ id: 0, flags: 16 });
  const event = dueInvasion({ id: 1, parentId: 0, monthsInitial: 3 });
  state.scenarioEvents = [parent, event];
  state.year = 3; state.month = 5; state.scenario = { startYear: 0 };
  state.city = { kingdomRating: 15 };
  assert.equal(processInvasionEvent(state, event), 0);
  assert.equal(event.isActive, 0);
  assert.equal(event.flags & 4, 4);
  assert.equal(state.eventPopup, 1);
});

test("the invasion pass walks the invasion events and leaves the scan index one step back", () => {
  const state = launchState();
  const first = dueInvasion({ id: 0, itemRuntimeValue: 0 });
  const other = { id: 1, type: 1, flags: 0 };
  state.scenarioEvents = [first, other];
  state.year = 3; state.month = 5; state.scenario = { startYear: 0 };
  runInvasionEvents(state);
  assert.equal(state.invasionSearchFlag, 1);
  assert.equal(first.flags & 4, 4);
  assert.equal(state.currentEventIndex, -1);
});

test("an enemy infantry walks one frame and publishes its facing into the image", () => {
  const state = { grids: { terrain: new Array(GRID * GRID).fill(0) }, orientation: 0, openPlay: 1,
    imageGroupBases: { 103: 500, 104: 600, 105: 700 } };
  const walker = { id: 1, state: WalkerState.Alive, gridOffset: 0, actionState: 0, direction: 2,
    previousDirection: 0, attackDirection: 0, animationFrame: 0, combatDelay: 0, formationIndex: 0 };
  updateEnemyInfantry(state, walker);
  assert.equal(walker.animationFrame, 1);
  assert.equal(walker.imageId, 500 + 8 + 2);
  assert.equal(state.imageDirection, 2);
});

test("an enemy on a flooded tile is removed before its action", () => {
  const state = { grids: { terrain: new Array(GRID * GRID).fill(WATER_FLOODPLAIN) } };
  const walker = { id: 1, state: WalkerState.Alive, gridOffset: 0 };
  assert.equal(soldierPrepare(state, walker, 1, WATER_FLOODPLAIN), null);
  assert.equal(walker.state, WalkerState.Dead);
});

test("the enemy action table covers the enemy, sheet, barbarian, kingdom, sentry and bedouin soldier types", () => {
  const keys = Object.keys(ENEMY_SOLDIER_UPDATES).map(Number).sort((a, b) => a - b);
  assert.deepEqual(keys, [43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 99]);
});

test("a fort creates a recruit in its legion and takes the infantry weapon", () => {
  const terrain = new Array(GRID * GRID).fill(0);
  terrain[9 * GRID + 10] = 64;
  const fort = { x: 10, y: 10, size: 3, player: 0, storedAmount: 200, secondaryInputStock: 0 };
  const walkers = [null];
  for (let i = 1; i < 20; i += 1) walkers.push({ id: i, state: WalkerState.Unused });
  const formations = [null, { state: BuildingState.InUse, isLegion: 1, requestEventId: -1, recruitType: 2,
    shipWalkerId: 0, buildingId: 1, walkerType: 12, strength: 50, memberCount: 3, morale: 50 }];
  for (let i = 2; i < 50; i += 1) formations.push({ state: BuildingState.Unused, herdKind: 0 });
  const state = { grids: { terrain }, mapOrigin: 0, buildings: [null, fort], formations, walkers };
  const created = createRecruitSoldier(state, 1, { findAcademy: () => 0, trainingBonus: () => 0, recountFigures: () => {} });
  assert.equal(created, 1);
  const recruit = walkers.find((w) => w && w.state === WalkerState.Alive);
  assert.equal(recruit.type, 12);
  assert.equal(recruit.actionState, SoldierAction.joiningLegion);
  assert.equal(recruit.formationIndex, 1);
  assert.equal(fort.storedAmount, 100);
  assert.equal(formations[1].strength, 42);
});

test("a sea transport keeps its troops aboard after the transport set-up clears the legion flag", () => {
  const points = Array.from({ length: 16 }, () => null);
  points[8] = { x: 5, y: 0 };
  const cleared = [];
  const state = launchState({
    invasionPoints: points,
    invasionHooks: {
      initTransport: (st, id) => { st.walkers[id].hasLegionAboard = 0; cleared.push(id); },
      freeWaterTile: (st, x, y) => ({ x: x + 1, y }),
    },
  });
  launchBySea(state, 1, 20, 9, 0, 140, null);
  const transports = state.walkers.filter((w) => w && w.state === WalkerState.Alive && w.type === InvaderType.enemyTransport);
  assert.equal(transports.length, 2);
  assert.deepEqual(cleared, transports.map((w) => w.id));
  assert.ok(transports.every((w) => w.hasLegionAboard === 1 && w.x === 6));
  assert.deepEqual(transports.map((w) => w.invasionSoldiers), [16, 4]);
});
