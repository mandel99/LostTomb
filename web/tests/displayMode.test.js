// Tests for the display modes (js/ui/displayMode.js) and the screenshot file (js/ui/screenCapture.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { displayModeOf, needsConfirmation, touchDisplayMode } from "../js/ui/displayMode.js";
import { windowOrigin } from "../js/ui/buildingInfo/buildingInfoWindow.js";
import { encodeScreenshot } from "../js/ui/screenCapture.js";

test("settings without a display mode use the large screen", () => {
  assert.equal(displayModeOf({ displayMode: 0 }), 3);
  assert.equal(displayModeOf(null), 3);
  assert.equal(displayModeOf({ displayMode: 2 }), 2);
});

test("a touch device starts in the largest mode that fits its screen, a phone in the smallest", () => {
  assert.equal(touchDisplayMode({ width: 844, height: 390 }), 1);
  assert.equal(touchDisplayMode({ width: 412, height: 915 }), 1);
  assert.equal(touchDisplayMode({ width: 960, height: 600 }), 2);
  assert.equal(touchDisplayMode({ width: 820, height: 1180 }), 3);
  assert.equal(touchDisplayMode({ width: 1024, height: 768 }), 3);
  assert.equal(touchDisplayMode({ width: 1024, height: 767 }), 2);
});

test("only a mode above the confirmed one asks", () => {
  assert.equal(needsConfirmation(3, 1), true);
  assert.equal(needsConfirmation(3, 3), false);
  assert.equal(needsConfirmation(1, 1), false);
});

test("a screenshot is a bottom-up RGB565 bitmap with colour masks", () => {
  // Three pixels wide: a row takes six bytes and two of padding.
  const rgba = [255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255, 0, 0, 0, 255, 8, 4, 8, 255];
  const file = encodeScreenshot(3, 2, rgba);
  const view = new DataView(file.buffer);
  assert.equal(String.fromCharCode(file[0], file[1]), "BM");
  assert.equal(file.length, 66 + 16);
  assert.equal(view.getUint32(2, true), 82);
  assert.equal(view.getUint32(10, true), 66);
  assert.deepEqual([view.getInt32(18, true), view.getInt32(22, true), view.getUint16(28, true), view.getUint32(30, true)], [3, 2, 16, 3]);
  assert.deepEqual([54, 58, 62].map((at) => view.getUint32(at, true)), [63488, 2016, 31]);
  assert.deepEqual([66, 68, 70].map((at) => view.getUint16(at, true)), [65535, 0, 2081]);
  assert.deepEqual([74, 76, 78].map((at) => view.getUint16(at, true)), [63488, 2016, 31]);
});

test("the info window stands where each screen height puts it", () => {
  assert.deepEqual(windowOrigin(16, { mouseY: 100 }, 480), { x: 8, y: 32 });
  assert.deepEqual(windowOrigin(16, { mouseY: 312 }, 600), { x: 68, y: 336 });
  assert.deepEqual(windowOrigin(16, { mouseY: 313, panelPositionMode: 1 }, 600), { x: 128, y: 32 });
  assert.deepEqual(windowOrigin(22, { mouseY: 396 }, 768), { x: 188, y: 408 });
});
