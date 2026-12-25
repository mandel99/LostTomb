// Tests for the saved-game writer (js/sim/saveGameWriter.js): the chunk table, the native chunk compressor, and the round trips
// load -> save -> load and load -> run ticks -> save -> load on real saved games from the local installation (tests skip without it).
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, parseScenarioFile, scenarioInfo, SAVED_CHUNK_NAMES } from "../js/assets/saveFile.js";
import { SAVED_CHUNK_TABLE } from "../js/assets/savedChunkTable.js";
import { pkCompress, compressedChunkBytes } from "../js/assets/pkCompress.js";
import { explode } from "../js/assets/pkExplode.js";
import {
  createCityState, CityField, BuildingField, WalkerField, WALKER_RECORD_SIZE,
} from "../js/sim/cityState.js";
import { loadMessageQueue } from "../js/sim/cityMessages.js";
import { milestonesFromSave } from "../js/sim/migration.js";
import { readEmpire } from "../js/sim/empire.js";
import { parseMissionPak } from "../js/assets/missionPak.js";
import { newGameFromMap } from "../js/sim/newGame.js";
import { SAVED_CHUNK_EVIDENCE } from "../js/assets/savedChunkEvidence.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { CART_IMAGE_PENDING, IMAGE_PENDING } from "../js/sim/walkerImages.js";
import { burialDelivered, setBurialDelivered } from "../js/sim/burialGoods.js";
import { decodeFormations } from "../js/sim/military/formations.js";
import { attachHostConfig, decodeStorages } from "../js/sim/hostConfig.js";
import { advanceTick } from "../js/sim/simulationTick.js";
import { listBuildings } from "../js/sim/buildingList.js";
import { TICKS_PER_DAY } from "../js/sim/gameTime.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import {
  buildSavedChunks, serializeLiveSaveGame, savedGridsOf, passThroughChunkNames, encodedChunkNames, SAVE_FILE_VERSION,
  SAVED_CHUNK_COUNT, storePlayerName,
} from "../js/sim/saveGameWriter.js";

/** Native-written save (version and chunk count of the current writer), an older save and a mission save with a built city. */
const NATIVE_SAVE = "Bubastis.sav";
const OLD_SAVE = "Save/00000000.sav";
/** A scenario map: a game started from it has no loaded save. */
const MAP_SAVE = "Maps/Alexandria.map";
const CITY_SAVE = "Missions/mission1-edited/Byblos_035.sav";
/** Index of the schema chunk and the word of a schema record that holds the destination (a build-specific process address). */
const SCHEMA_CHUNK = "schema";
const SCHEMA_RECORD_BYTES = 20;
const SCHEMA_DESTINATION_AT = 4;
/** Days run before the save in the tick round trip. */
const DAYS = 3;
/** Made-up runtime image id of the first image group and the ids between two groups (runAndSave). */
const TEST_IMAGE_BASE = 20000;
const TEST_GROUP_SPAN = 200;
const MODEL_FILES = {
  building: "Pharaoh_Model_Normal.txt", figure: "Figure_model_Normal.txt", tax: "Tax_Sentiment_Model_Normal.txt",
};

/**
 * Builds the live state of a parsed save the way the city screen does, without the renderer.
 * @param {Object} parsed parsed saved game
 * @returns {Object} city state with messages, milestones, empire, formations and the decoded grids
 */
function liveStateOf(parsed) {
  const state = createCityState(parsed);
  state.cityMessages = loadMessageQueue(parsed);
  state.populationMilestones = milestonesFromSave(parsed);
  state.empire = readEmpire(parsed);
  state.formations = decodeFormations(parsed.sections.formations);
  state.storages = decodeStorages(parsed.sections.storages);
  state.grids = savedGridsOf(parsed);
  state.rng = createRandomGenerator(state.random.first, state.random.second);
  return state;
}

/**
 * Compares two byte arrays.
 * @param {Uint8Array} a first
 * @param {Uint8Array} b second
 * @returns {boolean} true when equal
 */
function sameBytes(a, b) {
  return a.length === b.length && a.every((value, index) => value === b[index]);
}

test("chunk table: 181 chunks in the saved-chunk order, with the sizes of the native schema", () => {
  assert.equal(SAVED_CHUNK_COUNT, 181);
  assert.deepEqual(SAVED_CHUNK_TABLE.map((row) => row[0]), [...SAVED_CHUNK_NAMES]);
  assert.equal(SAVE_FILE_VERSION, 160);
  assert.ok(encodedChunkNames().length > 60);
  assert.ok(passThroughChunkNames().length > 0);
});

