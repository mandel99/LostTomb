/**
 * Construction preview of the sphinx (game/rendering/TripleBuildingGhost.c TripleBuildingGhostDraw with the tables of
 * game/platform/WindowsCityConstruction.c): the three part pictures in the valid colour, or a mask picture on every tile
 * of the three squares when a tile is blocked, a sphinx already stands or the treasury is at its credit limit.
 * The second native draw of each picture as an isometric top (DrawTop) is part of the full layer that drawFootprintImage
 * draws. Open: the native top context copies the tint word once when the construction scene is built, so the top may be
 * drawn untinted; the web tints the whole picture. Not ported: the diamond map border test, which the web port replaces
 * by the map margin its placement check uses (construction.js).
 */
import { MAP_SIDE, gridIndex } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { TERRAIN_NOT_CLEAR_BITS, MAP_MARGIN } from "../sim/construction.js";
import { SPHINX_IMAGE_GROUPS } from "../sim/sphinxPlacement.js";

/** Tile counts of the part squares: tiles per part. */
const PART_TILES = 36;
/** Side of a part square in tiles. */
const PART_SIDE = 6;
/** Grid columns from the first part's origin to the second and to the third part's origin. */
const SECOND_COLUMNS = 6;
const THIRD_COLUMNS = 12;
/**
 * Tile pixel sizes. TILE_WIDTH is the viewport tileWidth (58: the map columns are tileWidth + 2 apart, which the native
 * pixel extras of the step tables make up for); the halves convert a tile centre to the projected tile corner.
 */
const TILE_WIDTH = 58;
const TILE_HEIGHT = 30;
const TILE_HALF_WIDTH = 30;
const TILE_HALF_HEIGHT = 15;
/** Tint of a valid ghost (RGB565) and the treasury value from which the ghost turns red. */
const VALID_TINT = 8163;
const CREDIT_LIMIT_TREASURY = -4999;
/** Pixel steps of the second and third part by view orientation, times the tile size (native ghostTripleStepA and StepB). */
const STEP_A = Object.freeze([[3, 3], [3, -3], [-3, -3], [-3, 3]]);
const STEP_B = Object.freeze([[6, 6], [6, -6], [-6, -6], [-6, 6]]);
/** Extra pixels in x of the second and third part by view orientation (native ghostTripleExtraA and ExtraB). */
const EXTRA_A = Object.freeze([6, 6, -6, -5]);
const EXTRA_B = Object.freeze([12, 12, -12, -10]);
/** Screen offsets of the 36 tiles of a part square from its first tile (native ghostScreenOffsets). */
export const PIXEL_OFFSETS = Object.freeze([
  [0, 0], [-30, 15], [30, 15], [0, 30], [-60, 30], [60, 30], [-30, 45], [30, 45], [0, 60],
  [-90, 45], [90, 45], [-60, 60], [60, 60], [-30, 75], [30, 75], [0, 90], [-120, 60], [120, 60],
  [-90, 75], [90, 75], [-60, 90], [60, 90], [-30, 105], [30, 105], [0, 120], [-150, 75], [150, 75],
  [-120, 90], [120, 90], [-90, 105], [90, 105], [-60, 120], [60, 120], [-30, 135], [30, 135], [0, 150],
]);
/** Grid offsets of the 36 tiles for the first view orientation, as {row, column} (native ghostFootprintOffsets[0]). */
const TILE_ORDER = Object.freeze([
  [0, 0], [1, 0], [0, 1], [1, 1], [2, 0], [0, 2], [2, 1], [1, 2], [2, 2], [3, 0], [0, 3], [3, 1],
  [1, 3], [3, 2], [2, 3], [3, 3], [4, 0], [0, 4], [4, 1], [1, 4], [4, 2], [2, 4], [4, 3], [3, 4],
  [4, 4], [5, 0], [0, 5], [5, 1], [1, 5], [5, 2], [2, 5], [5, 3], [3, 5], [5, 4], [4, 5], [5, 5],
]);

/**
 * Tile of a part square for a view orientation: the first orientation's order turned by the orientation (native
 * ghostFootprintOffsets, one table per quarter turn).
 * @param {number} view view orientation in quarter turns, 0 to 3
 * @param {number} index tile number 0 to 35
 * @returns {{dx: number, dy: number}} column and row offset from the part's origin
 */
export function sphinxGhostTile(view, index) {
  const [row, column] = TILE_ORDER[index];
  switch (view) {
    case 1: return { dx: -row, dy: column };
    case 2: return { dx: -column, dy: -row };
    case 3: return { dx: row, dy: -column };
    default: return { dx: column, dy: row };
  }
}

/**
 * Whether a tile blocks the sphinx ghost (native Occupied): outside the buildable map or not clear terrain.
 * @param {Object} grids city grids with the terrain flags
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the tile is blocked
 */
function occupied(grids, x, y) {
  const last = MAP_SIDE - MAP_MARGIN;
  if (x < MAP_MARGIN || y < MAP_MARGIN || x >= last || y >= last) return true;
  return ((grids.terrain[gridIndex(x, y)] & ~TERRAIN_NOT_CLEAR_BITS) >>> 0) !== 0;
}

