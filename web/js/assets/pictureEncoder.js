/**
 * PNG pictures of canvases for HTML and CSS. The encoding runs in a worker (pictureWorker.js), because the page's
 * own encoder waits for idle time: over a running city every picture of a window would open it a second later.
 */

/** The worker once started, or null where workers are missing or fail. */
let worker;
/** Pictures sent to the worker, by number: the functions that settle their promises. */
const waiting = new Map();
let lastId = 0;

/** Returns the shared worker, starting it the first time; null when the browser cannot run it. */
function pictureWorker() {
  if (worker !== undefined) return worker;
  worker = null;
  if (typeof Worker === "undefined") return worker;
  worker = new Worker(new URL("./pictureWorker.js", import.meta.url), { type: "module" });
  worker.onmessage = ({ data: { id, blob, error } }) => {
    const { resolve, reject } = waiting.get(id);
    waiting.delete(id);
    if (blob) resolve(blob);
    else reject(new Error(error));
  };
  worker.onerror = () => {
    worker = null;
    for (const { reject } of waiting.values()) reject(new Error("The picture worker failed."));
    waiting.clear();
  };
  return worker;
}

/**
 * Returns the PNG blob URL of a finished canvas; the canvas is empty afterwards.
 * @param {OffscreenCanvas} canvas the drawn picture
 * @returns {Promise<string>} blob URL usable in <img> and CSS
 */
export async function canvasUrl(canvas) {
  const encoder = pictureWorker();
  if (!encoder) return URL.createObjectURL(await canvas.convertToBlob({ type: "image/png" }));
  const bitmap = canvas.transferToImageBitmap();
  const blob = await new Promise((resolve, reject) => {
    lastId += 1;
    waiting.set(lastId, { resolve, reject });
    encoder.postMessage({ id: lastId, bitmap }, [bitmap]);
  });
  return URL.createObjectURL(blob);
}
