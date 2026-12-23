// Tests for the Ptah minor blessing (js/sim/godBlessings.js ptahMinorBlessing): the random choice among the weaver,
// jeweler and shipwright and the filling of their input stocks.
import { test } from "node:test";
import assert from "node:assert/strict";
import { ptahMinorBlessing } from "../js/sim/godBlessings.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { countActiveBuildings } from "../js/sim/cultureCoverage.js";

/**
 * Builds a city with one building of each given type, all in use, with the workshop input model in subtype.
 * @param {Array<{type: number, subtype: number, resourceId?: number}>} list buildings to place
 * @param {number} roll value the random generator returns
 * @returns {Object} city state
 */
function makeCity(list, roll = 0) {
  const buildings = [null];
  list.forEach((spec, index) => {
    buildings.push({
      id: index + 1, state: BuildingState.InUse, buildingType: spec.type, subtype: spec.subtype ?? 0,
      resourceId: spec.resourceId ?? 0, storedAmount: 0, secondaryResourceModel: 0, secondaryInputStock: 0,
      x: 2 + index, y: 2, hasRoadAccess: 1, walkerId: 0, numWorkers: 1,
    });
  });
  const state = { buildings, crtSeed: roll };
  countActiveBuildings(state);
  return state;
}

test("the weaver's input is filled to the Ptah capacity", () => {
  const state = makeCity([{ type: BuildingType.Weaver, subtype: 1 }]);
  assert.equal(ptahMinorBlessing(state), 1);
  assert.equal(state.buildings[1].storedAmount, 200);
});

test("no weaver, jeweler or shipwright in use blesses nothing", () => {
  const state = makeCity([{ type: BuildingType.Potter, subtype: 5 }]);
  assert.equal(ptahMinorBlessing(state), 0);
  assert.equal(state.buildings[1].storedAmount, 0);
});

test("a shipwright alone qualifies and its stock stays within its model", () => {
  const state = makeCity([{ type: BuildingType.Shipwright, subtype: 4, storedAmount: 0 }]);
  assert.equal(ptahMinorBlessing(state), 1);
  assert.equal(state.buildings[1].storedAmount, 200);
});
