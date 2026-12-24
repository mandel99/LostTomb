// Tests for the hailstorm over the elements on the map (js/ui/hailCovers.js), from FramePixelEffectLive.c and
// GraphicsRefresh.c.
import { test } from "node:test";
import assert from "node:assert/strict";
import { applyHailFlash, applyHailNoise, cityFrameFrozen, isHailSpeck } from "../js/render/hailEffect.js";
import { effectArea, flashTable, levelTable } from "../js/ui/hailCovers.js";
import { HeldWindow, TickWindow } from "../js/ui/tickWindows.js";

/**
 * Entry of a discrete SVG transfer table for a channel value.
 * @param {number[]} table table values
 * @param {number} value channel value between 0 and 1
 * @returns {number} the value of the entry
 */
const discrete = (table, value) => table[Math.min(table.length - 1, Math.floor(value * table.length))];
/** Rounds a channel to 8 bits as a filter keeps it between two steps. */
const eightBit = (value) => Math.round(value * 255) / 255;

test("the filter of a flash gives the grey of the canvas effect for every red and blue level", () => {
  const steps = [3, 15, 0, 9];
  for (let red = 0; red < 256; red += 3) {
    for (let blue = 0; blue < 256; blue += 5) {
      const pixel = new Uint8ClampedArray([red, 77, blue, 255]);
      const brightness = steps.map((value) => applyHailFlash(pixel, { advance: () => ({ random1_15Bit: value }) }));
      const mean = eightBit((eightBit(discrete(levelTable(), red / 255)) + eightBit(discrete(levelTable(), blue / 255))) / 2);
      assert.equal(Math.round(discrete(flashTable(brightness), mean) * 31), pixel[0] >> 3, `red ${red} blue ${blue}`);
    }
  }
});

test("the effect leaves the top 30 rows and everything beside the map alone", () => {
  const map = { left: 0, top: 0, right: 838, bottom: 768 };
  assert.deepEqual(effectArea(map, { left: 0, top: 0 }, 1), { x: 0, y: 30, width: 838, height: 738 });
  assert.deepEqual(effectArea(map, { left: 100, top: 200 }, 2), { x: -100, y: -140, width: 838, height: 708 });
});

test("the hail hands out the speck phase of each row", () => {
  let next = 5;
  const data = new Uint8ClampedArray(130 * 2 * 4).fill(10);
  const phases = applyHailNoise(data, 130, { advance: () => ({ random1_15Bit: next++ }) });
  assert.deepEqual(phases, [5, 6]);
  for (let x = 0; x < 130; x += 1) assert.equal(data[(130 + x) * 4] === 255, isHailSpeck(x, 6));
});

test("only a dialog stands on the frozen city frame", () => {
  assert.ok(cityFrameFrozen(HeldWindow.Popup) && cityFrameFrozen(TickWindow.GameOptions));
  for (const id of [TickWindow.City, HeldWindow.CityTopMenu, TickWindow.CityBuildMenu, TickWindow.CityOverlayMenu, TickWindow.LegionCommand]) {
    assert.ok(!cityFrameFrozen(id));
  }
});
