/**
 * Bink RDFT audio decoder. Port of the C# BinkRdfAudioDecoder.
 *
 * Every float32 operation of the original is rounded with Math.fround so the
 * results match 32-bit single-precision arithmetic.
 */

import { BitReaderLE } from "./bitReader.js";

/** Rounds a JS number to the nearest float32 value. */
const f32 = Math.fround;

/** Critical band edge frequencies in Hz. */
const CRITICAL_FREQUENCIES = [
  100, 200, 300, 400, 510, 630, 770, 920,
  1080, 1270, 1480, 1720, 2000, 2320, 2700, 3150,
  3700, 4400, 5300, 6400, 7700, 9500, 12000, 15500, 24500,
];

/** Run-length multipliers selectable by a 4-bit code. */
const RLE_LENGTH_TABLE = [2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 32, 64];

/** Sample rates below this use a 512-sample base frame. */
const LOW_SAMPLE_RATE_LIMIT = 22050;
/** Sample rates below this (and at or above the low limit) use a 1024-sample base frame. */
const MID_SAMPLE_RATE_LIMIT = 44100;
const BASE_FRAME_BITS_LOW = 9;
const BASE_FRAME_BITS_MID = 10;
const BASE_FRAME_BITS_HIGH = 11;
/** Overlap region length is frameLength divided by this factor. */
const OVERLAP_DIVISOR = 16;
/** Full-scale PCM amplitude used to normalise the coefficient root. */
const PCM_FULL_SCALE = 32768.0;
/** Quantizer table entries (one per 8-bit index, clamped to the last entry). */
const QUANT_TABLE_SIZE = 96;
/** Exponential step of the quantizer table. */
const QUANT_EXP_STEP = 0.15289164787221954;
/** Maximum number of critical bands considered. */
const MAX_CRITICAL_BANDS = 25;
/** Bits used for each band quantizer index. */
const BAND_QUANT_INDEX_BITS = 8;
/** Lowest bin index that carries coded coefficients (bins 0 and 1 are DC and Nyquist). */
const FIRST_CODED_BIN = 2;
/** Coefficients per coded group when no run length is used. */
const GROUP_SIZE = 8;
/** Bits used for the run length code and the width code. */
const RUN_CODE_BITS = 4;
const WIDTH_CODE_BITS = 4;
/** Bits of the exponent and mantissa of a packed float. */
const PACKED_EXPONENT_BITS = 5;
const PACKED_MANTISSA_BITS = 23;
/** Exponent bias applied to packed floats. */
const PACKED_EXPONENT_BIAS = 23;
/** Largest quantizer index that addresses the table directly. */
const MAX_QUANT_INDEX = QUANT_TABLE_SIZE - 1;
/** Scale used for the DC/Nyquist butterfly. */
const HALF = 0.5;
/** Right shift that divides a length by four. */
const QUARTER_DIVISOR_SHIFT = 2;

/**
 * Integer ceil(log2(value)) for positive values.
 * @param {number} value Positive integer.
 * @returns {number} Smallest n with 2^n >= value.
 */
function intLog2Ceil(value) {
  let result = 0;
  while ((1 << result) < value) {
    result++;
  }
  return result;
}

/**
 * Reverses the lowest `width` bits of `value`.
 * @param {number} value Value to reverse.
 * @param {number} width Number of bits.
 * @returns {number} Bit-reversed value.
 */
function reverseBits(value, width) {
  let reversed = 0;
  let remaining = value;
  for (let i = 0; i < width; i++) {
    reversed = (reversed << 1) | (remaining & 1);
    remaining >>= 1;
  }
  return reversed;
}

/**
 * Reads a packed float: 5-bit exponent, 23-bit mantissa, sign bit.
 * @param {BitReaderLE} reader Source bitstream.
 * @returns {number} float32 value.
 */
