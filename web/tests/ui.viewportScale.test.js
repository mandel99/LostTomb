/**
 * Tests of the interface scale (trackUiScale): it follows the box the screens are laid out in, also when the window does
 * not announce a new size.
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { installDomStub } from "./domStub.js";

installDomStub();
/** Listeners of the window's resize and the callbacks of the size observers. */
const resizeListeners = [];
const observers = [];
globalThis.addEventListener = (name, listener) => { if (name === "resize") resizeListeners.push(listener); };
globalThis.dispatchEvent = (event) => { for (const listener of resizeListeners) listener(event); return true; };
globalThis.ResizeObserver = class {
  /** @param {Function} callback called when an observed box changes */
  constructor(callback) { this.callback = callback; }

  /** @param {object} target observed element */
  observe(target) { observers.push({ callback: this.callback, target }); }
};
globalThis.devicePixelRatio = 1;
const { setCityScreenSize, trackUiScale } = await import("../js/ui/uiTextures.js");

/** Screen of the smallest display mode. */
const SMALL_SCREEN = Object.freeze({ width: 640, height: 480 });
/** A landscape phone: its window while the bars of the browser show, and its whole screen. */
const WINDOW_WITH_BARS = Object.freeze({ width: 875, height: 316 });
const WHOLE_SCREEN = Object.freeze({ width: 915, height: 412 });

/** @returns {number} the scale of the city interface set on the page */
const cityScale = () => Number(document.documentElement.style.getPropertyValue("--city-px"));

test("the city scale follows the measured box of the screens", () => {
  globalThis.innerWidth = WINDOW_WITH_BARS.width;
  globalThis.innerHeight = WINDOW_WITH_BARS.height;
  setCityScreenSize(SMALL_SCREEN.width, SMALL_SCREEN.height);
  trackUiScale();
  // Before the box is laid out the window gives the size.
  assert.equal(cityScale(), WINDOW_WITH_BARS.height / SMALL_SCREEN.height);
  assert.equal(observers.length, 1);
  const { callback, target } = observers[0];
  assert.equal(target.className, "viewport-probe");

  // The bars hide and the window does not announce it: the box is announced in its place and the sidebar fills the height.
  Object.assign(target, { clientWidth: WHOLE_SCREEN.width, clientHeight: WHOLE_SCREEN.height });
  let announced = 0;
  resizeListeners.push(() => { announced += 1; });
  callback();
  assert.equal(announced, 1);
  assert.equal(cityScale(), WHOLE_SCREEN.height / SMALL_SCREEN.height);

  // The same box again announces nothing.
  callback();
  assert.equal(announced, 1);

  // A resize the window does announce reads the box, not the window.
  globalThis.dispatchEvent(new Event("resize"));
  assert.equal(cityScale(), WHOLE_SCREEN.height / SMALL_SCREEN.height);
});
