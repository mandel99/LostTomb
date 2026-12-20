// Tests for the pure helpers of the population, health, education and entertainment advisor pages.
// Run: node --test tests/
import { test } from "node:test";
import assert from "node:assert/strict";
import { populationGraphScale, graphBarHeight, foodRatioEntry, foodFont } from "../js/ui/advisors/pages/populationPage.js";
import { coverageEntry, plagueEntry } from "../js/ui/advisors/pages/healthPage.js";
import { coverageTextEntry, educationAdviceEntry } from "../js/ui/advisors/pages/educationPage.js";
import { entertainmentAdviceEntry } from "../js/ui/advisors/pages/entertainmentPage.js";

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
  assert.equal(foodFont(80), "Heading");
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
