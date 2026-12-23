/**
 * Loads sprite libraries (.sg3 + .555) from the game folder on demand and turns
 * single images into blob URLs for HTML/CSS or into ImageBitmaps for the canvas.
 */
import { canvasUrl } from "./pictureEncoder.js";
import { parseSg3, decodeSg3Layer, pixelFileName, SG3_LAYER } from "./sg3.js";

const DATA_FOLDER = "Data";
/** Images up to this many pixels stay decoded in memory. */
const KEPT_IMAGE_PIXELS = 128 * 128;

export class SpriteCache {
  #folder;
  #libraries = new Map();
  #pixelFiles = new Map();
  #urls = new Map();
  #decoded = new Map();
  /** Parsed libraries and pixel files that have arrived, by name (bitmapNow reads them without waiting). */
  #loadedLibraries = new Map();
  #loadedPixels = new Map();

  constructor(gameFolder) {
    this.#folder = gameFolder;
  }

  /** Parses a library index such as "Pharaoh_Unloaded" once and caches it. */
  async library(name) {
    if (!this.#libraries.has(name)) {
      const load = this.#folder.readBytes(`${DATA_FOLDER}/${name}.sg3`).then((bytes) => {
        const sg3 = parseSg3(bytes);
        this.#loadedLibraries.set(name, sg3);
        return sg3;
      });
      this.#libraries.set(name, load);
    }
    return this.#libraries.get(name);
  }

  /** Reads a .555 pixel file once and caches it. */
  async #pixels(fileName) {
    if (!this.#pixelFiles.has(fileName)) {
      this.#pixelFiles.set(fileName, this.#folder.readBytes(`${DATA_FOLDER}/${fileName}`).then((bytes) => {
        this.#loadedPixels.set(fileName, bytes);
        return bytes;
      }));
    }
    return this.#pixelFiles.get(fileName);
  }

  /**
   * Returns the 0-based image index of `offset` images after the first image of a group.
   * Group tables store game image ids, which count from 1.
   */
  async imageIndex(libraryName, group, offset = 0) {
    const sg3 = await this.library(libraryName);
    const entry = sg3.groups.find((g) => g.group === group);
    if (!entry) throw new Error(`Image group ${group} missing in ${libraryName}`);
    return entry.firstImage - 1 + offset;
  }

  /**
   * Decodes one image (or one layer of an isometric image, see SG3_LAYER) to RGBA pixels. Small images
   * (glyphs, frame tiles, buttons) are decoded once and kept, because the interface draws them again and
   * again; large pictures are decoded on each call. Resolves to null for an empty layer.
   */
  async decode(libraryName, imageIndex, layer = SG3_LAYER.full) {
    const key = `${libraryName}#${imageIndex}#${layer}`;
    const kept = this.#decoded.get(key);
    if (kept) return kept;
    const sg3 = await this.library(libraryName);
    const pixels = await this.#pixels(pixelFileName(sg3, imageIndex, `${libraryName}.sg3`));
    const image = decodeSg3Layer(sg3, imageIndex, pixels, layer);
    if (image && image.width * image.height <= KEPT_IMAGE_PIXELS) this.#decoded.set(key, image);
    return image;
  }

  /**
   * Returns an ImageBitmap for drawing on a canvas, or null when the requested layer is empty.
   * @param {string} libraryName sprite library name
   * @param {number} imageIndex 0-based image index
   * @param {string} layer one of SG3_LAYER
   * @returns {Promise<ImageBitmap | null>} the bitmap
   */
  async bitmap(libraryName, imageIndex, layer = SG3_LAYER.full) {
    const image = await this.decode(libraryName, imageIndex, layer);
    if (!image) return null;
    const { width, height, data } = image;
    return createImageBitmap(new ImageData(data, width, height));
  }

  /**
   * Reads a library and its own pixel file into memory, so bitmapNow can serve its pictures.
   * @param {string} libraryName sprite library name
   * @returns {Promise<void>} resolves when both files are in memory
   */
  async open(libraryName) {
    await Promise.all([this.library(libraryName), this.#pixels(pixelFileName({ images: [{}] }, 0, `${libraryName}.sg3`))]);
  }

  /**
   * Decodes one image at once when its library and pixel file are already in memory (see open), as the native draws
   * straight from its loaded libraries.
   * @param {string} libraryName sprite library name
   * @param {number} imageIndex 0-based image index
   * @returns {{bitmap: ImageBitmap, record: Object} | null} the picture and its library record, or null when a file is not in memory
   */
  bitmapNow(libraryName, imageIndex) {
    const sg3 = this.#loadedLibraries.get(libraryName);
    if (!sg3?.images[imageIndex]) return null;
    const pixels = this.#loadedPixels.get(pixelFileName(sg3, imageIndex, `${libraryName}.sg3`));
    if (!pixels) return null;
    const { width, height, data } = decodeSg3Layer(sg3, imageIndex, pixels, SG3_LAYER.full);
    const canvas = new OffscreenCanvas(width, height);
    canvas.getContext("2d").putImageData(new ImageData(data, width, height), 0, 0);
    return { bitmap: canvas.transferToImageBitmap(), record: sg3.images[imageIndex] };
  }

  /**
   * Whether bitmapNow can decode an image without waiting for a file.
   * @param {string} libraryName sprite library name
   * @param {number} imageIndex 0-based image index
   * @returns {boolean} true when the library and the pixel file of the image are in memory
   */
  isInMemory(libraryName, imageIndex) {
    const sg3 = this.#loadedLibraries.get(libraryName);
    return Boolean(sg3?.images[imageIndex]) && this.#loadedPixels.has(pixelFileName(sg3, imageIndex, `${libraryName}.sg3`));
  }

  /** Returns a cached PNG blob URL of a group image, usable in <img> or CSS. */
  async groupUrl(libraryName, group, offset = 0) {
    const key = `${libraryName}/${group}/${offset}`;
    if (!this.#urls.has(key)) {
      this.#urls.set(key, this.#imageUrl(libraryName, await this.imageIndex(libraryName, group, offset)));
    }
    return this.#urls.get(key);
  }

  /** Returns a cached PNG blob URL of an image by its index in a library. */
  async imageUrl(libraryName, imageIndex) {
    const key = `${libraryName}#${imageIndex}`;
    if (!this.#urls.has(key)) this.#urls.set(key, this.#imageUrl(libraryName, imageIndex));
    return this.#urls.get(key);
  }

  /** Renders an image through an offscreen canvas into a PNG blob URL. */
  async #imageUrl(libraryName, imageIndex) {
    const { width, height, data } = await this.decode(libraryName, imageIndex);
    const canvas = new OffscreenCanvas(width, height);
    canvas.getContext("2d").putImageData(new ImageData(data, width, height), 0, 0);
    return canvasUrl(canvas);
  }
}