/**
 * Draws the mask picture on every tile of one part square (native Markers).
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {Object} grids city grids
 * @param {{x: number, y: number}} origin first tile of the part
 * @param {number} view view orientation in quarter turns
 * @param {number} left pixel x of the part's first tile
 * @param {number} top pixel y of the part's first tile
 * @param {boolean} red true to draw every tile blocked
 * @returns {void}
 */
function markers(ctx, grids, origin, view, left, top, red) {
  for (let i = 0; i < PART_TILES; i++) {
    const tile = sphinxGhostTile(view, i);
    const blocked = red || occupied(grids, origin.x + tile.dx, origin.y + tile.dy);
    drawMaskDiamond(ctx, left + PIXEL_OFFSETS[i][0] + TILE_HALF_WIDTH, top + PIXEL_OFFSETS[i][1] + TILE_HALF_HEIGHT, !blocked);
  }
}

/**
 * Draws the sphinx preview at the cursor tile.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function, orientation: number, tint: number}} renderer city renderer
 * @param {Object} grids city grids with the terrain flags
 * @param {{x: number, y: number}} anchor cursor tile (grid coordinates)
 * @param {{sphinxStage: number, treasury: number}} city the city record fields the ghost reads
 * @returns {void}
 */
export function drawSphinxGhost(ctx, renderer, grids, anchor, city) {
  const view = renderer.viewTurn;
  const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
  const px = sx - TILE_HALF_WIDTH;
  const py = sy - TILE_HALF_HEIGHT;
  let red = false;
  let blocked = false;
  if ((city.sphinxStage ?? 0) !== 0 || city.treasury < CREDIT_LIMIT_TREASURY) red = blocked = true;
  const origins = [0, SECOND_COLUMNS, THIRD_COLUMNS].map((columns) => ({ x: anchor.x + columns, y: anchor.y }));
  for (const origin of origins) {
    for (let i = 0; i < PART_TILES; i++) {
      const tile = sphinxGhostTile(view, i);
      if (occupied(grids, origin.x + tile.dx, origin.y + tile.dy)) blocked = true;
    }
  }
  const stepA = STEP_A[view];
  const stepB = STEP_B[view];
  const secondLeft = stepA[0] * TILE_WIDTH + EXTRA_A[view] + px;
  const secondTop = stepA[1] * TILE_HEIGHT + py;
  const thirdLeft = stepB[0] * TILE_WIDTH + EXTRA_B[view] + px;
  const thirdTop = stepB[1] * TILE_HEIGHT + py;
  if (blocked) {
    markers(ctx, grids, origins[0], view, px, py, red);
    markers(ctx, grids, origins[1], view, secondLeft, secondTop, red);
    markers(ctx, grids, origins[2], view, thirdLeft, thirdTop, red);
    return;
  }
  const [a, b, c] = SPHINX_IMAGE_GROUPS.map((group) => renderer.groupRuntimeId(group));
  if (a === null || b === null || c === null) return;
  const draw = (image, x, y) => renderer.drawFootprintImage(image, x, y);
  renderer.tint = VALID_TINT;
  if (view === 0 || view === 2) {
    const first = view === 0 ? a : c;
    const last = (view === 0 ? c : a) + 1;
    draw(first + 1, px, py);
    const x2 = stepA[0] * TILE_WIDTH + EXTRA_A[view] + px;
    const y2 = stepA[1] * TILE_HEIGHT + py - TILE_HALF_HEIGHT;
    draw(b + 1, x2, y2);
    const x3 = stepB[0] * TILE_WIDTH + EXTRA_B[view] + x2;
    const y3 = stepB[1] * TILE_HEIGHT + y2 - TILE_HALF_HEIGHT;
    draw(last, x3, y3);
  } else if (view === 3) {
    draw(a, px, py);
    const x2 = stepA[0] * TILE_WIDTH + EXTRA_A[3] - 1 + px;
    const y2 = stepA[1] * TILE_HEIGHT + py - TILE_HALF_HEIGHT;
    draw(b, x2, y2);
    const x3 = stepB[0] * TILE_WIDTH + EXTRA_B[3] - 2 + x2;
    const y3 = stepB[1] * TILE_HEIGHT + y2 - TILE_HALF_HEIGHT;
    draw(c, x3, y3);
  } else {
    const x1 = stepB[0] * TILE_WIDTH + EXTRA_B[view] + px;
    const y1 = stepB[1] * TILE_HEIGHT + py;
    draw(a, x1, y1);
    const x2 = stepA[0] * TILE_WIDTH + EXTRA_A[view] + x1;
    const y2 = stepA[1] * TILE_HEIGHT + y1 - TILE_HALF_HEIGHT;
    draw(b, x2, y2);
    draw(c, x2, y2 - TILE_HALF_HEIGHT);
  }
  renderer.tint = 0;
}
