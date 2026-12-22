/**
 * Construction preview of the forts (native PairedBuildingGhostDraw of game/rendering/PairedBuildingGhost.c with the
 * tables of game/platform/WindowsCityConstruction.c). A fort is a 3x3 fort building and a 4x4 parade ground beside it.
 * A free site draws both pictures and the company flag in the valid colour; otherwise every tile of both parts shows its
 * mask, red when the tile is taken, flooded, the city already has six legions or the treasury is at its credit limit.
 */
import { gridIndex } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS, sphinxGhostTile } from "./sphinxGhost.js";
import { BuildingType } from "../sim/buildMenu.js";
import { TERRAIN_NOT_CLEAR_BITS } from "../sim/construction.js";
import { inactiveFloodTiles } from "../sim/farmTypes.js";
import { ensureTileChain } from "../sim/tileChain.js";
import { legionCount } from "../sim/warehousemanDeliveries.js";

/** Conversion from a tile centre to the projected tile corner. */
const CORNER_X = 30;
const CORNER_Y = 15;
/** Viewport tile sizes (tileWidth, tileHeight) and their halves (tileHalfWidth, tileHalfHeight). */
const TILE_WIDTH = 58;
const TILE_HEIGHT = 30;
const HALF_WIDTH = 29;
const HALF_HEIGHT = 15;
/** Tint of the valid ghost (RGB565). */
const VALID_TINT = 8163;
/** Legions a city may have. */
const MAX_LEGIONS = 6;
/** Treasury at or below which the site is red. */
const CREDIT_LIMIT_TREASURY = -5000;
/** Tiles of the fort building (3x3) and of the parade ground (4x4). */
const FORT_TILES = 9;
const GROUND_TILES = 16;
/** Floodplain terrain bit (part of TerrainMaskNotClearOrFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** First fort picture (native ImageGroupFort); the ground picture follows it. */
const FORT_GROUP = 335;
/** Parade ground origin from the fort tile by view turn, as {dx, dy} (native ghostPairedSecond -225, -224, 4, 3). */
const GROUND_ORIGIN = Object.freeze([[3, -1], [4, -1], [4, 0], [3, 0]]);
/** Pixel steps of the ground part by view turn (native ghostPairedStepB, StepA and Extra). */
const STEP_B = Object.freeze([[2, 1], [1, -3], [-2, -2], [-2, 1]]);
const STEP_A = Object.freeze([[0, 0], [1, 1], [0, 0], [1, 1]]);
const EXTRA = Object.freeze([4, 3, -4, -3]);
/** Flag picture of each fort kind, after the fort picture (native DrawVariant). */
const FLAG_OFFSETS = new Map([[BuildingType.FortCharioteers, 3], [BuildingType.FortInfantry, 4], [BuildingType.FortArchers, 2]]);

/**
 * Whether a building type is one of the three forts.
 * @param {number} type building type
 * @returns {boolean} true for a fort
 */
export function isFortType(type) {
  return FLAG_OFFSETS.has(type);
}

/**
 * Draws the fort ghost at the cursor tile.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function, viewTurn: number, tint: number}} renderer city renderer
 * @param {Object} state city state with grids, city, formations and walkers
 * @param {{x: number, y: number}} anchor cursor tile (grid coordinates)
 * @param {number} type fort building type
 * @returns {void}
 */
export function drawFortGhost(ctx, renderer, state, anchor, type) {
  const grids = state.grids;
  const view = renderer.viewTurn;
  const inactive = inactiveFloodTiles(state);
  const walkers = ensureTileChain(state)?.gridHeads ?? null;
  const flooded = (index) => ((grids.terrain[index] & (~TERRAIN_NOT_CLEAR_BITS | TERRAIN_FLOODPLAIN)) >>> 0) !== 0
    || inactive.has(index);
  const busy = (index) => (walkers?.[index] ?? 0) !== 0;
  const part = (x, y, count) => {
    const tiles = [];
    for (let i = 0; i < count; i++) {
      const offset = sphinxGhostTile(view, i);
      tiles.push(gridIndex(x + offset.dx, y + offset.dy));
    }
    return tiles;
  };
  const fort = part(anchor.x, anchor.y, FORT_TILES);
  const origin = GROUND_ORIGIN[view];
  const ground = part(anchor.x + origin[0], anchor.y + origin[1], GROUND_TILES);
  let red = legionCount(state) >= MAX_LEGIONS || (state.city?.treasury ?? 0) <= CREDIT_LIMIT_TREASURY;
  let blocked = red;
  for (const index of [...fort, ...ground]) if (flooded(index) || busy(index)) blocked = true;
  const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
  const px = sx - CORNER_X;
  const py = sy - CORNER_Y;
  const px2 = STEP_A[view][0] * HALF_WIDTH + STEP_B[view][0] * TILE_WIDTH + EXTRA[view] + px;
  if (blocked) {
    fort.forEach((index, i) => {
      drawMaskDiamond(ctx, sx + PIXEL_OFFSETS[i][0], sy + PIXEL_OFFSETS[i][1], !(flooded(index) || red));
    });
    const py2 = STEP_A[view][1] * HALF_HEIGHT + STEP_B[view][1] * TILE_HEIGHT + py + HALF_HEIGHT;
    ground.forEach((index, i) => {
      drawMaskDiamond(ctx, px2 + PIXEL_OFFSETS[i][0] + CORNER_X, py2 - HALF_HEIGHT + PIXEL_OFFSETS[i][1] + CORNER_Y,
        !(flooded(index) || busy(index) || red));
    });
    return;
  }
  const base = renderer.groupRuntimeId(FORT_GROUP);
  if (base === null) return;
  const py2 = STEP_B[view][1] * TILE_HEIGHT + (STEP_A[view][1] - 1) * HALF_HEIGHT + py + HALF_HEIGHT;
  const drawFort = () => {
    renderer.drawFootprintImage(base, px, py);
    renderer.drawFootprintImage(base + FLAG_OFFSETS.get(type), HALF_WIDTH + px + 4, HALF_HEIGHT + py - 5);
  };
  renderer.tint = VALID_TINT;
  // Native: in the views turned right and upside down the ground is drawn first, so the fort covers it.
  if (view !== 0 && view !== 3) {
    renderer.drawFootprintImage(base + 1, px2, py2);
    drawFort();
  } else {
    drawFort();
    renderer.drawFootprintImage(base + 1, px2, py2);
  }
  renderer.tint = 0;
}
