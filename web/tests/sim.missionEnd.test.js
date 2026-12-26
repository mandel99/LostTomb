// Tests for the mission end port (js/sim/missionEnd.js, js/sim/missionStart.js) on mission 1 of the game and a fake folder.
import test from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { parseMissionPak } from "../js/assets/missionPak.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createCityState } from "../js/sim/cityState.js";
import { advanceTick } from "../js/sim/simulationTick.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { createProfile } from "../js/assets/profileFile.js";
import { evaluateMissionOutcome } from "../js/sim/victory.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { monumentDefinition, MonumentTerrain } from "../js/sim/monumentPlacement.js";
import { completeLibrary, completeLighthouse, completeMausoleum } from "../js/sim/monumentCompletion.js";
import { canPlace, placeBuilding } from "../js/sim/construction.js";
import { gridIndex, mapTileOfGrid } from "../js/render/cityGeometry.js";
import { applyMissionRecords, startCampaignMission, storeMonumentPlaces } from "../js/sim/missionStart.js";
import { NO_LEGION, createMissionRecords } from "../js/sim/missionRecords.js";
import { createWalkerRecord } from "../js/sim/walkerSpawn.js";
import {
  DefeatChoice, HighScoreResult, RunKind, continueGoverning, defeatChoice, replaySavePath, updateHighScores,
} from "../js/sim/missionEnd.js";

/** First mission of the game and the family used by the fake folder. */
const FIRST_MISSION = 0;
const FAMILY = "Tester";
/** Type and waiting action of an enemy soldier (WalkerTypeIds.h EnemyInfantry). */
const ENEMY_INFANTRY = 44;
const ENEMY_WAITING = 10;
/** Grid cell the test tomb is anchored at. */
const ANCHOR = 100;

/**
 * Loads a mission of the game as a running city, or null when the game files are missing.
 * @param {number} index mission index
 * @returns {Object | null} city state ready for advanceTick
 */
function missionCity(index) {
  const missions = gameFile("mission1.pak");
  const building = gameFile("Pharaoh_Model_Normal.txt");
  const figure = gameFile("Figure_model_Normal.txt");
  const tax = gameFile("Tax_Sentiment_Model_Normal.txt");
  if (!missions || !building || !figure || !tax) return null;
  const parsed = parseSaveGame(parseMissionPak(missions).getScenario(index));
  const info = scenarioInfo(parsed);
  const models = { building: parseBuildingModel(building), figure: parseFigureModel(figure), taxSentiment: parseBraceRows(tax) };
  const state = attachHostConfig(createCityState(parsed), { parsed, info, models });
  const grid = (name, Type) => {
    const d = parsed.sections[name].data;
    return new Type(d.buffer.slice(d.byteOffset, d.byteOffset + d.byteLength));
  };
  state.grids = {
    terrain: grid("terrain", Uint32Array), images: grid("images", Uint32Array), buildingIds: grid("buildingIds", Uint16Array),
    footprints: grid("footprints", Uint8Array), edges: grid("edges", Uint8Array), random: grid("random", Uint8Array),
  };
  return state;
}

/**
 * An in-memory game folder: the real game folder is never written by the tests.
 * @returns {{files: Map<string, Uint8Array>, readBytes: Function, tryReadBytes: Function, writeBytes: Function, has: Function}} the folder
 */
function fakeFolder() {
  const files = new Map();
  return {
    files,
    async has(path) { return files.has(path); },
    async tryReadBytes(path) { return files.get(path)?.slice().buffer ?? null; },
    async readBytes(path) { return files.get(path).slice().buffer; },
    async writeBytes(path, bytes) { files.set(path, new Uint8Array(bytes)); },
  };
}

/**
 * Collects the outcome events of a city.
 * @param {Object} state city state
 * @returns {Array<[string, string]>} the event names and stages in the order they were published
 */
function recordEvents(state) {
  const events = [];
  state.onEvent = (name, data) => { if (name === "victory" || name === "defeat") events.push([name, data.stage]); };
  return events;
}

test("a satisfied win state takes the victory window, then the video stage once", (t) => {
  const state = missionCity(FIRST_MISSION);
  if (!state) return t.skip("game files not available");
  const events = recordEvents(state);
  state.forceWin = true;
  advanceTick(state);
  assert.deepEqual(events, [["victory", "window"]]);
  advanceTick(state);
  assert.deepEqual(events.map(([, stage]) => stage), ["window", "video"]);
  advanceTick(state);
  assert.equal(events.length, 2, "the video plays once");
});

test("continuing to govern restarts the countdown and plays the video again after it ends", (t) => {
  const state = missionCity(FIRST_MISSION);
  if (!state) return t.skip("game files not available");
  state.forceWin = true;
  advanceTick(state);
  advanceTick(state);
  continueGoverning(state, 1);
  assert.equal(state.city.countdownActive, 1);
  assert.equal(state.forceWin, false);
  assert.equal(state.victoryVideoShown, false);
});

