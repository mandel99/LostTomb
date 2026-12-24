/** Tests of the hover tooltip rules (TooltipHandleHoverLive). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { HOVER_DELAY_MS, TooltipAdvisor, TooltipKind, TooltipWindow, createHoverMemory, resolveHover } from "../js/ui/tooltip/hoverRules.js";

/** A city frame input with the pointer on nothing, at `nowMs`. */
const city = (extra = {}, nowMs = 1000) => ({ mode: 2, nowMs, window: TooltipWindow.City, tile: { id: 0 }, ...extra });

test("the sidebar buttons map their image focus to the tooltip text entry", () => {
  const memory = createHoverMemory();
  assert.equal(resolveHover(city({ imageFocus: 10 }), memory).textId, 10);
  assert.equal(resolveHover(city({ imageFocus: 11 }), memory).textId, 11);
  assert.equal(resolveHover(city({ imageFocus: 30 }), memory).textId, 20);
  assert.equal(resolveHover(city({ imageFocus: 45 }), memory).textId, 35);
  assert.equal(resolveHover(city({ imageFocus: 50 }), memory).textId, 41);
  assert.equal(resolveHover(city({ imageFocus: 51 }), memory).textId, 42);
});

test("the minimap, the menu bar and the top figures have their own entries", () => {
  const memory = createHoverMemory();
  assert.equal(resolveHover(city({ navigationHover: 1 }), memory).textId, 36);
  assert.equal(resolveHover(city({ menuFocus: 2 }), memory).textId, 52);
  assert.equal(resolveHover(city({ topInfoFocus: 3 }), memory).textId, 63);
});

test("a tooltip waits the hover delay after the pointer rested on nothing", () => {
  const memory = createHoverMemory();
  assert.equal(resolveHover(city({}, 5000), memory), null);
  assert.equal(memory.lastMs, 5000);
  assert.equal(resolveHover(city({ imageFocus: 10 }, 5000 + HOVER_DELAY_MS - 1), memory), null);
  assert.equal(resolveHover(city({ imageFocus: 10 }, 5000 + HOVER_DELAY_MS), memory).textId, 10);
});

test("only the full tooltip setting shows delayed tooltips; off rests the clock", () => {
  const memory = createHoverMemory();
  assert.equal(resolveHover(city({ mode: 1, imageFocus: 10 }, 9000), memory), null);
  assert.equal(memory.lastMs, 9000);
  assert.equal(resolveHover(city({ mode: 0, imageFocus: 10 }, 9500), memory), null);
  assert.equal(memory.lastMs, 9500);
});

test("the senate panel of a palace shows at once, also with the reduced setting", () => {
  const memory = createHoverMemory();
  const palace = { id: 7, overlay: 0, isRoad: false, buildingId: 3, buildingType: 189 };
  const result = resolveHover(city({ mode: 1, tile: palace }, 10), memory);
  assert.deepEqual([result.kind, result.textId], [TooltipKind.Senate, 1]);
  assert.equal(resolveHover(city({ tile: { ...palace, overlay: 8 } }, 20), memory), null);
  assert.equal(resolveHover(city({ tile: { ...palace, buildingType: 209 } }, 30), memory), null);
});

test("advisor tabs, the help button and the page controls", () => {
  const advisors = (extra) => ({ mode: 2, nowMs: 1000, window: TooltipWindow.Advisors, advisor: TooltipAdvisor.Labor, ...extra });
  const memory = createHoverMemory();
  assert.equal(resolveHover(advisors({ imageFocus: 10 }), memory).textId, 71);
  assert.equal(resolveHover(advisors({ imageFocus: 23 }), memory).textId, 84);
  assert.equal(resolveHover(advisors({ imageFocus: 25 }), memory).textId, 1);
  assert.equal(resolveHover(advisors({ focus: 3 }), memory).textId, 92);
  assert.equal(resolveHover(advisors({ arrowFocus: 10 }), memory).textId, 93);
  assert.equal(resolveHover(advisors({ advisor: TooltipAdvisor.Ratings, focus: 4 }), memory).textId, 107);
  assert.equal(resolveHover(advisors({ advisor: TooltipAdvisor.Military, focus: 19 }), memory).textId, 144);
  assert.equal(resolveHover(advisors({ advisor: TooltipAdvisor.Finance, arrowFocus: 11 }), memory).textId, 122);
  assert.equal(resolveHover(advisors({ advisor: TooltipAdvisor.Population, focus: 1 }), memory).textId, 113);
  assert.equal(resolveHover(advisors({ advisor: TooltipAdvisor.Religion, focus: 2 }), memory).textId, 114);
});

