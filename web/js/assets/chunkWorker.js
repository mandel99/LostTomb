/**
 * Worker of chunkCompressor.js: compresses the chunks of a saved game, so an autosave does not hold up the running city.
 */
import { compressedChunkBytes } from "./pkCompress.js";

/** Compresses the chunks `{ id, chunks }` and answers `{ id, parts }`, or `{ id, error }` when that fails. */
onmessage = ({ data: { id, chunks } }) => {
  try {
    const parts = chunks.map((data) => compressedChunkBytes(data));
    postMessage({ id, parts }, parts.map((part) => part.buffer));
  } catch (error) {
    postMessage({ id, error: error.message });
  }
};
