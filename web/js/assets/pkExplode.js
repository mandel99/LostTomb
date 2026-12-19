/**
 * PKWARE DCL "explode" decompressor used by the game's compressed chunks.
 * Follows the C decoder in core/PkExplode.c, with the tables from core/PkExplodeData.c.
 * The whole input is held in memory and the whole output is kept, so back-references need no sliding window.
 */

/** Token returned by the decoder when the stream is corrupt. */
const DECODE_ERROR = 0x306;
/** Tokens above this value end the stream. */
const LAST_DATA_TOKEN = 0x304;
/** First token of the copy range; smaller tokens are literal bytes. */
const LENGTH_TOKEN_BASE = 0x100;
/** Subtracted from a copy token to get the copy length. */
const COPY_LENGTH_OFFSET = 0xfe;
/** Token that the literal path tolerates when its trailing extra bits are missing. */
const TOLERATED_TOKEN = 0x10e;
/** Marker in the 8-bit length table: the code is longer than 8 bits. */
const LONG_CODE_MARKER = 0xff;
/** Size of a table indexed by one byte. */
const BYTE_TABLE_SIZE = 0x100;
/** Size of the 8-bit distance and literal code tables. */
const DISTANCE_SYMBOL_COUNT = 0x40;
/** Number of literal symbols in the literal table. */
const LITERAL_SYMBOL_COUNT = 0x10;
/** Number of length symbols in the length table. */
const LENGTH_SYMBOL_COUNT = 0x100;
/** Bytes in the stream header: literal mode, distance bits and the first bit-buffer byte. */
const HEADER_SIZE = 5;
/** Initial capacity used when the caller does not give the expected output size. */
const DEFAULT_OUTPUT_CAPACITY = 0x4000;
/** Shared area holding the three sparse decode tables; their overlap is intentional (see fillTable). */
const CODE_AREA_SIZE = 0x400;
/** Offset of the length table indexed by four bits inside the shared area. */
const LENGTH_CODE4_BASE = 0x000;
/** Offset of the length table indexed by six bits inside the shared area. */
const LENGTH_CODE6_BASE = 0x100;
/** Entries of the six-bit length table. */
const LENGTH_CODE6_SIZE = 0x80;
/** Offset of the direct literal table inside the shared area. */
const LITERAL_DIRECT_BASE = 0x180;
/** Bit lengths removed from a long length code before its sparse table is filled. */
const LENGTH_SHORT_BITS = 9;
const LENGTH_CODE_BITS_EXTRA = 8;
const LENGTH_CODE6_BITS_EXTRA = 6;
const LENGTH_CODE4_BITS_EXTRA = 4;
/** Bit masks used by the length code lookup. */
const SIX_BIT_MASK = 0x3f;
const BYTE_MASK = 0xff;
const SEVEN_BIT_MASK = 0x7f;
const TWO_BIT_MASK = 0x03;

/** PKWARE distance bits table (64 entries). */
const DISTANCE_BITS = Uint8Array.of(
  2, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6,
  6, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
  7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
);

/** PKWARE distance codes table (64 entries). */
const DISTANCE_CODES = Uint8Array.of(
  3, 13, 5, 25, 9, 17, 1, 62, 30, 46, 14, 54, 22, 38, 6, 58,
  26, 42, 10, 50, 18, 34, 66, 2, 124, 60, 92, 28, 108, 44, 76, 12,
  116, 52, 84, 20, 100, 36, 68, 4, 120, 56, 88, 24, 104, 40, 72, 8,
  240, 112, 176, 48, 208, 80, 144, 16, 224, 96, 160, 32, 192, 64, 128, 0,
);

/** PKWARE literal extra table (16 entries). */
const LITERAL_EXTRA = Uint8Array.of(
  0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8,
);

/** PKWARE literal base table (16 entries). */
const LITERAL_BASE = Uint16Array.of(
  0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 14, 22, 38, 70, 134, 262,
);

/** PKWARE literal bits table (16 entries). */
const LITERAL_BITS = Uint8Array.of(
  3, 2, 3, 3, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 7, 7,
);

