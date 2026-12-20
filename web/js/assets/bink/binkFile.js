/**
 * Bink (BIKf) container parser: header, audio track info, frame index and
 * per-frame packet extraction. Port of the C# BinkFile and
 * BinkSequentialPacketReader.
 */

/** Mask that keeps the three signature bytes of the codec tag. */
const BIK_TAG_MASK = 0x00ffffff;
/** Signature bytes 'B','I','K' read as a little-endian 24-bit value. */
const BIK_TAG = 0x004b4942;
/** Revision byte ('f') of the only supported container version. */
const SUPPORTED_REVISION = 0x66;
/** Bit in the 16-bit audio flags that marks stereo audio. */
const AUDIO_FLAG_STEREO = 0x2000;
/** Bit in the 16-bit audio flags that selects DCT (unsupported) audio. */
const AUDIO_FLAG_USE_DCT = 0x1000;
/** Bit 0 of a frame index entry marks a keyframe; bits 1.. hold the offset. */
const FRAME_KEYFRAME_BIT = 1;
/** Container header bytes counted before the declared file size. */
const SIZE_FIELD_BASE = 8;
/** Bytes of the audio size prefix at the start of every frame. */
const AUDIO_SIZE_FIELD = 4;
/** Bytes of the decoded-sample-count field following the audio size. */
const AUDIO_SAMPLE_COUNT_FIELD = 4;
/** Audio size at or below this value carries no audio payload. */
const MIN_AUDIO_SIZE_WITH_PAYLOAD = 3;
/** Video flags value that must be zero (no alpha, grayscale or scaling). */
const REQUIRED_VIDEO_FLAGS = 0;
/** The runtime supports exactly one audio track. */
const SUPPORTED_AUDIO_TRACK_COUNT = 1;
/** Largest value of a 32-bit unsigned integer. */
const UINT32_MAX = 0xffffffff;

/**
 * Clears bit 0 of an unsigned 32-bit value.
 * @param {number} value Unsigned 32-bit value.
 * @returns {number} Value with bit 0 cleared.
 */
function clearLowBit(value) {
  return (value & ~FRAME_KEYFRAME_BIT) >>> 0;
}

/**
 * Parses the Bink header and the frame index table.
 * @param {Uint8Array} bytes Whole file contents.
 * @returns {{
 *   width: number, height: number, fpsNumerator: number, fpsDenominator: number,
 *   frameCount: number, audioTracks: Array<{sampleRate: number, maxDecodedSize: number, isStereo: boolean}>,
 *   frames: Array<{offset: number, size: number, keyframe: boolean}>
 * }} Parsed file description.
 */
