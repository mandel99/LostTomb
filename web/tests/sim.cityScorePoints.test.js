// Points of the monument definitions in the city score (CityScore with the first extra word of monumentDefinitions).
import { test } from "node:test";
import assert from "node:assert/strict";
import { cityScore } from "../js/sim/missionEnd.js";
import { BuildingType } from "../js/sim/buildMenu.js";

test("the last monument definition counts with its 48 points", () => {
  const state = {
    buildings: [null, { buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 100 }],
    city: {
      monumentBuildingIds: [1, 0, 0], monumentDefinitionIds: [37, 0, 0], kingdomRating: 0, prosperityRating: 0, cultureRating: 0,
      population: 0, treasury: 0, difficulty: 2, cityScoreBase: 0,
    },
  };
  // 48 * 20 * 48 / (80 * 80 * 0.00015625) at the third difficulty.
  assert.equal(cityScore(state, 80), 46080);
});