/** PKWARE literal codes table (16 entries). */
const LITERAL_CODES = Uint8Array.of(
  5, 3, 1, 6, 10, 2, 12, 20, 4, 24, 8, 48, 16, 32, 64, 0,
);

/** PKWARE length bits table (256 entries). */
const LENGTH_BITS = Uint8Array.of(
  11, 12, 12, 12, 12, 12, 12, 12, 12, 8, 7, 12, 12, 7, 12, 12,
  12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 13, 12, 12, 12, 12, 12,
  4, 10, 8, 12, 10, 12, 10, 8, 7, 7, 8, 9, 7, 6, 7, 8,
  7, 6, 7, 7, 7, 7, 8, 7, 7, 8, 8, 12, 11, 7, 9, 11,
  12, 6, 7, 6, 6, 5, 7, 8, 8, 6, 11, 9, 6, 7, 6, 6,
  7, 11, 6, 6, 6, 7, 9, 8, 9, 9, 11, 8, 11, 9, 12, 8,
  12, 5, 6, 6, 6, 5, 6, 6, 6, 5, 11, 7, 5, 6, 5, 5,
  6, 10, 5, 5, 5, 5, 8, 7, 8, 8, 10, 11, 11, 12, 12, 12,
  13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
  13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
  13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
  12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
  12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
  12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
  13, 12, 13, 13, 13, 12, 13, 13, 13, 12, 13, 13, 13, 13, 12, 13,
  13, 13, 12, 12, 12, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13,
);

/** PKWARE length codes table (256 entries). */
const LENGTH_CODES = Uint16Array.of(
  1168, 4064, 2016, 3040, 992, 3552, 1504, 2528, 480, 184, 98, 3808, 1760, 34, 2784, 736,
  3296, 1248, 2272, 224, 3936, 1888, 2912, 864, 3424, 1376, 4672, 2400, 352, 3680, 1632, 2656,
  15, 592, 56, 608, 80, 3168, 912, 216, 66, 2, 88, 432, 124, 41, 60, 152,
  92, 9, 28, 108, 44, 76, 24, 12, 116, 232, 104, 1120, 144, 52, 176, 1808,
  2144, 49, 84, 17, 33, 23, 20, 168, 40, 1, 784, 304, 62, 100, 30, 46,
  36, 1296, 14, 54, 22, 68, 48, 200, 464, 208, 272, 72, 1552, 336, 96, 136,
  4000, 7, 38, 6, 58, 27, 26, 42, 10, 11, 528, 4, 19, 50, 3, 29,
  18, 400, 13, 21, 5, 25, 8, 120, 240, 112, 656, 1040, 16, 1952, 2976, 928,
  576, 7232, 3136, 5184, 1088, 6208, 2112, 4160, 64, 8064, 3968, 6016, 1920, 7040, 2944, 4992,
  896, 7552, 3456, 5504, 1408, 6528, 2432, 4480, 384, 7808, 3712, 5760, 1664, 6784, 2688, 4736,
  640, 7296, 3200, 5248, 1152, 6272, 2176, 4224, 128, 7936, 3840, 5888, 1792, 6912, 2816, 4864,
  3488, 1440, 2464, 416, 3744, 1696, 2720, 672, 3232, 1184, 2208, 160, 3872, 1824, 2848, 800,
  3360, 1312, 2336, 288, 3616, 1568, 2592, 544, 3104, 1056, 2080, 32, 4032, 1984, 3008, 960,
  3520, 1472, 2496, 448, 3776, 1728, 2752, 704, 3264, 1216, 2240, 192, 3904, 1856, 2880, 832,
  768, 3392, 7424, 3328, 5376, 1344, 1280, 6400, 2304, 2368, 4352, 256, 7680, 3584, 320, 5632,
  1536, 6656, 3648, 1600, 2624, 2560, 4608, 512, 7168, 3072, 5120, 1024, 6144, 2048, 4096, 0,
);


