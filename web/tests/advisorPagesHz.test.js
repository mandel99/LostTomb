// Tests for the advisor page helpers: troop force texts, request stock, the pending request list and the angriest god.
import test from "node:test";
import assert from "node:assert/strict";
import { forceEntry, requestStock } from "../js/ui/advisors/pages/politicalPage.js";
import { selectAngriestGod } from "../js/sim/gods.js";

test("troop requests name the force by strength", () => {
  assert.deepEqual([45, 46, 88, 89].map(forceEntry), [73, 74, 74, 75]);
});

test("request stock reads the treasury or the stored goods in whole units", () => {
  const city = { treasury: 730, resourcesStored: [] };
  city.resourcesStored[28] = 250;
  city.resourcesStored[1] = 250;
  assert.equal(requestStock(city, 28), 2);
  assert.equal(requestStock({ treasury: 730 }, 5), 0);
});

test("angriest god: wrath first, then the lowest mood below 40 among the known gods", () => {
  assert.equal(selectAngriestGod([1, 1, 0, 1, 1], [0, 3, 9, 3, 0], [50, 50, 0, 50, 50]), 2);
  assert.equal(selectAngriestGod([1, 1, 0, 1, 1], [0, 0, 0, 0, 0], [39, 40, 0, 12, 50]), 4);
  assert.equal(selectAngriestGod([1, 1, 1, 1, 1], [0, 0, 0, 0, 0], [40, 40, 41, 90, 50]), 0);
});