export function parseBinkHeader(bytes) {
  if (!(bytes instanceof Uint8Array)) {
    throw new TypeError("parseBinkHeader expects a Uint8Array.");
  }
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  let pos = 0;
  const readUint32 = () => {
    const value = view.getUint32(pos, true);
    pos += 4;
    return value;
  };
  const readUint16 = () => {
    const value = view.getUint16(pos, true);
    pos += 2;
    return value;
  };

  const codecTag = readUint32();
  if ((codecTag & BIK_TAG_MASK) !== BIK_TAG) {
    throw new Error("Unsupported file signature. Expected a plain BIK file.");
  }
  const revision = (codecTag >>> 24) & 0xff;
  if (revision !== SUPPORTED_REVISION) {
    throw new Error("Only BIKf video files are supported by the runtime decoder.");
  }

  const declaredFileSize = readUint32() + SIZE_FIELD_BASE;
  if (declaredFileSize > UINT32_MAX) {
    throw new RangeError("Declared file size overflows.");
  }
  const frameCount = readUint32();
  readUint32(); // largest frame size
  readUint32(); // unknown Bink 1 header field
  const width = readUint32();
  const height = readUint32();
  const fpsNumerator = readUint32();
  const fpsDenominator = readUint32();
  const videoFlags = readUint32();
  const audioTrackCount = readUint32();

  if (videoFlags !== REQUIRED_VIDEO_FLAGS) {
    throw new Error("Only plain YUV BIKf videos without alpha, grayscale, or scaling flags are supported.");
  }
  if (audioTrackCount !== SUPPORTED_AUDIO_TRACK_COUNT) {
    throw new Error("Only single-track BIKf files are supported.");
  }

  const maxDecodedSize = readUint32();
  const sampleRate = readUint16();
  const flags = readUint16();
  if ((flags & AUDIO_FLAG_USE_DCT) !== 0) {
    throw new Error("Only RDFT Bink audio is supported.");
  }
  const audioTrack = {
    sampleRate,
    maxDecodedSize,
    isStereo: (flags & AUDIO_FLAG_STEREO) !== 0,
  };

  readUint32(); // Bink audio track id

  let nextPos = readUint32();
  let nextKeyframe = true;
  const frames = [];
  for (let i = 0; i < frameCount; i++) {
    const keyframe = nextKeyframe;
    const offset = clearLowBit(nextPos);
    if (i === frameCount - 1) {
      nextPos = declaredFileSize;
      nextKeyframe = false;
    } else {
      const rawNextPos = readUint32();
      nextKeyframe = (rawNextPos & FRAME_KEYFRAME_BIT) !== 0;
      nextPos = clearLowBit(rawNextPos);
    }
    if (nextPos <= offset) {
      throw new Error("Invalid frame index table.");
    }
    frames.push({ offset, size: nextPos - offset, keyframe });
  }

  return {
    width,
    height,
    fpsNumerator,
    fpsDenominator,
    frameCount,
    audioTracks: [audioTrack],
    frames,
  };
}

/**
 * Returns a bounds-checked view of `count` bytes starting at `start`.
 * @param {Uint8Array} bytes Whole file contents.
 * @param {number} start Absolute start offset.
 * @param {number} count Byte count.
 * @param {string} description Label used in error messages.
 * @returns {Uint8Array} Subarray view of the payload.
 */
function readExact(bytes, start, count, description) {
  if (count < 0) {
    throw new Error(`Negative ${description} size.`);
  }
  if (start + count > bytes.length) {
    throw new Error(`Unexpected end of file while reading ${description}.`);
  }
  return bytes.subarray(start, start + count);
}

/**
 * Splits one frame of the file into its audio and video payloads.
 * @param {Uint8Array} bytes Whole file contents.
 * @param {{offset: number, size: number}} entry Frame index entry.
 * @returns {{audioPackets: Uint8Array[], video: Uint8Array}} Frame payloads.
 */
export function readBinkFramePacket(bytes, entry) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  let pos = entry.offset;
  if (pos + AUDIO_SIZE_FIELD > bytes.length) {
    throw new Error("Unexpected end of file while reading frame header.");
  }

  const audioSize = view.getUint32(pos, true);
  pos += AUDIO_SIZE_FIELD;
  let bytesConsumed = AUDIO_SIZE_FIELD;
  if (audioSize > entry.size - bytesConsumed) {
    throw new Error("Audio packet exceeds frame boundary.");
  }

  let encodedSize = 0;
  if (audioSize > MIN_AUDIO_SIZE_WITH_PAYLOAD) {
    pos += AUDIO_SAMPLE_COUNT_FIELD; // decoded sample count, not needed by the runtime path
    bytesConsumed += AUDIO_SAMPLE_COUNT_FIELD;
    encodedSize = audioSize - AUDIO_SAMPLE_COUNT_FIELD;
  }

  const audioPayload = readExact(bytes, pos, encodedSize, "audio payload");
  pos += encodedSize;
  bytesConsumed += audioPayload.length;

  const videoSize = entry.size - bytesConsumed;
  const videoPayload = readExact(bytes, pos, videoSize, "video payload");
  return { audioPackets: [audioPayload], video: videoPayload };
}