function readPackedFloat(reader) {
  const exponent = reader.readBits(PACKED_EXPONENT_BITS);
  const mantissa = reader.readBits(PACKED_MANTISSA_BITS);
  const negative = reader.readBit();
  const value = mantissa * 2 ** (exponent - PACKED_EXPONENT_BIAS);
  return negative ? f32(-value) : f32(value);
}

/** Decodes Bink RDFT audio packets into float32 PCM samples. */
export class BinkAudioDecoder {
  /**
   * @param {{sampleRate: number, isStereo: boolean}} track Audio track description.
   */
  constructor(track) {
    if (!track) {
      throw new TypeError("BinkAudioDecoder requires a track description.");
    }

    /** @type {number} 1 for mono, 2 for stereo. */
    this.originalChannels = track.isStereo ? 2 : 1;

    let frameLengthBits;
    if (track.sampleRate < LOW_SAMPLE_RATE_LIMIT) {
      frameLengthBits = BASE_FRAME_BITS_LOW;
    } else if (track.sampleRate < MID_SAMPLE_RATE_LIMIT) {
      frameLengthBits = BASE_FRAME_BITS_MID;
    } else {
      frameLengthBits = BASE_FRAME_BITS_HIGH;
    }
    frameLengthBits += intLog2Ceil(this.originalChannels);

    /** @type {number} Samples per transform block. */
    this.frameLength = 1 << frameLengthBits;
    /** @type {number} Samples overlapped between consecutive blocks. */
    this.overlapLength = this.frameLength / OVERLAP_DIVISOR;
    /** @type {number} Coefficient scale (float32). */
    this.root = f32(2.0 / (Math.sqrt(this.frameLength) * PCM_FULL_SCALE));

    /** @type {Float32Array} Quantizer values indexed by 8-bit code. */
    this.quantTable = new Float32Array(QUANT_TABLE_SIZE);
    for (let i = 0; i < QUANT_TABLE_SIZE; i++) {
      this.quantTable[i] = f32(Math.exp(i * QUANT_EXP_STEP) * this.root);
    }

    const sampleRateForBands = track.sampleRate * this.originalChannels;
    const sampleRateHalf = Math.trunc((sampleRateForBands + 1) / 2);
    let numBands = 1;
    while (numBands < MAX_CRITICAL_BANDS && sampleRateHalf > CRITICAL_FREQUENCIES[numBands - 1]) {
      numBands++;
    }

    /** @type {Uint32Array} Band start bins; the last entry is the frame length. */
    this.bands = new Uint32Array(numBands + 1);
    this.bands[0] = FIRST_CODED_BIN;
    for (let i = 1; i < numBands; i++) {
      this.bands[i] = Math.trunc((CRITICAL_FREQUENCIES[i - 1] * this.frameLength) / sampleRateHalf) & ~1;
    }
    this.bands[numBands] = this.frameLength;

    /** @type {Float32Array} Overlap tail of the previous block. */
    this.previousOverlap = new Float32Array(this.overlapLength);

    const quarterLength = this.frameLength >> QUARTER_DIVISOR_SHIFT;
    /** @type {Float32Array} */
    this.rdftCosTable = new Float32Array(quarterLength);
    /** @type {Float32Array} */
    this.rdftSinTable = new Float32Array(quarterLength);
    const theta = (2.0 * Math.PI) / this.frameLength;
    for (let i = 0; i < quarterLength; i++) {
      this.rdftCosTable[i] = f32(Math.cos(i * theta));
      this.rdftSinTable[i] = f32(Math.sin(i * theta));
    }

    const fftSize = this.frameLength >> 1;
    const fftBits = intLog2Ceil(fftSize);
    /** @type {Int32Array} */
    this.fftBitReverse = new Int32Array(fftSize);
    for (let i = 0; i < fftSize; i++) {
      this.fftBitReverse[i] = reverseBits(i, fftBits);
    }

    /** @type {Float32Array} Interleaved complex twiddle factors. */
    this.fftTwiddles = new Float32Array(fftSize);
    for (let i = 0; i < fftSize >> 1; i++) {
      const twiddleIndex = i << 1;
      const angle = (-2.0 * Math.PI * i) / fftSize;
      this.fftTwiddles[twiddleIndex] = f32(Math.cos(angle));
      this.fftTwiddles[twiddleIndex + 1] = f32(Math.sin(angle));
    }

    /** @type {boolean} True until the first block has been decoded. */
    this.firstFrame = true;
  }

