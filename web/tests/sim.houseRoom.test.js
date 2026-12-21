// Room in houses of the saved city: the housing capacity recompute (phase 22) on the real save must equal the saved value.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createCityState } from "../js/sim/cityState.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { stepHousingCapacity } from "../js/sim/migration.js";

const SAVE_PATH = "Save/Khensthoth/My Egyptian City.sav";

/**
 * Loads the Khensthoth save with the Normal difficulty models, as the city screen does.
 * @returns {Object} city state of the save
 */
function loadSaveState() {
  const parsed = parseSaveGame(gameFile(SAVE_PATH));
  const info = scenarioInfo(parsed);
  const models = {
    building: parseBuildingModel(gameFile("Pharaoh_Model_Normal.txt")),
    figure: parseFigureModel(gameFile("Figure_model_Normal.txt")),
    taxSentiment: parseBraceRows(gameFile("Tax_Sentiment_Model_Normal.txt")),
  };
  return attachHostConfig(createCityState(parsed), { parsed, info, models });
}

test("saved room in houses equals the phase 22 recompute on the Khensthoth save", { skip: !gameFile(SAVE_PATH) && "no game files" }, () => {
  const state = loadSaveState();
  const city = state.cities[state.currentCity];
  const saved = city.roomInHouses;
  stepHousingCapacity(state);
  assert.equal(city.roomInHouses, saved);
});
