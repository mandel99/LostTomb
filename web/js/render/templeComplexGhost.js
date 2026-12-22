/**
 * Construction preview of a temple complex over a free site (native TempleComplexPreviewLive of
 * game/rendering/TempleComplexPreviewLive.c with the tables of game/platform/WindowsCityConstruction.c): the decoration
 * tiles behind the parts, the three part pictures, then the decoration tiles in front, all in the valid colour. A blocked
 * site or a city that already has a complex shows the tile masks instead (constructionGhost.js). The second native draw
 * of each picture as an isometric top is part of the full layer that drawFootprintImage draws. In the views 2, 4 and 6
 * the decoration origin moves two tiles back in x or y before the rows are walked; the original's row loops read the
 * moved origin too (checked against the executable), so the shift is kept.
 */
import { templeDecorationCell } from "../sim/templeComplexImages.js";

/**
 * Tile pixel sizes: the viewport tileWidth (58, the map columns are tileWidth + 2 apart) and tileHalfWidth (29) that
 * the part offsets multiply, the tile height, and the halves that convert a tile centre to the projected tile corner.
 */
const TILE_WIDTH = 58;
const VIEWPORT_HALF_WIDTH = 29;
const TILE_HEIGHT = 30;
const TILE_HALF_WIDTH = 30;
const TILE_HALF_HEIGHT = 15;
/** Tint of the valid ghost (RGB565). */
const VALID_TINT = 8163;
/** Part groups the centre draws (native ImageGroupTempleComplexFirst, Middle and Last). */
const FIRST_GROUP = 569;
const MIDDLE_GROUP = 570;
const LAST_GROUP = 571;
/** Cells along one traversal row. */
const ROW_CELLS = 13;
/** Site anchors by view quarter * 4 + rotation (native ghostTempleAnchors). */
const ANCHORS = Object.freeze([[0, -2], [4, 2], [2, 4], [-2, 0], [-2, 0], [0, -2], [4, 2], [2, 4], [2, 4], [-2, 0], [0, -2],
  [4, 2], [4, 2], [2, 4], [-2, 0], [0, -2]]);
/** Tile offsets of the middle and end part pictures by rotation (native ghostTempleMiddle, ghostTempleEnd). */
const MIDDLE_OFFSETS = Object.freeze([[1, 1], [1, -2], [-2, -2], [-2, 1]]);
const END_OFFSETS = Object.freeze([[3, 3], [3, -3], [-3, -3], [-3, 3]]);
/** Extra pixels in x of the middle and end pictures by rotation (native ghostTempleMiddleAdjust, ghostTempleEndAdjust). */
const MIDDLE_ADJUST = Object.freeze([3, 2, -3, -2]);
const END_ADJUST = Object.freeze([6, 5, -6, -5]);
/**
 * Decoration traversal rows by phase * 16 + view * 2 + rotation (native traversalRows, generated from the original's
 * loops): [first cell, image variant, x, y, cell step, x step, y step]; each row walks 13 cells.
 */
