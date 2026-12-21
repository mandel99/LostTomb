/**
 * Pictures of the runtime images (the arrow buttons of the windows) looked up by their runtime id.
 */
import { locateRuntimeImage } from "../core/startup.js";

/**
 * Picture of a runtime image by its runtime id, or "" when it is not loaded.
 * @param {object} context render context with the runtime image table and sprites
 * @param {number} id runtime image id
 * @returns {Promise<string>} image URL
 */
export async function runtimeImageUrl(context, id) {
  const location = locateRuntimeImage(context.runtimeImages, id);
  return location ? ((await context.sprites.imageUrl(location.library, location.imageIndex)) ?? "") : "";
}
