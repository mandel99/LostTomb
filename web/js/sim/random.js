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
 * Remembers the previous 7-bit value in the pool and shifts both seeds, without deriving the values (native
 * EventRandomRememberShift, the first half of an advance).
 * @param {{values: Object, pool: number[], poolIndex: number}} generator the generator
 * @returns {void}
 */
export function rememberRandomShift(generator) {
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
}

/**
 * Advances the generator once: remembers the previous 7-bit value, shifts both seeds and derives the values.
 * @param {{values: Object, pool: number[], poolIndex: number}} generator the generator
 * @returns {Object} the values object
 */
export function advanceRandom(generator) {
  const { values } = generator;
  rememberRandomShift(generator);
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

/** The two seeds of the game generator when the program starts (ApplicationWindowInitialize). */
export const PROGRAM_SEEDS = Object.freeze({ first: 1415935623, second: 1919161955 });

/**
 * Creates the game generator of a program that has just started: its start seeds, and the pool that the first game state
 * setup fills (GameMain calls GameStateInitialize).
 * @returns {{values: Object, pool: number[], poolIndex: number, advance: () => Object}} the generator
 */
export function createProgramGenerator() {
  const generator = createRandomGenerator(PROGRAM_SEEDS.first, PROGRAM_SEEDS.second);
  fillRandomPool(generator);
  return generator;
}

/**
 * Gives the generator of a game that was just read what the running program holds. The original has one generator for the
 * whole run: a game file brings only the two seeds, while the pool, its place and the last drawn values stay those of the
 * game before, or of the program start. A new game on a map fills the pool from the seeds the program has before the map
 * brings its own (GameStateInitialize in ScenarioNewGameSetup).
 * @param {{values: Object, pool: number[], poolIndex: number}} generator generator with the seeds of the game file
 * @param {{values: Object, pool: number[], poolIndex: number}} program the generator the program held until now
 * @param {{newGame?: boolean}} [options] newGame: the game starts from a map
 * @returns {void}
 */
export function adoptProgramGenerator(generator, program, { newGame = false } = {}) {
  const { seed1, seed2 } = generator.values;
  Object.assign(generator.values, program.values);
  generator.pool = program.pool.slice();
  generator.poolIndex = program.poolIndex;
  if (newGame) fillRandomPool(generator);
  generator.values.seed1 = seed1;
  generator.values.seed2 = seed2;
}

/** Multiplier of the C runtime rand generator (CrtRandomNext). */
const CRT_MULTIPLIER = 214013;
/** Increment of the C runtime rand generator (CrtRandomNext). */
const CRT_INCREMENT = 2531011;
/** Shift that exposes the high bits of the CRT seed (CrtRandomNext). */
const CRT_OUTPUT_SHIFT = 16;
/** Mask of the 15-bit CRT output (CrtRandomNext). */
const CRT_OUTPUT_MASK = 32767;

/**
 * Creates the C runtime rand state (game/core/CrtRandom.c): a single 32-bit seed. The mission seeds it at start.
 * @param {number} [seed=0] initial seed
 * @returns {{seed: number}} the state
 */
export function createCrtRandom(seed = 0) {
  return { seed: seed >>> 0 };
}

/**
 * Reseeds the C runtime rand state (CrtRandomSeed).
 * @param {{seed: number}} random the state
 * @param {number} seed new seed
 * @returns {void}
 */
export function crtRandomSeed(random, seed) {
  random.seed = seed >>> 0;
}

/**
 * Next 15-bit value of the C runtime rand generator (CrtRandomNext): seed = seed * 214013 + 2531011 (mod 2^32),
 * then bits 16 to 30 of the seed.
 * @param {{seed: number}} random the state, updated in place
 * @returns {number} value from 0 to 32767
 */
export function crtRandomNext(random) {
  random.seed = (Math.imul(random.seed, CRT_MULTIPLIER) + CRT_INCREMENT) >>> 0;
  return (random.seed >>> CRT_OUTPUT_SHIFT) & CRT_OUTPUT_MASK;
}