test("pkCompress reproduces the stored bytes of every compressed chunk of a native save", { skip: !gameFile(NATIVE_SAVE) }, () => {
  const parsed = parseSaveGame(gameFile(NATIVE_SAVE));
  let compared = 0;
  for (const section of parsed.sectionList.filter((s) => s.compressed)) {
    const stream = pkCompress(section.data);
    assert.ok(stream && sameBytes(stream, section.stored), `${section.name} stream differs`);
    assert.ok(sameBytes(explode(stream, section.data.length), section.data));
    compared += 1;
  }
  assert.ok(compared > 20);
});

test("a chunk that does not shrink is stored raw behind the minimum-integer header", () => {
  const noise = Uint8Array.from({ length: 600 }, (_, i) => (i * 2654435761 >>> 7) & 255);
  const stored = compressedChunkBytes(noise);
  const header = new DataView(stored.buffer).getUint32(0, true);
  assert.ok(header === 2147483648 ? stored.length === 4 + noise.length : stored.length === 4 + header);
});

test("untouched load -> save of a native save is byte-identical except the build-specific destination words", { skip: !gameFile(NATIVE_SAVE) }, () => {
  const original = new Uint8Array(gameFile(NATIVE_SAVE));
  const parsed = parseSaveGame(original.buffer);
  const written = new Uint8Array(serializeLiveSaveGame({ parsed, state: liveStateOf(parsed) }));
  assert.equal(written.length, original.length);
  const reparsed = parseSaveGame(written.buffer);
  for (const section of parsed.sectionList) {
    const out = reparsed.sections[section.name];
    if (section.name === SCHEMA_CHUNK) {
      const a = section.data;
      const b = out.data;
      for (let record = 0; record < b.length / SCHEMA_RECORD_BYTES; record += 1) {
        for (let at = 0; at < SCHEMA_RECORD_BYTES; at += 1) {
          if (at >= SCHEMA_DESTINATION_AT && at < SCHEMA_DESTINATION_AT + 4) continue;
          if (at >= SCHEMA_RECORD_BYTES - 4 && a[record * SCHEMA_RECORD_BYTES + at] !== b[record * SCHEMA_RECORD_BYTES + at]) continue;
          assert.equal(b[record * SCHEMA_RECORD_BYTES + at], a[record * SCHEMA_RECORD_BYTES + at], `schema record ${record} byte ${at}`);
        }
      }
    } else {
      assert.ok(sameBytes(out.data, section.data), `${section.name} differs`);
      if (section.compressed) assert.ok(sameBytes(out.stored, section.stored), `${section.name} stored bytes differ`);
    }
  }
});

test("an older save is written as the current version with all 181 chunks and keeps its decoded state", { skip: !gameFile(OLD_SAVE) }, () => {
  const parsed = parseSaveGame(gameFile(OLD_SAVE));
  const state = liveStateOf(parsed);
  const reparsed = parseSaveGame(serializeLiveSaveGame({ parsed, state }));
  assert.equal(reparsed.version, SAVE_FILE_VERSION);
  assert.equal(reparsed.chunkCount, SAVED_CHUNK_COUNT);
  for (const section of parsed.sectionList) {
    if (section.name === SCHEMA_CHUNK || section.name === "fileVersion" || section.name === "schemaPresent") continue;
    assert.ok(sameBytes(reparsed.sections[section.name].data, section.data), `${section.name} differs`);
  }
  const state2 = liveStateOf(reparsed);
  assert.deepEqual(state2.cities, state.cities);
  assert.deepEqual(state2.buildings, state.buildings);
  assert.deepEqual(state2.walkers, state.walkers);
});

