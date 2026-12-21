/**
 * Map sweep of the river of blood (native MapSweepHasPassed and MapSweepMatchesTile in game/map/SurfaceQueries.c).
 * The sweep is a front that runs across the map by columns while the sweep countdown runs down from the saved total;
 * the water, floodplain and marsh image passes take their blood groups behind the front.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { surfaceBoundsOf } from "./surfaceBounds.js";

/**
 * Reads the map sweep of a city state: the countdown and the start value (the saved sweep total).
 * @param {{sweepCountdown?: number, sweepTotal?: number} | null | undefined} state city state
 * @returns {{countdown: number, start: number}} the sweep of the river of blood
 */
export function sweepOfState(state) {
  return { countdown: state?.sweepCountdown ?? 0, start: state?.sweepTotal ?? 0 };
}

/**
 * Tells whether the sweep has passed a column (native MapSweepHasPassed): the tiles right of the front run blood.
 * @param {{countdown: number, start: number} | null | undefined} sweep the map sweep
 * @param {number} column map column
 * @returns {boolean} true when the column lies behind the sweep front
 */
export function sweepHasPassed(sweep, column) {
  return !!sweep && sweep.countdown > 0 && MAP_SIDE - column < Math.trunc((sweep.start - sweep.countdown) / 2);
}

/**
 * Tells whether the sweep front stands on a column (native MapSweepMatchesTile, called with the block's left column).
 * @param {{countdown: number, start: number} | null | undefined} sweep the map sweep
 * @param {number} column map column
 * @returns {boolean} true when the front is on the column
 */
export function sweepMatchesColumn(sweep, column) {
  return !!sweep && sweep.countdown > 0 && Math.trunc((sweep.start - sweep.countdown) / 2) === MAP_SIDE - column;
}

/**
 * Left column of the 3x3 block that a Set*Image call rewrites around a centre (native left = x - 1, clamped to 0, in
 * map columns); the sweep tests of the whole block use it.
 * @param {object} grids the city grids (their surface bounds give the map origin)
 * @param {number} x grid column of the centre
 * @returns {number} map column of the block's left edge
 */
export function blockLeftColumn(grids, x) {
  const bounds = surfaceBoundsOf(grids);
  return Math.max(0, x - 1 - (bounds.whole ? 0 : bounds.left));
}
