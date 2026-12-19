/**
 * PKWARE DCL "implode" compressor for writing game chunks; its output is read back by explode in pkExplode.js.
 * Uses fixed 6-bit distance codes, a 4096-byte window and greedy matching on two-byte keys.
 */
import { PK_TABLES } from "./pkExplode.js";

/** Literal mode in the stream header: 0 means raw 8-bit literals. */
const LITERAL_MODE = 0;
/** Distance width in the header; the decoder accepts 4 to 6. */
const DISTANCE_BIT_COUNT = 6;
/** Shortest copy the format encodes. */
const MIN_COPY = 2;
/** Longest copy this encoder emits (the length tables allow more). */
const MAX_COPY = 264;
/** Back-reference window in bytes. */
const WINDOW = 4096;
/** Distance limit for two-byte copies, whose offset carries only eight bits. */
const SHORT_COPY_WINDOW = 256;
/** Candidate positions checked per two-byte key. */
const MAX_CANDIDATES = 32;
/** Literal symbol that ends the stream: its base plus extra bits reaches the end token. */
const END_LITERAL = 15;
/** Extra-bit value that completes the end token. */
const END_EXTRA_VALUE = 255;
/** Minimum stream length the decoder accepts. */
const MIN_STREAM_BYTES = 5;
/** Bits per byte. */
const BYTE_BITS = 8;
/** Bits of the low part of a long-distance offset. */
const LONG_OFFSET_BITS = 6;
/** Bits of the low part of a two-byte copy offset. */
const SHORT_OFFSET_BITS = 2;

/** Writes bit fields least-significant bit first, as the decoder reads them. */
class BitWriter {
  #bytes = [];
  #acc = 0;
  #count = 0;

  /** Appends the low `bits` bits of `value`. */
  write(value, bits) {
    for (let i = 0; i < bits; i += 1) {
      this.#acc |= ((value >>> i) & 1) << this.#count;
      this.#count += 1;
      if (this.#count === BYTE_BITS) {
        this.#bytes.push(this.#acc);
        this.#acc = 0;
        this.#count = 0;
      }
    }
  }

  /** Flushes the partial byte and returns all written bytes. */
  finish() {
    if (this.#count > 0) this.#bytes.push(this.#acc);
    return Uint8Array.from(this.#bytes);
  }
}

/** Returns the literal symbol whose base is the largest not above `value`. */
function lengthSymbol(value) {
  let symbol = 0;
  for (let i = 0; i < PK_TABLES.literalBase.length; i += 1) {
    if (PK_TABLES.literalBase[i] <= value) symbol = i;
  }
  return symbol;
}

/** Writes a copy token: flag, length symbol with its extra bits, then the distance. */
function writeCopy(writer, length, distance) {
  const value = length - MIN_COPY;
  const symbol = lengthSymbol(value);
  writer.write(1, 1);
  writer.write(PK_TABLES.literalCodes[symbol], PK_TABLES.literalBits[symbol]);
  writer.write(value - PK_TABLES.literalBase[symbol], PK_TABLES.literalExtra[symbol]);
  const offset = distance - 1;
  if (length === MIN_COPY) {
    const distanceSymbol = offset >>> SHORT_OFFSET_BITS;
    writer.write(PK_TABLES.distanceCodes[distanceSymbol], PK_TABLES.distanceBits[distanceSymbol]);
    writer.write(offset & ((1 << SHORT_OFFSET_BITS) - 1), SHORT_OFFSET_BITS);
  } else {
    const distanceSymbol = offset >>> LONG_OFFSET_BITS;
    writer.write(PK_TABLES.distanceCodes[distanceSymbol], PK_TABLES.distanceBits[distanceSymbol]);
    writer.write(offset & ((1 << LONG_OFFSET_BITS) - 1), LONG_OFFSET_BITS);
  }
}

/** Finds the longest earlier match for the bytes at `pos`; returns its length and distance. */
function findMatch(input, pos, candidates) {
  let bestLength = 0;
  let bestDistance = 0;
  if (!candidates) return { length: 0, distance: 0 };
  for (let k = candidates.length - 1; k >= 0 && k >= candidates.length - MAX_CANDIDATES; k -= 1) {
    const from = candidates[k];
    const distance = pos - from;
    if (distance > WINDOW) break;
    let length = 0;
    while (length < MAX_COPY && pos + length < input.length && input[from + length] === input[pos + length]) {
      length += 1;
    }
    if (length > bestLength) {
      bestLength = length;
      bestDistance = distance;
    }
  }
  return { length: bestLength, distance: bestDistance };
}

/**
 * Compresses bytes into a PKWARE DCL stream. explode(implode(x), x.length) returns x.
 */
export function implode(input) {
  const writer = new BitWriter();
  const positions = new Map();
  const key = (p) => (input[p] << BYTE_BITS) | input[p + 1];
  /** Records a position for later matching. */
  const remember = (p) => {
    if (p + 1 >= input.length) return;
    const k = key(p);
    let list = positions.get(k);
    if (!list) {
      list = [];
      positions.set(k, list);
    }
    list.push(p);
    if (list.length > MAX_CANDIDATES * 2) list.splice(0, list.length - MAX_CANDIDATES * 2);
  };

  let pos = 0;
  while (pos < input.length) {
    const candidates = pos + 1 < input.length ? positions.get(key(pos)) : undefined;
    let { length, distance } = findMatch(input, pos, candidates);
    if (length === MIN_COPY && distance > SHORT_COPY_WINDOW) length = 0;
    if (length >= MIN_COPY) {
      writeCopy(writer, length, distance);
      for (let i = 0; i < length; i += 1) remember(pos + i);
      pos += length;
    } else {
      writer.write(0, 1);
      writer.write(input[pos], BYTE_BITS);
      remember(pos);
      pos += 1;
    }
  }
  writer.write(1, 1);
  writer.write(PK_TABLES.literalCodes[END_LITERAL], PK_TABLES.literalBits[END_LITERAL]);
  writer.write(END_EXTRA_VALUE, PK_TABLES.literalExtra[END_LITERAL]);

  const body = writer.finish();
  const out = new Uint8Array(Math.max(MIN_STREAM_BYTES, body.length + 2));
  out[0] = LITERAL_MODE;
  out[1] = DISTANCE_BIT_COUNT;
  out.set(body, 2);
  return out;
}
