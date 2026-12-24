// Tests of the day tick tutorial checks (js/sim/simulationTick.js runDayStep, native DayTick): a city of 150 people
// gets the food tutorial, which unlocks the food buildings of the first mission.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { parseMissionPak } from "../js/assets/missionPak.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createCityState } from "../js/sim/cityState.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { enableTutorialRules } from "../js/sim/tutorialFlags.js";
import { runDayStep } from "../js/sim/simulationTick.js";

/**
 * Builds the city state of the first campaign mission.
 * @returns {Object} the city state
 */
function firstMission() {
  const pak = parseMissionPak(gameFile("mission1.pak"));
  const parsed = parseSaveGame(pak.getScenario(0));
  const models = {
    building: parseBuildingModel(gameFile("Pharaoh_Model_Normal.txt")),
    figure: parseFigureModel(gameFile("Figure_model_Normal.txt")),
    taxSentiment: parseBraceRows(gameFile("Tax_Sentiment_Model_Normal.txt")),
  };
  const state = attachHostConfig(createCityState(parsed), { parsed, info: scenarioInfo(parsed), models });
  state.missionId = 0;
  enableTutorialRules(state, 0);
  return state;
}

const skip = gameFile("mission1.pak") === null;

test("a first mission city of 150 people gets the food tutorial and its menu items", { skip }, () => {
  const state = firstMission();
  state.city.population = 149;
  runDayStep(state);
  assert.equal(state.tutorialFlags[1], 0);
  state.city.population = 150;
  runDayStep(state);
  assert.equal(state.tutorialFlags[1], 1);
  assert.equal(state.menuFlags[0], 1);
  assert.equal(state.menuFlags[7], 1);
});

test("the fire tutorial latches once with an event popup", { skip }, () => {
  const state = firstMission();
  state.tutorialFlags[0] = 1;
  state.city.tutorialActiveA = 0;
  state.eventPopup = 0;
  runDayStep(state);
  assert.equal(state.city.tutorialActiveA, 1);
  assert.equal(state.eventPopup, 1);
});
