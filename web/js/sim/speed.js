/**
 * Game speed setting to the tick interval, as in the native GameTickGate.
 * Original owner: game/runtime/GameTickGate.c (GameTickGatePoll) with the delay table of
 * game/platform/WindowsMissionRuntime.c (tickSpeedDelays).
 * The setting is settings.gameSpeed (see web/js/ui/optionsDialogs.js); 100 is the fastest level.
 */

/** Number of speed levels with a delay; a higher index means a slower game or a paused one. */
export const GAME_SPEED_LEVEL_COUNT = 10;
/** Delay in milliseconds for each speed level (speedDelayTicks in the native gate). */
export const GAME_SPEED_DELAYS_MS = Object.freeze([0, 20, 35, 55, 80, 110, 160, 240, 350, 500]);
/** Padding added to the delay before a tick is due (GameTickThresholdPadding). */
export const GAME_TICK_THRESHOLD_PADDING = 2;
/** Elapsed time reported when the clock went backwards (GameTickReadyInterval). */
export const GAME_TICK_READY_INTERVAL_MS = 10000;

/**
 * Speed level index for a game speed setting: (100 - gameSpeed) / 10, truncated toward zero as in C.
 * @param {number} gameSpeed settings.gameSpeed
 * @returns {number} speed index; negative for speeds above 100
 */
export function speedIndex(gameSpeed) {
  return Math.trunc((100 - gameSpeed) / 10);
}

/**
 * Milliseconds between two simulation ticks for a game speed setting.
 * @param {number} gameSpeed settings.gameSpeed
 * @returns {number} interval in milliseconds, or Infinity when the speed level is paused
 */
export function msPerTick(gameSpeed) {
  const index = speedIndex(gameSpeed);
  if (index >= GAME_SPEED_LEVEL_COUNT) return Infinity;
  return GAME_SPEED_DELAYS_MS[Math.max(index, 0)] + GAME_TICK_THRESHOLD_PADDING;
}

/**
 * Whether a simulation tick is due, given the time of the last tick (GameTickGatePoll). Not in this function: the pause flag, the window tick
 * suppression and the tick blockers of the native gate; the caller applies those.
 * @param {{lastTickMs:number, nowMs:number, gameSpeed:number}} clock clock readings and the speed setting
 * @returns {boolean} true when at least msPerTick milliseconds have passed
 */
export function isTickDue({ lastTickMs, nowMs, gameSpeed }) {
  const interval = msPerTick(gameSpeed);
  if (interval === Infinity) return false;
  let elapsed = nowMs - lastTickMs;
  if (elapsed < 0) elapsed = GAME_TICK_READY_INTERVAL_MS;
  return elapsed >= interval;
}
