// Tests for the game-file readers: PKWARE decompression, .map / .sav sections, mission packs and empire files.
// Real files come from the local game folder (see gameFiles.js); tests skip when it is absent.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { explode } from "../js/assets/pkExplode.js";
import { parseScenarioFile, parseSaveGame, scenarioInfo, scenarioRating, scenarioInvasionCount, serializeSaveGame } from "../js/assets/saveFile.js";
import { implode } from "../js/assets/pkImplode.js";
import { parseMissionPak } from "../js/assets/missionPak.js";
import { parseEmpireFile } from "../js/assets/empireFile.js";

const MAP_PATH = "Maps/Alexandria.map";
const SAVE_PATH = "Save/00000000.sav";
const PAK_PATH = "mission1.pak";
const EMP_PATH = "Pharaoh2.emp";

/** Fixed sizes from the C schema: the floodplain record, the enemy table and one 228x228 grid. */
const FLOODPLAIN_BYTES = 36;
const ENEMY_TABLE_BYTES = 8 * 36;
const GRID_BYTES = 228 * 228;
/** Save chunk count and file version as stored in the sample files. */
const SAVE_CHUNK_COUNT = 175;
const SAVE_VERSION = 147;
const MAP_CHUNK_COUNT = 24;
const MAP_VERSION = 149;
/** Empire file constants from the C loader. */
const EMPIRE_SLOTS = 40;
const EMPIRE_OBJECTS_PER_SLOT = 257;
const EMPIRE_ROUTE_BLOCK_BYTES = 0x4c90;

test("explode rejects a stream shorter than its header", () => {
  assert.throws(() => explode(new Uint8Array(4)), RangeError);
});

test("explode rejects a bad distance width", () => {
  assert.throws(() => explode(new Uint8Array([0, 2, 0, 0, 0])), RangeError);
});

test("map file parses into named sections with the C sizes", { skip: !gameFile(MAP_PATH) }, () => {
  const map = parseScenarioFile(gameFile(MAP_PATH));
  assert.equal(map.magic, "MAPS");
  assert.equal(map.version, MAP_VERSION);
  assert.equal(map.chunkCount, MAP_CHUNK_COUNT);
  assert.equal(map.sectionList.length, MAP_CHUNK_COUNT);
  assert.equal(map.trailingBytes, 0);
  assert.equal(map.gridSide, 228);
  assert.equal(map.sections.floodplain.data.length, FLOODPLAIN_BYTES);
  assert.equal(map.sections.enemyTable.data.length, ENEMY_TABLE_BYTES);
  assert.equal(map.sections.grassGrowth.data.length, GRID_BYTES);
  for (const section of map.sectionList) {
    assert.equal(section.data.length, section.elementSize * section.elementCount, section.name);
  }
});

test("save file parses into named sections and walks to the end of the file", { skip: !gameFile(SAVE_PATH) }, () => {
  const bytes = gameFile(SAVE_PATH);
  const save = parseSaveGame(bytes);
  assert.equal(save.version, SAVE_VERSION);
  assert.equal(save.chunkCount, SAVE_CHUNK_COUNT);
  assert.equal(save.sectionList.length, SAVE_CHUNK_COUNT);
  assert.equal(save.consumedBytes, bytes.byteLength);
  assert.equal(save.trailingBytes, 0);
  assert.equal(typeof save.mapName, "string");
  assert.ok(save.sections.missionId, "missionId section present");
  assert.equal(save.sections.fileVersion.data.length, 4);
  for (const section of save.sectionList) {
    assert.equal(section.data.length, section.elementSize * section.elementCount, section.name);
  }
});

test("mission pak lists missions and returns save-format bytes", { skip: !gameFile(PAK_PATH) }, () => {
  const pak = parseMissionPak(gameFile(PAK_PATH));
  assert.ok(pak.missionCount > 0);
  const first = pak.missions[0];
  const bytes = pak.getScenario(first.index);
  assert.ok(bytes instanceof ArrayBuffer);
  const mission = parseSaveGame(bytes);
  assert.equal(mission.chunkCount, SAVE_CHUNK_COUNT);
  assert.equal(mission.consumedBytes, bytes.byteLength);
  assert.equal(pak.getScenario(-1), null);
});

