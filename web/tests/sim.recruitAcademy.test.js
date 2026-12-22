// Tests of the academy search, the recruit training bonus and the sea route test of the requests.
import { test } from "node:test";
import assert from "node:assert/strict";
import { findClosestAcademy, recruitTrainingBonus } from "../js/sim/military/recruitment.js";
import { createEventHooks } from "../js/sim/scenarioHooks.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { EmpireRouteKind } from "../js/sim/empire.js";

/**
 * A building record in use.
 * @param {number} type BuildingType
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} [workers] employed workers
 * @returns {Object} the record
 */
function building(type, x, y, workers = 0) {
  return { state: BuildingState.InUse, buildingType: type, x, y, numWorkers: workers };
}

test("the closest staffed academy is chosen by the larger axis distance", () => {
  const state = {
    buildingModels: { [BuildingType.MilitaryAcademy]: { laborers: 20 } },
    formations: [null, { buildingId: 1 }],
    buildings: [
      null,
      building(BuildingType.Fort, 10, 10),
      building(BuildingType.MilitaryAcademy, 30, 10, 20),
      building(BuildingType.MilitaryAcademy, 14, 18, 20),
      building(BuildingType.MilitaryAcademy, 11, 11, 19),
    ],
  };
  assert.equal(findClosestAcademy(state, 1), 3);
  state.buildings[3].numWorkers = 0;
  assert.equal(findClosestAcademy(state, 1), 2);
});

test("the training bonus is 25 with an academy, 35 and 10 with the temple complex of Seth", () => {
  const state = { city: { templeComplexPlaced: 0, templeComplexBuildingId: 1 },
    buildings: [null, building(BuildingType.TempleComplexSeth, 0, 0)] };
  assert.equal(recruitTrainingBonus(state, 4), 25);
  assert.equal(recruitTrainingBonus(state, 0), 0);
  state.city.templeComplexPlaced = 1;
  assert.equal(recruitTrainingBonus(state, 4), 35);
  assert.equal(recruitTrainingBonus(state, 0), 10);
});

test("a request route is a sea route only when its empire route is one", () => {
  const hooks = createEventHooks();
  const state = { empire: { routes: [{ kind: EmpireRouteKind.Land }, { kind: EmpireRouteKind.Sea }] } };
  assert.equal(hooks.isSeaRoute(state, 1), true);
  assert.equal(hooks.isSeaRoute(state, 0), false);
  assert.equal(hooks.isSeaRoute(state, -1), false);
  assert.equal(hooks.isSeaRoute(state, 50), false);
});
