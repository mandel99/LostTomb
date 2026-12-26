/**
 * The death frames of the walkers: every dying walker shows the same row of frames of its corpse group, stepped by its wait
 * counter (native walkerCorpseOffsets, WindowsSimulation.c). The counter stops at 127 (WalkerWaitTick), so the index stays
 * inside the table.
 */

/** Frame of each two wait ticks. */
const CORPSE_FRAMES = Object.freeze([
  0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
  5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
  6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
]);

/**
 * Death frame of a dying walker.
 * @param {number | undefined} waitTicks wait counter of the walker
 * @returns {number} the frame in its corpse group, 0 to 6
 */
export function corpseFrame(waitTicks) {
  return CORPSE_FRAMES[Math.trunc((waitTicks ?? 0) / 2) & (CORPSE_FRAMES.length - 1)];
}
