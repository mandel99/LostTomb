/** Tests of the tooltip panel sizes and places (ActiveTooltipLive.c, TooltipTextPanels.c). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { TooltipColour, layoutComposedPanel, layoutPlainPanel, layoutSenatePanel, rgb565Css } from "../js/ui/tooltip/panelLayout.js";

/** A line breaker that gives `counts[width]` lines. */
const lines = (counts) => (width) => Array.from({ length: counts[width] ?? 1 }, () => ({ text: "x", indent: 0 }));

test("the plain panel widens to 300 when the text needs more than two lines", () => {
  const narrow = layoutPlainPanel({ breakLines: lines({ 180: 2 }), mouseX: 100, mouseY: 100, window: "city", originX: 0, originY: 0 });
  assert.equal(narrow.width, 220);
  assert.equal(narrow.height, 42);
  const wide = layoutPlainPanel({ breakLines: lines({ 180: 3, 280: 3 }), mouseX: 100, mouseY: 100, window: "city", originX: 0, originY: 0 });
  assert.equal(wide.width, 320);
  assert.equal(wide.height, 58);
});

test("the plain panel of the city sits under the pointer in the upper half and above it below", () => {
  const input = { breakLines: lines({}), window: "city", originX: 0, originY: 0 };
  const upper = layoutPlainPanel({ ...input, mouseX: 100, mouseY: 100 });
  assert.deepEqual([upper.x, upper.y], [120, 140]);
  const lower = layoutPlainPanel({ ...input, mouseX: 100, mouseY: 400 });
  assert.equal(lower.y, 338);
  const right = layoutPlainPanel({ ...input, mouseX: 800, mouseY: 100 });
  assert.equal(right.x, 580);
  assert.deepEqual([right.text.x, right.text.y, right.text.width], [585, 147, 180]);
});

test("the advisor panel sits above the pointer, at the tab bar below the bar's top", () => {
  const input = { breakLines: lines({}), window: "advisors", originX: 192, originY: 144, advisor: 1 };
  assert.equal(layoutPlainPanel({ ...input, mouseX: 300, mouseY: 300 }).y, 226);
  assert.equal(layoutPlainPanel({ ...input, mouseX: 300, mouseY: 300 }).x, 350);
  assert.equal(layoutPlainPanel({ ...input, advisor: 7, mouseX: 300, mouseY: 300 }).y, 242);
  assert.equal(layoutPlainPanel({ ...input, advisor: 6, mouseX: 300, mouseY: 300 }).y, 246);
  assert.equal(layoutPlainPanel({ ...input, advisor: 11, mouseX: 300, mouseY: 300 }).y, 236);
  assert.equal(layoutPlainPanel({ ...input, mouseX: 300, mouseY: 600 }).y, 576);
});

test("the labor priority and donate panels", () => {
  const input = { breakLines: lines({}), originX: 0, originY: 0, mouseX: 400, mouseY: 100 };
  const labor = layoutPlainPanel({ ...input, window: "laborPriority" });
  assert.deepEqual([labor.x, labor.y], [290, 140]);
  assert.equal(layoutPlainPanel({ ...input, window: "laborPriority", mouseY: 300 }).y, 228);
  assert.equal(layoutPlainPanel({ ...input, window: "donate" }).y, 48);
});

test("the composed (overlay) panel matches the reference measurements", () => {
  // Reference screenshot: a two-line box 240 wide and 42 high.
  const box = layoutComposedPanel({ breakLines: lines({ 190: 2 }), mouseX: 400, mouseY: 600 });
  assert.equal(box.width, 240);
  assert.equal(box.height, 42);
  assert.equal(box.y, 528);
  assert.equal(box.x, 160);
  assert.equal(layoutComposedPanel({ breakLines: lines({ 190: 1 }), mouseX: 100, mouseY: 100 }).y, 150);
  assert.equal(layoutComposedPanel({ breakLines: lines({ 190: 4, 270: 3 }), mouseX: 100, mouseY: 100 }).width, 320);
});

test("the senate panel and the colours", () => {
  const box = layoutSenatePanel({ mouseX: 100, mouseY: 100 });
  assert.deepEqual([box.x, box.y, box.width, box.height], [120, 110, 180, 120]);
  assert.deepEqual(box.rows[1], { labelX: 125, valueX: 260, y: 129 });
  assert.equal(layoutSenatePanel({ mouseX: 500, mouseY: 300 }).x, 300);
  assert.equal(layoutSenatePanel({ mouseX: 500, mouseY: 300 }).y, 268);
  assert.equal(rgb565Css(TooltipColour.Fill), "rgb(189, 113, 65)");
  assert.equal(rgb565Css(TooltipColour.Frame), "rgb(90, 20, 0)");
});
