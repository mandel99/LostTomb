/**
 * Chunk compressor of the saved-game writer: a port of the C PkCompress / PkImplode / CompressionFindLongestMatch
 * (game/core/PkImplode.c, game/core/CompressionTables.c, game/runtime/CompressionBuffer.c, game/core/CompressionIo.c).
 * The writer uses the binary literal mode and a 4096-byte dictionary (SaveLiveFill) and the encoder's work area is
 * emulated as the same flat buffers (window, pair index, offsets), so the output equals the native bytes.
 */
import { PK_TABLES } from "./pkExplode.js";

/** Literal mode of the save writer (saveCompressionMode): raw 8-bit literals. */
const COMPRESSION_MODE = 0;
/** Dictionary size of the save writer (saveCompressionDictionary). */
const DICTIONARY_BYTES = 4096;
/** Distance bit count that goes with the 4096-byte dictionary. */
const DICTIONARY_BITS = 6;
/** Mask of the distance bits that follow a copy token. */
const DICTIONARY_MASK = 63;
/** Input bytes requested per read (PkImplodeReadBytes). */
const READ_BYTES = 4096;
/** Longest copy the encoder looks for, and the lookahead the window keeps after the dictionary. */
const MAX_MATCH = 516;
/** Bytes of the window buffer: dictionary, lookahead and one read block. */
const WORK_BYTES = 8708;
/** Spare entries so the C reads past the ends of the work and offset buffers see zeros. */
const SLACK = 2048;
/** Entries of the pair index (hashToIndex). */
const PAIR_INDEX_ENTRIES = 2304;
/** Output buffer bytes of the encoder and the size of one flushed block. */
const OUTPUT_BYTES = 2050;
const FLUSH_BYTES = 2048;
/** Character table size: 256 literals then the 518 copy lengths (the stream end is the last entry). */
const CHARACTER_ENTRIES = 774;
/** Index of the stream-end token in the character table. */
const END_TOKEN = 773;
/** Prefix of a chunk stored uncompressed (CompressedChunkWrite header INT32_MIN). */
export const UNCOMPRESSED_HEADER = 2147483648;
/** Largest chunk the writer accepts (CompressedChunkWrite byteCount limit). */
const CHUNK_BYTE_LIMIT = 1200000;

/** Builds the literal and copy token tables of the encoder (PkImplode, binary mode). */
function buildTokenTables() {
  const bits = new Uint8Array(CHARACTER_ENTRIES);
  const codes = new Uint16Array(CHARACTER_ENTRIES);
  for (let i = 0; i < 256; i += 1) {
    bits[i] = 9;
    codes[i] = i * 2;
  }
  let index = 256;
  for (let group = 0; group < 16; group += 1) {
    const count = 1 << PK_TABLES.literalExtra[group];
    for (let item = 0; item < count; item += 1) {
      const shift = PK_TABLES.literalBits[group] + 1;
      bits[index] = PK_TABLES.literalExtra[group] + PK_TABLES.literalBits[group] + 1;
      codes[index] = ((item << shift) | (PK_TABLES.literalCodes[group] * 2) | 1) & 65535;
      index += 1;
    }
  }
  return { bits, codes };
}

const TOKENS = buildTokenTables();

/** Encoder state (PkImplodeState) plus the output sink that stands for CodecWrite in encode mode. */
class Encoder {
  /** Creates the zeroed workspace the native allocation provides. */
  constructor(input) {
    this.input = input;
    this.inputPosition = 0;
    // The window and the sorted offsets share one block like the native state (the offsets follow the window), so
    // a match scan that runs past the window end reads the offset bytes.
    const memory = new ArrayBuffer(WORK_BYTES + 2 * (WORK_BYTES + SLACK));
    this.work = new Uint8Array(memory);
    this.offsets = new Uint16Array(memory, WORK_BYTES, WORK_BYTES + SLACK);
    this.pairIndex = new Uint16Array(PAIR_INDEX_ENTRIES + 1);
    this.matchNext = new Int16Array(MAX_MATCH + 4);
    this.output = new Uint8Array(OUTPUT_BYTES + 8);
    this.outputBytes = 0;
    this.outputBits = 0;
    this.distance = 0;
    this.encoded = new Uint8Array(input.length);
    this.encodedPosition = 0;
    this.failed = false;
  }

  /** Callback CodecWrite (encode mode): appends to the buffer whose capacity is the input size. */
  write(source, length) {
    if (this.failed) return;
    if (this.encodedPosition >= this.encoded.length || this.encoded.length - this.encodedPosition < length) {
      this.failed = true;
      return;
    }
    this.encoded.set(source.subarray(0, length), this.encodedPosition);
    this.encodedPosition += length;
  }

  /** Callback CodecRead (encode mode): copies up to `requested` input bytes to the work buffer at `at`. */
  read(at, requested) {
    const available = Math.max(0, this.input.length - this.inputPosition);
    const copied = Math.min(available, requested);
    if (copied !== 0) this.work.set(this.input.subarray(this.inputPosition, this.inputPosition + copied), at);
    this.inputPosition += copied;
    return copied;
  }

