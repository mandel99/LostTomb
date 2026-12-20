/**
 * Little-endian bit reader for Bink bitstreams.
 *
 * Bits are consumed least-significant first within each byte, matching the
 * original runtime. Values are returned as unsigned 32-bit numbers.
 */

/** Largest number of bits a single read may request. */
const MAX_READ_BITS = 32;
/** Bits in one byte. */
const BITS_PER_BYTE = 8;
/** Bit-within-byte mask (log2 of 8). */
const BYTE_BIT_MASK = 7;
/** Alignment unit, in bits, used by Bink bitstream sections. */
const ALIGN_BITS = 32;

/** Reads bits from a byte array, least-significant bit first. */
export class BitReaderLE {
  /**
   * @param {Uint8Array} data Bytes to read from.
   */
  constructor(data) {
    if (!data) {
      throw new TypeError("BitReaderLE requires a byte array.");
    }
    /** @type {Uint8Array} */
    this.data = data;
    /** @type {number} Absolute read position in bits. */
    this.bitPosition = 0;
  }

  /** @returns {number} Bits left to read. */
  get bitsRemaining() {
    return this.data.length * BITS_PER_BYTE - this.bitPosition;
  }

  /** @returns {number} Bits consumed so far. */
  get bitsRead() {
    return this.bitPosition;
  }

  /** @returns {boolean} The next bit as a boolean. */
  readBit() {
    return this.readBits(1) !== 0;
  }

  /**
   * Reads `count` bits (0..32) as an unsigned value.
   * @param {number} count Number of bits.
   * @returns {number} Unsigned value; the first bit read is the least significant.
   */
  readBits(count) {
    if (count < 0 || count > MAX_READ_BITS) {
      throw new RangeError("Bit count out of range.");
    }
    if (this.bitsRemaining < count) {
      throw new Error("Not enough bits remaining.");
    }

    let value = 0;
    for (let i = 0; i < count; i++) {
      const absoluteBit = this.bitPosition + i;
      const bit = (this.data[absoluteBit >> 3] >> (absoluteBit & BYTE_BIT_MASK)) & 1;
      value |= bit << i;
    }

    this.bitPosition += count;
    return value >>> 0;
  }

  /**
   * Skips `count` bits without reading them.
   * @param {number} count Bits to skip.
   */
  skipBits(count) {
    if (count < 0 || this.bitsRemaining < count) {
      throw new RangeError("Skip count out of range.");
    }
    this.bitPosition += count;
  }

  /** Advances to the next 32-bit boundary (no-op when already aligned). */
  align32() {
    const padding = (-this.bitPosition) & (ALIGN_BITS - 1);
    if (padding !== 0) {
      this.skipBits(padding);
    }
  }
}
