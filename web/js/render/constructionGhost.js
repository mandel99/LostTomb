/**
 * Draws the construction preview of the web port: the tiles a building would cover, in green when the site
 * is valid and red when it is not, as the native construction ghost does. A valid single building is drawn as
 * its own sprite in the valid colour (CityBuildingGhost DrawValid); a blocked one shows the red mask per tile.
 */
import { TILE_HALF_WIDTH, TILE_HALF_HEIGHT } from "./cityGeometry.js";
import { locateTagImage } from "../core/startup.js";
import { colourGlyph, glyphOf } from "../ui/gameFont.js";
import { locateRuntimeImage } from "../core/startup.js";
import { footprintTiles } from "../assets/sg3.js";

/** Image group of the placement mask picture (ImageGroupPlacementMask) drawn once per tile of a preview. */
const PLACEMENT_MASK_GROUP = 518;
/** Mask colours of CityBuildingGhost's DrawMask calls (RGB565): a tile that takes the building, and one that blocks it. */
const MASK_VALID = 8163;
const MASK_INVALID = 63587;
/** The decoded placement mask picture (its opaque pixels are the diamond), set by `loadGhostMask`. */
let maskPicture = null;

/**
 * Loads the placement mask picture and tints it with the two mask colours (ImageDrawMasked ANDs the channels).
 * Until it is loaded the preview falls back to flat translucent diamonds.
 * @param {object} context game context holding the sprite cache and the image tags
 * @returns {Promise<void>} resolves when the pictures are ready
 */
export async function loadGhostMask(context) {
  const first = locateTagImage(context.imageTags, PLACEMENT_MASK_GROUP);
  if (!first) return;
  maskPicture = await context.sprites.decode(first.library, first.imageIndex);
}

/** Channel expansion of the 565 pixel format back to eight bits. */
const expand5 = (value) => (value << 3) | (value >> 2);
const expand6 = (value) => (value << 2) | (value >> 4);

/**
 * Masks the screen under the placement picture (ImageDrawMasked, SpriteRleBlit RleMask): every pixel the picture draws
 * has its destination channels ANDed with the mask colour, so the terrain and buildings under the tile show through
 * in the mask colour.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {number} left left of the picture in canvas pixels
 * @param {number} top top of the picture in canvas pixels
 * @param {number} colour mask colour in RGB565
 * @param {{width: number, height: number, data: Uint8ClampedArray}} [picture] decoded picture whose opaque pixels mask
 *   the screen; the placement mask picture by default
 * @returns {void}
 */
function maskScreen(ctx, left, top, colour, picture = maskPicture) {
  const { width, height, data: shape } = picture;
  const x0 = Math.max(0, left);
  const y0 = Math.max(0, top);
  const x1 = Math.min(ctx.canvas.width, left + width);
  const y1 = Math.min(ctx.canvas.height, top + height);
  if (x1 <= x0 || y1 <= y0) return;
  const screen = ctx.getImageData(x0, y0, x1 - x0, y1 - y0);
  const red = colour >> 11;
  const green = (colour >> 5) & 63;
  const blue = colour & 31;
  const pixels = screen.data;
  for (let y = y0; y < y1; y += 1) {
    for (let x = x0; x < x1; x += 1) {
      if (shape[((y - top) * width + (x - left)) * 4 + 3] === 0) continue;
      const at = ((y - y0) * (x1 - x0) + (x - x0)) * 4;
      pixels[at] = expand5((pixels[at] >> 3) & red);
      pixels[at + 1] = expand6((pixels[at + 1] >> 2) & green);
      pixels[at + 2] = expand5((pixels[at + 2] >> 3) & blue);
    }
  }
  ctx.putImageData(screen, x0, y0);
}

/** Pixel rows of one tile diamond, the step of the sprite's footprint rows. */
const DIAMOND_ROWS = 30;
/** Pixels between the left corners of neighbouring footprint tiles along one side of a sprite. */
const TILE_STEP = 60;
/** Tinted building sprites by runtime image id: a canvas, or null while the decode runs or when it failed. */
const tintedSprites = new Map();

