/**
 * Real-time clock of the building animations and of the water. Native: GameFrameLive reads timeGetTime (milliseconds) on
 * every frame of the main loop and AnimationFrameStateUpdate marks slot n due once ANIMATION_STAGGER_TICKS * n milliseconds
 * have passed since its last update; CityRender steps the water once more than WATER_STEP_MS milliseconds have passed
 * since its last step. Neither depends on the game speed setting or on the simulation ticks. The native loop is not
 * throttled (no sleep or frame limit in the C), so it checks the clock far more often than a 60 Hz browser frame; this
 * module checks each millisecond between two browser frames to give the same rates.
 */
import { advanceAnimationSlots, ANIMATION_SLOT_COUNT } from "./cityRenderer.js";

/** Longest span in milliseconds that is replayed after a stalled frame; older time is dropped. */
export const MAX_CATCH_UP_MS = 250;
/** Most animation passes drawn for one browser frame. */
export const MAX_PASSES_PER_FRAME = 4;
/** The water steps once more than this many milliseconds have passed since its last step (native CityRender). */
export const WATER_STEP_MS = 60;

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
 * Tells whether the water steps on this frame (native CityRender: the ground pass moves every water tile in view one
 * picture on when more than WATER_STEP_MS milliseconds have passed since the last step, or when the clock went
 * backwards, and the step records the clock). The clock is replayed in one-millisecond steps like the slots; one frame
 * steps the water once at most, as one native frame does.
 * @param {{lastStepMs: number}} state clock reading of the last water step, changed in place
 * @param {number|null} previousMs clock reading of the previous frame, or null for the first frame
 * @param {number} nowMs clock reading of this frame in whole milliseconds
 * @returns {boolean} true when the water steps on this frame
 */
export function waterStepDue(state, previousMs, nowMs) {
  const now = nowMs >>> 0;
  const first = previousMs === null ? now : Math.max((previousMs >>> 0) + 1, now - MAX_CATCH_UP_MS) >>> 0;
  let due = false;
  for (let tick = first; tick <= now; tick++) {
    const elapsed = (tick - state.lastStepMs) | 0;
    if (elapsed < 0 || elapsed > WATER_STEP_MS) {
      state.lastStepMs = tick;
      due = true;
    }
  }
  return due;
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
