/**
 * Construction previews of the sun temple (native GhostDrawSunTemple of game/rendering/ConstructionGhostParts.c) and
 * the mausoleum (native MausoleumPreviewDrawLive of game/monuments/MausoleumPreviewLive.c): every part draws the tile
 * masks of its square, green when the site can take the monument (native SunTempleCanPlace and MausoleumCanPlace),
 * else red. A part sits at its view offset from the cursor tile (native SunTemplePartGeometryInitialize of
 * game/monuments/StartupGeometry.c and MausoleumProjectionInitialize, the mausoleum with its parts described for the
 * view); a square larger than one tile is moved to the corner the view faces.
 */
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS } from "./sphinxGhost.js";
import { checkMonumentSite, monumentParts } from "../sim/monumentPlacement.js";

/** Horizontal pixel step of one tile column in the view offsets (native tileHalfWidth plus one). */
const STEP_X = 30;
/** Vertical pixel step of one tile row in the view offsets (native tileHalfHeight). */
const STEP_Y = 15;

/**
 * Pixel offset of a sun temple part from the cursor tile in a view (native viewX and viewY of the part record).
 * @param {{dx: number, dy: number}} part sun temple part
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {{x: number, y: number}} the offset in pixels
 */
export function sunTemplePartOffset(part, viewTurn) {
  const { dx, dy } = part;
  switch (viewTurn) {
    case 1: return { x: (dx + dy) * STEP_X, y: (dy - dx) * STEP_Y };
    case 2: return { x: (dy - dx) * STEP_X, y: -(dx + dy) * STEP_Y };
    case 3: return { x: -(dx + dy) * STEP_X, y: (dx - dy) * STEP_Y };
    default: return { x: (dx - dy) * STEP_X, y: (dx + dy) * STEP_Y };
  }
}

/**
 * Shift of a part square larger than one tile to the corner the view faces.
 * @param {number} size side of the part square
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {{x: number, y: number}} the shift in pixels
 */
function sizeShift(size, viewTurn) {
  const steps = size - 1;
  if (steps <= 0) return { x: 0, y: 0 };
  switch (viewTurn) {
    case 1: return { x: steps * STEP_X, y: -steps * STEP_Y };
    case 2: return { x: 0, y: -steps * STEP_Y * 2 };
    case 3: return { x: -steps * STEP_X, y: -steps * STEP_Y };
    default: return { x: 0, y: 0 };
  }
}

/**
 * Draws the sun temple or mausoleum ghost at the cursor tile.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, viewTurn: number}} renderer city renderer
 * @param {Object} grids city grids with the terrain flags
 * @param {{x: number, y: number}} anchor cursor tile (grid coordinates)
 * @param {number} type BuildingType.SunTemple or BuildingType.Mausoleum
 * @param {Object | null} [geometry] playable diamond of the map (monumentSiteGeometry)
 * @returns {void}
 */
export function drawSunTempleGhost(ctx, renderer, grids, anchor, type, geometry = null) {
  const orientation = renderer.viewTurn * 2;
  const valid = checkMonumentSite(grids, type, anchor.x, anchor.y, orientation, geometry).ok;
  const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
  for (const part of monumentParts(type, orientation)) {
    const offset = sunTemplePartOffset(part, renderer.viewTurn);
    const shift = sizeShift(part.size, renderer.viewTurn);
    const x = sx + offset.x + shift.x;
    const y = sy + offset.y + shift.y;
    for (let i = 0; i < part.size * part.size; i++) {
      drawMaskDiamond(ctx, x + PIXEL_OFFSETS[i][0], y + PIXEL_OFFSETS[i][1], valid);
    }
  }
}
