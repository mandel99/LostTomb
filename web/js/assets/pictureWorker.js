/**
 * Worker of pictureEncoder.js: turns the pictures it receives into PNG files. Browsers encode a canvas of
 * the page only while the page is idle, which a running city hardly ever is; a worker encodes at once.
 */

/** Encodes the picture `{ id, bitmap }` and answers `{ id, blob }`, or `{ id, error }` when that fails. */
onmessage = async ({ data: { id, bitmap } }) => {
  try {
    const canvas = new OffscreenCanvas(bitmap.width, bitmap.height);
    canvas.getContext("2d").drawImage(bitmap, 0, 0);
    bitmap.close();
    postMessage({ id, blob: await canvas.convertToBlob({ type: "image/png" }) });
  } catch (error) {
    postMessage({ id, error: error.message });
  }
};
