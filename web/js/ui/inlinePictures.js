/**
 * The numbered pictures of the message texts: the "@G<n>" pictures that RichTextDraw (game/ui/RichText.c) draws between the
 * lines of a rich text, in the message dialogs and in the mission briefings.
 */
import { groupRuntimeId } from "../sim/buildingImages.js";
import { locateRuntimeImage } from "../core/startup.js";

/** Image group of the pictures inside a text (inlineImageFirst of RichTextState). */
export const INLINE_PICTURE_GROUP = 10;
/** A picture starts 8 pixels below the top of its line (RichTextDraw). */
export const INLINE_PICTURE_DROP = 8;
/** Pixels per text block, and the pixels RichTextDraw takes off when it centres a picture. */
const BLOCK = 16;
const CENTRE_TRIM = 4;
const LEFT_TRIM = 4;

/**
 * Loads one picture of an image group with its size.
 * @param {Object} context game context with the runtime images
 * @param {number} group image group number
 * @param {number} offset images after the first image of the group
 * @returns {Promise<{url: string, width: number, height: number} | null>} the picture, or null when there is none
 */
export async function groupPicture(context, group, offset) {
  const base = groupRuntimeId(context, group);
  const location = base === null ? null : locateRuntimeImage(context.runtimeImages ?? [], base + offset);
  const url = location ? await context.sprites.imageUrl(location.library, location.imageIndex).catch(() => null) : null;
  if (!url) return null;
  const size = await new Promise((resolve) => { const probe = new Image(); probe.onload = () => resolve(probe); probe.onerror = () => resolve(null); probe.src = url; });
  return size ? { url, width: size.naturalWidth, height: size.naturalHeight } : null;
}

/**
 * Loads the pictures a rich text names with "@G<n>".
 * @param {Object} context game context with the runtime images
 * @param {string} content rich text with its markup
 * @returns {Promise<Map<number, {url: string, width: number, height: number} | null>>} the pictures by number, counted from 1
 */
export async function inlinePictures(context, content) {
  const numbers = new Set([...content.matchAll(/@G(\d+)/g)].map(([, number]) => Number(number)));
  return new Map(await Promise.all([...numbers].map(async (number) => [number, await groupPicture(context, INLINE_PICTURE_GROUP, number - 1)])));
}

/**
 * Left of a picture from the left edge of the text (RichTextDraw): centred in the width of the text frame.
 * @param {number} textBlocks width of the text frame in blocks (textWidthBlocks)
 * @param {number} width picture width in pixels
 * @returns {number} pixels right of the text's left edge
 */
export function inlinePictureLeft(textBlocks, width) {
  return Math.trunc((textBlocks * BLOCK - width - CENTRE_TRIM) / 2) - LEFT_TRIM;
}
