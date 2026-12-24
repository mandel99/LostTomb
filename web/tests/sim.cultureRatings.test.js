// Tests of the service coverage, culture rating, prosperity cap and monument score (cultureRatings.js, monumentScore.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  CoverageSlot, updateCultureRating, updateProsperityCap, updateServiceCoverage,
  rebuildLoadedCoverage,
} from "../js/sim/cultureRatings.js";
import { stepGodsMood } from "../js/sim/cityPhases.js";
import { monumentGoalScore } from "../js/sim/monumentScore.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * An occupied house record.
 * @param {number} people house population
 * @param {Object} [extra] fields to override
 * @returns {Object} the record
 */
function house(people, extra = {}) {
  return { state: BuildingState.InUse, houseSize: 1, housePopulation: people, subtype: 0, ...extra };
}

test("the service coverage caps the venues, averages the worshipped gods and counts the health access", () => {
  const active = [];
  active[BuildingType.Booth] = 3;
  active[BuildingType.TempleRa] = 2;
  active[BuildingType.ScribalSchool] = 1;
  const peopleAtAge = new Array(100).fill(0);
  peopleAtAge[5] = 150;
  peopleAtAge[15] = 40;
  const state = {
    activeBuildings: active, godStatus: [0, 1, 0, 0, 0],
    city: { population: 1000, peopleAtAge },
    buildings: [null, house(600, { houseDentistAccess: 1 }), house(400, { houseApothecaryAccess: 1 })],
  };
  updateServiceCoverage(state);
  assert.equal(state.serviceCoverage[CoverageSlot.booth], 100);
  assert.deepEqual(state.godCoverage, [0, 100, 0, 0, 0]);
  assert.equal(state.serviceCoverage[CoverageSlot.religion], 100);
  assert.equal(state.city.schoolAgePopulation, 150);
  assert.equal(state.city.academyAgePopulation, 40);
  assert.equal(state.serviceCoverage[CoverageSlot.school], 100);
  assert.equal(state.serviceCoverage[CoverageSlot.dentist], 60);
  assert.equal(state.serviceCoverage[CoverageSlot.apothecary], 40);
  assert.deepEqual(state.venueCoverage, state.serviceCoverage.slice(0, 5));
  state.godStatus = [0, 0, 0, 0, 0];
  updateServiceCoverage(state);
  assert.equal(state.serviceCoverage[CoverageSlot.religion], -2147483648);
});

test("the culture rating is the lowest row plus five for each row far above it", () => {
  const coverage = new Array(12).fill(100);
  coverage[CoverageSlot.booth] = 30;
  const state = { serviceCoverage: coverage, city: {} };
  updateCultureRating(state);
  assert.equal(state.cultureLowestPoints, 25);
  assert.equal(state.city.cultureExplanation, 0);
  assert.equal(state.cultureBonus, 0);
  assert.equal(state.city.cultureRating, 25);
  coverage.fill(0);
  updateCultureRating(state);
  assert.equal(state.cultureLowestPoints, 0);
  assert.equal(state.city.cultureExplanation, 5);
  assert.equal(state.cultureBonus, 0);
  assert.equal(state.city.cultureRating, 0);
});

test("the prosperity cap is the people-weighted prosperity of the house levels", () => {
  const state = {
    houseModels: [{ prosperity: 10 }, { prosperity: 40 }],
    buildings: [null, house(30, { subtype: 0 }), house(10, { subtype: 1 })],
    city: {},
  };
  updateProsperityCap(state);
  assert.equal(state.city.prosperityCap, Math.trunc((30 * 10 + 10 * 40) / 40));
});

test("the monument score weighs the progress and takes a point off an unfinished monument", () => {
  const state = {
    goalDefinitionIds: [1, 0, 0],
    buildings: [null, { buildingType: BuildingType.SmallObelisk, pyramidWorkPhase: 50 }],
    city: { monumentBuildingIds: [1, 0, 0], monumentDefinitionIds: [2, 0, 0] },
  };
  assert.equal(monumentGoalScore(state), Math.sqrt(5) * 6.32 + 0.5 - 1);
  assert.equal(monumentGoalScore(state, true), Math.sqrt(4) * 6.32 + 0.5);
  state.goalDefinitionIds = [0, 0, 0];
  assert.equal(monumentGoalScore(state), 0.5);
});

test("a loaded city covers its gods before the first tick, so their moods keep the temples", () => {
  const state = {
    buildings: [null, { state: BuildingState.InUse, buildingType: BuildingType.TempleRa, numWorkers: 8 }, house(700)],
    godStatus: [0, 1, 0, 0, 0],
    city: {
      population: 700, peopleAtAge: new Array(100).fill(0), godMoods: [50, 50, 50, 50, 50],
      godDisplayedMoods: [50, 50, 50, 50, 50], godMonthsSinceFestival: [0, 0, 0, 0, 0],
    },
  };
  rebuildLoadedCoverage(state);
  assert.equal(state.activeBuildings[BuildingType.TempleRa], 1);
  assert.deepEqual(state.godCoverage, [0, 100, 0, 0, 0]);
  state.godConfig = { godStatus: state.godStatus, godCoverage: state.godCoverage, difficulty: 2, scenarioMode: 1, tutorialFlags: [1] };
  stepGodsMood(state, 0);
  assert.equal(state.city.godMoods[1], 100);
});
