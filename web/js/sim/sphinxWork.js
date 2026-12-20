/**
 * Sphinx work spots: how many carpenters and masons the sphinx has and how far each trade has got through the current
 * stage. Original owner: game/building/SphinxQueries.c (SphinxGetWorkPercentages).
 */

/** Number of work spots of the sphinx (native SphinxWorkSpotCount). */
export const SPHINX_WORK_SPOT_COUNT = 22;

/** Walker types of the sphinx work spots (walker/WalkerTypeIds.h). */
export const SphinxWalkerType = Object.freeze({ carpenter: 79, stoneMason: 81 });

/**
 * Counts the sphinx work spots per trade and the share of each trade whose spots are past the current stage.
 * A spot whose stage is below the current stage counts as done; any other walker type counts as a mason.
 * A trade with no spots reports 0 percent (the native code divides by the count).
 * @param {ReadonlyArray<{stage: number, walkerType: number}>} spots work spots of the sphinx
 * @param {number} currentStage stage the sphinx is building
 * @returns {{carpenters: number, carpentersDone: number, masons: number, masonsDone: number,
 *   carpenterPercent: number, masonPercent: number}} counts and whole-number percentages
 */
export function sphinxWorkPercentages(spots, currentStage) {
  const result = { carpenters: 0, carpentersDone: 0, masons: 0, masonsDone: 0, carpenterPercent: 0, masonPercent: 0 };
  for (const spot of spots.slice(0, SPHINX_WORK_SPOT_COUNT)) {
    const done = spot.stage < currentStage;
    if (spot.walkerType === SphinxWalkerType.carpenter) {
      result.carpenters += 1;
      if (done) result.carpentersDone += 1;
    } else {
      result.masons += 1;
      if (done) result.masonsDone += 1;
    }
  }
  result.carpenterPercent = result.carpenters > 0 ? Math.floor((result.carpentersDone * 100) / result.carpenters) : 0;
  result.masonPercent = result.masons > 0 ? Math.floor((result.masonsDone * 100) / result.masons) : 0;
  return result;
}
