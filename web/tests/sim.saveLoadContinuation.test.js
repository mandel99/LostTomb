// Tests of what a saved game must hold so that the loaded city goes on like the city that was saved: walker routes, cleared
// record slots, shared formation words, vegetation flags and the tile places of merged houses. Also the File menu rows that
// leave a loaded city. Tests with a real saved game skip without the local installation.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createCityState, copyRecord, isClearedRecord, noteClearedRecord } from "../js/sim/cityState.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { loadMessageQueue } from "../js/sim/cityMessages.js";
import { milestonesFromSave } from "../js/sim/migration.js";
import { advanceTick } from "../js/sim/simulationTick.js";
import { savedGridsOf, serializeLiveSaveGame } from "../js/sim/saveGameWriter.js";
import { linkSharedFields, FORMATION_FIELDS } from "../js/sim/military/formations.js";
import { repairHouseTilePlaces } from "../js/sim/loadRepairs.js";
import { updateOrientationCorners } from "../js/sim/rotationImages.js";
import { RunKind, replaySavePath } from "../js/sim/missionEnd.js";
import { replayFromMenu, restartFromMenu } from "../js/ui/missionReplay.js";
import { findContinuedGame } from "../js/core/profiles.js";
import { createCampaignProfile } from "../js/sim/campaign.js";
import { parseProfile, serializeProfile } from "../js/assets/profileFile.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CITY_SAVE = "Missions/mission1-edited/Byblos_035.sav";
const MODEL_FILES = {
  building: "Pharaoh_Model_Normal.txt", figure: "Figure_model_Normal.txt", tax: "Tax_Sentiment_Model_Normal.txt",
};
/** Skip option of the tests that need a real city. */
const NEEDS_CITY = { skip: !gameFile(CITY_SAVE) || !gameFile(MODEL_FILES.building) };
/** Ticks run before the save. */
const TICKS_BEFORE = 200;
/** Route bytes of one slot. */
const SLOT_BYTES = 500;
const DRAW_TILE = 64;
const EDGE_ROW = 8;

/**
 * Builds a live city from a parsed save.
 * @param {Object} parsed parsed saved game
 * @returns {Object} city state ready to run
 */
function liveCity(parsed) {
  const models = {
    building: parseBuildingModel(gameFile(MODEL_FILES.building)),
    figure: parseFigureModel(gameFile(MODEL_FILES.figure)),
    taxSentiment: parseBraceRows(gameFile(MODEL_FILES.tax)),
  };
  const state = attachHostConfig(createCityState(parsed), { parsed, info: scenarioInfo(parsed), models });
  state.cityMessages = loadMessageQueue(parsed);
  state.populationMilestones = milestonesFromSave(parsed);
  state.grids = savedGridsOf(parsed);
  return state;
}

/**
 * Lists the walkers that own a route slot, with the steps they still have to walk.
 * @param {Object} state city state
 * @returns {Array<{id: number, slot: number, progress: number, steps: number[]}>} the walkers with their steps
 */
function slottedRoutes(state) {
  return state.walkers.filter((walker) => walker?.state === 1 && walker.slotLinkId > 0).map((walker) => {
    const start = walker.slotLinkId * SLOT_BYTES;
    return {
      id: walker.id, slot: walker.slotLinkId, progress: walker.routeProgress,
      steps: [...state.routeBytes.slice(start + walker.routeProgress, start + walker.routeLength)],
    };
  });
}

test("the routes of the walkers under way are saved in their route slots", NEEDS_CITY, () => {
  const parsed = parseSaveGame(gameFile(CITY_SAVE));
  const state = liveCity(parsed);
  for (let tick = 0; tick < TICKS_BEFORE; tick += 1) advanceTick(state);
  const routes = slottedRoutes(state);
  assert.ok(routes.length > 0, "walkers hold route slots");
  for (const route of routes) assert.equal(state.routeOwners[route.slot], route.id);
  const again = liveCity(parseSaveGame(serializeLiveSaveGame({ parsed, state })));
  assert.deepEqual(slottedRoutes(again), routes);
});

test("a cleared walker slot is saved from zeros and not over the bytes of the loaded walker", NEEDS_CITY, () => {
  const parsed = parseSaveGame(gameFile(CITY_SAVE));
  const state = liveCity(parsed);
  const walker = state.walkers.find((record) => record?.state === 1);
  const bytes = parsed.sections.walkers.data;
  const stride = bytes.length / state.walkers.length;
  for (const key of Object.keys(walker)) if (typeof walker[key] === "number" && key !== "id") walker[key] = 0;
  for (const value of Object.values(walker)) if (Array.isArray(value)) value.fill(0);
  noteClearedRecord(walker);
  const written = parseSaveGame(serializeLiveSaveGame({ parsed, state })).sections.walkers.data;
  const slot = written.slice(walker.id * stride, (walker.id + 1) * stride);
  assert.ok(bytes.slice(walker.id * stride, (walker.id + 1) * stride).some((byte) => byte !== 0));
  assert.ok(slot.every((byte) => byte === 0));
});

test("the found flags of the vegetation survive save -> load", NEEDS_CITY, () => {
  const parsed = parseSaveGame(gameFile(CITY_SAVE));
  for (const found of [true, false]) {
    const state = liveCity(parsed);
    state.treesFound = found;
    state.reedsFound = !found;
    const again = createCityState(parseSaveGame(serializeLiveSaveGame({ parsed, state })));
    assert.equal(again.treesFound, found);
    assert.equal(again.reedsFound, !found);
  }
});