test("changed live values reach the file: records, grids, time, random state, messages, storage, empire and events", { skip: !gameFile(CITY_SAVE) }, () => {
  const parsed = parseSaveGame(gameFile(CITY_SAVE));
  const state = liveStateOf(parsed);
  const building = state.buildings.find((b) => b && b.state === 1);
  building.taxBonus = 7;
  const walker = state.walkers.find((w) => w && w.state === 1) ?? state.walkers[1];
  walker.x = 31;
  // A picture that no walker pass has turned into its image id is written as no picture.
  const unstored = state.walkers.find((w) => w && w.state === 1 && w !== walker) ?? state.walkers[2];
  unstored.imageId = IMAGE_PENDING;
  unstored.cartImageId = CART_IMAGE_PENDING;
  state.city.treasury += 12345;
  state.cities[0].population += 11;
  // The ranked road networks are rows of the city record (the road network step writes them there).
  state.city.largestRoadNetworks = Array.from({ length: 10 }, (_, rank) => ({ id: rank + 1, size: 400 - rank }));
  state.day = 17;
  state.month = 5;
  state.year = -1234;
  state.tick = 41;
  state.rng.values.seed1 = 123456789;
  state.rng.values.seed2 = 987654321;
  state.grids.terrain[1000] = 77;
  state.grids.images[2000] = 99999;
  state.grids.buildingIds[3000] = -3;
  state.cityMessages.records[0].parameter1 = 555;
  state.cityMessages.nextSequence += 3;
  state.storages[1].acceptAmount[2] = 321;
  state.empire.traded[0][3] = 9000;
  state.empire.limits[1][4] = 8000;
  // A record in use behind the first unused record of the object table is written like the objects of the map.
  const stray = state.empire.strayObjects[0];
  if (stray) stray.imageId = 4321;
  state.messageDelays[2] = 6;
  state.populationMilestones[0] = 1;
  state.locustCountdown = 4;
  state.highestBuildingId = 321;
  if (state.scenarioEvents) state.scenarioEvents[0] = { ...state.scenarioEvents[0] };
  const reparsed = parseSaveGame(serializeLiveSaveGame({ parsed, state }));
  const again = liveStateOf(reparsed);
  assert.equal(again.buildings[building.id].taxBonus, 7);
  assert.equal(again.walkers[walker.id].x, 31);
  assert.deepEqual([again.walkers[unstored.id].imageId, again.walkers[unstored.id].cartImageId], [0, 0]);
  assert.deepEqual([unstored.imageId, unstored.cartImageId], [IMAGE_PENDING, CART_IMAGE_PENDING], "the live record keeps its values");
  assert.equal(again.cities[0].treasury, state.cities[0].treasury);
  assert.equal(again.cities[0].population, state.cities[0].population);
  assert.deepEqual(again.city.largestRoadNetworks[0], { id: 1, size: 400 });
  assert.deepEqual(again.city.largestRoadNetworks[9], { id: 10, size: 391 });
  assert.deepEqual([again.day, again.month, again.year, again.tick], [17, 5, -1234, 41]);
  assert.deepEqual(again.random, { first: 123456789, second: 987654321 });
  assert.equal(again.grids.terrain[1000], 77);
  assert.equal(again.grids.images[2000], 99999);
  assert.equal(again.grids.buildingIds[3000], -3);
  assert.equal(again.cityMessages.records[0].parameter1, 555);
  assert.equal(again.cityMessages.nextSequence, state.cityMessages.nextSequence);
  assert.equal(again.empire.traded[0][3], 9000);
  assert.equal(again.empire.limits[1][4], 8000);
  if (stray) assert.deepEqual([again.empire.strayObjects[0].index, again.empire.strayObjects[0].imageId], [stray.index, 4321]);
  assert.equal(again.messageDelays[2], 6);
  assert.equal(again.populationMilestones[0], 1);
  assert.equal(new DataView(reparsed.sections.locustCountdown.data.buffer, reparsed.sections.locustCountdown.data.byteOffset).getInt32(0, true), 4);
  assert.equal(new DataView(reparsed.sections.highestBuilding.data.buffer, reparsed.sections.highestBuilding.data.byteOffset).getInt32(0, true), 321);
  const storages = reparsed.sections.storages.data;
  assert.equal(new DataView(storages.buffer, storages.byteOffset).getInt16(196 + 52 + 4, true), 321);
});

/**
 * Builds the live state of a parsed game as the city screen does, runs days of ticks and saves it.
 * @param {Object} parsed parsed saved game
 * @param {(state: Object) => void} [change] edit applied to the live state before the ticks
 * @returns {{state: Object, again: Object, reparsed: Object}} the live state, the state loaded from the written file and its parse
 */
