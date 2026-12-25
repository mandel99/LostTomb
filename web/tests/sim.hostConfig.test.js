// Tests for the host configuration (js/sim/hostConfig.js) on the real saved game: 30 days of the daily steps.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createCityState } from "../js/sim/cityState.js";
import { advanceTick } from "../js/sim/simulationTick.js";
import { TICKS_PER_DAY } from "../js/sim/gameTime.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { createMessageQueue, MessageId } from "../js/sim/cityMessages.js";
import { MinorWalkerType } from "../js/sim/walkerTypes/minorWalkers.js";

/** Mission save of the local installation with a built city (151 buildings, 431 people). */
const SAVE_PATH = "Missions/mission1-edited/Byblos_035.sav";
/** Model files per difficulty level (VeryEasy, Easy, Normal, Hard, Impossible). */
const BUILDING_MODEL_FILES = [
  "Pharaoh_Model_VeryEasy.txt", "Pharaoh_Model_Easy.txt", "Pharaoh_Model_Normal.txt",
  "Pharaoh_Model_Hard.txt", "Pharaoh_Model_Impossible.txt",
];
const FIGURE_MODEL_FILES = [
  "Figure_model_VeryEasy.txt", "Figure_model_Easy.txt", "Figure_model_Normal.txt",
  "Figure_model_Hard.txt", "Figure_model_Impossible.txt",
];
const TAX_MODEL_FILES = [
  "Tax_Sentiment_Model_VeryEasy.txt", "Tax_Sentiment_Model_Easy.txt", "Tax_Sentiment_Model_Normal.txt",
  "Tax_Sentiment_Model_Hard.txt", "Tax_Sentiment_Model_Impossible.txt",
];
/** Walker type of a dust cloud (native WalkerTypeIds.h Explosion). */
const EXPLOSION_WALKER_TYPE = MinorWalkerType.explosion;
/** Days simulated by the test. */
const DAYS = 30;
/** Rating fields that must stay within the 0 to 100 range. */
const RATING_FIELDS = ["healthRating", "cultureRating", "prosperityRating", "monumentRating", "kingdomRating", "peaceRating"];

/**
 * Returns the saved difficulty level, clamped to the five model files.
 * @param {Object} parsed parsed saved game
 * @returns {number} index 0 to 4
 */
function difficultyOf(parsed) {
  const bytes = parsed.sections.difficulty?.data;
  const value = bytes && bytes.byteLength >= 4 ? new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength).getInt32(0, true) : 2;
  return Math.min(BUILDING_MODEL_FILES.length - 1, Math.max(0, value));
}

test("30 days of the daily steps on a loaded save keep population, treasury and ratings plausible",
  { skip: !gameFile(SAVE_PATH) && "no game files" }, () => {
    const parsed = parseSaveGame(gameFile(SAVE_PATH));
    const info = scenarioInfo(parsed);
    const level = difficultyOf(parsed);
    const models = {
      building: parseBuildingModel(gameFile(BUILDING_MODEL_FILES[level])),
      figure: parseFigureModel(gameFile(FIGURE_MODEL_FILES[level])),
      taxSentiment: parseBraceRows(gameFile(TAX_MODEL_FILES[level])),
    };
    const state = attachHostConfig(createCityState(parsed), { parsed, info, models });
    // This state has no tile grids, so the houses keep their saved water distances.
    state.healthRecalculate = 0;
    const city = state.city;
    const startPopulation = city.population;
    const startTreasury = city.treasury;

    // A new worker shortage posts the employees needed message (CityLaborUpdateUnemployment), and a silenced
    // compliance notice has its dispatch.
    const posted = createMessageQueue();
    state.laborConfig.postEmployeesNeeded({ cityMessages: posted, year: 0, month: 0 });
    assert.equal(posted.records[0].type, MessageId.EmployeesNeeded);
    assert.equal(typeof state.onComplianceDispatch, "function");
    // The temple complex bonuses know the god of a complex.
    assert.equal(state.industryHooks.godGroup({ buildings: [{ buildingType: BuildingType.TempleComplexPtah }] }, 0), 2);
    assert.ok(state.laborConfig && state.sentimentConfig && state.healthConfig && state.foodConfig);
    assert.ok(Array.isArray(state.storages) && state.storages.length > 0);
    assert.ok(state.buildings.some((b) => b && b.state === 1), "the save has buildings in use");

    for (let tick = 0; tick < DAYS * TICKS_PER_DAY; tick += 1) advanceTick(state);

    const after = state.city;
    assert.ok(Number.isInteger(after.population) && after.population >= 0, "population is a non-negative integer");
    assert.ok(after.population <= 2 * Math.max(startPopulation, 1) + 500, "population does not explode in 30 days");
    assert.ok(Number.isInteger(after.treasury), "treasury is an integer");
    assert.ok(Math.abs(after.treasury - startTreasury) < 1000000000, "treasury stays in a plausible range");
    for (const field of RATING_FIELDS) {
      assert.ok(after[field] >= 0 && after[field] <= 100, `${field} stays within 0 to 100 (got ${after[field]})`);
    }
    assert.ok(state.laborCategories && state.foodSupply && state.granarySupply, "labour and food steps ran");
    assert.ok(Number.isInteger(after.happiness), "sentiment step ran");
  });

test("the loaded city supplies the ram sound and the four dust clouds of a rammed ship",
  { skip: !gameFile(SAVE_PATH) && "no game files" }, () => {
    const parsed = parseSaveGame(gameFile(SAVE_PATH));
    const level = difficultyOf(parsed);
    const models = {
      building: parseBuildingModel(gameFile(BUILDING_MODEL_FILES[level])),
      figure: parseFigureModel(gameFile(FIGURE_MODEL_FILES[level])),
      taxSentiment: parseBraceRows(gameFile(TAX_MODEL_FILES[level])),
    };
    const state = attachHostConfig(createCityState(parsed), { parsed, info: scenarioInfo(parsed), models });
    assert.equal(typeof state.shipHooks.sound, "function");
    const explosions = () => state.walkers.filter((w) => w && w.state !== 0 && w.type === EXPLOSION_WALKER_TYPE).length;
    const before = explosions();
    state.shipHooks.dust(state, 30, 30);
    assert.equal(explosions() - before, 4);
  });

test("the loaded city supplies the bailout amount and the debt interest of its scenario",
  { skip: !gameFile(SAVE_PATH) && "no game files" }, () => {
    const parsed = parseSaveGame(gameFile(SAVE_PATH));
    const level = difficultyOf(parsed);
    const models = {
      building: parseBuildingModel(gameFile(BUILDING_MODEL_FILES[level])),
      figure: parseFigureModel(gameFile(FIGURE_MODEL_FILES[level])),
      taxSentiment: parseBraceRows(gameFile(TAX_MODEL_FILES[level])),
    };
    const state = attachHostConfig(createCityState(parsed), { parsed, info: scenarioInfo(parsed), models });
    assert.equal(state.scenario.bailoutAmount, 5000, "the money the kingdom pays once to this city in debt");
    assert.equal(state.scenario.debtInterestRate, 20);
  });
