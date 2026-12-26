// Tests of a new game on a scenario map: the chunks the start builds (js/sim/newGame.js), the reset of the loaded map
// (js/sim/mapStart.js) and what the running program keeps over the games (js/sim/programState.js, js/sim/random.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { newGameFromMap, storeMapName, PROGRAM_CHUNKS } from "../js/sim/newGame.js";
import { resetLoadedMap } from "../js/sim/mapStart.js";
import {
  PROGRAM_SEEDS, RANDOM_POOL_LENGTH, adoptProgramGenerator, createProgramGenerator, createRandomGenerator, fillRandomPool,
} from "../js/sim/random.js";
import { adoptProgramCells, keepProgramCells, programCellsOf } from "../js/sim/programState.js";
import { startSpotChunks } from "../js/sim/saveGameWriter.js";
import { EVENT_CAPACITY, EVENT_COUNT_BYTES, EVENT_RECORD_SIZE } from "../js/assets/saveFile.js";
import { QUEUE_SNAPSHOT_BYTES, QUEUE_SNAPSHOT_COUNT } from "../js/sim/dynamicQueue.js";
import { EventType } from "../js/sim/events.js";
import { FLOOD_SETTINGS_FIELDS } from "../js/sim/floodSettings.js";

/** Side of the city grids. */
const SIDE = 228;
/** Terrain flags of a tree and a shrub. */
const TREE = 1;
const SHRUB = 16;
/** Fields of an empire object record the tests set (EmpireObjectRecord) and the bytes of one record. */
const ObjectField = Object.freeze({ kind: 0, inUse: 1, cityType: 24, isOpen: 27, sold: 30, bought: 52, amounts: 62 });
const OBJECT_BYTES = 98;
/** Object kind of a city, the type of a city that trades, and the amount code a city without amounts gets. */
const KIND_CITY = 1;
const TRADING_CITY = 2;
const MIDDLE_AMOUNT = 2;
/** Fields of a saved repair queue snapshot: count, ring words, head. */
const QueueField = Object.freeze({ capacity: 4, head: 8 });

/**
 * Starts a new game from a map that holds only the given chunks.
 * @param {Object} [options] start options over the difficulty
 * @param {Object<string, {data: Uint8Array}>} [sections] chunks of the map
 * @returns {Object} the game as newGameFromMap builds it
 */
function start(options = {}, sections = {}) {
  return newGameFromMap({ format: "save", version: 160, sections }, { difficulty: 2, ...options });
}

/** Reads the bytes of a chunk as 32-bit words. */
const wordsOf = (data) => [...new Int32Array(data.buffer.slice(data.byteOffset, data.byteOffset + data.byteLength))];
/** Reads the first bytes of a chunk as text, a zero byte shown as a bar. */
const textOf = (data, length) => [...data.subarray(0, length)].map((byte) => (byte ? String.fromCharCode(byte) : "|")).join("");

test("the map name chunk holds the file name as the loader leaves it", () => {
  assert.equal(textOf(start({ mapFileName: "My map.map" }).sections.mapName.data, 12), "My map|map||");
  // The name is written over what the buffer held: the bytes behind it stay.
  const bytes = Uint8Array.from("ABCDEFGHIJ", (letter) => letter.charCodeAt(0));
  storeMapName(bytes, "Ab.map");
  assert.equal(textOf(bytes, 10), "Ab|map|HIJ");
  // A start without a file name leaves the chunk alone.
  assert.ok(start().sections.mapName.data.every((byte) => byte === 0));
});

test("a new game keeps the mission cells of the settings and is no replay", () => {
  const { sections } = start({ missionId: 7, campaign: 2, campaignLink: -1, previousCampaignLink: 255, personalSavings: 12 });
  assert.deepEqual(
    ["missionId", "campaign", "campaignLink", "previousCampaignLink", "gameIsReplay"].map((name) => sections[name].data[0]),
    [7, 2, 255, 255, 0],
  );
  assert.equal(wordsOf(sections.personalSavings.data)[0], 12);
  assert.equal(wordsOf(sections.isCustomScenario.data)[0], 1);
});

test("the flood season of a new map starts from its initial values", () => {
  const stored = { initialSeason: 210, initialDuration: 90, initialQuality: 60, season: 1, duration: 2, quality: 3, reserved: 4, nextQuality: 5, lastQuality: 6 };
  const data = new Uint8Array(new Int32Array(FLOOD_SETTINGS_FIELDS.map((name) => stored[name])).buffer);
  const words = wordsOf(start({}, { floodplain: { data } }).sections.floodplain.data);
  const settings = Object.fromEntries(FLOOD_SETTINGS_FIELDS.map((name, index) => [name, words[index]]));
  assert.deepEqual(settings, { ...stored, season: 210, duration: 90, quality: 60, reserved: 0, nextQuality: 60 });
});