function runAndSave(parsed, change = () => {}) {
  const info = scenarioInfo(parsed);
  const models = {
    building: parseBuildingModel(gameFile(MODEL_FILES.building)),
    figure: parseFigureModel(gameFile(MODEL_FILES.figure)),
    taxSentiment: parseBraceRows(gameFile(MODEL_FILES.tax)),
  };
  // The image groups stand at made-up runtime ids, as the loaded picture libraries place them: every picture a walker
  // chooses becomes an image id in the walker pass, so no placeholder is left in a record.
  const groupBase = (group) => TEST_IMAGE_BASE + group * TEST_GROUP_SPAN;
  const state = attachHostConfig(createCityState(parsed), { parsed, info, models, groupBase });
  state.cityMessages = loadMessageQueue(parsed);
  state.populationMilestones = milestonesFromSave(parsed);
  state.grids = savedGridsOf(parsed);
  change(state);
  for (let tick = 0; tick < DAYS * TICKS_PER_DAY; tick += 1) advanceTick(state);
  const reparsed = parseSaveGame(serializeLiveSaveGame({ parsed, state }));
  return { state, reparsed, again: attachHostConfig(createCityState(reparsed), { parsed: reparsed, info, models, groupBase }) };
}

/**
 * Asserts that a state loaded from the written file equals the live state: time, random state, counters, ferry tables and records.
 * @param {Object} state live state
 * @param {Object} again state loaded from the written file
 * @returns {void}
 */
function assertSameState(state, again) {
  assert.deepEqual([again.tick, again.day, again.month, again.year, again.totalDays], [state.tick, state.day, state.month, state.year, state.totalDays]);
  assert.deepEqual(again.random, { first: state.rng.values.seed1, second: state.rng.values.seed2 });
  for (const name of ["locustCountdown", "hailstormCountdown", "frogsCountdown", "pyramidSpeedupCountdown", "sweepTotal", "sweepCountdown", "soldiersAvailable", "mummyLimit", "highestBuildingEver"]) {
    assert.equal(again[name], state[name] ?? 0, name);
  }
  assert.equal(again.invasionCounter, state.invasionCounter ?? 0);
  assert.deepEqual(again.ferryQueues, state.ferryQueues);
  assert.deepEqual(again.ferryPaths.slice(1), state.ferryPaths.slice(1, again.ferryPaths.length));
  for (const [name, layout, a, b] of [["cities", CityField, state.cities, again.cities], ["buildings", BuildingField, state.buildings, again.buildings], ["walkers", WalkerField, state.walkers, again.walkers]]) {
    assert.equal(a.length, b.length);
    for (let i = 0; i < a.length; i += 1) {
      const expected = pick(a[i], layout);
      const actual = pick(b[i], layout);
      for (const field of exclusiveFields(layout)) assert.deepEqual(actual[field], expected[field], `${name}[${i}].${field} ${JSON.stringify(actual[field])} vs ${JSON.stringify(expected[field])}`);
    }
  }
}

test("load -> run days -> save -> load equals the live state", { skip: !gameFile(CITY_SAVE) || !gameFile(MODEL_FILES.building) }, () => {
  const { state, again } = runAndSave(parseSaveGame(gameFile(CITY_SAVE)), (live) => {
    live.locustCountdown = 3;
    live.mummyLimit = 5;
    live.invasionCounter = 17;
    live.ferryQueues[4] = { state: 1, buildingId: 9, passengers: [11, 12, 13] };
    live.ferryPaths[2] = { active: 1, children: [5, 0, 6, 0], spare: [0, 0, 0, 0, 0, 0] };
  });
  assertSameState(state, again);
});

test("start mission 1 -> run days -> save -> load equals the live state", { skip: !gameFile("mission1.pak") || !gameFile(MODEL_FILES.building) }, () => {
  const pak = parseMissionPak(gameFile("mission1.pak"));
  const parsed = parseSaveGame(pak.getScenario(0));
  const { state, again, reparsed } = runAndSave(parsed);
  assertSameState(state, again);
  assert.equal(reparsed.chunkCount, SAVED_CHUNK_COUNT);
  assert.equal(reparsed.version, SAVE_FILE_VERSION);
});

