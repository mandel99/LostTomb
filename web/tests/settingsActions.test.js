// Tests for the options-window logic ported from SettingsActions.c.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  Adjust, SoundToggle, SoundStream, adjustValue, captureDefaults, toggleSound,
  adjustVolume, cancelSound, adjustScrollSpeed, toggleGameOption, isGameOptionEnabled,
} from "../js/sim/settingsActions.js";

/** Builds a settings object with every field the options windows touch. */
const makeSettings = () => ({
  soundMusicEnabled: 1, soundSpeechEnabled: 1, soundEffectsEnabled: 1, soundCityEnabled: 1,
  soundMusicVolume: 80, soundSpeechVolume: 80, soundEffectsVolume: 80, soundCityVolume: 80,
  gameSpeed: 80, scrollSpeed: 95,
});

test("adjustValue clamps to 0..100", () => {
  assert.equal(adjustValue(99, Adjust.Up, 10), 100);
  assert.equal(adjustValue(3, Adjust.Down, 10), 0);
});

test("turning music off stops the music stream, turning it on does not", () => {
  const settings = makeSettings();
  assert.deepEqual(toggleSound(settings, SoundToggle.Music), { stopStream: SoundStream.Music });
  assert.deepEqual(toggleSound(settings, SoundToggle.Music), { stopStream: null });
  assert.deepEqual(toggleSound(settings, SoundToggle.Effects), { stopStream: null });
});

test("cancel restores the values captured on open", () => {
  const settings = makeSettings();
  const defaults = captureDefaults(settings);
  adjustVolume(settings, SoundToggle.City, Adjust.Down);
  toggleSound(settings, SoundToggle.Speech);
  cancelSound(settings, defaults);
  assert.deepEqual(settings, makeSettings());
});

test("scroll speed moves in steps of 10", () => {
  const settings = makeSettings();
  adjustScrollSpeed(settings, Adjust.Up);
  assert.equal(settings.scrollSpeed, 100);
});

test("game option n uses bit 2 << n", () => {
  const flags = toggleGameOption(0, 0);
  assert.equal(flags, 2);
  assert.ok(isGameOptionEnabled(flags, 0));
  assert.equal(toggleGameOption(flags, 12), flags);
});