/** Code tables shared with the compressor (pkImplode.js). */
export const PK_TABLES = Object.freeze({
  distanceBits: DISTANCE_BITS, distanceCodes: DISTANCE_CODES,
  literalExtra: LITERAL_EXTRA, literalBase: LITERAL_BASE,
  literalBits: LITERAL_BITS, literalCodes: LITERAL_CODES,
});

/**
 * Fills a byte-indexed decode table: every slot whose low bits match a code gets its symbol.
 * Symbols are processed from the last to the first, so lower symbols win.
 */
function buildDecodeTable(table, symbolCount, lengths, starts) {
  for (let symbol = symbolCount - 1; symbol >= 0; symbol -= 1) {
    const step = 1 << (lengths[symbol] & 31);
    let index = starts[symbol];
    do {
      table[index] = symbol;
      index += step;
    } while (index < BYTE_TABLE_SIZE);
  }
}

/**
 * Stores a symbol at base + index, then every step until the limit.
 * Like the C loop it stores once before testing the limit, so an index past the limit still lands in the shared area.
 */
function fillTable(table, base, index, limit, stepBits, symbol) {
  do {
    table[base + index] = symbol;
    index += 1 << (stepBits & 31);
  } while (index < limit);
}

/** Decoder state for one compressed stream; mirrors the C work area field by field. */
class PkExplodeDecoder {
  #input;
  #inputPos;
  #literalMode;
  #distanceBitCount;
  #distanceMask;
  #bitBuffer;
  #bitsRemaining;
  #lengthBitCount;
  #literalBitCount;
  #literalExtraBitCount;
  #literalBase;
  #distanceExtraBitCount;
  #lengthCode;
  #literalCode;
  #distanceCode;
  #codeArea;
  #lengthCode4;
  #lengthCode6;
  #literalCodeDirect;

  /** Prepares empty tables and bit state for the given compressed bytes. */
  constructor(input) {
    this.#input = input;
    this.#inputPos = 0;
    this.#literalMode = 0;
    this.#distanceBitCount = 0;
    this.#distanceMask = 0;
    this.#bitBuffer = 0;
    this.#bitsRemaining = 0;
    this.#lengthBitCount = new Uint8Array(LENGTH_SYMBOL_COUNT);
    this.#literalBitCount = new Uint8Array(LITERAL_SYMBOL_COUNT);
    this.#literalExtraBitCount = new Uint8Array(LITERAL_SYMBOL_COUNT);
    this.#literalBase = new Uint16Array(LITERAL_SYMBOL_COUNT);
    this.#distanceExtraBitCount = new Uint8Array(DISTANCE_SYMBOL_COUNT);
    this.#lengthCode = new Uint8Array(BYTE_TABLE_SIZE);
    this.#literalCode = new Uint8Array(BYTE_TABLE_SIZE);
    this.#distanceCode = new Uint8Array(BYTE_TABLE_SIZE);
    this.#codeArea = new Uint8Array(CODE_AREA_SIZE);
    this.#lengthCode4 = this.#codeArea.subarray(LENGTH_CODE4_BASE, LENGTH_CODE4_BASE + BYTE_TABLE_SIZE);
    this.#lengthCode6 = this.#codeArea.subarray(LENGTH_CODE6_BASE, LENGTH_CODE6_BASE + LENGTH_CODE6_SIZE);
    this.#literalCodeDirect = this.#codeArea.subarray(LITERAL_DIRECT_BASE, LITERAL_DIRECT_BASE + BYTE_TABLE_SIZE);
  }

