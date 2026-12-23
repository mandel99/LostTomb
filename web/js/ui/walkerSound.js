/**
 * Plays the walker sounds that the simulation requested (sim/walkerSoundRequests.js) the way the native walker sound does
 * (game/walker/Sound.c WalkerSoundPlay): nothing plays when sound effects are off; a walker outside the view is silent unless
 * its type is a soldier or ship, which then plays at a quarter of the volume; the sample comes from the walker catalog; the
 * stereo position follows the walker's column on the screen; a sample that is still playing is not started again.
 */
import { walkerSoundFile, takeWalkerSoundRequests, OFFSCREEN_SOUND_TYPES } from "../sim/walkerSoundRequests.js";

/** Pan range of the native sample request (0 left to 128 right, 64 the middle) and its middle. */
const PAN_RANGE = 128;
const PAN_MIDDLE = 64;
/** Share of the volume of a walker that is outside the view (native volume / 4). */
const OFFSCREEN_VOLUME_DIVISOR = 4;
/** Settings default: sound effects on at full volume when the settings do not say otherwise. */
const DEFAULT_VOLUME = 100;

/**
 * Stereo position of a sound on the screen (native WalkerSoundPanPosition).
 * @param {number} x place across the view in canvas pixels
 * @param {number} width width of the view
 * @returns {number} pan from -1 (left) to 1 (right)
 */
export function screenPan(x, width) {
  const pan = Math.trunc((PAN_RANGE / width) * x);
  return Math.min(1, Math.max(-1, (pan - PAN_MIDDLE) / PAN_MIDDLE));
}

/**
 * Decides how one walker sound request plays (native WalkerSoundPlay after the sound and variant checks).
 * @param {{type: number, sound: number, variant: number}} request the request with the screen position of the walker
 * @param {{sx: number, sy: number}} screen the walker's place in canvas pixels
 * @param {{width: number, height: number}} view size of the city view in the same pixels
 * @param {{soundEffectsEnabled?: number, soundEffectsVolume?: number}} settings settings file values
 * @returns {{path: string, volume: number, pan: number} | null} the sample, volume 0 to 1 and pan -1 to 1, or null when silent
 */
export function planWalkerSound(request, screen, view, settings) {
  if (settings?.soundEffectsEnabled === 0) return null;
  let quiet = false;
  if (screen.sx < 0 || screen.sy < 0 || screen.sx > view.width || screen.sy > view.height) {
    if (!OFFSCREEN_SOUND_TYPES.has(request.type)) return null;
    quiet = true;
  }
  const path = walkerSoundFile(request.sound, request.variant);
  if (!path) return null;
  const volume = (settings?.soundEffectsVolume ?? DEFAULT_VOLUME) / DEFAULT_VOLUME;
  return {
    path,
    volume: quiet ? volume / OFFSCREEN_VOLUME_DIVISOR : volume,
    pan: screenPan(screen.sx, view.width),
  };
}

/**
 * Plays the queued walker sounds after a city tick.
 * @param {Object} state city state with walkerSoundRequests
 * @param {{canvas: {width: number, height: number}, tileCentre: function(number, number): {sx: number, sy: number}}} map the city view
 * @param {{play: function(string, number, number): void, prepare: function(string): Promise}|undefined} effects sound effects player
 * @param {Object} settings settings file values
 * @returns {void}
 */
export function playWalkerSounds(state, map, effects, settings) {
  const requests = takeWalkerSoundRequests(state);
  if (!effects || requests.length === 0) return;
  const view = { width: map.canvas.width, height: map.canvas.height };
  for (const request of requests) {
    const plan = planWalkerSound(request, map.tileCentre(request.x, request.y), view, settings);
    if (plan) effects.play(plan.path, plan.volume, plan.pan);
  }
}