const TRAVERSAL_ROWS = Object.freeze([
  [[0, 0, 0, 0, 1, 1, 0], [13, 0, 0, 1, 1, 1, 0], [26, 0, 0, 2, 1, 1, 0], [39, 0, 0, 3, 1, 1, 0], [52, 0, 0, 4, 1, 1, 0]],
  [[77, 3, -5, -12, -1, 0, 1], [90, 3, -6, -12, -1, 0, 1]],
  [[38, 2, -12, -2, -1, 1, 0], [51, 2, -12, -3, -1, 1, 0], [64, 2, -12, -4, -1, 1, 0], [77, 2, -12, -5, -1, 1, 0], [90, 2, -12, -6, -1, 1, 0]],
  [[13, 1, 1, 0, 1, 0, 1], [0, 1, 0, 0, 1, 0, 1]],
  [[26, 2, 2, 0, 1, 0, 1], [39, 2, 3, 0, 1, 0, 1], [52, 2, 4, 0, 1, 0, 1], [65, 2, 5, 0, 1, 0, 1], [78, 2, 6, 0, 1, 0, 1]],
  [[12, 1, 12, 0, -1, -1, 0], [25, 1, 12, 1, -1, -1, 0], [38, 1, 12, 2, -1, -1, 0], [51, 1, 12, 3, -1, -1, 0], [64, 1, 12, 4, -1, -1, 0]],
  [[12, 0, 0, -12, -1, 0, 1], [25, 0, -1, -12, -1, 0, 1], [38, 0, -2, -12, -1, 0, 1], [51, 0, -3, -12, -1, 0, 1], [64, 0, -4, -12, -1, 0, 1]],
  [[26, 3, 0, -2, 1, -1, 0], [39, 3, 0, -3, 1, -1, 0], [52, 3, 0, -4, 1, -1, 0], [65, 3, 0, -5, 1, -1, 0], [78, 3, 0, -6, 1, -1, 0]],
  [[13, 0, 0, -1, 1, -1, 0], [0, 0, 0, 0, 1, -1, 0]],
  [[38, 3, 2, 12, -1, 0, -1], [51, 3, 3, 12, -1, 0, -1], [64, 3, 4, 12, -1, 0, -1], [77, 3, 5, 12, -1, 0, -1], [90, 3, 6, 12, -1, 0, -1]],
  [[77, 2, 12, 5, -1, -1, 0], [90, 2, 12, 6, -1, -1, 0]],
  [[0, 1, 0, 0, 1, 0, -1], [13, 1, -1, 0, 1, 0, -1], [26, 1, -2, 0, 1, 0, -1], [39, 1, -3, 0, 1, 0, -1], [52, 1, -4, 0, 1, 0, -1]],
  [[65, 2, -5, 0, 1, 0, -1], [78, 2, -6, 0, 1, 0, -1]],
  [[25, 1, -12, -1, -1, 1, 0], [12, 1, -12, 0, -1, 1, 0]],
  [[25, 0, 1, 12, -1, 0, -1], [12, 0, 0, 12, -1, 0, -1]],
  [[65, 3, 0, 5, 1, 1, 0], [78, 3, 0, 6, 1, 1, 0]],
  [[65, 0, 0, 5, 1, 1, 0], [78, 0, 0, 6, 1, 1, 0]],
  [[12, 3, 0, -12, -1, 0, 1], [25, 3, -1, -12, -1, 0, 1], [38, 3, -2, -12, -1, 0, 1], [51, 3, -3, -12, -1, 0, 1], [64, 3, -4, -12, -1, 0, 1]],
  [[25, 2, -12, -1, -1, 1, 0], [12, 2, -12, 0, -1, 1, 0]],
  [[26, 1, 2, 0, 1, 0, 1], [39, 1, 3, 0, 1, 0, 1], [52, 1, 4, 0, 1, 0, 1], [65, 1, 5, 0, 1, 0, 1], [78, 1, 6, 0, 1, 0, 1]],
  [[13, 2, 1, 0, 1, 0, 1], [0, 2, 0, 0, 1, 0, 1]],
  [[77, 1, 12, 5, -1, -1, 0], [90, 1, 12, 6, -1, -1, 0]],
  [[77, 0, -5, -12, -1, 0, 1], [90, 0, -6, -12, -1, 0, 1]],
  [[13, 3, 0, -1, 1, -1, 0], [0, 3, 0, 0, 1, -1, 0]],
  [[26, 0, 0, -2, 1, -1, 0], [39, 0, 0, -3, 1, -1, 0], [52, 0, 0, -4, 1, -1, 0], [65, 0, 0, -5, 1, -1, 0], [78, 0, 0, -6, 1, -1, 0]],
  [[25, 3, 1, 12, -1, 0, -1], [12, 3, 0, 12, -1, 0, -1]],
  [[64, 2, 12, 4, -1, -1, 0], [51, 2, 12, 3, -1, -1, 0], [38, 2, 12, 2, -1, -1, 0], [25, 2, 12, 1, -1, -1, 0], [12, 2, 12, 0, -1, -1, 0]],
  [[65, 1, -5, 0, 1, 0, -1], [78, 1, -6, 0, 1, 0, -1]],
  [[52, 2, -4, 0, 1, 0, -1], [39, 2, -3, 0, 1, 0, -1], [26, 2, -2, 0, 1, 0, -1], [13, 2, -1, 0, 1, 0, -1], [0, 2, 0, 0, 1, 0, -1]],
  [[38, 1, -12, -2, -1, 1, 0], [51, 1, -12, -3, -1, 1, 0], [64, 1, -12, -4, -1, 1, 0], [77, 1, -12, -5, -1, 1, 0], [90, 1, -12, -6, -1, 1, 0]],
  [[38, 0, 2, 12, -1, 0, -1], [51, 0, 3, 12, -1, 0, -1], [64, 0, 4, 12, -1, 0, -1], [77, 0, 5, 12, -1, 0, -1], [90, 0, 6, 12, -1, 0, -1]],
  [[52, 3, 0, 4, 1, 1, 0], [39, 3, 0, 3, 1, 1, 0], [26, 3, 0, 2, 1, 1, 0], [13, 3, 0, 1, 1, 1, 0], [0, 3, 0, 0, 1, 1, 0]],
]);