/**
 * Returns the building sprite in the valid colour, starting its decode on first use (DrawValid: the sprite
 * with the valid mask applied to its channels).
 * @param {{runtimeImages: Array, sprites: {decode: function}, onImageReady?: function}} renderer city renderer
 * @param {number} imageId runtime image id of the building picture
 * @returns {OffscreenCanvas|null} the tinted sprite, or null while it loads
 */
function tintedSprite(renderer, imageId) {
  if (tintedSprites.has(imageId)) return tintedSprites.get(imageId);
  tintedSprites.set(imageId, null);
  const location = locateRuntimeImage(renderer.runtimeImages, imageId);
  if (!location) return null;
  renderer.sprites.decode(location.library, location.imageIndex).then((picture) => {
    const tinted = colourGlyph(picture, MASK_VALID, false);
    const canvas = new OffscreenCanvas(tinted.width, tinted.height);
    canvas.getContext("2d").putImageData(new ImageData(tinted.data, tinted.width, tinted.height), 0, 0);
    tintedSprites.set(imageId, canvas);
    renderer.onImageReady?.();
  }).catch(() => {});
  return null;
}

/**
 * Draws a valid building's sprite in the valid colour, bottom-anchored at the cursor tile as ImageDraw and
 * ImageDrawIsometricTop place it.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {object} renderer city renderer
 * @param {{image: number, anchor: {x: number, y: number}}} ghost preview with the building picture and cursor tile
 * @returns {boolean} true when the sprite was drawn
 */
function drawSprite(ctx, renderer, ghost) {
  const sprite = tintedSprite(renderer, ghost.image);
  if (!sprite) return false;
  const { sx, sy } = renderer.tileCentre(ghost.anchor.x, ghost.anchor.y);
  const tiles = footprintTiles(sprite.width);
  const left = sx - TILE_HALF_WIDTH - (tiles - 1) * (TILE_STEP / 2);
  const top = sy - TILE_HALF_HEIGHT - (sprite.height - tiles * DIAMOND_ROWS);
  ctx.drawImage(sprite, Math.round(left), Math.round(top));
  return true;
}

/** Decoded pictures for masked draws by runtime image id: the picture, or null while the decode runs or when it failed. */
const maskedPictures = new Map();

/**
 * Masks the screen under any picture (native ImageDrawMasked of a plain image): the pixels the picture draws take the
 * valid or invalid mask colour. The picture's decode starts on first use; nothing is masked until it is ready.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{runtimeImages: Array, sprites: {decode: function}, onImageReady?: function}} renderer city renderer
 * @param {number} imageId runtime image id of the picture
 * @param {number} left left of the picture in canvas pixels (the native draw position)
 * @param {number} top top of the picture in canvas pixels
 * @param {boolean} valid true for the valid colour
 * @returns {void}
 */
export function drawMaskedPicture(ctx, renderer, imageId, left, top, valid) {
  if (!maskedPictures.has(imageId)) {
    maskedPictures.set(imageId, null);
    const location = locateRuntimeImage(renderer.runtimeImages, imageId);
    if (location) {
      renderer.sprites.decode(location.library, location.imageIndex).then((picture) => {
        maskedPictures.set(imageId, picture);
        renderer.onImageReady?.();
      }).catch(() => {});
    }
  }
  const picture = maskedPictures.get(imageId);
  if (picture) maskScreen(ctx, Math.round(left), Math.round(top), valid ? MASK_VALID : MASK_INVALID, picture);
}

/** Fill of a tile that can take the building. */
export const GHOST_VALID_COLOUR = "rgba(64, 200, 84, 0.55)";

/** Fill of a tile that blocks the building. */
export const GHOST_INVALID_COLOUR = "rgba(224, 56, 56, 0.55)";

/**
 * Draws one preview tile centred on a screen point: the native placement mask picture in the tile's colour, or a
 * flat diamond while the picture is not loaded.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {number} cx tile centre x in canvas pixels
 * @param {number} cy tile centre y in canvas pixels
 * @param {boolean} valid true when the tile takes the building
 * @returns {void}
 */