  /** Reads the header, builds the code tables and decodes the whole stream. */
  decodeStream(expectedSize) {
    this.#literalMode = this.#input[0];
    this.#distanceBitCount = this.#input[1];
    this.#bitBuffer = this.#input[2];
    this.#bitsRemaining = 0;
    this.#inputPos = 3;
    if (this.#distanceBitCount <= 3 || this.#distanceBitCount >= 7) {
      throw new RangeError(`PKWARE header has a bad distance width (${this.#distanceBitCount})`);
    }
    this.#distanceMask = 0xffff >>> (16 - this.#distanceBitCount);
    if (this.#literalMode !== 0) {
      if (this.#literalMode !== 1) throw new RangeError(`PKWARE literal mode ${this.#literalMode} is unknown`);
      this.#lengthBitCount.set(LENGTH_BITS);
      this.#buildLengthTables(LENGTH_CODES);
    }
    this.#literalBitCount.set(LITERAL_BITS);
    buildDecodeTable(this.#literalCode, LITERAL_SYMBOL_COUNT, this.#literalBitCount, LITERAL_CODES);
    this.#literalExtraBitCount.set(LITERAL_EXTRA);
    this.#literalBase.set(LITERAL_BASE);
    this.#distanceExtraBitCount.set(DISTANCE_BITS);
    buildDecodeTable(this.#distanceCode, DISTANCE_SYMBOL_COUNT, this.#distanceExtraBitCount, DISTANCE_CODES);
    return this.#decodeAll(expectedSize);
  }

  /**
   * Builds the sparse length tables for literal mode 1.
   * Long codes are split into prefix tables; the bit counts of those symbols shrink accordingly.
   */
  #buildLengthTables(codeTable) {
    for (let symbol = LENGTH_SYMBOL_COUNT - 1; symbol >= 0; symbol -= 1) {
      let length = this.#lengthBitCount[symbol];
      const code = codeTable[symbol];
      if (length < LENGTH_SHORT_BITS) {
        fillTable(this.#lengthCode, 0, code, BYTE_TABLE_SIZE, length, symbol);
      } else if ((code & BYTE_MASK) === 0) {
        length -= LENGTH_CODE_BITS_EXTRA;
        this.#lengthBitCount[symbol] = length;
        fillTable(this.#codeArea, LITERAL_DIRECT_BASE, code >>> 8, BYTE_TABLE_SIZE, length, symbol);
      } else {
        this.#lengthCode[code & BYTE_MASK] = LONG_CODE_MARKER;
        if ((code & SIX_BIT_MASK) === 0) {
          length -= LENGTH_CODE6_BITS_EXTRA;
          this.#lengthBitCount[symbol] = length;
          fillTable(this.#codeArea, LENGTH_CODE6_BASE, code >>> 6, LENGTH_CODE6_SIZE, length, symbol);
        } else {
          length -= LENGTH_CODE4_BITS_EXTRA;
          this.#lengthBitCount[symbol] = length;
          fillTable(this.#codeArea, LENGTH_CODE4_BASE, code >>> 4, BYTE_TABLE_SIZE, length, symbol);
        }
      }
    }
  }

  /**
   * Refills the bit buffer so that `count` bits can be consumed.
   * Returns false when the input is exhausted.
   */
  #consumeBits(count) {
    const remaining = this.#bitsRemaining;
    if (count <= remaining) {
      this.#bitsRemaining = remaining - count;
      this.#bitBuffer >>>= count & 31;
      return true;
    }
    this.#bitBuffer >>>= remaining & 31;
    if (this.#inputPos >= this.#input.length) return false;
    this.#bitBuffer = (this.#bitBuffer | (this.#input[this.#inputPos] << 8)) >>> 0;
    this.#inputPos += 1;
    this.#bitBuffer >>>= (count - remaining) & 31;
    this.#bitsRemaining = (remaining - count + 8) >>> 0;
    return true;
  }

  /** Reads the next literal or copy token; returns DECODE_ERROR on a bad stream. */
  #decodeNextToken() {
    let token;
    if ((this.#bitBuffer & 1) === 0) {
      if (!this.#consumeBits(1)) return DECODE_ERROR;
      token = this.#bitBuffer & BYTE_MASK;
      if (this.#literalMode === 0) {
        if (!this.#consumeBits(8)) return DECODE_ERROR;
      } else {
        if (token === 0) {
          if (!this.#consumeBits(8)) return DECODE_ERROR;
          token = this.#literalCodeDirect[this.#bitBuffer & BYTE_MASK];
        } else {
          token = this.#lengthCode[token];
          if (token === LONG_CODE_MARKER) {
            if ((this.#bitBuffer & SIX_BIT_MASK) === 0) {
              if (!this.#consumeBits(6)) return DECODE_ERROR;
              token = this.#lengthCode6[this.#bitBuffer & SEVEN_BIT_MASK];
            } else {
              if (!this.#consumeBits(4)) return DECODE_ERROR;
              token = this.#lengthCode4[this.#bitBuffer & BYTE_MASK];
            }
          }
        }
        if (!this.#consumeBits(this.#lengthBitCount[token])) return DECODE_ERROR;
      }
    } else {
      if (!this.#consumeBits(1)) return DECODE_ERROR;
      token = this.#literalCode[this.#bitBuffer & BYTE_MASK];
      if (!this.#consumeBits(this.#literalBitCount[token])) return DECODE_ERROR;
      const extraBits = this.#literalExtraBitCount[token];
      if (extraBits !== 0) {
        const extraValue = ((1 << extraBits) - 1) & this.#bitBuffer;
        if (!this.#consumeBits(extraBits) && token + extraValue !== TOLERATED_TOKEN) {
          return DECODE_ERROR;
        }
        token = this.#literalBase[token] + extraValue;
      }
      token += LENGTH_TOKEN_BASE;
    }
    return token;
  }

  /** Reads the back-reference distance for a copy of `length` bytes; returns 0 on a bad stream. */
  #copyOffset(length) {
    let offset = this.#distanceCode[this.#bitBuffer & BYTE_MASK];
    if (!this.#consumeBits(this.#distanceExtraBitCount[offset])) return 0;
    if (length === 2) {
      offset = (offset << 2) | (this.#bitBuffer & TWO_BIT_MASK);
      if (!this.#consumeBits(2)) return 0;
    } else {
      offset = ((offset << this.#distanceBitCount) | (this.#distanceMask & this.#bitBuffer)) >>> 0;
      if (!this.#consumeBits(this.#distanceBitCount)) return 0;
    }
    return offset + 1;
  }

  /** Decodes tokens until the end marker and returns the bytes written. */
  #decodeAll(expectedSize) {
    let output = new Uint8Array(expectedSize ?? DEFAULT_OUTPUT_CAPACITY);
    let length = 0;
    /** Makes room for `extra` more bytes, enforcing the expected size when one is given. */
    const reserve = (extra) => {
      if (expectedSize !== undefined && length + extra > expectedSize) {
        throw new RangeError("PKWARE output is larger than the expected size");
      }
      if (length + extra > output.length) {
        const grown = new Uint8Array(Math.max(output.length * 2, length + extra));
        grown.set(output.subarray(0, length));
        output = grown;
      }
    };
    for (;;) {
      const token = this.#decodeNextToken();
      if (token > LAST_DATA_TOKEN) {
        if (token === DECODE_ERROR) throw new RangeError("PKWARE stream is corrupt");
        break;
      }
      if (token < LENGTH_TOKEN_BASE) {
        reserve(1);
        output[length] = token;
        length += 1;
        continue;
      }
      const copyLength = token - COPY_LENGTH_OFFSET;
      const offset = this.#copyOffset(copyLength);
      if (offset === 0) throw new RangeError("PKWARE copy distance is corrupt");
      reserve(copyLength);
      for (let i = 0; i < copyLength; i += 1) {
        const from = length - offset;
        output[length] = from >= 0 ? output[from] : 0;
        length += 1;
      }
    }
    return output.slice(0, length);
  }
}

/**
 * Decompresses one PKWARE DCL stream (the format of the game's compressed chunks).
 * `expectedSize`, when given, is the largest output allowed; a larger result throws.
 */
export function explode(compressedBytes, expectedSize) {
  const input = compressedBytes instanceof Uint8Array ? compressedBytes : new Uint8Array(compressedBytes);
  if (input.length < HEADER_SIZE) throw new RangeError("PKWARE stream is shorter than its header");
  return new PkExplodeDecoder(input).decodeStream(expectedSize);
}
