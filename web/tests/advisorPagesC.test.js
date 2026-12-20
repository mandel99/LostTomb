import { test } from "node:test";
import assert from "node:assert/strict";
import { iconCount, religionMessageEntry, godBuildingCount } from "../js/ui/advisors/pages/religionPage.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { effectiveTaxRate, uncollectedTaxes, debenText } from "../js/ui/advisors/pages/financePage.js";
import { happinessMessage, rowTop } from "../js/ui/advisors/pages/summaryPage.js";
import { pyramidBase, pyramidMessage } from "../js/ui/advisors/pages/monumentsPage.js";

test("religion icons count one per ten points", () => {
  assert.equal(iconCount(0), 0);
  assert.equal(iconCount(9), 0);
  assert.equal(iconCount(10), 1);
  assert.equal(iconCount(45), 4);
  assert.equal(iconCount(undefined), 0);
});

test("religion message follows the angriest god and the demand", () => {
  assert.equal(religionMessageEntry({ angriestGod: 2, godWrathBolts: [0, 50] }), 16);
  assert.equal(religionMessageEntry({ religionDemand: 1, housesRequiringReligion: 0 }), 9);
  assert.equal(religionMessageEntry({ religionDemand: 1, housesRequiringReligion: 3 }), 10);
  assert.equal(religionMessageEntry({ religionDemand: 2 }), 11);
  assert.equal(religionMessageEntry({ religionDemand: 3 }), 12);
  assert.equal(religionMessageEntry({}), 13);
  assert.equal(religionMessageEntry({ housesRequiringReligion: 1 }), 14);
});

test("god building counts read the per-god table", () => {
  const active = [];
  active[BuildingType.TempleBast] = 1;
  active[BuildingType.TempleOsiris] = 2;
  const data = { state: { activeBuildings: active } };
  assert.equal(godBuildingCount(data, "temple", 4), 1);
  assert.equal(godBuildingCount(data, "temple", 0), 2);
  assert.equal(godBuildingCount(data, "shrine", 0), 0);
  assert.equal(godBuildingCount({}, "complex", 1), 0);
});

test("temple complex lowers the tax rate by five, never below zero", () => {
  assert.equal(effectiveTaxRate(12, true), 7);
  assert.equal(effectiveTaxRate(3, true), 0);
  assert.equal(effectiveTaxRate(12, false), 12);
});

test("uncollected taxes sum both bands and money text carries Db", () => {
  assert.equal(uncollectedTaxes({ taxesUncollected: [4, 6] }), 10);
  assert.equal(uncollectedTaxes({}), 0);
  assert.equal(debenText(250), "250 Db");
});

test("happiness message bands and detail", () => {
  assert.deepEqual(happinessMessage(0, 0), { message: 20, font: "Red", cause: -1 });
  assert.equal(happinessMessage(0, 2).cause, 34);
  assert.deepEqual(happinessMessage(100), { message: 31, font: "Green", cause: -1 });
  assert.deepEqual(happinessMessage(35, 0), { message: 24, font: "Heading", cause: -1 });
  assert.equal(happinessMessage(40, 3).cause, 34);
  assert.equal(happinessMessage(75, 3).font, "Green");
});

test("summary rows are 20 pixels apart", () => {
  assert.equal(rowTop(1), 67);
  assert.equal(rowTop(12), 287);
});

test("pyramid bases and provision messages", () => {
  assert.equal(pyramidBase("bent"), 15);
  assert.equal(pyramidBase("mudbrick"), 5);
  assert.equal(pyramidBase("other"), 20);
  assert.deepEqual(pyramidMessage({ base: 10, started: false }), { message: 24, detail: 25, percent: 100, highlight: false });
  assert.deepEqual(pyramidMessage({ base: 10, started: true, percent: 40 }), { message: 26, detail: 13, percent: 40, highlight: true });
  assert.equal(pyramidMessage({ base: 0, started: true, percent: 100, completedWait: true }).message, 17);
  assert.equal(pyramidMessage({ base: 0, started: true, percent: 100, completedWait: false }).message, 18);
});
