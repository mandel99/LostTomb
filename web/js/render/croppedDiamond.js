/**
 * @file The pixels of a footprint picture that the original draws from the wrong place when the left edge of the view
 * crops one of its diamonds. The native diamond blit has a path of its own for a diamond that starts left of the
 * view: it crops the first 30 columns, and on two rows it reads pixels that lie two columns too far left
 * (game/rendering/TerrainDiamond.c, the left edge path; the reconstruction keeps these possible raster bugs of the
 * original). The city renderer repeats them after it drew such a picture.
 */
import { footprintTiles } from "../assets/sg3.js";
import { TILE_HALF_HEIGHT, TILE_HALF_WIDTH } from "./cityGeometry.js";

/** Columns between two diamonds of one footprint row and rows of one diamond. */
const TILE_STEP = 60;
const DIAMOND_ROWS = 30;
/** Columns the native blit crops from a diamond that the left edge of the view cuts. */
const CROPPED_LEFT = 30;
/** Per row of such a diamond: `width` pixels from column `to` show the pixels from column `from` again. */
const CROPPED_REPEATS = Object.freeze([
  Object.freeze({ row: 15, from: 36, to: 38, width: 2 }),
  Object.freeze({ row: 25, from: 35, to: 37, width: 1 }),
]);

/**
 * Lists the pixel runs to repeat in a footprint picture drawn at a canvas column: for every diamond of its footprint
 * that starts the cropped 30 columns left of the view, the runs of CROPPED_REPEATS. The view starts at canvas
 * column 0. A picture that is not a footprint picture (its width is no footprint width) has none.
 * @param {number} width picture width in pixels
 * @param {number} height picture height in pixels; the bottom rows hold the footprint
 * @param {number} left canvas column of the picture's left edge
 * @returns {Array<{fromX: number, toX: number, y: number, width: number}>} runs in picture pixels: `width` pixels
 *   of row `y` from column `fromX` are drawn again at column `toX`
 */
export function croppedDiamondRepeats(width, height, left) {
  const tiles = footprintTiles(width);
  const footprintTop = height - tiles * DIAMOND_ROWS;
  if (tiles < 1 || width !== tiles * TILE_STEP - 2 || footprintTop < 0) return [];
  const runs = [];
  for (let diagonal = 0; diagonal < 2 * tiles - 1; diagonal++) {
    const count = diagonal < tiles ? diagonal + 1 : 2 * tiles - 1 - diagonal;
    const rowLeft = (tiles - count) * TILE_HALF_WIDTH;
    for (let column = 0; column < count; column++) {
      const x = rowLeft + column * TILE_STEP;
      if (left + x !== -CROPPED_LEFT) continue;
      const y = footprintTop + diagonal * TILE_HALF_HEIGHT;
      for (const repeat of CROPPED_REPEATS) {
        runs.push({ fromX: x + repeat.from, toX: x + repeat.to, y: y + repeat.row, width: repeat.width });
      }
    }
  }
  return runs;
}
