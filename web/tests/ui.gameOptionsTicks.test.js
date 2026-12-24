import { test } from "node:test";
import assert from "node:assert/strict";
import { leaveGameOptions } from "../js/ui/optionsDialogs.js";
import { HeldWindow, TICK_WINDOW_COUNT, TickWindow, cityWindowId, tickSuppressed, windowHoldsTicks, windowTicks } from "../js/ui/tickWindows.js";

/** Document stand-in with open windows of the given classes, the last one in front. */
function windows(...classes) {
  const dialogs = classes.map((name) => ({ name, open: true, classList: { contains: (other) => other === name }, close() { this.open = false; } }));
  return {
    dialogs,
    querySelectorAll: (selector) => dialogs.filter((dialog) => dialog.open && (selector === "dialog[open]" || selector.includes(`.${dialog.name}`))),
  };
}

test("the tick table lets exactly the native windows run", () => {
  const running = Array.from({ length: TICK_WINDOW_COUNT }, (_, id) => id).filter((id) => !tickSuppressed(id));
  assert.deepEqual(running, [1, 2, 6, 8, 18, 29, 30, 31, 32, 35, 39, 72, 73, 86, 87]);
  assert.equal(windowTicks(TickWindow.GameOptions), true);
  assert.equal(windowTicks(74), false);
  assert.equal(windowTicks(TickWindow.Tooltip) || windowTicks(TickWindow.CityAlternate), false);
});

test("only the game options and the event list of the editor let the city run", () => {
  assert.equal(windowHoldsTicks(windows()), false);
  assert.equal(windowHoldsTicks(windows("game-options-window")), false);
  assert.equal(windowHoldsTicks(windows("editor-window", "editor-event-list")), false);
  assert.equal(windowHoldsTicks(windows("editor-event-list", "editor-window")), true);
  assert.equal(windowHoldsTicks(windows("sound-options")), true);
  assert.equal(windowHoldsTicks(windows("game-options-window", "message")), true);
});

test("the end of a mission closes the game options and no other window", () => {
  const root = windows("message", "game-options-window");
  leaveGameOptions(root);
  assert.deepEqual(root.dialogs.map((dialog) => dialog.open), [true, false]);
});

test("the window in front of the city has its native id", () => {
  const idle = { menuOpen: false, legion: null, ship: null };
  const page = (selector, dialogs = []) => ({ querySelectorAll: () => dialogs, querySelector: (asked) => (asked === selector ? {} : null) });
  const dialog = (name, message) => ({ classList: { contains: (other) => other === name }, querySelector: () => (message ? {} : null) });
  assert.equal(cityWindowId(idle, page("")), TickWindow.City);
  assert.equal(cityWindowId({ ...idle, menuOpen: true }, page("")), HeldWindow.CityTopMenu);
  assert.equal(cityWindowId({ ...idle, legion: { fort: true } }, page("")), TickWindow.FortLegionCommand);
  assert.equal(cityWindowId({ ...idle, ship: { transport: true } }, page("")), TickWindow.TransportCommand);
  assert.equal(cityWindowId(idle, page(".city-build-popup")), TickWindow.CityBuildMenu);
  assert.equal(cityWindowId(idle, page(".city-overlay-menu")), TickWindow.CityOverlayMenu);
  assert.equal(cityWindowId(idle, page(".city-slide-fill:not([hidden])")), TickWindow.CitySidebarSlide);
  assert.equal(cityWindowId(idle, page("", [dialog("game-options-window")])), TickWindow.GameOptions);
  assert.equal(cityWindowId(idle, page("", [dialog("messages-window", true)])), HeldWindow.MessageDialog);
  assert.equal(cityWindowId(idle, page("", [dialog("advisors-window")])), HeldWindow.Popup);
});
