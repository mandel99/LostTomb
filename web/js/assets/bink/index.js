/**
 * Public entry point of the Bink (.bik) BIKf video and RDFT audio decoder.
 *
 * Usage:
 *   const movie = parseBink(bytes);
 *   const decoder = new BinkVideoDecoder(movie);
 *   const audio = new BinkAudioDecoder(movie.audioTracks[0]);
 *   for (let i = 0; i < movie.frameCount; i++) {
 *     const { audioPackets, video } = movie.readFrame(i);
 *     const frame = decoder.decode({ video });
 *     yuvToRgba(frame, rgba);
 *   }
 */

import { parseBinkHeader, readBinkFramePacket } from "./binkFile.js";

export { BitReaderLE } from "./bitReader.js";
export { BinkVideoDecoder, yuvToRgba } from "./binkVideo.js";
export { BinkAudioDecoder } from "./binkAudio.js";

/**
 * Parses a Bink file held in memory.
 * @param {Uint8Array} bytes Whole .bik file contents.
 * @returns {{
 *   width: number, height: number, fpsNumerator: number, fpsDenominator: number,
 *   frameCount: number,
 *   audioTracks: Array<{sampleRate: number, maxDecodedSize: number, isStereo: boolean}>,
 *   frames: Array<{offset: number, size: number, keyframe: boolean}>,
 *   readFrame: (index: number) => {audioPackets: Uint8Array[], video: Uint8Array}
 * }} Header fields, frame index, and a packet reader bound to `bytes`.
 */
export function parseBink(bytes) {
  const header = parseBinkHeader(bytes);
  return {
    ...header,
    /**
     * Returns the audio and video payloads of one frame.
     * @param {number} index Frame number, 0-based.
     * @returns {{audioPackets: Uint8Array[], video: Uint8Array}} Frame payloads.
     */
    readFrame(index) {
      if (!Number.isInteger(index) || index < 0 || index >= header.frames.length) {
        throw new RangeError(`Frame index out of range: ${index}`);
      }
      return readBinkFramePacket(bytes, header.frames[index]);
    },
  };
}
