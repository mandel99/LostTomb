import test from "node:test";
import assert from "node:assert/strict";
import { ProblemFlag, buildingProblemsText, updateBuildingProblems } from "../js/sim/buildingProblems.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** Text lookup that names the entry. */
const text = (group, entry) => `T${group}.${entry}`;
/** First part of a building: itself. */
const follow = (_buildings, id) => id;

/** Blank building record with the fields the problem check reads. */
function record(fields) {
  return {
    buildingType: 0, houseSize: 0, prevPartBuildingId: 0, damageRisk: 0, fireRisk: 0, state: BuildingState.InUse,
    walkerId: 0, storedAmount: 0, laborShare: 0, numWorkers: 0, housePopulation: 0, housePlagueDistance: 0,
    houseDiseaseState: 0, housePlagueRisk: 0, houseCrimeRisk: 0, resourceId: 0, ...fields,
  };
}

test("damage and fire above the limit raise their flags", () => {
  const state = { buildings: [record({}), record({ buildingType: BuildingType.Well, damageRisk: 900 }), record({ buildingType: BuildingType.Road, damageRisk: 801, fireRisk: 801 })], walkers: [], city: {} };
  updateBuildingProblems(state, 2);
  assert.equal(state.buildings[2].problemOverlayFlags, ProblemFlag.Damage | ProblemFlag.Fire);
  state.buildings[1].problemOverlayFlags = 3;
  updateBuildingProblems(state, 1);
  assert.equal(state.buildings[1].problemOverlayFlags, 0);
});

test("an empty house raises the empty flag and a part of a larger building is skipped", () => {
  const state = { buildings: [record({}), record({ houseSize: 1, buildingType: BuildingType.HouseCrudeHut }), record({ prevPartBuildingId: 1, damageRisk: 900 })], walkers: [], city: {}, houseModels: [] };
  updateBuildingProblems(state, 1);
  assert.equal(state.buildings[1].problemOverlayFlags, ProblemFlag.Empty);
  updateBuildingProblems(state, 2);
  assert.equal(state.buildings[2].problemOverlayFlags, undefined);
});

test("a workplace without laborers raises the no-laborer flag", () => {
  const state = { buildings: [record({}), record({ buildingType: BuildingType.Potter, storedAmount: 1 })], walkers: [], city: { resourcePermissions: [] }, buildingModels: { [BuildingType.Potter]: { laborers: 5 } } };
  updateBuildingProblems(state, 1);
  assert.equal(state.buildings[1].problemOverlayFlags, ProblemFlag.NoLaborer);
});

test("a listed service building without stock raises the no-stock flag", () => {
  const state = { buildings: [record({}), record({ buildingType: BuildingType.Potter })], walkers: [], city: {}, buildingModels: {} };
  updateBuildingProblems(state, 1);
  assert.equal(state.buildings[1].problemOverlayFlags, ProblemFlag.NoStock);
});

test("the problems sentence lists the heading and the numbered flags", () => {
  const state = { buildings: [record({}), record({ problemOverlayFlags: ProblemFlag.Damage | ProblemFlag.Empty }), record({ houseSize: 1, problemOverlayFlags: ProblemFlag.Fire })] };
  assert.equal(buildingProblemsText(state, follow, text, 1), "T66.142@L@L1. T66.143@L2. T66.146");
  assert.equal(buildingProblemsText(state, follow, text, 2), "T66.141@L@L1. T66.144");
  state.buildings[1].problemOverlayFlags = 0;
  assert.equal(buildingProblemsText(state, follow, text, 1), null);
});

test("a line break inside a word keeps the digits that follow it", async () => {
  const { richTextLines } = await import("../js/ui/richText.js");
  const lines = richTextLines("Head@L@L1. A@L2. B", 190, (word) => word.length * 5).map((line) => line.text);
  assert.deepEqual(lines, ["Head", "", "1. A", "2. B"]);
});
