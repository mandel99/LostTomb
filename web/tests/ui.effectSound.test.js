import { test } from "node:test";
import assert from "node:assert/strict";
import { requestEffectSound } from "../js/sim/effectSoundRequests.js";
import { playEffectSounds } from "../js/ui/effectSound.js";

/**
 * Builds a sound effects player that records what it plays.
 * @returns {{played: Array<Array>, play: function(string, number, number): void}} the recording player
 */
function recorder() {
  const played = [];
  return { played, play: (path, volume, pan) => played.push([path, volume, pan]) };
}

test("a requested effect plays its table file centred at the effects volume (native SoundEffectRequest)", () => {
  const state = {};
  requestEffectSound(state, 2);
  requestEffectSound(state, 19);
  requestEffectSound(state, 17);
  const effects = recorder();
  playEffectSounds(state, effects, { soundEffectsEnabled: 1, soundEffectsVolume: 50 });
  assert.deepEqual(effects.played, [["audio/wavs/dig.wav", 0.5, 0], ["audio/wavs/crash.wav", 0.5, 0]]);
  assert.deepEqual(state.effectSoundRequests, []);
});

test("effects stay silent while sound effects are off, and the requests are dropped", () => {
  const state = {};
  requestEffectSound(state, 9);
  const effects = recorder();
  playEffectSounds(state, effects, { soundEffectsEnabled: 0, soundEffectsVolume: 100 });
  assert.deepEqual(effects.played, []);
  assert.deepEqual(state.effectSoundRequests, []);
});
