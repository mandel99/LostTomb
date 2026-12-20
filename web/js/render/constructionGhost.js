/**
 * Draws the construction preview of the web port: the tiles a building would cover, in green when the site
 * is valid and red when it is not, as the native construction ghost does. Only the outline of each tile
 * diamond is filled here; the building sprite itself is not previewed yet.
 */
import { TILE_HALF_WIDTH, TILE_HALF_HEIGHT } from "./cityGeometry.js";

/** Fill of a tile that can take the building. */
export const GHOST_VALID_COLOUR = "rgba(64, 200, 84, 0.55)";

/** Fill of a tile that blocks the building. */
export const GHOST_INVALID_COLOUR = "rgba(224, 56, 56, 0.55)";

/**
 * Fills one isometric tile diamond centred on a screen point.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {number} cx diamond centre x in canvas pixels
 * @param {number} cy diamond centre y in canvas pixels
 * @returns {void}
 */
function fillDiamond(ctx, cx, cy) {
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
  if (!ghost || !ghost.tiles || ghost.tiles.length === 0) return;
  ctx.fillStyle = ghost.valid ? GHOST_VALID_COLOUR : GHOST_INVALID_COLOUR;
  for (const tile of ghost.tiles) {
    const { sx, sy } = renderer.tileCentre(tile.x, tile.y);
    fillDiamond(ctx, sx, sy);
  }
}