test("every event record of a new map gets its number", () => {
  const { data } = start().sections.events;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const ids = Array.from({ length: EVENT_CAPACITY }, (_, index) => view.getInt16(EVENT_COUNT_BYTES + index * EVENT_RECORD_SIZE, true));
  assert.deepEqual(ids, Array.from({ length: EVENT_CAPACITY }, (_, index) => index));
});

test("a city of a new map trades the middle amount of its goods and has no open route", () => {
  const data = new Uint8Array(200 * OBJECT_BYTES);
  const city = 3 * OBJECT_BYTES;
  data[city + ObjectField.kind] = KIND_CITY;
  data[city + ObjectField.inUse] = 1;
  data[city + ObjectField.cityType] = TRADING_CITY;
  data[city + ObjectField.isOpen] = 1;
  data[city + ObjectField.sold] = 4;
  data[city + ObjectField.bought] = 9;
  const objects = start({}, { empireObjects: { data } }).sections.empireObjects.data;
  const amounts = [...objects.subarray(city + ObjectField.amounts, city + ObjectField.amounts + 36)];
  assert.deepEqual(amounts.map((code, resource) => (code ? resource : 0)).filter(Boolean), [4, 9]);
  assert.equal(amounts[4], MIDDLE_AMOUNT);
  assert.equal(amounts[9], MIDDLE_AMOUNT);
  assert.equal(objects[city + ObjectField.isOpen], 0);
});

test("a new game holds the cells of the program: its start values, or those of the game before", () => {
  const fresh = start().sections;
  assert.deepEqual(wordsOf(fresh.vegetationRates.data).slice(0, 4), [25, 35, 0, 0]);
  for (const [name, bytes] of Object.entries(startSpotChunks())) assert.deepEqual([...fresh[name].data], [...bytes], name);
  // The first five repair queues start with a ring of twenty words, the others with none; every head is one.
  const history = wordsOf(fresh.history.data);
  const queue = (index, field) => history[(index * QUEUE_SNAPSHOT_BYTES + field) / 4];
  assert.deepEqual(Array.from({ length: QUEUE_SNAPSHOT_COUNT }, (_, index) => queue(index, QueueField.capacity)), [20, 20, 20, 20, 20, 0, 0, 0, 0, 0]);
  assert.ok(Array.from({ length: QUEUE_SNAPSHOT_COUNT }, (_, index) => queue(index, QueueField.head)).every((head) => head === 1));
  // The game before leaves its rates and its spots; a chunk of another length is not taken.
  const rates = fresh.vegetationRates.data.slice();
  rates[0] = 77;
  const carried = start({ carried: { vegetationRates: rates, librarySpots: new Uint8Array(3).fill(9), mapName: new Uint8Array(65).fill(65) } }).sections;
  assert.equal(carried.vegetationRates.data[0], 77);
  assert.deepEqual([...carried.librarySpots.data], [...fresh.librarySpots.data]);
  assert.equal(carried.mapName.data[0], 65);
  assert.ok(PROGRAM_CHUNKS.includes("vegetationRates") && PROGRAM_CHUNKS.includes("mapName"));
});

test("the reset of a loaded map grows its plants, resets its events and forgets the square and the known goods", () => {
  /** An event record of the given type with every value fixed at zero and its runtime fields set. */
  const event = (type) => ({
    type, flags: 1, month: 3, state: 5, isActive: 1, parentId: 4, parentPhrase: 2, parentCity: 6, canComplyShown: 1, invasionWarningsShown: 2,
    itemRuntimeValue: 0, itemValue: 0, itemMin: 0, itemMax: 0, amountRuntimeValue: 0, amountValue: 0, amountMin: 0, amountMax: 0,
    yearRuntimeValue: 0, yearValue: 0, yearMin: 0, yearMax: 0, routeRuntimeValue: 0, routeValue: 0, routeMin: 0, routeMax: 0,
    invasionValue: 0, invasionFixed: 0, invasionMin: 0, invasionMax: 0, earthquakeLocations: new Array(8).fill(0),
  });
  const state = {
    grids: { terrain: new Uint32Array(SIDE * SIDE), variation: new Uint8Array(SIDE * SIDE) },
    rng: createRandomGenerator(11, 22),
    scenarioEvents: [event(EventType.request), event(EventType.earthquake)],
    earthquakeEntry: { x: 9, y: 8 },
    city: { festivalSquarePlaced: 1, festivalSquareX: 5, festivalSquareY: 6, foodKnown: [1, 1], resourceKnown: [1, 0, 1] },
    buildings: [null],
  };
  state.grids.terrain[1000] = SHRUB;
  const before = state.rng.values.seed1;
  resetLoadedMap(state);
  assert.equal(state.grids.terrain[1000], TREE);
  assert.ok(state.grids.variation.every((growth) => growth === 255));
  assert.deepEqual(
    state.scenarioEvents.map((item) => [item.state, item.isActive, item.parentId, item.parentPhrase, item.parentCity, item.canComplyShown]),
    [[0, 0, -1, -1, 0, 0], [0, 0, -1, -1, 0, 0]],
  );
  assert.deepEqual(state.scenarioEvents[1].earthquakeLocations, [9, 8, 9, 8, 9, 8, 9, 8]);
  assert.notEqual(state.rng.values.seed1, before, "the events draw from the game generator");
  assert.deepEqual([state.city.festivalSquarePlaced, state.city.festivalSquareX, state.city.festivalSquareY], [0, -1, -1]);
  assert.deepEqual([state.city.foodKnown, state.city.resourceKnown], [[0, 0], [0, 0, 0]]);
  assert.equal(state.warshipWharfCount, 0);
});

