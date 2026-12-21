// Tests for the scripted monument pages (scriptedMonumentReport and scriptedMonumentStatus in
// js/ui/buildingInfo/pages/monumentsPage.js), translated from InfoMonumentsDrawCaesareum, InfoMonumentsDrawLighthouse,
// InfoMonumentsDrawGreatLibrary and the BaseProgress.c reports.
import { test } from "node:test";
import assert from "node:assert/strict";
import { scriptedMonumentReport, scriptedMonumentStatus } from "../js/ui/buildingInfo/pages/monumentsPage.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** In-use building record of the current city. */
const record = (buildingType, extra = {}) => ({ buildingType, state: BuildingState.InUse, player: 0, ...extra });

/** City with a monument main part at a stage, reachable from the entry, and the listed buildings. */
function city(type, stage, extra = []) {
  return {
    currentCity: 0,
    buildings: [null, record(type, { subtype: 0, monumentStage: stage, distanceFromEntry: 4 }), ...extra.map((t) => record(t))],
    walkers: [],
    activeBuildings: [],
    grids: { citizenRouting: new Int8Array(10) },
    monumentAnimation: {},
  };
}

test("scripted reports follow BaseProgress.c", () => {
  assert.deepEqual(scriptedMonumentReport(city(BuildingType.Caesareum, 3), 1),
    { stage: 3, stonemasons: 0, stonemasonsWaiting: 0, laborers: 0, carpenters: 0, material: 12800, percent: 20 });
  const lighthouse = scriptedMonumentReport(city(BuildingType.Lighthouse, 4), 1);
  assert.equal(lighthouse.material, 6000);
  assert.equal(lighthouse.percent, 50);
  assert.equal(scriptedMonumentReport(city(BuildingType.AlexandriaLibrary, 2), 1).material, 14400);
  assert.equal(scriptedMonumentReport(city(BuildingType.AlexandriaLibrary, 5), 1).material, 12800);
});

test("Caesareum asks for a work camp, then shows its stage text with marble and granite lines", () => {
  const state = city(BuildingType.Caesareum, 3);
  const status = scriptedMonumentStatus(state, 1);
  assert.equal(status.entry, 13);
  state.buildings.push(record(BuildingType.WorkCamp));
  state.activeBuildings[BuildingType.WorkCamp] = 1;
  const working = scriptedMonumentStatus(state, 1);
  assert.equal(working.entry, 124);
  assert.deepEqual(working.lines.map((line) => line.first), [ResourceId.Marble, ResourceId.Marble, ResourceId.Granite]);
});

test("a finished lighthouse shows its completion line and no requirement lines", () => {
  const status = scriptedMonumentStatus(city(BuildingType.Lighthouse, 9), 1);
  assert.equal(status.entry, 140);
  assert.deepEqual(status.lines, []);
});

test("a blocked library shows the staging text", () => {
  const state = city(BuildingType.AlexandriaLibrary, 4);
  state.buildings[1].distanceFromEntry = 0;
  assert.equal(scriptedMonumentStatus(state, 1).entry, 149);
});
