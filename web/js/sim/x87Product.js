/**
 * Truncated float products of the game (native X87I32MultiplyPair and X87I32RatioMultiply of game/core/X87Numeric.c:
 * an integer load, two multiplies or a divide and a multiply, then truncation toward zero). The native process leaves
 * the precision control of its float unit at 53 bits, the default of its C runtime, so every step rounds to a binary64
 * significand and the steps are plain double operations here. The game's own saved games show it: a floodplain tile of
 * depth 30 and a meadow tile of the best image both store fertility 99, where a 64-bit significand would give 98.
 */

/**
 * Truncates toward zero as the native integer store does; a result between -1 and 1 is a plain zero.
 * @param {number} value finite value
 * @returns {number} the whole part
 */
function truncate(value) {
  const whole = Math.trunc(value);
  return whole === 0 ? 0 : whole;
}

/**
 * Computes trunc((numerator / denominator) * multiplier) like the native X87I32RatioMultiply.
 * @param {number} numerator integer numerator
 * @param {number} denominator integer denominator, not 0
 * @param {number} multiplier integer factor
 * @returns {number} the truncated value
 */
export function x87RatioMultiply(numerator, denominator, multiplier) {
  return truncate((numerator / denominator) * multiplier);
}

/**
 * Computes trunc((n * first) * second) like the native X87I32MultiplyPair, for an integer n and two binary64 scales.
 * @param {number} n the integer input
 * @param {number} first first binary64 scale
 * @param {number} second second binary64 scale
 * @returns {number} the truncated integer product
 */
export function x87TruncatedProduct(n, first, second) {
  return truncate((n * first) * second);
}
