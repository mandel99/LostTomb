/**
 * Clock of the animated pictures of the empire map: tells how often the speed slot of an animation came due since the
 * last browser frame (AnimationFrameStateUpdate, run by the original on every frame of its main loop).
 */
import { countSlotDue } from "../../render/animationClock.js";
import { ANIMATION_SLOT_COUNT } from "../../render/cityRenderer.js";

/** Slot state of one window, read once per browser frame. */
export class SpriteClock {
  #slots = { lastUpdateTick: new Uint32Array(ANIMATION_SLOT_COUNT), updateDue: new Uint8Array(ANIMATION_SLOT_COUNT) };
  #previous = null;

  /**
   * Counts the due updates of each speed slot since the last call.
   * @param {number} nowMs clock reading in milliseconds
   * @returns {Uint8Array} due count per slot
   */
  advance(nowMs) {
    const now = Math.floor(nowMs) >>> 0;
    const counts = countSlotDue(this.#slots, this.#previous, now);
    this.#previous = now;
    return counts;
  }
}