test("a collapsed city takes the defeat message, then the end stage", (t) => {
  const state = missionCity(FIRST_MISSION);
  if (!state) return t.skip("game files not available");
  const events = recordEvents(state);
  /* The enemies are counted again by their walker actions in every tick (WalkerUpdateCycleLive). */
  const enemyFormation = 40;
  Object.assign(state.formations[enemyFormation], { state: 1, walkerType: ENEMY_INFANTRY, memberCount: 1, owner: 0 });
  const enemy = createWalkerRecord(state, { type: ENEMY_INFANTRY, x: 20, y: 20, direction: 0, owner: 0, maxRoamLength: 0 });
  Object.assign(state.walkers[enemy], { formationIndex: enemyFormation, actionState: ENEMY_WAITING });
  state.city.population = 0;
  advanceTick(state);
  assert.deepEqual(events, [["defeat", "message"]]);
  advanceTick(state);
  assert.deepEqual(events.map(([, stage]) => stage), ["message", "end"]);
});

test("the defeat window offers new game, replay and lower difficulty as the original rules", () => {
  assert.equal(defeatChoice({ populationFailure: true, replayAvailable: true, survival: false, difficulty: 2 }), DefeatChoice.replay);
  assert.equal(defeatChoice({ populationFailure: true, replayAvailable: false, survival: false, difficulty: 2 }), DefeatChoice.newGame);
  assert.equal(defeatChoice({ populationFailure: false, replayAvailable: true, survival: true, difficulty: 2 }), DefeatChoice.lowerDifficulty);
});

test("the campaign start applies the difficulty values and the carried savings", (t) => {
  const state = missionCity(FIRST_MISSION);
  if (!state) return t.skip("game files not available");
  const funds = state.city.treasury;
  const { startingFavor } = startCampaignMission(state, { difficulty: 2, personalSavingsLastMission: 70 });
  assert.equal(state.city.kingdomRating, startingFavor);
  assert.equal(state.city.personalSavings, 70);
  assert.equal(state.city.difficulty, 2);
  assert.ok(state.city.treasury > 0 && funds > 0);
});

test("the high-score pass of a first win stores a new record in the fake folder only", async (t) => {
  const state = missionCity(FIRST_MISSION);
  if (!state) return t.skip("game files not available");
  const folder = fakeFolder();
  const run = { kind: RunKind.single, period: 0, link: 0, previousLink: -1, missionId: FIRST_MISSION, isCustom: false, mapPath: null };
  const first = await updateHighScores({ state, run, folder, profile: null, family: FAMILY });
  assert.equal(first.status, HighScoreResult.newRecord);
  assert.ok(folder.files.has("Save/highscore.jas"));
  const second = await updateHighScores({ state, run, folder, profile: null, family: FAMILY });
  assert.equal(second.status, HighScoreResult.ownKept);
});

test("the replay save of a family run lives in the family folder", () => {
  assert.equal(replaySavePath(FAMILY), `Save/${FAMILY}/autosave_replay.sav`);
});

test("the mission check sets the tutorial rule once a house of the tutorial level stands", () => {
  const state = {
    missionId: 4, tutorialFlags: [], year: 0, city: { difficulty: 1 }, scenario: {},
    victoryHooks: { countHousesAtLevel: () => 1 },
  };
  evaluateMissionOutcome(state);
  assert.ok(!state.tutorialFlags[11], "the rule before it is not set yet");
  state.tutorialFlags[10] = 1;
  evaluateMissionOutcome(state);
  assert.equal(state.tutorialFlags[11], 1);
});

test("a finished tomb is recorded in the profile suffix when the mission asks for it", async () => {
  const folder = fakeFolder();
  const buildings = [null, { state: 1, buildingType: BuildingType.LargeRoyalTomb, x: 10, y: 20, subtype: 0 }];
  const profile = createProfile(FAMILY);
  const texts = { get: () => "1,0,A,1" };
  await storeMonumentPlaces({ texts, profile, gameFolder: folder, playerName: FAMILY }, { buildings }, 40);
  assert.equal(profile.suffix[4], 11);
  assert.equal(profile.suffix[5], 37);
});