  /**
   * Decodes one audio packet into float32 samples (blocks concatenated in order).
   * @param {Uint8Array} audioPayload Encoded packet bytes.
   * @returns {Float32Array} Decoded PCM samples in the range [-1, 1].
   */
  decodePacket(audioPayload) {
    if (!audioPayload) {
      throw new TypeError("decodePacket requires a payload.");
    }

    const reader = new BitReaderLE(audioPayload);
    const blocks = [];
    let total = 0;
    const playable = this.frameLength - this.overlapLength;
    while (reader.bitsRemaining > 0) {
      const coeffs = this.decodeCoefficients(reader);
      const transformed = this.inversePackedRdft(coeffs);
      this.applyOverlap(transformed);
      blocks.push(transformed.slice(0, playable));
      total += playable;
      reader.align32();
    }

    const output = new Float32Array(total);
    let offset = 0;
    for (const block of blocks) {
      output.set(block, offset);
      offset += block.length;
    }
    return output;
  }

  /**
   * Reads the quantized spectrum of one block.
   * @param {BitReaderLE} reader Packet bitstream.
   * @returns {Float32Array} Dequantized coefficients (frame length).
   */
  decodeCoefficients(reader) {
    const n = this.frameLength;
    const coeffs = new Float32Array(n);
    coeffs[0] = f32(readPackedFloat(reader) * this.root);
    coeffs[1] = f32(readPackedFloat(reader) * this.root);

    const quantizers = new Float32Array(this.bands.length - 1);
    for (let i = 0; i < quantizers.length; i++) {
      const index = reader.readBits(BAND_QUANT_INDEX_BITS);
      quantizers[i] = this.quantTable[Math.min(index, MAX_QUANT_INDEX)];
    }

    let bandIndex = 0;
    let currentQuantizer = quantizers[0];
    let coefficientIndex = FIRST_CODED_BIN;
    while (coefficientIndex < n) {
      const hasRun = reader.readBit();
      let groupEnd;
      if (hasRun) {
        const runLength = RLE_LENGTH_TABLE[reader.readBits(RUN_CODE_BITS)];
        groupEnd = coefficientIndex + runLength * GROUP_SIZE;
      } else {
        groupEnd = coefficientIndex + GROUP_SIZE;
      }
      groupEnd = Math.min(groupEnd, n);

      const width = reader.readBits(WIDTH_CODE_BITS);
      if (width === 0) {
        while (coefficientIndex < groupEnd) {
          coeffs[coefficientIndex++] = 0;
          while (bandIndex + 1 < this.bands.length && this.bands[bandIndex] < coefficientIndex) {
            currentQuantizer = quantizers[Math.min(bandIndex, quantizers.length - 1)];
            bandIndex++;
          }
        }
        continue;
      }

      while (coefficientIndex < groupEnd) {
        if (bandIndex < this.bands.length - 1 && this.bands[bandIndex] === coefficientIndex) {
          currentQuantizer = quantizers[bandIndex];
          bandIndex++;
        }

        const coefficient = reader.readBits(width);
        if (coefficient === 0) {
          coeffs[coefficientIndex] = 0;
        } else {
          const negative = reader.readBit();
          const value = f32(currentQuantizer * coefficient);
          coeffs[coefficientIndex] = negative ? -value : value;
        }
        coefficientIndex++;
      }
    }

    return coeffs;
  }

