/**
 * Compresses saved-game chunks away from the page's own thread (chunkWorker.js), or on it where workers are missing.
 */
import { compressedChunkBytes } from "./pkCompress.js";

/** The worker once started, or null where workers are missing or fail. */
let worker;
/** Requests sent to the worker, by number: their chunks and the functions that settle their promises. */
const waiting = new Map();
let lastId = 0;

/** Returns the shared worker, starting it the first time; null when the browser cannot run it. */
function chunkWorker() {
  if (worker !== undefined) return worker;
  worker = null;
  if (typeof Worker === "undefined") return worker;
  worker = new Worker(new URL("./chunkWorker.js", import.meta.url), { type: "module" });
  worker.onmessage = ({ data: { id, parts, error } }) => {
    const { resolve, reject } = waiting.get(id);
    waiting.delete(id);
    if (parts) resolve(parts);
    else reject(new Error(error));
  };
  worker.onerror = () => {
    worker = null;
    // A worker that cannot start leaves the work to the page.
    for (const { chunks, resolve } of waiting.values()) resolve(chunks.map((data) => compressedChunkBytes(data)));
    waiting.clear();
  };
  return worker;
}

/**
 * Compresses chunks into their stored bytes (header and stream, see compressedChunkBytes).
 * @param {Uint8Array[]} chunks chunk bytes; the caller's arrays are not changed
 * @returns {Promise<Uint8Array[]>} the stored bytes in the same order
 */
export async function compressChunks(chunks) {
  const compressor = chunkWorker();
  if (!compressor) return chunks.map((data) => compressedChunkBytes(data));
  return new Promise((resolve, reject) => {
    lastId += 1;
    waiting.set(lastId, { chunks, resolve, reject });
    compressor.postMessage({ id: lastId, chunks });
  });
}
