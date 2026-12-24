// Tests for the hailstorm screen effect (js/render/hailEffect.js), from the branches of GraphicsRefresh.c and
// FramePixelEffectLive.c.
import { test } from "node:test";
import assert from "node:assert/strict";
import { HAIL_FLASH_PERIOD, applyHailFlash, applyHailNoise, hailEffectOf } from "../js/render/hailEffect.js";
import { HeldWindow, TickWindow } from "../js/ui/tickWindows.js";

/**
 * @param {number[]} values values handed out as random1_15Bit
 * @returns {{advance: Function, calls: number}} a generator stand-in
 */
function rngOf(...values) {
  return { calls: 0, advance() { return { random1_15Bit: values[this.calls++ % values.length] }; } };
}

test("the countdown flashes at each full period and hails between", () => {
  assert.equal(hailEffectOf(0), "none");
  assert.equal(hailEffectOf(HAIL_FLASH_PERIOD * 3), "flash");
  assert.equal(hailEffectOf(HAIL_FLASH_PERIOD + 1), "hail");
});

test("hail halves the pixels and puts a white speck every 128 pixels at the row phase", () => {
  const width = 200;
  const data = new Uint8ClampedArray(width * 2 * 4).fill(100);
  const rng = rngOf(126, 0);
  applyHailNoise(data, width, rng);
  assert.equal(rng.calls, 2, "one random value per row");
  const white = [];
  for (let i = 0; i < width * 2; i += 1) if (data[i * 4] === 255) white.push(i);
  assert.deepEqual(white, [2, 130, width, width + 128]);
  assert.deepEqual([...data.slice(0, 4)], [50, 50, 50, 100]);
});

test("a flash step turns the frame grey with one random brightness, kept in range", () => {
  const data = new Uint8ClampedArray([80, 255, 160, 255, 0, 0, 0, 255]);
  applyHailFlash(data, rngOf(10));
  // Red 10 and blue 20 of 31 give level 15, brightness 10 - 8.
  assert.deepEqual([...data], [140, 140, 140, 255, 16, 16, 16, 255]);
  applyHailFlash(data, rngOf(0));
  assert.deepEqual([...data.slice(4)], [0, 0, 0, 255]);
});

test("the hail falls only in the city windows, the flash everywhere but in the message dialog", () => {
  assert.equal(hailEffectOf(100, HeldWindow.CityTopMenu), "hail");
  assert.equal(hailEffectOf(100, TickWindow.LegionCommand), "hail");
  assert.equal(hailEffectOf(100, TickWindow.CityBuildMenu), "none");
  assert.equal(hailEffectOf(HAIL_FLASH_PERIOD, TickWindow.CityBuildMenu), "flash");
  assert.equal(hailEffectOf(HAIL_FLASH_PERIOD, HeldWindow.MessageDialog), "none");
  assert.equal(hailEffectOf(100, HeldWindow.MessageDialog), "none");
});