  /**
   * Converts packed (half-complex) spectrum to time samples.
   * @param {Float32Array} packedCoefficients Spectrum from decodeCoefficients.
   * @returns {Float32Array} Time-domain block of frame length.
   */
  inversePackedRdft(packedCoefficients) {
    const n = this.frameLength;
    const data = packedCoefficients.slice(0, n);

    const dc = data[0];
    const nyquist = data[1];
    data[0] = f32(HALF * f32(dc + nyquist));
    data[1] = f32(HALF * f32(dc - nyquist));

    const quarterLength = n >> QUARTER_DIVISOR_SHIFT;
    for (let i = 1; i < quarterLength; i++) {
      const i1 = 2 * i;
      const i2 = n - i1;

      const d01 = data[i1];
      const d02 = data[i2];
      const d11 = data[i1 + 1];
      const d12 = data[i2 + 1];

      const evenRe = f32(HALF * f32(d01 + d02));
      const oddIm = f32(HALF * f32(d01 - d02));
      const evenIm = f32(HALF * f32(d11 - d12));
      const oddRe = f32(-HALF * f32(d11 + d12));

      const cosValue = this.rdftCosTable[i];
      const sinValue = this.rdftSinTable[i];

      const oddReCos = f32(oddRe * cosValue);
      const oddImSin = f32(oddIm * sinValue);
      const oddImCos = f32(oddIm * cosValue);
      const oddReSin = f32(oddRe * sinValue);

      data[i1] = f32(f32(evenRe + oddReCos) - oddImSin);
      data[i1 + 1] = f32(f32(evenIm + oddImCos) + oddReSin);
      data[i2] = f32(f32(evenRe - oddReCos) + oddImSin);
      data[i2 + 1] = f32(f32(f32(-evenIm) + oddImCos) + oddReSin);
    }

    this.forwardFftInPlace(data);
    return data;
  }

  /**
   * Cross-fades the overlap region with the previous block and stores the new tail.
   * @param {Float32Array} samples Time-domain block, modified in place.
   */
  applyOverlap(samples) {
    const overlap = this.overlapLength;
    if (!this.firstFrame) {
      for (let i = 0; i < overlap; i++) {
        const fading = f32(this.previousOverlap[i] * (overlap - i));
        const rising = f32(samples[i] * i);
        samples[i] = f32(f32(fading + rising) / overlap);
      }
    }

    this.previousOverlap.set(samples.subarray(this.frameLength - overlap, this.frameLength));
    this.firstFrame = false;
  }

  /**
   * In-place radix-2 complex FFT over interleaved float32 pairs.
   * @param {Float32Array} data Interleaved complex values (frame length floats).
   */
  forwardFftInPlace(data) {
    const n = data.length >> 1;
    for (let i = 0; i < n; i++) {
      const j = this.fftBitReverse[i];
      if (j > i) {
        const i2 = i << 1;
        const j2 = j << 1;
        const tr = data[i2];
        const ti = data[i2 + 1];
        data[i2] = data[j2];
        data[i2 + 1] = data[j2 + 1];
        data[j2] = tr;
        data[j2 + 1] = ti;
      }
    }

    const twiddles = this.fftTwiddles;
    for (let length = 2; length <= n; length <<= 1) {
      const halfSize = length >> 1;
      const step = n / length;

      for (let i = 0; i < n; i += length) {
        let twiddleIndex = 0;
        for (let j = 0; j < halfSize; j++) {
          const wr = twiddles[twiddleIndex << 1];
          const wi = twiddles[(twiddleIndex << 1) + 1];

          const evenIndex = (i + j) << 1;
          const oddIndex = (i + j + halfSize) << 1;

          const er = data[evenIndex];
          const ei = data[evenIndex + 1];
          const oddRe = data[oddIndex];
          const oddIm = data[oddIndex + 1];

          const tr = f32(f32(wr * oddRe) - f32(wi * oddIm));
          const ti = f32(f32(wr * oddIm) + f32(wi * oddRe));

          data[evenIndex] = f32(er + tr);
          data[evenIndex + 1] = f32(ei + ti);
          data[oddIndex] = f32(er - tr);
          data[oddIndex + 1] = f32(ei - ti);

          twiddleIndex += step;
        }
      }
    }
  }
}
