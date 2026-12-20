/**
 * The city random generator (game/runtime/RandomGenerator.c): two 31-bit shift-register seeds, the values
 * derived from them after each advance, and the pool of the last hundred 7-bit values.
 */

/** Number of remembered 7-bit values (RandomPoolLength). */
export const RANDOM_POOL_LENGTH = 100;
/** Distance of the second feedback tap (RandomFeedbackShift). */
const FEEDBACK_SHIFT = 4;
/** Bit set at the top of a seed when its feedback is one (bit 30). */
const FEEDBACK_TOP_BIT = 1073741824;
/** Shifts made by one advance. */
const SHIFTS_PER_ADVANCE = 31;
/** Low-bit masks of the derived values. */
const MASK_3_BIT = 7;
const MASK_7_BIT = 127;
const MASK_15_BIT = 32767;

/**
 * Creates the generator from the two seeds kept in the save game.
 * @param {number} seed1 first seed
 * @param {number} seed2 second seed
 * @returns {{values: Object, pool: number[], poolIndex: number, advance: () => Object}} the generator
 */
export function createRandomGenerator(seed1, seed2) {
  const values = {
    random2_15Bit: 0, random2_7Bit: 0, random2_3Bit: 0,
    random1_15Bit: 0, random1_7Bit: 0, random1_3Bit: 0,
    seed3: 0, seed2: seed2 >>> 0, seed1: seed1 >>> 0,
  };
  const generator = {
    values,
    pool: new Array(RANDOM_POOL_LENGTH).fill(0),
    poolIndex: 0,
    /** Advances both seeds by 31 shifts and returns the refreshed values (RandomGeneratorAdvance). */
    advance: () => advanceRandom(generator),
  };
  return generator;
}

/**
 * Advances the generator once: remembers the previous 7-bit value, shifts both seeds and derives the values.
 * @param {{values: Object, pool: number[], poolIndex: number}} generator the generator
 * @returns {Object} the values object
 */
export function advanceRandom(generator) {
  const { values } = generator;
  generator.pool[generator.poolIndex] = values.random1_7Bit;
  generator.poolIndex = (generator.poolIndex + 1) % RANDOM_POOL_LENGTH;
  for (let shift = 0; shift < SHIFTS_PER_ADVANCE; shift++) {
    const feedback1 = ((values.seed1 >>> FEEDBACK_SHIFT) ^ values.seed1) & 1;
    const feedback2 = ((values.seed2 >>> FEEDBACK_SHIFT) ^ values.seed2) & 1;
    values.seed1 >>>= 1;
    values.seed2 >>>= 1;
    if (feedback1) values.seed1 = (values.seed1 | FEEDBACK_TOP_BIT) >>> 0;
    if (feedback2) values.seed2 = (values.seed2 | FEEDBACK_TOP_BIT) >>> 0;
  }
  values.random1_15Bit = values.seed1 & MASK_15_BIT;
  values.random1_7Bit = values.seed1 & MASK_7_BIT;
  values.random1_3Bit = values.seed1 & MASK_3_BIT;
  values.random2_15Bit = values.seed2 & MASK_15_BIT;
  values.random2_7Bit = values.seed2 & MASK_7_BIT;
  values.random2_3Bit = values.seed2 & MASK_3_BIT;
  return values;
}

/**
 * Fills the pool with a hundred fresh values (RandomGeneratorFillPool).
 * @param {{values: Object, pool: number[], poolIndex: number}} generator the generator
 * @returns {void}
 */
export function fillRandomPool(generator) {
  generator.poolIndex = 0;
  for (let item = 0; item < RANDOM_POOL_LENGTH; item++) advanceRandom(generator);
}
