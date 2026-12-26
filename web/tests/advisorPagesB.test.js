// Tests for the pure helpers of the population, health, education and entertainment advisor pages.
// Run: node --test tests/
import { test } from "node:test";
import assert from "node:assert/strict";
import { populationGraphScale, graphBarHeight, foodRatioEntry, foodFont } from "../js/ui/advisors/pages/populationPage.js";
import { coverageEntry, plagueEntry } from "../js/ui/advisors/pages/healthPage.js";
import { coverageTextEntry, educationAdviceEntry } from "../js/ui/advisors/pages/educationPage.js";
import { entertainmentAdviceEntry, entertainmentPage, refreshCultureFigures } from "../js/ui/advisors/pages/entertainmentPage.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { installDomStub, stubContext, drawnTexts } from "./domStub.js";

test("population graph scale steps up at each limit", () => {
  assert.deepEqual(populationGraphScale(0), { scale: 100, shift: -1 });
  assert.deepEqual(populationGraphScale(100), { scale: 100, shift: -1 });
  assert.deepEqual(populationGraphScale(101), { scale: 200, shift: 0 });
  assert.deepEqual(populationGraphScale(201), { scale: 400, shift: 1 });
});

test("graph bars double at the smallest scale and never go negative", () => {
  assert.equal(graphBarHeight(5, -1), 10);
  assert.equal(graphBarHeight(200, 2), 50);
  assert.equal(graphBarHeight(-3, 2), 0);
});

test("food ratio picks the entry and its font", () => {
  assert.equal(foodRatioEntry(160), 51);
  assert.equal(foodRatioEntry(100), 45);
  assert.equal(foodRatioEntry(60), 36);
  assert.equal(foodFont(60), "Red");
  assert.equal(foodFont(80), "White");
  assert.equal(foodFont(100), "Green");
});

test("health coverage and plague entries", () => {
  assert.equal(coverageEntry(0), 2);
  assert.equal(coverageEntry(55), 48);
  assert.equal(coverageEntry(100), 53);
  assert.equal(plagueEntry(0), 54);
  assert.equal(plagueEntry(2), 55);
  assert.equal(plagueEntry(7), 57);
  assert.equal(plagueEntry(9), 58);
});

test("coverage text entries follow the zero, low and full rule", () => {
  assert.equal(coverageTextEntry(0, 7, 8, 18), 7);
  assert.equal(coverageTextEntry(55, 7, 8, 18), 13);
  assert.equal(coverageTextEntry(100, 7, 8, 18), 18);
});

test("education advice by demand and missing houses", () => {
  assert.equal(educationAdviceEntry({ educationDemand: 1, housesRequiringSchool: 2 }, []), 20);
  assert.equal(educationAdviceEntry({ educationDemand: 0, housesRequiringSchool: 0 }, []), 24);
  assert.equal(educationAdviceEntry({ housesRequiringSchool: 1, housesRequiringLibrary: 0 }, [0, 0, 0, 0, 0, 50]), 26);
  assert.equal(educationAdviceEntry({ housesRequiringSchool: 1, housesRequiringLibrary: 1 }, [0, 0, 0, 0, 0, 60, 40]), 27);
});

test("entertainment advice by missing entertainment houses", () => {
  assert.equal(entertainmentAdviceEntry({ housesMissingMoreEntertainment: 1, housesMissingEntertainment: 3 }), 10);
  assert.equal(entertainmentAdviceEntry({ housesMissingMoreEntertainment: 0, housesMissingEntertainment: 0, entertainmentAdviceFlag: 1 }), 8);
  assert.equal(entertainmentAdviceEntry({ housesMissingMoreEntertainment: 2, housesMissingEntertainment: 0, entertainmentAdviceMode: 2 }), 12);
});

/**
 * A city with two bandstands, one of them without musicians, and one god whose mood follows its coverage.
 * @returns {object} the city state
 */
function showCity() {
  const venue = (musicianShowDays) => ({ state: BuildingState.InUse, buildingType: BuildingType.Bandstand, houseSize: 0, jugglerShowDays: 5, musicianShowDays });
  return {
    buildings: [null, venue(3), venue(0)],
    city: {
      population: 1000, venueShows: [9, 9, 9, 9, 9, 9, 9, 9], festivalCosts: [0, 0, 0], resourcesStored: new Array(36).fill(0),
      godMoods: [0, 0, 0, 0, 0], godDisplayedMoods: [40, 40, 40, 40, 40], godMonthsSinceFestival: [2, 0, 0, 0, 0],
    },
    godConfig: { godStatus: [1, 0, 0, 0, 0], godCoverage: [60, 0, 0, 0, 0], scenarioMode: 1, tutorialFlags: [0, 0], difficulty: 2 },
  };
}

test("the entertainment page recomputes the shows and the god moods before it draws, like the original", async () => {
  const state = showCity();
  refreshCultureFigures(state);
  // Both bandstands have jugglers, one has musicians; the other adds its weight to the musicians without a show.
  assert.deepEqual(state.city.venueShows, [2, 0, 1, 2, 0, 0, 0, 0]);
  assert.deepEqual(state.city.festivalCosts, [60, 120, 240]);
  // The mood is the coverage plus twelve less the months since the festival; the shown mood moves only in a tick.
  assert.equal(state.city.godMoods[0], 70);
  assert.deepEqual(state.city.godDisplayedMoods, [40, 40, 40, 40, 40]);
  installDomStub();
  const drawn = drawnTexts(await entertainmentPage(stubContext(), { state: showCity() }));
  assert.deepEqual(drawn.filter((node) => node.y === 80 - 3 && /^@\d+ $/.test(node.text)).map((node) => node.text), ["@0 ", "@2 "]);
  assert.deepEqual(drawn.filter((node) => node.y === 104 - 3 && /^@\d+ $/.test(node.text)).map((node) => node.text), ["@0 ", "@1 "]);
});

test("an entertainment page drawn without building records leaves the city figures alone", async () => {
  const city = { venueShows: [4, 0, 3, 0, 2, 0, 1, 0] };
  refreshCultureFigures({ city });
  assert.deepEqual(city.venueShows, [4, 0, 3, 0, 2, 0, 1, 0]);
});
