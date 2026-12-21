/**
 * Number drawn on a map flag (native CityDrawWalker MapFlag case, drawNumber with runtime image 107 as the font's first image).
 * The native text is the space prefix, the decimal digits and one trailing space, drawn by BitmapTextDrawNative with the
 * plain font spacing (space 6, no gap, baseline 11) in colour 0. Each glyph is drawn through BitmapFontDrawGlyph: the
 * glyph image is `first + glyph - 1`, placed three pixels above the pen y (digits carry no accent shift).
 * Sources: game/rendering/WalkerDraw.c, game/ui/BitmapFont.c, game/platform/WindowsStartupHost.c (ImageFontView).
 */
import { locateRuntimeImage } from "../core/startup.js";
import { glyphOf, colourGlyph } from "../ui/gameFont.js";

/** Runtime image id that is the first image of the flag number font (the literal font argument of the native MapFlag draw). */
export const FLAG_FONT_FIRST_IMAGE = 107;
/** Advance of a space with the plain font (native drawSpace). */
const SPACE_ADVANCE = 6;
/** Pixels a glyph is drawn above the pen y (BitmapFontDrawGlyph y - 3). */
const GLYPH_RAISE = 3;
/** Draw type of a glyph drawn in the text colour (ImageDrawCompressedColor). */
const DRAW_TYPE_COMPRESSED_COLOR = 20;
/** Text colour of the flag number (the native colour argument is 0, black in RGB565). */
const NUMBER_COLOUR = 0;
/** Load states of a glyph in the per-renderer cache. */
const caches = new WeakMap();

/**
 * Returns the picture of a font glyph, starting its load on first use.
 * @param {Object} renderer the city renderer (sprites, runtimeImages, onImageReady, disposed)
 * @param {number} imageId runtime image id of the glyph
 * @returns {{canvas: (ImageBitmap|OffscreenCanvas), width: number, height: number}|null} the glyph, or null while loading or missing
 */
function glyphPicture(renderer, imageId) {
  let cache = caches.get(renderer);
  if (!cache) {
    cache = new Map();
    caches.set(renderer, cache);
  }
  if (cache.has(imageId)) return cache.get(imageId);
  cache.set(imageId, null);
  const location = locateRuntimeImage(renderer.runtimeImages, imageId);
  if (!location) return null;
  Promise.all([renderer.sprites.library(location.library), renderer.sprites.decode(location.library, location.imageIndex)])
    .then(([library, picture]) => {
      if (renderer.disposed) return;
      const solid = library.images[location.imageIndex].type === DRAW_TYPE_COMPRESSED_COLOR;
      const tinted = colourGlyph(picture, NUMBER_COLOUR, solid);
      const canvas = new OffscreenCanvas(tinted.width, tinted.height);
      canvas.getContext("2d").putImageData(new ImageData(tinted.data, tinted.width, tinted.height), 0, 0);
      cache.set(imageId, { canvas, width: tinted.width, height: tinted.height });
      renderer.onImageReady?.();
    })
    .catch(() => {});
  return null;
}

/**
 * Draws the number of a map flag with the pen at (x, y).
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer
 * @param {Object} renderer the city renderer
 * @param {number} value flag number (1 or more)
 * @param {number} x pen x in canvas pixels
 * @param {number} y pen y in canvas pixels
 * @returns {void}
 */
export function drawFlagNumber(ctx, renderer, value, x, y) {
  let pen = x;
  for (const character of ` ${value} `) {
    const glyph = character === " " ? 0 : glyphOf(character);
    if (glyph === 0) {
      pen += SPACE_ADVANCE;
      continue;
    }
    const picture = glyphPicture(renderer, FLAG_FONT_FIRST_IMAGE + glyph - 1);
    if (!picture) return;
    ctx.drawImage(picture.canvas, Math.round(pen), Math.round(y - GLYPH_RAISE));
    pen += picture.width;
  }
}
