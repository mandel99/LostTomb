/**
 * Native crops: the five crop stages the walker generation moves on (native NativeCropsAdvance). Original owner:
 * game/simulation/IndustryProduction.c (NativeCropsAdvance).
 */

/** Native crops cycle through five images (NativeCropsAdvance). */
const NATIVE_CROPS_STAGES = 5;

/**
 * Wraps a value to a signed 16-bit word.
 * @param {number} value value to wrap
 * @returns {number} the signed word
 */
function int16(value) { return ((value + 32768) & 65535) - 32768; }

/**
 * Advances the image of a native crops building one stage and writes it to the image grid (NativeCropsAdvance).
 * @param {Object} state city state; grids.images receives the image id
 * @param {number} id building id
 * @param {number | null} cropImageBase image id of stage 0 (null while the image table is not loaded: no image is written)
 * @returns {void}
 */
export function nativeCropsAdvance(state, id, cropImageBase) {
  const b = state.buildings[id];
  b.farmProgress = int16(b.farmProgress + 1);
  if (b.farmProgress >= NATIVE_CROPS_STAGES) b.farmProgress = 0;
  if (cropImageBase !== null && state.grids && state.grids.images) {
    state.grids.images[b.gridOffset] = cropImageBase + b.farmProgress;
  }
}