export function drawMaskDiamond(ctx, cx, cy, valid) {
  if (maskPicture) {
    maskScreen(ctx, Math.round(cx - maskPicture.width / 2), Math.round(cy - TILE_HALF_HEIGHT), valid ? MASK_VALID : MASK_INVALID);
    return;
  }
  ctx.fillStyle = valid ? GHOST_VALID_COLOUR : GHOST_INVALID_COLOUR;
  ctx.beginPath();
  ctx.moveTo(cx, cy - TILE_HALF_HEIGHT);
  ctx.lineTo(cx + TILE_HALF_WIDTH, cy);
  ctx.lineTo(cx, cy + TILE_HALF_HEIGHT);
  ctx.lineTo(cx - TILE_HALF_WIDTH, cy);
  ctx.closePath();
  ctx.fill();
}

/**
 * Draws the placement preview over the city view.
 * @param {CanvasRenderingContext2D} ctx canvas context to draw on
 * @param {{tileCentre: function(number, number): {sx: number, sy: number}}} renderer city renderer that maps tiles to canvas pixels
 * @param {{tiles: Array<{x: number, y: number}>, valid: boolean}} ghost tiles covered by the preview and its validity
 * @returns {void}
 */
export function drawGhost(ctx, renderer, ghost) {
  if (!ghost) return;
  if (ghost.cells) {
    // A drag preview colours every cell by its own validity.
    for (const cell of ghost.cells) {
      const { sx, sy } = renderer.tileCentre(cell.x, cell.y);
      drawMaskDiamond(ctx, sx, sy, cell.valid);
    }
    return;
  }
  if (ghost.parts && ghost.parts.length > 0) {
    // A gate strip that fits is drawn as its part pictures in view order.
    for (const part of ghost.parts) drawSprite(ctx, renderer, part);
    return;
  }
  if (!ghost.tiles || ghost.tiles.length === 0) return;
  if (ghost.valid && ghost.image && ghost.anchor && drawSprite(ctx, renderer, ghost)) return;
  for (const tile of ghost.tiles) {
    const { sx, sy } = renderer.tileCentre(tile.x, tile.y);
    drawMaskDiamond(ctx, sx, sy, ghost.valid);
  }
}

/** Image group of the small bitmap font that writes construction costs (native fontIdSmall). */
const COST_FONT_GROUP = 634;
/** Characters of a cost label: the prefix (native '@', which the small font has no glyph for) and the digits. */
const COST_CHARACTERS = "@0123456789";
/** Pixels between two glyphs of the small font (BitmapTextDrawNative spacing of the small font). */
const COST_GLYPH_GAP = 1;
/** Pixels a character without a glyph advances the pen (BitmapTextDrawNative space of the small font). */
const COST_SPACE = 4;
/** Pixels a glyph is raised above the pen row (BitmapFontDrawGlyph draws at y - 3 for these characters). */
const COST_GLYPH_RAISE = 3;
/** Draw type of a glyph drawn in its own colour (ImageDrawCompressedColor), as gameFont.js reads it. */
const COST_SOLID_TYPE = 20;
/** Text colour of an affordable cost in RGB565 (native PlacementCostDraw gold). */
const COST_AFFORDABLE = 64193;
/** Text colour of a cost the treasury cannot pay in RGB565 (pure red). */
const COST_UNAFFORDABLE = 63488;
/** Viewport tile width PlacementCostDraw adds to the tile's left corner (CityTileWidth). */
const COST_TILE_WIDTH = 58;
/** Text colour of the one-pixel shadow under the cost text in RGB565 (black). */
const COST_SHADOW = 0;

/** Glyph pictures of the cost font by character: { picture, solid }; null until `loadCostFont` finishes. */
let costGlyphs = null;
/** Tinted glyph canvases by character and colour. */
const costGlyphCanvases = new Map();

/**
 * Loads the glyph pictures of the small font that writes construction costs (its digits and the coin prefix).
 * Until it is loaded no cost is drawn and the cost keeps its value.
 * @param {object} context game context holding the sprite cache and the image tags
 * @returns {Promise<void>} resolves when the glyphs are ready
 */
