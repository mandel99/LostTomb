/**
 * Pictures of the empire editor: the window pictures by role and the object pictures by runtime image id, which load
 * when they are first drawn. The image records are read once, so sizes are known without waiting.
 */
import { tagImageUrl } from "../../uiTextures.js";
import { locateRuntimeImage } from "../../../core/startup.js";
import { groupRuntimeId } from "../../../sim/buildingImages.js";

/** Image tags of the window. */
const ImageTag = Object.freeze({ Border: 441, Banner: 491, Dots: 418, Land: 447, Ship: 448, EmpireMap: 576 });
/** First and last ornament. */
const ORNAMENT_TAGS = Object.freeze({ base: 459, limit: 460 });
/** Picture a new object of each kind starts with (empireModeImageTags). */
const KIND_TAGS = Object.freeze([460, 399, 449, 446, 447]);

/** Decoded pictures by address, kept for the whole game. */
const decoded = new Map();

/**
 * Decodes a picture once.
 * @param {string|null} url picture address
 * @returns {Promise<HTMLImageElement|null>} the picture, or null when there is none
 */
function loadPicture(url) {
  if (!url) return Promise.resolve(null);
  if (!decoded.has(url)) {
    decoded.set(url, new Promise((resolve) => {
      const picture = new Image();
      picture.onload = () => resolve(picture);
      picture.onerror = () => resolve(null);
      picture.src = url;
    }));
  }
  return decoded.get(url);
}

/** Pictures and image records of one opening of the editor. */
export class EmpireArt {
  #context;
  #libraries = new Map();
  #pictures = new Map();
  #onLoad = () => {};

  /** @param {object} context render context */
  constructor(context) {
    this.#context = context;
    /** First and last ornament picture. */
    this.ornaments = { base: groupRuntimeId(context, ORNAMENT_TAGS.base) ?? 0, limit: groupRuntimeId(context, ORNAMENT_TAGS.limit) ?? 0 };
  }

  /**
   * Loads the window pictures and all image records.
   * @returns {Promise<EmpireArt>} this object
   */
  async load() {
    const context = this.#context;
    const names = new Set((context.runtimeImages ?? []).map((entry) => locateRuntimeImage(context.runtimeImages, entry.first)?.library).filter(Boolean));
    await Promise.all([...names].map(async (name) => this.#libraries.set(name, await context.sprites.library(name))));
    const tag = async (group, offset) => loadPicture(await tagImageUrl(context, group, offset));
    const banner = groupRuntimeId(context, ImageTag.Banner);
    this.bannerAnimation = banner ? this.record(banner)?.animation ?? null : null;
    const frames = Array.from({ length: Math.max(1, this.bannerAnimation?.sprites ?? 0) + 1 }, (_, i) => i);
    [this.background, this.dot, this.point, this.land, this.ship, this.border, this.banners] = await Promise.all([
      tag(ImageTag.EmpireMap, 0), tag(ImageTag.Dots, 1), tag(ImageTag.Dots, 2), tag(ImageTag.Land, 0), tag(ImageTag.Ship, 0),
      Promise.all([0, 1, 2, 3].map((i) => tag(ImageTag.Border, i))), Promise.all(frames.map((i) => tag(ImageTag.Banner, i))),
    ]);
    return this;
  }

  /**
   * Sets what runs when a late picture arrived.
   * @param {() => void} callback paints the map again
   * @returns {void}
   */
  whenLoaded(callback) {
    this.#onLoad = callback;
  }

  /**
   * Image record of a runtime image.
   * @param {number} id runtime image id
   * @returns {object|null} the record, or null when no library holds it
   */
  record(id) {
    const location = locateRuntimeImage(this.#context.runtimeImages, id);
    return location ? this.#libraries.get(location.library)?.images[location.imageIndex] ?? null : null;
  }

  /**
   * Size of a runtime image.
   * @param {number} id runtime image id
   * @returns {{width: number, height: number}} the size, zero for an unknown image
   */
  sizeOf(id) {
    const { width = 0, height = 0 } = this.record(id) ?? {};
    return { width, height };
  }

  /**
   * Picture of a runtime image; the first request starts its loading.
   * @param {number} id runtime image id
   * @returns {HTMLImageElement|null} the picture, or null until it is loaded
   */
  picture(id) {
    if (!this.#pictures.has(id)) {
      this.#pictures.set(id, null);
      const location = locateRuntimeImage(this.#context.runtimeImages, id);
      if (location) {
        void this.#context.sprites.imageUrl(location.library, location.imageIndex).then(loadPicture).then((picture) => {
          this.#pictures.set(id, picture);
          if (picture) this.#onLoad();
        });
      }
    }
    return this.#pictures.get(id);
  }

  /**
   * First picture of a new object.
   * @param {number} kind object kind
   * @returns {number} runtime image id
   */
  firstOfKind(kind) {
    return groupRuntimeId(this.#context, KIND_TAGS[Math.min(kind, KIND_TAGS.length - 1)]) ?? 0;
  }
}
