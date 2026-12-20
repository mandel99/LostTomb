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
  if (!ghost) return;
  if (ghost.cells) {
    // A drag preview colours every cell by its own validity.
    for (const cell of ghost.cells) {
      ctx.fillStyle = cell.valid ? GHOST_VALID_COLOUR : GHOST_INVALID_COLOUR;
      const { sx, sy } = renderer.tileCentre(cell.x, cell.y);
      fillDiamond(ctx, sx, sy);
    }
    return;
  }
  if (!ghost.tiles || ghost.tiles.length === 0) return;
  ctx.fillStyle = ghost.valid ? GHOST_VALID_COLOUR : GHOST_INVALID_COLOUR;
  for (const tile of ghost.tiles) {
    const { sx, sy } = renderer.tileCentre(tile.x, tile.y);
    fillDiamond(ctx, sx, sy);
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