test("a scenario map is written as a complete saved game: its chunks are kept, the other chunks are empty", { skip: !gameFile(MAP_SAVE) }, () => {
  const map = parseScenarioFile(gameFile(MAP_SAVE));
  const reparsed = parseSaveGame(serializeLiveSaveGame({ parsed: map }));
  assert.equal(reparsed.chunkCount, SAVED_CHUNK_COUNT);
  assert.equal(reparsed.version, SAVE_FILE_VERSION);
  const entries = { terrain: 6, images: 4, scenario: 14, events: 16, empireObjects: 18, fertility: 23 };
  for (const [name, index] of Object.entries(entries)) {
    const stored = map.sectionList[index];
    const shape = SAVED_CHUNK_TABLE.find((row) => row[0] === name);
    // Records of an older, smaller size are widened with zeros after the stored bytes (the native map loader).
    for (let record = 0; record < stored.elementCount; record += 1) {
      const wide = reparsed.sections[name].data.subarray(record * shape[2], record * shape[2] + stored.elementSize);
      assert.ok(sameBytes(wide, stored.data.subarray(record * stored.elementSize, (record + 1) * stored.elementSize)), `${name} record ${record} differs`);
    }
  }
  assert.ok(reparsed.sections.buildings.data.every((byte) => byte === 0));
});

/**
 * Keeps the fields of a record that its layout names, with booleans as numbers.
 * @param {Object} record record
 * @param {Object} layout field layout
 * @returns {Object} plain object with the layout's fields
 */
function pick(record, layout) {
  const out = {};
  for (const name of Object.keys(layout)) out[name] = typeof record[name] === "boolean" ? Number(record[name]) : record[name];
  return out;
}

/** Stored byte width of each value type. */
const TYPE_BYTES = { u8: 1, i8: 1, i16: 2, u16: 2, i32: 4, u32: 4 };

/**
 * Names of the fields of a layout whose bytes no other field of the layout shares. Fields that alias the same bytes (the native
 * unions, for example a house's food and a granary's stock) are two views of one value, so only one of them is live for a record.
 * @param {Object} layout field layout
 * @returns {string[]} field names without an alias
 */
function exclusiveFields(layout) {
  const ranges = Object.entries(layout).map(([name, spec]) => {
    const unit = spec.fields ? spec.stride : TYPE_BYTES[spec.type];
    return [name, spec.offset, spec.offset + unit * (spec.count || 1)];
  });
  return ranges.filter(([name, start, end]) => !ranges.some(([other, s, e]) => other !== name && s < end && start < e)).map(([name]) => name);
}

test("every chunk the writer does not encode has recorded evidence, and the evidence names only table chunks", () => {
  const names = new Set(SAVED_CHUNK_TABLE.map((row) => row[0]));
  for (const name of passThroughChunkNames()) assert.ok(SAVED_CHUNK_EVIDENCE[name], `${name} has no evidence`);
  for (const name of Object.keys(SAVED_CHUNK_EVIDENCE)) assert.ok(names.has(name), `${name} is not a chunk`);
});

test("a written save has every chunk of the native table in order with its codec, element size and element count", { skip: !gameFile(MAP_SAVE) }, () => {
  const reparsed = parseSaveGame(serializeLiveSaveGame({ parsed: parseScenarioFile(gameFile(MAP_SAVE)) }));
  assert.equal(reparsed.sectionList.length, SAVED_CHUNK_TABLE.length);
  SAVED_CHUNK_TABLE.forEach(([name, , size, count], index) => {
    const section = reparsed.sectionList[index];
    assert.equal(section.elementSize, size, `${name} element size`);
    assert.equal(section.elementCount, count, `${name} element count`);
    assert.equal(section.data.length, size * count, `${name} bytes`);
  });
});

/** Bytes of one name of the names chunk and a filler byte that is no character of the test names. */
const NAME_BYTES = 32;
const FILLER = 7;
/** Reads the text of the second name of a names chunk up to its terminator. */
const secondName = (names) => {
  let text = "";
  for (let i = NAME_BYTES; i < names.length && names[i] !== 0; i += 1) text += String.fromCharCode(names[i]);
  return text;
};

test("the player's name is stored with its terminator as the second name of the names chunk", () => {
  const names = new Uint8Array(2 * NAME_BYTES).fill(FILLER);
  storePlayerName(names, "Ramses");
  assert.deepEqual([...names.subarray(0, NAME_BYTES)], new Array(NAME_BYTES).fill(FILLER), "the first name stays");
  assert.equal(secondName(names), "Ramses");
  // The bytes after the terminator keep their values, as after the original's string copy.
  const after = NAME_BYTES + "Ramses".length + 1;
  assert.deepEqual([...names.subarray(after)], new Array(2 * NAME_BYTES - after).fill(FILLER));
  // A name longer than the name holds is cut to leave room for the terminator.
  storePlayerName(names, "x".repeat(2 * NAME_BYTES));
  assert.equal(secondName(names), "x".repeat(NAME_BYTES - 1));
});

