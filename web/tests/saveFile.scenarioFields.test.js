// Tests for the scenario metadata invasion points (saveFile.js scenarioInfo) and the pyramid part fields of a saved building.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { createCityState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const MISSION = "Missions/mission1-edited/Khmun (Hermopolis)_033.sav";

test("a mission lists its invasion points as signed 16-bit tile pairs", (t) => {
  const bytes = gameFile(MISSION);
  if (!bytes) return t.skip("game files not available");
  const info = scenarioInfo(parseSaveGame(new Uint8Array(bytes)));
  assert.deepEqual(info.invasionPoints, [{ x: 15, y: 56 }, { x: 57, y: 14 }]);
});

test("a saved pyramid part keeps its size variant and part fields", (t) => {
  const bytes = gameFile(MISSION);
  if (!bytes) return t.skip("game files not available");
  const state = createCityState(parseSaveGame(new Uint8Array(bytes)));
  const parts = state.buildings.filter((b) => b && b.buildingType === BuildingType.Pyramid);
  assert.ok(parts.length > 0, "the mission holds pyramid parts");
  for (const part of parts) {
    assert.equal(typeof part.pyramidSizeVariant, "number");
    assert.equal(typeof part.pyramidWorkPhase, "number");
    assert.equal(typeof part.monumentRemainingBlocks, "number");
  }
});
