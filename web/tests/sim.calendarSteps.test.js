// Tests for the calendar steps (js/sim/calendarSteps.js): house crime risk, house population classes, population history
// and the yearly house population request.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  updateHouseCrimeRisk, calculateHousePopulationTypes, recordPopulationHistory, requestYearlyPopulationUpdate,
} from "../js/sim/calendarSteps.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * Builds a minimal state with one city and buildings. Building id 0 stays unused, as in the native table.
 * @param {Object} cityValues city fields to set
 * @param {Object[]} houses house records placed at ids 1..n
 * @returns {Object} city state
 */
function makeState(cityValues = {}, houses = []) {
  const buildings = [{ state: BuildingState.Unused }];
  for (const house of houses) buildings.push({ state: BuildingState.InUse, houseSize: 1, subtype: 0, housePopulation: 5, houseCrimeRisk: 0, ...house });
  const city = {
    happiness: 60, templeComplexPlaced: 0, population: 0, populationHistory: new Array(2400).fill(0),
    populationHistoryWriteIndex: 0, populationHistoryRecordedCount: 0, populationInHuts: 0, populationInPoorHousing: 0,
    populationInResidences: 0, populationInFineHousing: 0, yearlyUpdateRequested: 0, ...cityValues,
  };
  return { city, buildings, highestBuildingId: buildings.length - 1 };
}

test("crime risk moves by happiness and stays inside its clamp", () => {
  // Happiness 60 gives (80 - 60) / 5 = 4 per day.
  const state = makeState({ happiness: 60 }, [{ houseCrimeRisk: 10 }]);
  updateHouseCrimeRisk(state);
  assert.equal(state.buildings[1].houseCrimeRisk, 14);
  // Happiness 0 gives 16 per day; the risk stops at the upper bound.
  const high = makeState({ happiness: 0 }, [{ houseCrimeRisk: 995 }]);
  updateHouseCrimeRisk(high);
  assert.equal(high.buildings[1].houseCrimeRisk, 1000);
  // Happiness 100 gives -4 per day; the risk stops at zero.
  const low = makeState({ happiness: 100 }, [{ houseCrimeRisk: 2 }]);
  updateHouseCrimeRisk(low);
  assert.equal(low.buildings[1].houseCrimeRisk, 0);
});

test("crime risk skips empty houses and houses not in use", () => {
  const state = makeState({ happiness: 0 }, [
    { housePopulation: 0, houseCrimeRisk: 7 },
    { state: BuildingState.Rubble, houseCrimeRisk: 7 },
    { houseSize: 0, houseCrimeRisk: 7 },
  ]);
  updateHouseCrimeRisk(state);
  assert.deepEqual(state.buildings.slice(1).map((b) => b.houseCrimeRisk), [7, 7, 7]);
});

test("an Ra temple upgrade lowers the crime risk by two", () => {
  const state = makeState({ happiness: 60, templeComplexPlaced: 1, templeComplexBuildingId: 1 }, [{ houseCrimeRisk: 10, templeUpgrade: 1 }]);
  state.raTempleComplex = true;
  updateHouseCrimeRisk(state);
  assert.equal(state.buildings[1].houseCrimeRisk, 12);
});

test("house population classes follow the subtype thresholds", () => {
  const state = makeState({}, [
    { subtype: 0, housePopulation: 1 },
    { subtype: 3, housePopulation: 2 },
    { subtype: 10, housePopulation: 4 },
    { subtype: 14, housePopulation: 8 },
    { state: BuildingState.DeletedByPlayer, housePopulation: 100 },
  ]);
  const total = calculateHousePopulationTypes(state, state.highestBuildingId);
  assert.equal(total, 15);
  assert.equal(state.city.populationInHuts, 1);
  assert.equal(state.city.populationInPoorHousing, 3);
  assert.equal(state.city.populationInResidences, 12);
  assert.equal(state.city.populationInFineHousing, 8);
});

test("population history is a ring of 2400 values", () => {
  const state = makeState({ population: 321, populationHistoryWriteIndex: 2399, populationHistoryRecordedCount: 5 });
  recordPopulationHistory(state);
  assert.equal(state.city.populationHistory[2399], 321);
  assert.equal(state.city.populationHistoryWriteIndex, 0);
  assert.equal(state.city.populationHistoryRecordedCount, 6);
});

test("the yearly request sets the flag and recomputes the house classes", () => {
  const state = makeState({}, [{ subtype: 0, housePopulation: 9 }]);
  requestYearlyPopulationUpdate(state);
  assert.equal(state.city.yearlyUpdateRequested, 1);
  assert.equal(state.city.populationInHuts, 9);
});
