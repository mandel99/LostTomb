// Tests for the sun temple page status (sunTempleInfoReport and sunTempleStatusEntry in
// js/ui/buildingInfo/pages/monumentsPage.js), translated from InfoMonumentsDrawSunTemple.
import { test } from "node:test";
import assert from "node:assert/strict";
import { sunTempleInfoReport, sunTempleStatusEntry } from "../js/ui/buildingInfo/pages/monumentsPage.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** In-use building record of the current city. */
const record = (buildingType, extra = {}) => ({ buildingType, state: BuildingState.InUse, player: 0, ...extra });

/** City with the listed buildings, then the 100 sun temple parts (the main part at the given stage, the others done). */
function city(stage, extra) {
  return {
    currentCity: 0,
    buildings: [null, ...extra.map((type) => record(type)),
      ...Array.from({ length: 100 }, (_, part) => record(BuildingType.SunTemple, { subtype: part, monumentStage: part === 0 ? stage : 4 }))],
    walkers: [],
    activeBuildings: [],
    monumentAnimation: { sunTemple: [] },
  };
}

/** Id of the temple main part. */
const temple = (state) => state.buildings.length - 100;

test("an unstarted sun temple asks for a work camp, then for peasants", () => {
  let state = city(0, []);
  assert.equal(sunTempleStatusEntry(state, temple(state), sunTempleInfoReport(state, temple(state))), 13);
  state = city(0, [BuildingType.WorkCamp]);
  assert.equal(sunTempleStatusEntry(state, temple(state), sunTempleInfoReport(state, temple(state))), 17);
  state.activeBuildings[BuildingType.WorkCamp] = 1;
  assert.equal(sunTempleStatusEntry(state, temple(state), sunTempleInfoReport(state, temple(state))), 53);
});

test("the scaffolding phase needs carpenters", () => {
  const state = city(2, []);
  const report = sunTempleInfoReport(state, temple(state));
  assert.equal(report.phase, 2);
  assert.equal(sunTempleStatusEntry(state, temple(state), report), 16);
});

test("the obelisk phase without free spots shows the obelisk text", () => {
  const state = city(5, []);
  assert.equal(sunTempleStatusEntry(state, temple(state), sunTempleInfoReport(state, temple(state))), 55);
});
