// Tests for the screen switching (js/ui/screenManager.js): what a screen that fails to open leads to.
import { test } from "node:test";
import assert from "node:assert/strict";
import { ScreenManager } from "../js/ui/screenManager.js";

/** Section of a screen: a class list and nothing that is still being painted. @returns {object} the section */
const section = () => ({ dataset: {}, hidden: true, classList: { add() {}, remove() {} }, querySelector: () => null, querySelectorAll: () => [] });

/**
 * Installs a page with a section for each screen name.
 * @param {string[]} names screen names
 * @returns {Object<string, object>} sections by screen name
 */
function installPage(names) {
  const sections = Object.fromEntries(names.map((name) => [name, section()]));
  globalThis.addEventListener = () => {};
  globalThis.requestAnimationFrame = (run) => setTimeout(run, 0);
  globalThis.ResizeObserver = class {
    /** @param {Function} report called once an observed element is laid out */
    constructor(report) { this.report = report; }
    /** Reports the element at once. */
    observe() { queueMicrotask(() => this.report([], this)); }
    /** Nothing is kept to let go. */
    unobserve() {}
    /** Nothing is kept to let go. */
    disconnect() {}
  };
  globalThis.document = {
    querySelector: (selector) => sections[/"(.+)"/.exec(selector)[1]] ?? null,
    querySelectorAll: () => Object.values(sections),
  };
  return sections;
}

/** Screen that opens at once. @param {string} name screen name @returns {object} the screen */
const working = (name) => ({ name, mount: async () => {} });
/** Screen whose file cannot be read. @param {string} name screen name @returns {object} the screen */
const failing = (name) => ({ name, mount: async () => { throw new RangeError("damaged"); } });

test("a city that does not open leads to the main menu", async (t) => {
  const sections = installPage(["main-menu", "city"]);
  const logged = t.mock.method(console, "error", () => {});
  const screens = new ScreenManager({ texts: {} });
  screens.register(working("main-menu"), failing("city"));
  await screens.show("city", { savePath: "damaged.sav" });
  assert.equal(screens.current, "main-menu");
  assert.equal(sections["main-menu"].hidden, false);
  assert.equal(sections.city.hidden, true);
  assert.equal(logged.mock.callCount(), 1);
});

test("a failure without a main menu to return to is passed on", async () => {
  installPage(["main-menu", "city"]);
  const menu = new ScreenManager({ texts: {} });
  menu.register(failing("main-menu"));
  await assert.rejects(menu.show("main-menu"), RangeError);
  const unloaded = new ScreenManager({ texts: null });
  unloaded.register(working("main-menu"), failing("city"));
  await assert.rejects(unloaded.show("city"), RangeError);
});