export async function loadCostFont(context) {
  const first = locateTagImage(context.imageTags, COST_FONT_GROUP);
  if (!first) return;
  const library = await context.sprites.library(first.library);
  const glyphs = new Map();
  for (const character of COST_CHARACTERS) {
    const glyph = glyphOf(character);
    if (glyph === 0) continue;
    const index = first.imageIndex + glyph - 1;
    try {
      const picture = await context.sprites.decode(first.library, index);
      glyphs.set(character, { picture, solid: library.images[index]?.type === COST_SOLID_TYPE });
    } catch {
      // A glyph outside the font stays undrawn.
    }
  }
  costGlyphs = glyphs;
}

/**
 * Colour of a construction cost: red when the treasury cannot pay it, gold otherwise (PlacementCostDraw).
 * @param {number} amount cost of the preview
 * @param {number} treasury treasury of the city
 * @returns {number} text colour in RGB565
 */
export function costLabelColour(amount, treasury) {
  return amount <= treasury ? COST_AFFORDABLE : COST_UNAFFORDABLE;
}

/**
 * Canvas of one cost glyph tinted in a colour, cached by character and colour.
 * @param {string} character glyph character with a loaded picture
 * @param {number} colour text colour in RGB565
 * @returns {OffscreenCanvas} the coloured glyph
 */
function costGlyphCanvas(character, colour) {
  const key = `${character}:${colour}`;
  if (!costGlyphCanvases.has(key)) {
    const { picture, solid } = costGlyphs.get(character);
    const tinted = colourGlyph(picture, colour, solid);
    const canvas = new OffscreenCanvas(tinted.width, tinted.height);
    canvas.getContext("2d").putImageData(new ImageData(tinted.data, tinted.width, tinted.height), 0, 0);
    costGlyphCanvases.set(key, canvas);
  }
  return costGlyphCanvases.get(key);
}

/**
 * Writes a cost label glyph by glyph from a pen position, as BitmapTextDrawNative does for the small font.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {string} text cost label; a character without a glyph advances the pen by a space
 * @param {number} x pen x in canvas pixels
 * @param {number} y pen row in canvas pixels
 * @param {number} colour text colour in RGB565
 * @returns {void}
 */
function drawCostText(ctx, text, x, y, colour) {
  let pen = x;
  for (const character of text) {
    if (!costGlyphs.has(character)) {
      pen += COST_SPACE;
      continue;
    }
    const canvas = costGlyphCanvas(character, colour);
    ctx.drawImage(canvas, Math.round(pen), Math.round(y - COST_GLYPH_RAISE));
    pen += canvas.width + COST_GLYPH_GAP;
  }
}

/**
 * Writes the cost of a drag preview beside the cursor tile, as PlacementCostDraw does: the amount with the coin prefix,
 * red when the treasury cannot pay it and gold otherwise, over a one-pixel black shadow. The native draw clears the cost
 * because its ghost recomputes it every frame; the preview here keeps it until the next pointer move. Nothing is drawn without an
 * anchor, while the city is scroll-hidden, for a zero cost, or before the font loads (the cost then keeps its value).
 * @param {CanvasRenderingContext2D} ctx canvas context to draw on
 * @param {{tileCentre: function(number, number): {sx: number, sy: number}}} renderer city renderer that maps tiles to canvas pixels
 * @param {{cost?: number} | null} ghost drag preview whose cost is written
 * @param {{anchor: {x: number, y: number} | null, treasury: number, hidden?: boolean} | null} placement cursor tile the
 *   cost is anchored to, the city treasury, and whether the city view is scroll-hidden
 * @returns {void}
 */
export function drawGhostCost(ctx, renderer, ghost, placement) {
  if (!ghost || !ghost.cost || !placement?.anchor || placement.hidden || !costGlyphs) return;
  const amount = ghost.cost;
  const { sx, sy } = renderer.tileCentre(placement.anchor.x, placement.anchor.y);
  // Native text origin: the tile's left corner plus the viewport tile width (58, not two half steps of 30), on the top row.
  const x = sx - TILE_HALF_WIDTH + COST_TILE_WIDTH;
  const y = sy - TILE_HALF_HEIGHT;
  const label = `@${amount}`;
  drawCostText(ctx, label, x + 1, y + 1, COST_SHADOW);
  drawCostText(ctx, label, x, y, costLabelColour(amount, placement.treasury));
}