test("empire file splits into slots, objects and route blocks", { skip: !gameFile(EMP_PATH) }, () => {
  const emp = parseEmpireFile(gameFile(EMP_PATH));
  assert.equal(emp.slotCount, EMPIRE_SLOTS);
  assert.equal(emp.scenarios.length, EMPIRE_SLOTS);
  assert.equal(emp.scenarios[0].objects.length, EMPIRE_OBJECTS_PER_SLOT);
  assert.equal(emp.scenarios[0].routes.length, EMPIRE_ROUTE_BLOCK_BYTES);
  assert.equal(emp.byteLength, gameFile(EMP_PATH).byteLength);
});

test("scenario info decodes the map and save metadata", { skip: !gameFile(MAP_PATH) }, () => {
  const info = scenarioInfo(parseScenarioFile(gameFile(MAP_PATH)));
  assert.ok(info.mapWidth > 0 && info.mapWidth <= 228, `map width ${info.mapWidth}`);
  assert.ok(info.mapHeight > 0 && info.mapHeight <= 228, `map height ${info.mapHeight}`);
  assert.ok(Array.isArray(info.winCriteria.ratingGoals) && info.winCriteria.ratingGoals.length === 4);
  assert.equal(typeof info.title, "string");
});

test("save file round-trips through serializeSaveGame with identical sections", { skip: !gameFile(SAVE_PATH) }, () => {
  const original = parseSaveGame(gameFile(SAVE_PATH));
  const rebuilt = parseSaveGame(serializeSaveGame(original));
  assert.equal(rebuilt.sectionList.length, original.sectionList.length);
  for (const [i, section] of original.sectionList.entries()) {
    const other = rebuilt.sectionList[i];
    assert.equal(other.name, section.name);
    assert.deepEqual(Buffer.from(other.data), Buffer.from(section.data), section.name);
  }
  assert.equal(rebuilt.trailingBytes, 0);
  const info = scenarioInfo(rebuilt);
  assert.deepEqual(info, scenarioInfo(original));
});

test("implode output decodes back to the same bytes", () => {
  const samples = [
    new Uint8Array(0),
    new Uint8Array([1, 2, 3]),
    new Uint8Array(1000).fill(7),
    Uint8Array.from({ length: 5000 }, (_, i) => (i * 31) % 251),
    new TextEncoder().encode("abcabcabd ".repeat(300)),
  ];
  let seed = 1;
  const noise = new Uint8Array(4000);
  for (let i = 0; i < noise.length; i += 1) {
    seed = (Math.imul(seed, 1103515245) + 12345) >>> 0;
    noise[i] = (seed >>> 16) & 0xff;
  }
  samples.push(noise);
  for (const sample of samples) {
    const packed = implode(sample);
    assert.ok(packed.length >= 5);
    assert.deepEqual(Buffer.from(explode(packed, sample.length)), Buffer.from(sample));
  }
});

test("scenario facts, rating and invasion count agree for a map and a pak mission", { skip: !gameFile(MAP_PATH) || !gameFile(PAK_PATH) }, () => {
  const map = parseScenarioFile(gameFile(MAP_PATH));
  const info = scenarioInfo(map);
  assert.ok(info.climate >= 0 && info.climate <= 0xff);
  assert.equal(info.goals.culture.value, info.winCriteria.ratingGoals[0]);
  assert.equal(info.goals.kingdom.value, info.winCriteria.ratingGoals[3]);
  assert.equal(info.requirements.length, 3);
  assert.equal(info.invasionCount, scenarioInvasionCount(map));
  assert.ok(Number.isInteger(scenarioRating(info)));

  const pak = parseMissionPak(gameFile(PAK_PATH));
  const mission = parseSaveGame(pak.getScenario(pak.missions[0].index));
  const missionInfo = scenarioInfo(mission);
  assert.equal(missionInfo.invasionCount, scenarioInvasionCount(mission));
  assert.ok(Number.isInteger(scenarioRating(missionInfo)));
});
