/**
 * Truncated products of an integer and two binary64 scales at x87 extended precision (native X87I32MultiplyPair of
 * game/core/X87Numeric.c: fild, fmul by the first scale, fmul by the second, fstp to 80 bits, then truncation). Each
 * multiply rounds its exact result to a 64-bit significand, round to nearest even, so a product that is a hair under
 * an integer in binary64 can still truncate to the lower integer natively.
 */

/**
 * Splits a finite double into an exact integer significand and a binary exponent (value = m * 2^e, m >= 0).
 * @param {number} value finite double
 * @returns {{m: bigint, e: number, negative: boolean}} the exact decomposition
 */
function decompose(value) {
  const view = new DataView(new ArrayBuffer(8));
  view.setFloat64(0, value);
  const hi = view.getUint32(0);
  const lo = view.getUint32(4);
  const expBits = (hi >>> 20) % 2048;
  let m = (BigInt(hi % 1048576) << 32n) + BigInt(lo);
  let e;
  if (expBits === 0) {
    e = -1074;
  } else {
    m += 4503599627370496n;
    e = expBits - 1075;
  }
  return { m, e, negative: hi >>> 31 === 1 };
}

/**
 * Rounds an exact binary value to a 64-bit significand, round to nearest even (x87 precision control).
 * @param {bigint} m significand, zero or more
 * @param {number} e binary exponent
 * @returns {{m: bigint, e: number}} the rounded value
 */
function roundTo64(m, e) {
  const bits = m.toString(2).length;
  if (bits <= 64) return { m, e };
  const shift = BigInt(bits - 64);
  let q = m >> shift;
  const rem = m - (q << shift);
  const half = 1n << (shift - 1n);
  if (rem > half || (rem === half && (q & 1n) === 1n)) q += 1n;
  return { m: q, e: e + Number(shift) };
}

/**
 * Multiplies an exact value by a double with x87 rounding after the multiply.
 * @param {{m: bigint, e: number}} value exact value so far
 * @param {number} factor binary64 factor
 * @returns {{m: bigint, e: number}} the rounded product
 */
function multiply(value, factor) {
  const f = decompose(factor);
  return roundTo64(value.m * f.m, value.e + f.e);
}

/** Spare quotient bits that keep the division exact enough to round to a 64-bit significand. */
const QUOTIENT_SPARE_BITS = 130n;

/**
 * Computes trunc(round64(round64(numerator / denominator) * multiplier)) like the native X87I32RatioMultiply.
 * @param {number} numerator integer numerator
 * @param {number} denominator integer denominator, not 0
 * @param {number} multiplier integer factor
 * @returns {number} the truncated value
 */
export function x87RatioMultiply(numerator, denominator, multiplier) {
  const negative = (numerator < 0) !== (denominator < 0) !== (multiplier < 0);
  const top = BigInt(Math.abs(numerator)) << QUOTIENT_SPARE_BITS;
  const bottom = BigInt(Math.abs(denominator));
  // A lost remainder is kept as one more low bit, so a rounding tie is told from a value just above it.
  const quotient = ((top / bottom) << 1n) + (top % bottom === 0n ? 0n : 1n);
  const product = multiply(roundTo64(quotient, -Number(QUOTIENT_SPARE_BITS) - 1), Math.abs(multiplier));
  const magnitude = product.e >= 0 ? Number(product.m << BigInt(product.e)) : Number(product.m >> BigInt(-product.e));
  return negative && magnitude !== 0 ? -magnitude : magnitude;
}

/**
 * Computes trunc(round64(round64(n * first) * second)) like the native X87I32MultiplyPair, for an integer n and two
 * binary64 scales. The result is truncated toward zero.
 * @param {number} n the integer input
 * @param {number} first first binary64 scale
 * @param {number} second second binary64 scale
 * @returns {number} the truncated integer product
 */
export function x87TruncatedProduct(n, first, second) {
  const input = decompose(Math.abs(n));
  const product = multiply(multiply({ m: input.m, e: input.e }, first), second);
  const magnitude = product.e >= 0 ? Number(product.m << BigInt(product.e)) : Number(product.m >> BigInt(-product.e));
  return n < 0 ? -magnitude : magnitude;
}
