/**
 * Integer percentage helpers shared by the finance and rating ports, with the 32-bit wrap of the native code.
 * Original owners: game/core/PercentageAdjust.c (AdjustByPercentage) and game/core/PercentageScale.c
 * (ScaleValueToPercent).
 */

/** Status returned when a percentage scale would overflow a 32-bit signed quotient (PercentageScaleSignedDivideOverflow). */
export const PERCENTAGE_SCALE_OK = 0;
export const PERCENTAGE_SCALE_OVERFLOW = 1;

/** Largest and smallest 32-bit signed integers. */
const INT32_MAX = 2147483647;
const INT32_MIN = -2147483648;

/**
 * Takes `value` percent of `percentage` in native 32-bit arithmetic: the product wraps to int32, then divides by 100 toward zero.
 * @param {number} value signed 32-bit value
 * @param {number} percentage signed 32-bit percentage
 * @returns {number} the int32 result
 */
export function adjustByPercentage(value, percentage) {
  const product = Math.imul(value | 0, percentage | 0);
  return Math.trunc(product / 100) | 0;
}

/**
 * Computes value * 100 / denominator as ScaleValueToPercent does. A zero denominator yields 0.
 * @param {number} value signed 32-bit numerator
 * @param {number} denominator signed 32-bit denominator
 * @returns {{status:number, value:number}} status PERCENTAGE_SCALE_OK with the quotient, or the overflow status
 */
export function scaleValueToPercent(value, denominator) {
  if ((denominator | 0) === 0) return { status: PERCENTAGE_SCALE_OK, value: 0 };
  const product = (value >>> 0) * 100 >>> 0;
  const signed = product > INT32_MAX ? product - 4294967296 : product;
  const quotient = Math.trunc(signed / (denominator | 0));
  if (quotient < INT32_MIN || quotient > INT32_MAX) return { status: PERCENTAGE_SCALE_OVERFLOW, value: 0 };
  return { status: PERCENTAGE_SCALE_OK, value: quotient };
}

/**
 * Converts an unsigned 32-bit bit pattern to its signed value (SignedDword).
 * @param {number} bits unsigned 32-bit value
 * @returns {number} the signed 32-bit value
 */
export function signedDword(bits) {
  return bits | 0;
}