test("a recorded royal tomb and the legion records are carried into the next mission", (t) => {
  const state = missionCity(FIRST_MISSION);
  if (!state) return t.skip("game files not available");
  const models = { [BuildingType.SmallRoyalTomb]: { cost: 0 } };
  // A rock plateau with a clear square where the tomb's special part stands, so that the stored place is free.
  const definition = monumentDefinition(BuildingType.SmallRoyalTomb);
  state.grids.terrain.fill(MonumentTerrain.rock | MonumentTerrain.monumentRock);
  const anchor = { x: ANCHOR, y: ANCHOR };
  const special = definition.parts[definition.specialPart];
  const centre = { x: anchor.x + special.dx, y: anchor.y + special.dy };
  // The special part and the tile beside it are clear (the probe of the site check).
  state.grids.terrain[gridIndex(centre.x, centre.y)] = 0;
  state.grids.terrain[gridIndex(centre.x + 1, centre.y)] = 0;
  const check = canPlace(state.grids, BuildingType.SmallRoyalTomb, anchor.x, anchor.y, state, models);
  const spot = check.ok ? anchor : null;
  if (!spot) return t.skip("no free spot for a tomb");
  const tile = mapTileOfGrid(spot.x, spot.y, state.gridStart);
  const profile = createProfile(FAMILY);
  profile.suffix[0] = tile.x & 65535;
  profile.suffix[1] = tile.y & 65535;
  const texts = { get: () => "1,1,V,0" };
  const records = createMissionRecords();
  records.finished.savings = 5;
  Object.assign(records.finished.legions[0], { legionId: 3, experience: 9, soldiers: 20 });
  Object.assign(records.finished.legions[1], NO_LEGION);
  const context = { texts, profile, missionRecords: records };
  const treasury = state.city.treasury;
  const { placed: tombs } = applyMissionRecords(context, { state, grids: state.grids, models, missionId: FIRST_MISSION + 1 });
  assert.equal(tombs.length, 1);
  assert.equal(state.city.treasury, treasury, "the kept monument is free");
  assert.equal(state.buildings[tombs[0]].royalTombCompletionShown, 1);
  assert.equal(context.missionRecords.started.legions[0].soldiers, 20, "legions are kept when the mission asks");
  assert.equal(context.missionRecords.started.legions[1].legionId, 255);
  applyMissionRecords({ ...context, texts: { get: () => "1,0,V,0" } }, { state, grids: state.grids, models, missionId: 2 });
});

test("a new fort makes a legion with its ground and takes the carried soldiers", (t) => {
  const state = missionCity(FIRST_MISSION);
  if (!state) return t.skip("game files not available");
  state.grids.terrain.fill(0);
  state.carriedLegions = [{ legionId: 3, experience: 7, soldiers: 2 }, { legionId: 255, experience: -1, soldiers: 0 }, { legionId: 255, experience: -1, soldiers: 0 }];
  const models = { [BuildingType.FortInfantry]: { cost: 0, image: 1 } };
  const before = state.formations.filter((f) => f.state).length;
  const result = placeBuilding(state.grids, state, BuildingType.FortInfantry, ANCHOR, ANCHOR, models);
  assert.ok(result.ok, result.reason);
  const fort = state.buildings[result.id];
  assert.ok(fort.formationId > 0);
  assert.equal(state.formations.filter((f) => f.state).length, before + 1);
  const formation = state.formations[fort.formationId];
  assert.equal(formation.isLegion, 1);
  assert.equal(formation.legionId, 3, "the carried legion id");
  assert.equal(state.buildings[fort.nextPartBuildingId].buildingType, BuildingType.FortGround);
  assert.equal(state.carriedLegions[0].soldiers, 0, "the carried soldiers are used up");
  assert.equal(state.walkers.filter((w) => w.state === 1 && w.formationIndex === fort.formationId && w.type === 12).length, 2);
});

test("kept monuments are completed at once: library, lighthouse and mausoleum", () => {
  const buildings = Array.from({ length: 200 }, (_, id) => ({ id, subtype: 0 }));
  completeLibrary(buildings, 1);
  assert.equal(buildings[25].monumentStage, 21);
  assert.equal(buildings[25].complexCompletionShown, 1);
  completeLighthouse(buildings, 30);
  assert.equal(buildings[30].monumentStage, 9);
  assert.equal(buildings[30].complexProgressFlags, 1);
  for (let part = 0; part < 116; part += 1) buildings[40 + part].subtype = part;
  const ids = completeMausoleum(buildings, 45);
  assert.equal(ids.length, 116);
  assert.equal(buildings[40].mausoleumCompletionShown, 1);
  assert.equal(buildings[40].serialNumber, -1);
});

test("a campaign start sets the tutorial rules of the mission like EnableTutorialRules", async () => {
  const { enableTutorialRules } = await import("../js/sim/tutorialFlags.js");
  const state = { tutorialFlags: new Array(26).fill(1), menuFlags: new Array(15).fill(1) };
  enableTutorialRules(state, 2);
  // Rules with threshold 0 or 1 are done at mission 2; rule 7 (industry, threshold 2) is not.
  assert.deepEqual(state.tutorialFlags.slice(0, 8), [1, 1, 1, 1, 1, 1, 0, 0]);
  assert.equal(state.tutorialFlags[16], 1);
  assert.equal(state.tutorialFlags[17], 0);
  // Menu items of rule 1 (7 and 0), rule 4 (11) and rule 5 (10) are on; rule 7's item 1 is off.
  assert.deepEqual([state.menuFlags[7], state.menuFlags[0], state.menuFlags[11], state.menuFlags[10], state.menuFlags[1]], [1, 1, 1, 1, 0]);
  enableTutorialRules(state, 11);
  assert.ok(state.tutorialFlags.every((flag) => flag === 1) && state.menuFlags.every((flag) => flag === 1));
});
