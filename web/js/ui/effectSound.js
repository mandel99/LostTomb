/**
 * Plays the interface sound effects the simulation asked for (sim/effectSoundRequests.js). The native SoundEffectRequest
 * plays the file of the effect slot centred, once, at the effects volume, and only while sound effects are on.
 *
 * Original owners: game/runtime/SoundEffectInitialization.c (the effect table) and game/runtime/SoundEffectRequest.c.
 */
import { takeEffectSoundRequests } from "../sim/effectSoundRequests.js";

/** Sound file of each effect slot (SoundEffectInitialization.c); a missing slot has no file. */
export const EFFECT_SOUND_FILES = Object.freeze({
  0: "audio/wavs/button.wav", 1: "audio/wavs/no.wav", 2: "audio/wavs/dig.wav", 3: "audio/wavs/fire.wav",
  4: "audio/wavs/crash.wav", 5: "audio/wavs/splash.wav", 6: "audio/wavs/menu.wav", 7: "audio/wavs/build.wav",
  8: "audio/wavs/build.wav", 9: "audio/wavs/fanfare1.wav", 10: "audio/wavs/fanfare2.wav",
  11: "audio/wavs/ship_collision_beam.wav", 12: "audio/wavs/ship_collision_fore_quarter.wav",
  13: "audio/wavs/ship_collision_aft_quarter.wav", 14: "audio/wavs/ship_collision_bow.wav",
  15: "audio/wavs/ship_collision_stern.wav", 16: "audio/wavs/ship_order_top_speed.wav", 17: "audio/wavs/crash.wav",
  18: "audio/wavs/fire.wav",
});

/**
 * Plays the queued sound effects after a city tick (native SoundEffectRequest gate, file lookup and volume).
 * @param {Object} state city state with effectSoundRequests
 * @param {{play: function(string, number, number): void}|undefined} effects sound effects player
 * @param {Object} settings settings file values (soundEffectsEnabled, soundEffectsVolume)
 * @returns {void}
 */
export function playEffectSounds(state, effects, settings) {
  const requests = takeEffectSoundRequests(state);
  if (!effects || requests.length === 0) return;
  const { soundEffectsEnabled = 1, soundEffectsVolume = 100 } = settings ?? {};
  if (!soundEffectsEnabled) return;
  for (const slot of requests) {
    const path = EFFECT_SOUND_FILES[slot];
    if (path) effects.play(path, soundEffectsVolume / 100, 0);
  }
}
