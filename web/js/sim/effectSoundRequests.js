/**
 * Interface sound effect requests of the simulation. The native SoundEffectRequest takes an effect slot (0 to 18), looks
 * its sound file up in the effect table and plays it centred at the effects volume when digital sound and sound effects
 * are on. The simulation only records the slot; the host (ui/effectSound.js) knows the settings and the audio output,
 * and plays the requests after each tick.
 *
 * Original owners: game/runtime/SoundEffectRequest.c (SoundEffectRequest) and its callers in game/building/Demolition.c,
 * game/building/Fire.c, game/religion/GodCurses.c and game/ui/CityMessagePublish.c.
 */

/** Effect slots of the native table (SoundEffectRequestSlotCount). */
export const EFFECT_SOUND_SLOTS = 19;
/** Requests kept for the host between two flushes (a headless run never flushes; the oldest are dropped). */
const MAX_PENDING_REQUESTS = 64;

/**
 * Records a sound effect request (native SoundEffectRequest); a slot outside the table is ignored like the native code.
 * @param {Object} state city state; the slot lands in state.effectSoundRequests
 * @param {number} slot effect slot
 * @returns {void}
 */
export function requestEffectSound(state, slot) {
  if (!Number.isInteger(slot) || slot < 0 || slot >= EFFECT_SOUND_SLOTS) return;
  const queue = (state.effectSoundRequests ??= []);
  queue.push(slot);
  if (queue.length > MAX_PENDING_REQUESTS) queue.shift();
}

/**
 * Takes the recorded sound effect requests, oldest first, and empties the queue.
 * @param {Object} state city state
 * @returns {number[]} the effect slots
 */
export function takeEffectSoundRequests(state) {
  const queue = state.effectSoundRequests ?? [];
  state.effectSoundRequests = [];
  return queue;
}
