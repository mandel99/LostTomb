// Tests for the settings of a start (js/core/startup.js startSettings) and Pharaoh.ini (js/assets/settingsIni.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { startSettings, DEFAULT_SETTINGS } from "../js/core/startup.js";
import { parseSettingsIni } from "../js/assets/settingsIni.js";
import { SETTINGS_BYTES, parseSettings, serializeSettings } from "../js/assets/settingsFile.js";

const ini = (text) => new TextEncoder().encode(text).buffer;

test("Pharaoh.ini gives the memory and the processor", () => {
  assert.deepEqual(parseSettingsIni(ini("[Config]\r\nCDDrive=G\r\nRAM=-1\r\nCPU=2810\r\n")), { ram: -1, cpu: 2810 });
  assert.deepEqual(parseSettingsIni(ini("nothing")), {});
});

test("little memory sets only the default speeds, never the stored ones", () => {
  assert.equal(startSettings(null, null).gameSpeed, 100);
  assert.equal(startSettings(null, ini("[Config]\r\nRAM=64")).gameSpeed, DEFAULT_SETTINGS.gameSpeed);
  const stored = Object.assign(parseSettings(new ArrayBuffer(SETTINGS_BYTES)), DEFAULT_SETTINGS, { gameSpeed: 40, scrollSpeed: 30 });
  const bytes = serializeSettings(stored);
  const settings = startSettings(bytes.buffer.slice(bytes.byteOffset, bytes.byteOffset + bytes.byteLength), ini("[Config]\r\nRAM=8"));
  assert.deepEqual([settings.gameSpeed, settings.scrollSpeed, settings.ram], [40, 30, 8]);
});

test("without stored settings the desktop width picks the display mode, and a wide desktop keeps the smallest", () => {
  const modes = [640, 799, 800, 1023, 1024, 1920].map((width) => startSettings(null, null, width));
  assert.deepEqual(modes.map((settings) => settings.displayMode), [1, 1, 2, 2, 1, 1]);
  assert.ok(modes.every((settings) => settings.displayModeStart === settings.displayMode));
  const stored = serializeSettings(Object.assign(startSettings(null, null), { displayMode: 3, displayModeStart: 3 }));
  assert.equal(startSettings(stored.buffer, null, 640).displayMode, 3);
});
