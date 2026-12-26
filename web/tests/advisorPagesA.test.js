/** Tests of the pure helpers of the labor, military, request and trade advisor pages. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { categoryRowTop, assignedFont, laborCategories, laborPage } from "../js/ui/advisors/pages/laborPage.js";
import { militaryCount, hasFormations } from "../js/ui/advisors/pages/militaryPage.js";
import {
  isUnscaledItem, requestAmount, requestLabelEntry, requestStatusEntry, visibleRequests,
} from "../js/ui/advisors/pages/politicalPage.js";
import {
  isUnitResource, stockValue, availabilityEntry, firstVisibleRow,
} from "../js/ui/advisors/pages/tradePage.js";
import { installDomStub, stubContext, drawnTexts } from "./domStub.js";

test("labor category rows step down from the first box and fill nine records", () => {
  assert.equal(categoryRowTop(0), 77);
  assert.equal(categoryRowTop(1), 102);
  const categories = laborCategories({ laborCategories: [{ demand: 4, allocated: 3, priority: 2 }] });
  assert.equal(categories.length, 9);
  assert.deepEqual(categories[0], { demand: 4, allocated: 3, priority: 2 });
  assert.deepEqual(categories[8], { demand: 0, allocated: 0, priority: 0 });
});

test("labor assigned figure is highlighted only when it differs from the demand", () => {
  assert.equal(assignedFont(3, 3), "White");
  assert.equal(assignedFont(2, 3), "Red");
});

test("a sector name is drawn at its full width, as the native text has no limit before the Need column", async () => {
  installDomStub();
  const nodes = await laborPage(stubContext(), { state: { city: {} } });
  const all = nodes.flatMap((node) => [node, ...(node.children ?? [])]);
  const name = all.find((node) => node.textContent === "50/8" && node.attributes?.["data-font"] === "White");
  assert.ok(name);
  assert.equal(name.style.overflow, undefined);
  assert.equal(name.style.width, undefined);
});

test("the labor summary, wage and forecast lines follow the pen of the original", async () => {
  installDomStub();
  const city = { laborEmployed: 1717, laborFreeWorkers: 39, unemploymentRate: 2, wageRate: 36, wageRateKingdom: 28, wagesForecast: 6169 };
  const drawn = drawnTexts(await laborPage(stubContext(), { state: { city }, wageBonus: 2 }));
  /** Left edge of a drawn text. */
  const left = (text) => drawn.find((node) => node.text === text)?.x;
  // The stub font: a space is 10 wide, and a drawn string moves the pen by 10 for each character and 10 at its end.
  assert.equal(left("1717"), 32 + 10);
  assert.equal(left("50/12 "), 32 + 70);
  // The runs after the employed label are drawn from the second left edge with the same carried width.
  assert.equal(left("39"), 50 + 140 + 10);
  assert.equal(left("50/13 "), 50 + 140 + 50);
  assert.equal(left("2%)"), 50 + 260 + 10);
  assert.equal(left("36"), 230 + 10);
  assert.equal(left("50/15 "), 230 + 50);
  assert.equal(left("50/18 "), 230 + 120);
  assert.equal(left("30 )"), 230 + 190 + 10);
  assert.equal(left("50/19 "), 64);
  assert.equal(left("6169 Db"), 64 + 70 + 10);
});

test("the numbers of a labor sector stand one space right of their column, after the blank prefix glyph", async () => {
  installDomStub();
  const city = { laborCategories: [{ demand: 394, allocated: 390, priority: 3 }] };
  const nodes = await laborPage(stubContext(), { state: { city } });
  const row = nodes.find((node) => node.attributes?.["aria-label"] === "Sector 1");
  const drawn = drawnTexts(row.children);
  /** Left edge of a drawn text in the window: the row button stands at 40. */
  const left = (text) => drawn.find((node) => node.text === text)?.x + 40;
  assert.equal(left("394"), 410 + 10);
  assert.equal(left("390"), 510 + 10);
  assert.equal(left("3"), 90 + 10);
  assert.equal(drawn.find((node) => node.text === "390").font, "Red");
});

test("military counts default to zero and formations decide the page body", () => {
  assert.equal(militaryCount({ militaryCounts: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7] }, 10), 7);
  assert.equal(militaryCount({}, 7), 0);
  assert.equal(hasFormations([]), false);
  assert.equal(hasFormations([{}]), true);
});

test("request amounts scale by 100 except unscaled items, units and treasury", () => {
  assert.equal(isUnscaledItem(24), true);
  assert.equal(requestAmount(24, 5), 5);
  assert.equal(requestAmount(1, 5), 500);
  assert.equal(requestAmount(28, 5), 5);
  assert.equal(requestAmount(36, 5), 5);
});

test("request labels use the plural entry for unscaled items and units above one", () => {
  assert.equal(requestLabelEntry(28, 2), 82);
  assert.equal(requestLabelEntry(28, 1), 28);
  assert.equal(requestLabelEntry(24, 1), 78);
  assert.equal(requestLabelEntry(1, 9), 1);
});

test("request status says whether the stock covers the amount", () => {
  assert.equal(requestStatusEntry(3, 5), 48);
  assert.equal(requestStatusEntry(5, 5), 47);
});

test("visible requests skip the events that are not pending and stop at the row limit", () => {
  const pending = { type: 1, isActive: 1, state: 0 };
  const requests = [{ ...pending, isActive: 0 }, { ...pending, type: 2 }, ...Array.from({ length: 7 }, () => pending)];
  assert.equal(visibleRequests(requests).length, 5);
  assert.equal(visibleRequests(undefined).length, 0);
});

test("trade stock is in whole units for unit-based resources only", () => {
  assert.equal(isUnitResource(10), true);
  assert.equal(isUnitResource(1), false);
  assert.equal(stockValue(10, 250), 2);
  assert.equal(stockValue(1, 250), 250);
});

test("trade availability picks the entry of the import and export options", () => {
  const none = { canImport: false, canExport: false, potentialImport: false, potentialExport: false };
  assert.equal(availabilityEntry(none), null);
  assert.deepEqual(availabilityEntry({ ...none, canImport: true, canExport: true }), { entry: 33, potential: false });
  assert.deepEqual(availabilityEntry({ ...none, canImport: true }), { entry: 31, potential: false });
  assert.deepEqual(availabilityEntry({ ...none, canExport: true }), { entry: 32, potential: false });
  assert.deepEqual(availabilityEntry({ ...none, potentialImport: true, potentialExport: true }), { entry: 36, potential: true });
  assert.deepEqual(availabilityEntry({ ...none, potentialExport: true }), { entry: 35, potential: true });
});

test("trade list keeps a full page of rows and starts at the first resource", () => {
  assert.equal(firstVisibleRow(1, 30), 1);
  assert.equal(firstVisibleRow(20, 30), 16);
  assert.equal(firstVisibleRow(1, 5), 1);
});

test("request row click opens the native popup for each dispatch status", async () => {
  const { requestRowAction } = await import("../js/ui/advisors/pages/politicalPage.js");
  assert.deepEqual(requestRowAction(0), { kind: "none" });
  assert.deepEqual(requestRowAction(-1), { kind: "message", id: 8 });
  assert.deepEqual(requestRowAction(-4), { kind: "message", id: 10 });
  assert.deepEqual(requestRowAction(-2), { kind: "confirm", id: 14 });
  assert.deepEqual(requestRowAction(3), { kind: "confirm", id: 6 });
});