test("a copied record keeps its own arrays and the note that it was cleared", () => {
  const record = { id: 3, goods: [1, 2] };
  noteClearedRecord(record);
  const copy = copyRecord(record);
  record.goods.fill(0);
  assert.deepEqual(copy.goods, [1, 2]);
  assert.ok(isClearedRecord(copy));
  assert.ok(!isClearedRecord({ id: 3 }));
});

test("formation fields that share a stored word always hold the same value", () => {
  const shared = FORMATION_FIELDS.filter((field) => field.shares);
  assert.ok(shared.length > 0);
  const record = linkSharedFields({ id: 1 });
  shared.forEach((field, index) => {
    record[field.name] = index + 5;
    assert.equal(record[field.shares], index + 5);
    record[field.shares] = index + 40;
    assert.equal(record[field.name], index + 40);
  });
});

test("a merged house saved without tile places gets them back and is drawn in every view", () => {
  const cells = MAP_SIDE * MAP_SIDE;
  const grids = { buildingIds: new Int16Array(cells), edges: new Uint8Array(cells), footprints: new Uint8Array(cells) };
  const x = 100;
  const y = 100;
  const tiles = [gridIndex(x, y), gridIndex(x + 1, y), gridIndex(x, y + 1), gridIndex(x + 1, y + 1)];
  for (const tile of tiles) {
    grids.buildingIds[tile] = 1;
    grids.footprints[tile] = 1;
  }
  grids.edges[tiles[2]] = DRAW_TILE;
  const state = { buildings: [null, { id: 1, state: 1, houseSize: 2, x, y }], gridStart: gridIndex(0, 0) };
  assert.equal(repairHouseTilePlaces(state, grids, 0), 1);
  assert.deepEqual(tiles.map((tile) => grids.edges[tile] % DRAW_TILE), [0, 1, EDGE_ROW, EDGE_ROW + 1]);
  assert.deepEqual(tiles.map((tile) => grids.edges[tile] >= DRAW_TILE), [false, false, true, false]);
  assert.equal(repairHouseTilePlaces(state, grids, 0), 0, "a whole house is left alone");
  for (const [orientation, corner] of [[2, 0], [4, 1], [6, 3], [0, 2]]) {
    updateOrientationCorners(grids, orientation);
    assert.deepEqual(tiles.map((tile) => grids.edges[tile] >= DRAW_TILE), tiles.map((_, index) => index === corner), `view ${orientation}`);
  }
});

/**
 * An application context that records the screens shown.
 * @param {boolean} hasReplay whether the replay save exists
 * @returns {Object} context with a `shown` list
 */
function menuContext(hasReplay) {
  const shown = [];
  return {
    shown, playerName: "Neshi", campaign: { links: [] }, gameFolder: { has: async () => hasReplay },
    screens: { show: async (name, params) => void shown.push([name, params]) },
  };
}

test("the File menu replays the run of a loaded city and does not start an empty one", async () => {
  const family = { kind: RunKind.family, isCustom: false, period: 0, link: 0, missionId: 0 };
  const loaded = menuContext(true);
  await replayFromMenu(loaded, family);
  assert.deepEqual(loaded.shown, [["city", { savePath: replaySavePath("Neshi") }]]);
  const missing = menuContext(false);
  await replayFromMenu(missing, family);
  assert.equal(missing.shown[0][0], "main-menu");
  const single = menuContext(false);
  await replayFromMenu(single, { kind: RunKind.single, isCustom: false, period: 2, link: 4, missionId: 7 });
  assert.equal(single.shown[0][0], "briefing");
  assert.deepEqual(single.campaignRun, { period: 2, link: 4, missionId: 7, isReplay: true });
  const custom = menuContext(false);
  await replayFromMenu(custom, { kind: RunKind.none, isCustom: true, mapPath: "Maps/a.map" });
  assert.deepEqual(custom.shown, [["city", { mapPath: "Maps/a.map", isCustomScenario: true }]]);
  const restarted = menuContext(true);
  await restartFromMenu(restarted);
  assert.equal(restarted.shown[0][0], "main-menu");
});

test("a family goes on with its saved game when its name or the city name has letters outside the Latin code page", { skip: !gameFile("campaign.txt") }, async () => {
  const names = ["autosave_replay", "M\u011bsto"];
  const folder = {
    has: async (path) => names.some((name) => path === `Save/\u017dofie/${name}.sav`),
    list: async () => names.map((name) => `${name}.sav`),
  };
  const path = `Save/\u017dofie/${names[1]}.sav`;
  const profile = createCampaignProfile("\u017dofie", gameFile("campaign.txt"));
  profile.savedGamePath = path;
  const written = serializeProfile(profile);
  const stored = parseProfile(written.buffer.slice(written.byteOffset, written.byteOffset + written.byteLength)).savedGamePath;
  assert.notEqual(stored, path, "one byte a character does not hold the name");
  assert.equal(await findContinuedGame(folder, "\u017dofie", stored), path);
  assert.equal(await findContinuedGame(folder, "\u017dofie", path), path);
  assert.equal(await findContinuedGame(folder, "\u017dofie", "Save/other.sav"), "");
  assert.equal(await findContinuedGame(folder, "\u017dofie", ""), "");
});
