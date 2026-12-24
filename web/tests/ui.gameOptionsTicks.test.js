import { test } from "node:test";
import assert from "node:assert/strict";
import { leaveGameOptions } from "../js/ui/optionsDialogs.js";
import { TICK_WINDOW_COUNT, TickWindow, tickSuppressed, windowHoldsTicks, windowTicks } from "../js/ui/tickWindows.js";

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