test("only a map older than version 145 gets its water and fertility computed again", () => {
  const WATER = 4;
  const DEEP_WATER = 2 ** 26;
  const lone = 100 * SIDE + 100;
  const STALE = 77;
  for (const [version, computed] of [[144, true], [145, false], [160, false], [undefined, false]]) {
    const cells = SIDE * SIDE;
    const grids = {
      terrain: new Uint32Array(cells), variation: new Uint8Array(cells), fertility: new Uint8Array(cells).fill(STALE), images: new Uint32Array(cells),
      random: new Uint8Array(cells), edges: new Uint8Array(cells),
    };
    grids.terrain[lone] = WATER | DEEP_WATER;
    const state = { grids, gridStart: 0, mapOrigin: 0, mapWidth: 200, mapHeight: 200, scenarioEvents: [], city: {}, buildings: [null] };
    resetLoadedMap(state, version);
    assert.equal((grids.terrain[lone] & DEEP_WATER) === 0, computed, `deep water of version ${version}`);
    assert.equal(grids.fertility[lone] === 0, computed, `fertility of version ${version}`);
  }
});

test("the program starts with its seeds and a filled pool", () => {
  const program = createProgramGenerator();
  const manual = createRandomGenerator(PROGRAM_SEEDS.first, PROGRAM_SEEDS.second);
  fillRandomPool(manual);
  assert.equal(program.pool.length, RANDOM_POOL_LENGTH);
  assert.equal(program.poolIndex, 0);
  assert.deepEqual(program.pool, manual.pool);
  assert.deepEqual(program.values, manual.values);
  assert.ok(program.pool.some((value) => value !== 0));
});

test("a game file brings its two seeds; the pool and the last values stay the program's", () => {
  const program = createProgramGenerator();
  const loaded = createRandomGenerator(5, 6);
  adoptProgramGenerator(loaded, program);
  assert.deepEqual([loaded.values.seed1, loaded.values.seed2], [5, 6]);
  assert.deepEqual(loaded.pool, program.pool);
  assert.notEqual(loaded.pool, program.pool, "the pool is a copy");
  assert.equal(loaded.values.random1_7Bit, program.values.random1_7Bit);
  // A new game on a map fills the pool from the seeds the program has, then takes the seeds of the map.
  const refilled = createProgramGenerator();
  fillRandomPool(refilled);
  const started = createRandomGenerator(5, 6);
  adoptProgramGenerator(started, program, { newGame: true });
  assert.deepEqual(started.pool, refilled.pool);
  assert.deepEqual([started.values.seed1, started.values.seed2], [5, 6]);
});

test("a city gets the generator, the repair queues and the records of the program", () => {
  const context = {};
  const program = programCellsOf(context);
  assert.equal(programCellsOf(context), program, "the cells are made once");
  // A game file is imported into the queues of the program.
  const history = new Uint8Array(QUEUE_SNAPSHOT_COUNT * QUEUE_SNAPSHOT_BYTES);
  const flagAt = 16;
  history[2 * QUEUE_SNAPSHOT_BYTES + flagAt] = 1;
  const loaded = { rng: createRandomGenerator(5, 6) };
  adoptProgramCells(context, loaded, { parsed: { version: 160, sections: { history: { data: history } } }, newMap: false });
  assert.equal(loaded.shipQueues, program.shipQueues);
  assert.equal(program.shipQueues[3].ringFlag, 1);
  assert.equal(program.gameRandom, loaded.rng);
  assert.equal(loaded.carriedLegions, context.missionRecords.started.legions);
  // What the city leaves stays for the next game.
  loaded.pyramidSpeedupActive = 1;
  keepProgramCells(context, { state: loaded });
  assert.equal(program.pyramidSpeedupActive, 1);
  assert.deepEqual(Object.keys(program.chunks), [...PROGRAM_CHUNKS]);
  // A new game on a map clears the flags of the queues and keeps the speedup flag of the game before.
  const started = { rng: createRandomGenerator(7, 8) };
  adoptProgramCells(context, started, { parsed: { sections: {} }, newMap: true });
  assert.equal(program.shipQueues[3].ringFlag, 0);
  assert.equal(started.pyramidSpeedupActive, 1);
  assert.equal(started.shipQueues, program.shipQueues);
  assert.deepEqual([started.rng.values.seed1, started.rng.values.seed2], [7, 8]);
});
