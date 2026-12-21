/**
 * Draws the construction preview of the web port: the tiles a building would cover, in green when the site
 * is valid and red when it is not, as the native construction ghost does. Only the outline of each tile
 * diamond is filled here; the building sprite itself is not previewed yet.
 */
import { TILE_HALF_WIDTH, TILE_HALF_HEIGHT } from "./cityGeometry.js";
import { locateTagImage } from "../core/startup.js";
import { colourGlyph } from "../ui/gameFont.js";

/** Image group of the placement mask picture (ImageGroupPlacementMask) drawn once per tile of a preview. */
const PLACEMENT_MASK_GROUP = 518;
/** Mask colours of CityBuildingGhost's DrawMask calls (RGB565): a tile that takes the building, and one that blocks it. */
const MASK_VALID = 8163;
const MASK_INVALID = 63587;
/** The placement mask picture in the valid and blocked colours (canvases), set by `loadGhostMask`. */
let maskCanvases = null;

/**
 * Loads the placement mask picture and tints it with the two mask colours (ImageDrawMasked ANDs the channels).
 * Until it is loaded the preview falls back to flat translucent diamonds.
 * @param {object} context game context holding the sprite cache and the image tags
 * @returns {Promise<void>} resolves when the pictures are ready
 */
export async function loadGhostMask(context) {
  const first = locateTagImage(context.imageTags, PLACEMENT_MASK_GROUP);
  if (!first) return;
  const picture = await context.sprites.decode(first.library, first.imageIndex);
  const canvasOf = (colour) => {
    const tinted = colourGlyph(picture, colour, false);
    const canvas = new OffscreenCanvas(tinted.width, tinted.height);
    canvas.getContext("2d").putImageData(new ImageData(tinted.data, tinted.width, tinted.height), 0, 0);
    return canvas;
  };
  maskCanvases = { valid: canvasOf(MASK_VALID), invalid: canvasOf(MASK_INVALID) };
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
function fillDiamond(ctx, cx, cy, valid) {
  if (maskCanvases) {
    const mask = valid ? maskCanvases.valid : maskCanvases.invalid;
    ctx.drawImage(mask, Math.round(cx - mask.width / 2), Math.round(cy - TILE_HALF_HEIGHT));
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
      fillDiamond(ctx, sx, sy, cell.valid);
    }
    return;
  }
  if (!ghost.tiles || ghost.tiles.length === 0) return;
  for (const tile of ghost.tiles) {
    const { sx, sy } = renderer.tileCentre(tile.x, tile.y);
    fillDiamond(ctx, sx, sy, ghost.valid);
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
  if (!ghost || !ghost.cells || ghost.cells.length === 0) return;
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