  /** CompressionFlushFullOutput: writes one block and keeps the bytes past it. */
  flush() {
    this.write(this.output, FLUSH_BYTES);
    const whole = this.output[FLUSH_BYTES];
    const partial = this.output[this.outputBytes];
    this.outputBytes -= FLUSH_BYTES;
    this.output.fill(0, 0, FLUSH_BYTES + 2);
    if (this.outputBytes !== 0) this.output[0] = whole;
    if (this.outputBits !== 0) this.output[this.outputBytes] = partial;
  }

  /** PkImplodeOutputBits: appends `bitCount` low bits of `value`, at most 16 per request. */
  outputBitsOf(bitCount, value) {
    let count = bitCount;
    let bits = value;
    if (count > 8) {
      count -= 8;
      this.outputBitsOf(8, bits);
      bits >>>= 8;
    }
    const shift = this.outputBits & 255;
    const total = this.outputBits + count;
    this.output[this.outputBytes] |= (bits << (shift & 31)) & 255;
    this.outputBits = total;
    if (total < 9) {
      this.outputBits &= 7;
      if (this.outputBits === 0) this.outputBytes += 1;
    } else {
      const position = this.outputBytes;
      this.outputBytes = position + 1;
      this.output[position + 1] = (bits >>> ((8 - shift) & 31)) & 255;
      this.outputBits &= 7;
    }
    if (this.outputBytes > 2047) this.flush();
  }

  /** Emits one literal byte. */
  literal(value) {
    this.outputBitsOf(TOKENS.bits[value], TOKENS.codes[value]);
  }

  /** Writes the stream end token and the pending bytes. */
  finish() {
    this.outputBitsOf(TOKENS.bits[END_TOKEN], TOKENS.codes[END_TOKEN]);
    if (this.outputBits !== 0) this.outputBytes += 1;
    this.write(this.output, this.outputBytes);
  }

  /** CompressionBuildPairIndex over the window positions begin..end (end exclusive). */
  buildPairIndex(begin, end) {
    const work = this.work;
    const index = this.pairIndex;
    index.fill(0, 0, PAIR_INDEX_ENTRIES);
    let p = begin;
    do {
      index[work[p] * 4 + work[p + 1] * 5] += 1;
      p += 1;
    } while (p < end);
    let total = 0;
    for (let i = 0; i < PAIR_INDEX_ENTRIES; i += 1) {
      total = (total + index[i]) & 65535;
      index[i] = total;
    }
    let position = end;
    do {
      position -= 1;
      const key = work[position] * 4 + work[position + 1] * 5;
      const slot = (index[key] - 1) & 65535;
      index[key] = slot;
      this.offsets[slot] = position & 65535;
    } while (position > begin);
  }

  /** CompressionFindLongestMatch at window position `cur`; sets this.distance. */
  findLongestMatch(cur) {
    const work = this.work;
    const ho = this.offsets;
    const mn = this.matchNext;
    let best = 1;
    const key = work[cur] * 4 + work[cur + 1] * 5;
    let index = this.pairIndex[key];
    const lower = cur - DICTIONARY_BYTES + 1;
    if (ho[index] < lower) {
      do { index += 1; } while (ho[index] < lower);
      this.pairIndex[key] = index;
    }
    const last = cur - 1;
    let cand = ho[index];
    if (last <= cand) return 0;
    for (;;) {
      if (work[cand + best - 1] === work[cur + best - 1] && work[cand] === work[cur]) {
        let scan = cand + 1;
        let input = cur;
        let length = 2;
        do {
          scan += 1;
          if (work[scan] !== work[input + 2]) break;
          length += 1;
          input += 1;
        } while (length < MAX_MATCH);
        if (best <= length) {
          this.distance = (cur - scan + length - 1) >>> 0;
          best = length;
          if (length > 10) {
            if (length === MAX_MATCH) {
              this.distance = (this.distance - 1) >>> 0;
              return MAX_MATCH;
            }
            if (last <= ho[index + 1]) return length;
            let prefix = 0;
            let built = 1;
            mn[0] = -1;
            mn[1] = 0;
            do {
              if (work[cur + built] === work[cur + prefix] || (prefix = mn[prefix], prefix === -1)) {
                built += 1;
                prefix += 1;
                mn[built] = prefix;
              }
            } while (built < length);
            let frontier = ho[index] + length;
            for (;;) {
              length = mn[length];
              if (length === -1) length = 0;
              do {
                index += 1;
                cand = ho[index];
                if (last <= cand) return best;
              } while (cand + length < frontier);
              if (work[cand + best - 2] === work[cur + best - 2]) {
                if (cand + length !== frontier) {
                  length = 0;
                  frontier = cand;
                }
              } else {
                do {
                  index += 1;
                  cand = ho[index];
                  if (last <= cand) return best;
                } while (work[cand + best - 2] !== work[cur + best - 2] || work[cur] !== work[cand]);
                length = 2;
                frontier = cand + 2;
              }
              if (work[cur + length] === work[frontier]) {
                do {
                  length += 1;
                  if (length > 515) break;
                  frontier += 1;
                } while (work[cur + length] === work[frontier]);
              }
              if (best <= length) {
                this.distance = (cur - cand - 1) >>> 0;
                if (best < length) {
                  if (length === MAX_MATCH) return MAX_MATCH;
                  do {
                    if (work[cur + built] === work[cur + prefix] || (prefix = mn[prefix], prefix === -1)) {
                      built += 1;
                      prefix += 1;
                      mn[built] = prefix;
                    }
                    best = length;
                  } while (built < length);
                }
              }
            }
          }
        }
      }
      index += 1;
      cand = ho[index];
      if (last <= cand) return best < 2 ? 0 : best;
    }
  }

