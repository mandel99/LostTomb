/**
 * Draws the construction preview of the web port: the tiles a building would cover, in green when the site
 * is valid and red when it is not, as the native construction ghost does. A valid single building is drawn as
 * its own sprite in the valid colour (CityBuildingGhost DrawValid); a blocked one shows the red mask per tile.
 */
import { TILE_HALF_WIDTH, TILE_HALF_HEIGHT } from "./cityGeometry.js";
import { locateTagImage } from "../core/startup.js";
import { colourGlyph } from "../ui/gameFont.js";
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

/**
 * Writes the total cost of a drag preview beside its last cell, so the player sees the charge while dragging.
 * @param {CanvasRenderingContext2D} ctx canvas context to draw on
 * @param {{tileCentre: function(number, number): {sx: number, sy: number}}} renderer city renderer that maps tiles to canvas pixels
 * @param {{cells?: Array<{x: number, y: number}>, cost?: number} | null} ghost drag preview with its cost
 * @returns {void}
 */
export function drawGhostCost(ctx, renderer, ghost) {
  if (!ghost || !ghost.cells || ghost.cells.length === 0 || ghost.cost === undefined) return;
  const last = ghost.cells[ghost.cells.length - 1];
  const { sx, sy } = renderer.tileCentre(last.x, last.y);
  ctx.save();
  ctx.font = "bold 14px sans-serif";
  ctx.textAlign = "left";
  ctx.lineWidth = 3;
  ctx.strokeStyle = "rgba(0, 0, 0, 0.8)";
  ctx.fillStyle = "rgb(255, 255, 255)";
  const text = `${ghost.cost ?? 0}`;
  ctx.strokeText(text, sx + TILE_HALF_WIDTH, sy - TILE_HALF_HEIGHT);
  ctx.fillText(text, sx + TILE_HALF_WIDTH, sy - TILE_HALF_HEIGHT);
  ctx.restore();
}
