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
import { installDomStub, stubContext } from "./domStub.js";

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
