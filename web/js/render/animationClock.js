/**
 * Real-time clock of the building animations. Native: GameFrameLive reads timeGetTime (milliseconds) on every frame of
 * the main loop and AnimationFrameStateUpdate marks slot n due once ANIMATION_STAGGER_TICKS * n milliseconds have passed
 * since its last update, so building animation speed does not depend on the game speed setting. The native loop is not
 * throttled (no sleep or frame limit in the C), so it checks the clock far more often than a 60 Hz browser frame; this
 * module checks each millisecond between two browser frames to give the same slot rates.
 */
import { advanceAnimationSlots, ANIMATION_SLOT_COUNT } from "./cityRenderer.js";

/** Longest span in milliseconds that is replayed after a stalled frame; older time is dropped. */
export const MAX_CATCH_UP_MS = 250;
/** Most animation passes drawn for one browser frame. */
export const MAX_PASSES_PER_FRAME = 4;

/**
 * Replays the animation clock from the previous frame to now in one-millisecond steps and counts how often each slot
 * became due. Slot 0 (no stagger) is due on every check; it counts once per frame, like one native frame.
 * @param {{lastUpdateTick: Uint32Array, updateDue: Uint8Array}} state slot state of AnimationFrameState, changed in place
 * @param {number|null} previousMs clock reading of the previous frame, or null for the first frame
 * @param {number} nowMs clock reading of this frame in whole milliseconds
 * @returns {Uint8Array} due count per slot for this frame (capped at 255)
 */
export function countSlotDue(state, previousMs, nowMs) {
  const counts = new Uint8Array(ANIMATION_SLOT_COUNT);
  const now = nowMs >>> 0;
  const first = previousMs === null ? now : Math.max((previousMs >>> 0) + 1, now - MAX_CATCH_UP_MS) >>> 0;
  for (let tick = first; tick <= now; tick++) {
    advanceAnimationSlots(state, tick);
    for (let slot = 0; slot < ANIMATION_SLOT_COUNT; slot++) {
      if (state.updateDue[slot] === 1 && counts[slot] < 255) counts[slot]++;
    }
  }
  counts[0] = Math.min(counts[0], 1);
  return counts;
}

/**
 * Number of animation passes for a frame: the largest due count of any slot, limited to MAX_PASSES_PER_FRAME.
 * @param {Uint8Array} counts due count per slot from countSlotDue
 * @returns {number} passes to run (0 when no slot above zero was due)
 */
export function passesFor(counts) {
  let most = 0;
  for (let slot = 1; slot < counts.length; slot++) if (counts[slot] > most) most = counts[slot];
  return Math.min(most, MAX_PASSES_PER_FRAME);
}