/**
 * Draws the decoration tiles of one phase (native DrawParts): each traversal row of the view and rotation walks 13 cells
 * and draws the used ones at their tiles.
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function}} renderer city renderer
 * @param {number} phase 0 behind the parts, 1 in front of them
 * @param {number} view city orientation (0, 2, 4 or 6)
 * @param {number} rotation construction rotation 0 to 3
 * @param {number} x tile column of the block origin
 * @param {number} y tile row of the block origin
 * @returns {void}
 */
function drawParts(renderer, phase, view, rotation, x, y) {
  if (view < 0 || view > 6 || (view & 1) !== 0 || rotation < 0 || rotation > 3) return;
  for (const [index, variant, rowX, rowY, indexStep, xStep, yStep] of TRAVERSAL_ROWS[phase * 16 + view * 2 + rotation]) {
    for (let i = 0; i < ROW_CELLS; i++) {
      const cell = templeDecorationCell(index + i * indexStep);
      if (cell.group === 0) continue;
      const base = renderer.groupRuntimeId(cell.group);
      if (base === null) continue;
      const { sx, sy } = renderer.tileCentre(x + rowX + i * xStep, y + rowY + i * yStep);
      renderer.drawFootprintImage(base + cell.offsets[variant], sx - TILE_HALF_WIDTH, sy - TILE_HALF_HEIGHT);
    }
  }
}

/**
 * Draws the three part pictures (native DrawCenter): the end pictures and the middle one at their pixel offsets from
 * the cursor tile; the first and the last picture swap places by rotation.
 * @param {{groupRuntimeId: Function, drawFootprintImage: Function}} renderer city renderer
 * @param {number} orientation construction rotation 0 to 3
 * @param {number} px left of the cursor tile
 * @param {number} bottom cursor tile top plus half a tile
 * @returns {void}
 */
function drawCenter(renderer, orientation, px, bottom) {
  const first = renderer.groupRuntimeId(FIRST_GROUP);
  const middle = renderer.groupRuntimeId(MIDDLE_GROUP);
  const last = renderer.groupRuntimeId(LAST_GROUP);
  if (first === null || middle === null || last === null) return;
  const variant = orientation === 0 || orientation === 2 ? 0 : 3;
  const end = END_OFFSETS[orientation];
  const endX = end[0] * TILE_WIDTH + END_ADJUST[orientation] + px;
  const endY = end[1] * TILE_HEIGHT - TILE_HALF_HEIGHT + bottom;
  const atEnd = (moved) => (moved ? [endX, endY] : [px, bottom - TILE_HALF_HEIGHT]);
  renderer.drawFootprintImage(first + variant, ...atEnd(orientation !== 0 && orientation !== 3));
  const centre = MIDDLE_OFFSETS[orientation];
  renderer.drawFootprintImage(middle + variant, centre[0] * TILE_WIDTH + MIDDLE_ADJUST[orientation] + VIEWPORT_HALF_WIDTH + px,
    centre[1] * TILE_HEIGHT + bottom);
  renderer.drawFootprintImage(last + variant, ...atEnd(orientation === 0 || orientation === 3));
}

/**
 * Draws the picture preview of a temple complex on a free site (native TempleComplexPreviewLive, the free branch).
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function, tint: number}} renderer city renderer
 * @param {{x: number, y: number}} anchor cursor tile (grid coordinates)
 * @param {number} view city orientation (0, 2, 4 or 6)
 * @param {number} rotation construction rotation 0 to 3
 * @returns {void}
 */
export function drawTempleComplexGhost(renderer, anchor, view, rotation) {
  const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
  const px = sx - TILE_HALF_WIDTH;
  const bottom = sy - TILE_HALF_HEIGHT + TILE_HALF_HEIGHT;
  const anchorOffset = ANCHORS[rotation + Math.trunc(view / 2) * 4];
  const x = anchor.x + anchorOffset[0] + (view === 2 || view === 4 ? -2 : 0);
  const y = anchor.y + anchorOffset[1] + (view === 4 || view === 6 ? -2 : 0);
  renderer.tint = VALID_TINT;
  drawParts(renderer, 0, view, rotation, x, y);
  drawCenter(renderer, rotation, px, bottom);
  drawParts(renderer, 1, view, rotation, x, y);
  renderer.tint = 0;
}