  /** Writes a copy token of `length` bytes at this.distance. */
  copyToken(length) {
    this.outputBitsOf(TOKENS.bits[length + 254], TOKENS.codes[length + 254]);
    if (length === 2) {
      const group = this.distance >>> 2;
      this.outputBitsOf(PK_TABLES.distanceBits[group], PK_TABLES.distanceCodes[group]);
      this.outputBitsOf(2, this.distance & 3);
    } else {
      const group = this.distance >>> DICTIONARY_BITS;
      this.outputBitsOf(PK_TABLES.distanceBits[group], PK_TABLES.distanceCodes[group]);
      this.outputBitsOf(DICTIONARY_BITS, DICTIONARY_MASK & this.distance);
    }
  }

  /** PkImplodeEncode: reads the input in blocks and emits literals and copies with the lazy-match policy. */
  encode() {
    let phase = 0;
    let eof = false;
    this.output[0] = COMPRESSION_MODE;
    this.output[1] = DICTIONARY_BITS;
    this.outputBytes = 2;
    this.output.fill(0, 2, 2 + FLUSH_BYTES);
    this.outputBits = 0;
    const start = DICTIONARY_BYTES + MAX_MATCH;
    let current = start;
    for (;;) {
      let remaining = READ_BYTES;
      let total = 0;
      do {
        const got = this.read(start + total, remaining);
        if (got === 0) {
          if (total === 0 && phase === 0) {
            this.finish();
            return;
          }
          eof = true;
          break;
        }
        total += got;
        remaining -= got;
      } while (remaining !== 0);
      let end = DICTIONARY_BYTES + total;
      if (eof) end += MAX_MATCH;
      if (phase === 0) {
        this.buildPairIndex(current, end + 1);
        phase += 1;
        if (DICTIONARY_BYTES !== 4096) phase += 1;
      } else if (phase === 1) {
        this.buildPairIndex(current + MAX_MATCH - DICTIONARY_BYTES, end + 1);
        phase += 1;
      } else {
        this.buildPairIndex(current - DICTIONARY_BYTES, end + 1);
      }
      while (current < end) {
        let length = this.findLongestMatch(current);
        let emitted = false;
        for (;;) {
          if (length === 0 || (length === 2 && this.distance > 255)) {
            this.literal(this.work[current]);
            current += 1;
            emitted = true;
            break;
          }
          if (eof && end < current + length) {
            length = end - current;
            if (length < 2 || (length === 2 && this.distance >= 256)) {
              this.literal(this.work[current]);
              current += 1;
              emitted = true;
            }
            break;
          }
          if (length > 7 || end <= current + 1) break;
          const distance = this.distance;
          const next = this.findLongestMatch(current + 1);
          if (next <= length || (next <= length + 1 && distance < 129)) {
            this.distance = distance;
            break;
          }
          this.literal(this.work[current]);
          current += 1;
          length = next;
        }
        if (emitted) continue;
        this.copyToken(length);
        current += length;
      }
      if (eof) {
        this.finish();
        return;
      }
      current -= READ_BYTES;
      this.work.copyWithin(0, READ_BYTES, READ_BYTES + DICTIONARY_BYTES + MAX_MATCH);
    }
  }
}

/**
 * PkCompress of the save writer: the encoded stream, or null when the encoder reports an error (the stream would
 * not fit in a buffer of the input's size), in which case CompressedChunkWrite stores the chunk uncompressed.
 * @param {Uint8Array} input the chunk bytes
 * @returns {Uint8Array|null} PKWARE stream bytes, or null
 */
export function pkCompress(input) {
  const encoder = new Encoder(input);
  encoder.encode();
  return encoder.failed ? null : encoder.encoded.slice(0, encoder.encodedPosition);
}

/**
 * Stored bytes of one compressed-codec chunk exactly as CompressedChunkWrite writes them: a 4-byte header and then the
 * PKWARE stream, or INT32_MIN and the raw bytes when compression fails.
 * @param {Uint8Array} data the chunk bytes
 * @returns {Uint8Array} header and payload
 */
export function compressedChunkBytes(data) {
  if (data.length > CHUNK_BYTE_LIMIT) throw new RangeError("chunk larger than the writer's limit");
  const stream = pkCompress(data);
  const payload = stream ?? data;
  const out = new Uint8Array(4 + payload.length);
  new DataView(out.buffer).setUint32(0, stream ? stream.length : UNCOMPRESSED_HEADER, true);
  out.set(payload, 4);
  return out;
}
