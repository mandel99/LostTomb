import { test } from "node:test";
import assert from "node:assert/strict";
import { iconCount, religionMessageEntry, godBuildingCount } from "../js/ui/advisors/pages/religionPage.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { shownInterestRate, uncollectedTaxes } from "../js/ui/advisors/pages/financePage.js";
import { summaryLines, summaryAdvice, canOpenSummaryAdvice, rowTop } from "../js/ui/advisors/pages/summaryPage.js";
import { pyramidBase, monumentLine, monumentsPage } from "../js/ui/advisors/pages/monumentsPage.js";
import { installDomStub, stubContext, drawnTexts } from "./domStub.js";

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
  const total = [];
  total[BuildingType.TempleBast] = 1;
  total[BuildingType.TempleOsiris] = 2;
  const data = { state: { totalBuildings: total } };
  assert.equal(godBuildingCount(data, "temple", 4), 1);
  assert.equal(godBuildingCount(data, "temple", 0), 2);
  assert.equal(godBuildingCount(data, "shrine", 0), 0);
  assert.equal(godBuildingCount({}, "complex", 1), 0);
});

test("temple complex lowers the tax rate by five, never below zero", () => {
  assert.equal(shownInterestRate(12, true), 7);
  assert.equal(shownInterestRate(3, true), 0);
  assert.equal(shownInterestRate(12, false), 12);
});

test("uncollected taxes sum both bands", () => {
  assert.equal(uncollectedTaxes({ taxesUncollected: [4, 6] }), 10);
  assert.equal(uncollectedTaxes({}), 0);
});

test("summary happiness line keeps the cause on the same pen line", () => {
  const first = (city) => summaryLines({ city })[0];
  assert.deepEqual(first({ happiness: 0, sentimentLowMoodCause: 0 }), { row: 1, font: "Red", runs: [{ text: { group: 61, entry: 20 } }] });
  assert.deepEqual(first({ happiness: 0, sentimentLowMoodCause: 2 }).runs[1], { text: { group: 61, entry: 34 } });
  assert.equal(first({ happiness: 100 }).runs[0].text.entry, 31);
  assert.equal(first({ happiness: 35 }).font, "White");
  assert.equal(first({ happiness: 40, sentimentLowMoodCause: 3 }).runs[1].text.entry, 34);
  assert.equal(first({ happiness: 75, sentimentLowMoodCause: 3 }).font, "Green");
});

test("summary rows use the native row records", () => {
  assert.equal(rowTop(1), 66);
  assert.equal(rowTop(12), 286);
  assert.equal(rowTop(13), 306);
});

test("summary advice entries and advisors", () => {
  assert.deepEqual(summaryAdvice({ city: { happiness: 30, sentimentLowMoodCause: 3 } }, 0), { entry: 40, advisor: 12 });
  assert.deepEqual(summaryAdvice({ city: { happiness: 80, sentimentLowMoodCause: 3 } }, 0), { entry: 42, advisor: 0 });
  assert.deepEqual(summaryAdvice({ city: { unemploymentRate: 3, laborUnfilled: 2 } }, 2), { entry: 93, advisor: 1 });
  assert.deepEqual(summaryAdvice({ city: { godMoods: [50, 50, 50, 50, 50] } }, 6), { entry: 146, advisor: 11 });
  assert.equal(summaryAdvice({ city: { foodMonths: 2, foodStoredTotal: 10, foodMonthlyNeed: 0 } }, 3), null);
  assert.equal(canOpenSummaryAdvice({ happiness: 100 }, 0), false);
  assert.equal(canOpenSummaryAdvice({ migrationState: 0, kingdomSoldiersPresent: 2, enemiesInCity: 2 }, 1), false);
});

test("pyramid bases and provision messages", () => {
  assert.equal(pyramidBase(1), 15);
  assert.equal(pyramidBase(2), 5);
  assert.equal(pyramidBase(5), 20);
  const unstarted = { city: { monumentDefinitionIds: [0, 0, 0], resourcesStored: [] } };
  assert.deepEqual(monumentLine(unstarted, 0, { kind: 1, subkind: 3 }), { message: 24, detail: 25, percent: 100, provided: 0, needed: 0, highlight: false });
  const sunTemple = { city: { monumentDefinitionIds: [0, 0, 0], resourcesStored: Object.assign([], { 30: 500 }) } };
  assert.deepEqual(monumentLine(sunTemple, 0, { kind: 2, subkind: 3 }), { message: 47, detail: 48, percent: 100, provided: 500, needed: 22000, highlight: false });
  const sphinx = { city: { monumentDefinitionIds: [21, 0, 0], monumentBuildingIds: [5, 0, 0], sphinxStage: 8 }, buildings: [] };
  assert.deepEqual(monumentLine(sphinx, 0, { kind: 2, subkind: 1 }), { message: 41, detail: 13, percent: 50, provided: 0, needed: 0, highlight: true });
});

test("a monument line carries the spaces at the end of its text to the percent drawn after it", async () => {
  installDomStub();
  const state = { goalDefinitionIds: [21, 0, 0], city: { monumentDefinitionIds: [21, 0, 0], monumentBuildingIds: [5, 0, 0], sphinxStage: 8 }, buildings: [] };
  const nodes = await monumentsPage(stubContext(), { state });
  const drawn = drawnTexts(nodes.flatMap((node) => [node, ...(node.children ?? [])]));
  /** Left edge of a drawn text. */
  const left = (text) => drawn.find((node) => node.text === text)?.x;
  // The stub's stored text ends with a space: its seven characters and the end of the string move the pen by 80,
  // the digits stand one space after the blank prefix glyph, and the word after them follows the four characters "@50%".
  assert.equal(left("50%") - left("199/41 "), 80 + 10);
  assert.equal(left("199/2 ") - left("199/41 "), 80 + 50);
});