test("the political advisor keeps the clock when the mansion is missing", () => {
  const input = { mode: 2, nowMs: 2000, window: TooltipWindow.Advisors, advisor: TooltipAdvisor.Political, focus: 2, mansionPlaced: false };
  const memory = createHoverMemory();
  assert.equal(resolveHover(input, memory), null);
  assert.equal(memory.lastMs, 0);
  assert.equal(resolveHover({ ...input, mansionPlaced: true }, memory).textId, 97);
  assert.equal(resolveHover({ ...input, focus: 3 }, memory).textId, 133);
  assert.equal(resolveHover({ ...input, focus: 4 }, memory), null);
});

test("labor priority, donate and festival windows", () => {
  const memory = createHoverMemory();
  assert.equal(resolveHover({ mode: 2, nowMs: 1000, window: TooltipWindow.LaborPriority, focus: 1 }, memory).textId, 94);
  assert.equal(resolveHover({ mode: 2, nowMs: 1000, window: TooltipWindow.LaborPriority, focus: 5 }, memory).textId, 95);
  // The resource settings panel is no window of the hover rules: the trade list below it gives no tooltip.
  assert.equal(resolveHover({ mode: 2, nowMs: 1000, window: TooltipWindow.ResourceSettings, advisor: TooltipAdvisor.Trade, focus: 1 }, createHoverMemory()), null);
  assert.equal(resolveHover({ mode: 2, nowMs: 1000, window: TooltipWindow.Donate, focus: 4 }, memory).textId, 102);
  const festival = { mode: 2, nowMs: 1000, window: TooltipWindow.Festival, festivalCounts: [0, 1, 0, 0, 0] };
  assert.equal(resolveHover({ ...festival, imageFocus: 12 }, memory).textId, 115);
  assert.equal(resolveHover({ ...festival, focus: 2 }, memory).textId, 118);
  // A zero count leaves the text out, without resting the clock.
  assert.equal(resolveHover({ ...festival, focus: 1 }, memory).textId, 0);
});

test("the building info buttons use their own text table", () => {
  const memory = createHoverMemory();
  const info = { mode: 2, nowMs: 1000, window: TooltipWindow.BuildingInfo, buildingInfo: { kind: 1, buildingType: 5 } };
  assert.equal(resolveHover({ ...info, imageFocus: 12 }, memory).textId, 3);
  assert.equal(resolveHover({ ...info, imageFocus: 46 }, memory).textId, 70);
  assert.equal(resolveHover({ ...info, buildingInfo: { kind: 2, buildingType: 20 }, focus: 1 }, memory).textId, 123);
});

test("the world map reads the trade resource first, then the button focus", () => {
  const memory = createHoverMemory();
  const map = { mode: 2, nowMs: 1000, window: TooltipWindow.WorldMap, worldResource: () => 4 };
  assert.equal(resolveHover(map, memory).textId, 137);
  assert.equal(resolveHover({ ...map, worldResource: () => 0, imageFocus: 12 }, memory).textId, 70);
  assert.equal(resolveHover({ ...map, worldResource: () => 0, imageFocus: 15 }, memory).textId, 6);
  assert.equal(resolveHover({ ...map, worldResource: () => 0 }, memory), null);
});
