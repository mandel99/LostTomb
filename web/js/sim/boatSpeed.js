/**
 * Boat speed cadence of the sea walkers: how many speed units a boat moves on each tick, following the paced
 * schedule of the native WalkerUpdateBoatSpeed (game/walker/NavigationLive2.c). A boat sails fast for a number of
 * calls, rests, then sails at a slower pace; the fast run applies after marchTilesMoved reaches the type's
 * fastRunTileLimit. The result is a speed in units for the caller's progress along the tile, or 0 when the boat
 * makes no move call this tick.
 * Original owner: game/walker/NavigationLive2.c (WalkerUpdateBoatSpeed, Tick, AdjustByPercentage of the slow pace).
 */
import { adjustByPercentage } from "./percentage.js";

/** Speed multiplier of the fast pace (the native doubled speed). */
const FAST_MULTIPLIER = 2;
/** Upper bound of a fast-pace speed unit (native clamp to 18). */
const FAST_CAP = 18;
/** Slow pace in percent of the type speed (native AdjustByPercentage 40). */
const SLOW_PERCENT = 40;
/** Ticks of the rest and of the slow pace (native 200). */
const PACE_TICKS = 200;

/** Pace phases of a boat (native movementPhase): fast or timed, slow, rest. */
export const BoatPhase = Object.freeze({ fast: 0, slow: 1, rest: 2 });

/**
 * Counts one pace tick: increments the walker's pace counter and returns the new count (native Tick).
 * @param {{paceTicks?: number}} walker boat walker record (paceTicks is updated)
 * @returns {number} the pace count after this tick
 */
function countPaceTick(walker) {
  walker.paceTicks = (walker.paceTicks ?? 0) + 1;
  return walker.paceTicks;
}

/**
 * Speed units of one boat tick (native WalkerUpdateBoatSpeed). The timed fast run counts the tiles moved in the
 * current direction and stops the timed schedule at the type's activeMoveCallLimit.
 * @param {Object} walker boat walker record (movementPhase, paceTicks, direction, previousDirection, marchTilesMoved,
 *   shipLandingX, shipLandingY, x, y are updated)
 * @param {{speed: number, fastRunTileLimit: number, activeMoveCallLimit: number}} model walker type columns
 * @param {boolean} timed true for the paced schedule, false for the fast pace only
 * @returns {number} speed units moved this tick, or 0 when the boat makes no move call
 */
export function boatSpeedTick(walker, model, timed) {
  const phase = walker.movementPhase ?? BoatPhase.fast;
  if (phase === BoatPhase.rest) {
    if (countPaceTick(walker) >= PACE_TICKS) {
      walker.paceTicks = 0;
      walker.movementPhase = BoatPhase.slow;
    }
    return 0;
  }
  if (phase === BoatPhase.slow) {
    if (countPaceTick(walker) >= PACE_TICKS) {
      walker.paceTicks = 0;
      walker.movementPhase = BoatPhase.fast;
    }
    return adjustByPercentage(model.speed, SLOW_PERCENT);
  }
  if (timed) {
    if (countPaceTick(walker) >= model.activeMoveCallLimit) {
      walker.paceTicks = 0;
      walker.movementPhase = BoatPhase.rest;
      return 0;
    }
    if (walker.previousDirection !== walker.direction) walker.marchTilesMoved = 0;
    if (walker.x !== walker.shipLandingX || walker.y !== walker.shipLandingY) {
      walker.shipLandingX = walker.x;
      walker.shipLandingY = walker.y;
      walker.marchTilesMoved = (walker.marchTilesMoved ?? 0) + 1;
    }
    if ((walker.marchTilesMoved ?? 0) >= model.fastRunTileLimit) return model.speed;
  }
  return Math.min(model.speed * FAST_MULTIPLIER, FAST_CAP);
}
