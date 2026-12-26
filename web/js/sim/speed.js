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

/** Ticks per second at full speed. The original has no limit there and runs as fast as the computer allows. */
export const FULL_SPEED_TICKS_PER_SECOND = 60;
/** Length of a frame at full speed, on which the tick intervals of all speeds are counted. */
const FRAME_MS = 1000 / FULL_SPEED_TICKS_PER_SECOND;
/** How much earlier than its due time a tick may run, so that the jitter of the frame clock skips no frame. */
const FRAME_JITTER_MS = 2;
/** Most simulation ticks run for one browser frame, so that a slow computer still shows frames; the rest is dropped. */
export const MAX_TICKS_PER_FRAME = 8;
/** Longest time the ticks of one frame may make up for; a slow game speed fits only one tick in it. */
const MAX_CATCH_UP_MS = MAX_TICKS_PER_FRAME * FRAME_MS;
/** Time after which a frame starts no further tick, so that slow ticks do not make the frames slower and slower. */
export const TICK_BUDGET_MS = 32;

/**
 * Milliseconds between two ticks on the screen: the native gate is asked once per frame, so its interval lasts until the
 * next frame. The frames of a sixtieth of a second are counted whatever the display and the drawing time really give.
 * @param {number} gameSpeed settings.gameSpeed
 * @returns {number} a whole number of frames in milliseconds, or Infinity when the speed level is paused
 */
export function tickRhythm(gameSpeed) {
  return Math.ceil(msPerTick(gameSpeed) / FRAME_MS) * FRAME_MS;
}

/**
 * Simulation ticks to run in a browser frame. The original runs at most one tick per frame, which ties the game speed to
 * the drawing time: a zoomed-out view, which takes longer to draw, would slow the city down. Here a slow frame makes up
 * for the ticks it missed, and the due times keep their own rhythm on every display. A longer stall is dropped.
 * @param {{lastTickMs:number, nowMs:number, gameSpeed:number}} clock due time of the last tick, now, and the speed setting
 * @returns {{count:number, lastTickMs:number}} ticks to run (0 to MAX_TICKS_PER_FRAME) and the new due time of the last tick
 */
export function ticksDue({ lastTickMs, nowMs, gameSpeed }) {
  const rhythm = tickRhythm(gameSpeed);
  if (rhythm === Infinity) return { count: 0, lastTickMs };
  const elapsed = nowMs - lastTickMs;
  // The clock went back: the native gate counts that as a long elapsed time.
  if (elapsed < -FRAME_JITTER_MS) return { count: 1, lastTickMs: nowMs };
  const missed = Math.floor((elapsed + FRAME_JITTER_MS) / rhythm);
  const most = Math.ceil(MAX_CATCH_UP_MS / rhythm);
  if (missed > most) return { count: most, lastTickMs: nowMs };
  return { count: missed, lastTickMs: lastTickMs + missed * rhythm };
}

/**
 * Time of the last tick while the city stands still but its clock goes on (the view scrolls): at most one tick is due
 * afterwards, as in the original.
 * @param {{lastTickMs:number, nowMs:number, gameSpeed:number}} clock due time of the last tick, now, and the speed setting
 * @returns {number} the new due time of the last tick
 */
export function holdTicks({ lastTickMs, nowMs, gameSpeed }) {
  return Math.max(lastTickMs, nowMs - tickRhythm(gameSpeed));
}