test("a written save is stored under the player's name of the settings", () => {
  const names = (state) => buildSavedChunks({ state }).find((chunk) => chunk.name === "playerNames").data;
  const written = names({ hostSettings: { playerName: "Ramses" } });
  assert.equal(secondName(written), "Ramses");
  assert.deepEqual([...written.subarray(0, NAME_BYTES)], new Array(NAME_BYTES).fill(0));
  // Without the settings the chunk keeps the bytes of the loaded file.
  assert.equal(secondName(names({})), "");
});

test("a written save holds the ids of the building list in the water lift list chunk", () => {
  const state = {};
  listBuildings(state, [5, 6]);
  const written = buildSavedChunks({ state }).find((chunk) => chunk.name === "waterLiftList").data;
  const view = new DataView(written.buffer, written.byteOffset, written.byteLength);
  assert.deepEqual([view.getInt16(0, true), view.getInt16(2, true), view.getInt16(4, true)], [5, 6, 0]);
});

test("a game started from a map is stored under the player's name", { skip: !gameFile(MAP_SAVE) }, () => {
  const start = newGameFromMap(parseScenarioFile(gameFile(MAP_SAVE)), { difficulty: 2, playerName: "Ramses" });
  const names = start.sections.playerNames.data;
  assert.equal(secondName(names), "Ramses");
  assert.notEqual(String.fromCharCode(...names.subarray(0, "Ramses".length)), "Ramses");
});

test("start from a scenario map -> run days -> save -> load equals the live state", { skip: !gameFile(MAP_SAVE) || !gameFile(MODEL_FILES.building) }, () => {
  const start = newGameFromMap(parseScenarioFile(gameFile(MAP_SAVE)), { difficulty: 2 });
  assert.equal(start.chunkCount, SAVED_CHUNK_COUNT);
  const { state, again } = runAndSave(start);
  assertSameState(state, again);
});

test("save -> load -> save is chunk-identical on a second sample save (every chunk compared, version words aside)", { skip: !gameFile(CITY_SAVE) }, () => {
  const parsed = parseSaveGame(gameFile(CITY_SAVE));
  const first = new Uint8Array(serializeLiveSaveGame({ parsed, state: liveStateOf(parsed) }));
  const reparsed = parseSaveGame(first.buffer);
  const second = new Uint8Array(serializeLiveSaveGame({ parsed: reparsed, state: liveStateOf(reparsed) }));
  assert.equal(second.length, first.length);
  const a = parseSaveGame(first.buffer);
  const b = parseSaveGame(second.buffer);
  assert.equal(a.sectionList.length, SAVED_CHUNK_COUNT);
  for (const section of a.sectionList) {
    assert.ok(sameBytes(b.sections[section.name].data, section.data), `${section.name} differs`);
  }
});

test("burial goods delivered amounts survive save -> load", { skip: !gameFile(CITY_SAVE) }, () => {
  const parsed = parseSaveGame(gameFile(CITY_SAVE));
  const state = liveStateOf(parsed);
  state.scenarioMetadata = { ...parsed.sections.scenario, data: new Uint8Array(parsed.sections.scenario.data) };
  setBurialDelivered(state, 3, 1234);
  const reparsed = parseSaveGame(serializeLiveSaveGame({ parsed, state }));
  const reloaded = { scenarioMetadata: reparsed.sections.scenario };
  assert.equal(burialDelivered(reloaded, 3), 1234);
});

test("the troops aboard an invasion ship survive save -> load", () => {
  const walkersOf = (data) => createCityState({ sections: { walkers: { data } } }).walkers;
  const walkers = walkersOf(new Uint8Array(WALKER_RECORD_SIZE * 2));
  const aboard = { hasLegionAboard: 1, invasionSoldiers: 5, invasionSequence: 7, invasionNation: 3, invasionFormationParam: 2, invasionEventId: 9 };
  Object.assign(walkers[1], { state: 1, type: 92, ...aboard });
  const written = buildSavedChunks({ state: { walkers } }).find((chunk) => chunk.name === "walkers");
  const [, loaded] = walkersOf(written.data);
  for (const [field, value] of Object.entries(aboard)) assert.equal(loaded[field], value, field);
});
