/**
 * Construction preview of the part-table monuments: the library, the Caesareum, Abu Simbel and the lighthouse (native
 * MonumentPreviewPartsLive of game/monuments/PlacementPreviewLive.c, called by LibraryUpdatePartViews,
 * CaesareumUpdatePartViews, AbuSimbelUpdatePartViews and GhostLighthouse) and the royal tombs (native
 * MonumentPreviewSpecialPartsLive). Every tile of every part draws a mask, green when the part's tile test accepts
 * the tile, red otherwise; the tombs' shaft part is green only when one of the four tiles beside its first tile is
 * accepted too. Tiles near the map edge are skipped. A part sits at its
 * view offset from the cursor tile (native ProjectionRecordUpdate) and its tiles take the preview tile order of the
 * view (native ghostPartTileOrder).
 */
import { MAP_SIDE, gridIndex } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS } from "./sphinxGhost.js";
import { sunTemplePartOffset } from "./sunTempleGhost.js";
import { BuildingType } from "../sim/buildMenu.js";
import { gridSizeReachesOutside } from "../sim/mapGeometry.js";
import { MONUMENT_MARGIN, monumentDefinition, royalTombTileIsAllowed } from "../sim/monumentPlacement.js";

/** Horizontal and vertical pixel steps of the view shift of a larger part (native tileHalfWidth plus one, tileHalfHeight). */
const STEP_X = 30;
const STEP_Y = 15;
/** Side of the preview tile order table. */
const ORDER_SIDE = 6;
/** Preview tile order by footprint cell (native ghostPartTileOrder). */
const PART_TILE_ORDER = Object.freeze([
  0, 1, 4, 9, 16, 25, 2, 3, 6, 11, 18, 27, 5, 7, 8, 13, 20, 29, 10, 12, 14, 15, 22, 31,
  17, 19, 21, 23, 24, 33, 26, 28, 30, 32, 34, 35,
]);
/** Monuments drawn by this preview. */
const PREVIEW_TYPES = new Set([BuildingType.AlexandriaLibrary, BuildingType.Caesareum, BuildingType.AbuSimbel,
  BuildingType.Lighthouse, BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb,
  BuildingType.GrandRoyalTomb]);
/** Grid steps from the shaft part's first tile to the four tiles its preview probes (native up, down, left, right). */
const PROBE_STEPS = Object.freeze([-MAP_SIDE, MAP_SIDE, -1, 1]);

/**
 * Whether a building type draws the part-table monument preview.
 * @param {number} type building type
 * @returns {boolean} true for the library, the Caesareum, Abu Simbel, the lighthouse and the royal tombs
 */
export function isMonumentPartsGhostType(type) {
  return PREVIEW_TYPES.has(type);
}

/**
 * Preview tile order index and pixel shift of a part tile in a view (native PreviewParts orientation cases).
 * @param {number} row tile row in the part
 * @param {number} col tile column in the part
 * @param {number} size part side
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @returns {{index: number, x: number, y: number}} the pixel offset index and the shift in pixels
 */
export function partTilePlacement(row, col, size, viewTurn) {
  const n = size;
  switch (viewTurn) {
    case 1: return { index: PART_TILE_ORDER[n - col + row * ORDER_SIDE - 1], x: (n - 1) * STEP_X, y: -(n - 1) * STEP_Y };
    case 2: return { index: PART_TILE_ORDER[n * 7 - col * ORDER_SIDE - row - 7], x: 0, y: -(n - 1) * STEP_Y * 2 };
    case 3: return { index: PART_TILE_ORDER[col + (n - row - 1) * ORDER_SIDE], x: -(n - 1) * STEP_X, y: -(n - 1) * STEP_Y };
    default: return { index: PART_TILE_ORDER[row + col * ORDER_SIDE], x: 0, y: 0 };
  }
}

/**
 * Draws the monument preview at the cursor tile.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, viewTurn: number}} renderer city renderer
 * @param {Object} grids city grids with the terrain flags
 * @param {{x: number, y: number}} anchor cursor tile (grid coordinates)
 * @param {number} type monument building type
 * @param {Object | null} [geometry] playable diamond of the map (monumentSiteGeometry); the tiles that reach its edge are
 *   skipped, without it the tiles near the edge of the whole grid
 * @returns {void}
 */
export function drawMonumentPartsGhost(ctx, renderer, grids, anchor, type, geometry = null) {
  const def = monumentDefinition(type);
  if (!def) return;
  const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
  const last = MAP_SIDE - MONUMENT_MARGIN;
  const special = def.specialPart;
  const accept = special === undefined
    ? (terrain, index) => def.tileTest(terrain, def.parts[index].kind)
    : (terrain, index) => royalTombTileIsAllowed(terrain, index, special);
  for (const [index, part] of def.parts.entries()) {
    const offset = sunTemplePartOffset(part, renderer.viewTurn);
    const x0 = anchor.x + part.dx;
    const y0 = anchor.y + part.dy;
    const base = gridIndex(x0, y0);
    const neighbour = index === special && PROBE_STEPS.some((step) => accept(grids.terrain[base + step] ?? 0, index));
    for (let row = 0; row < part.size; row++) {
      for (let col = 0; col < part.size; col++) {
        const tx = x0 + col;
        const ty = y0 + row;
        if (geometry !== null) {
          if (gridSizeReachesOutside(geometry, tx, ty, MONUMENT_MARGIN)) continue;
        } else if (tx < MONUMENT_MARGIN || ty < MONUMENT_MARGIN || tx >= last || ty >= last) continue;
        const accepted = accept(grids.terrain[gridIndex(tx, ty)] ?? 0, index) && (index !== special || neighbour);
        const place = partTilePlacement(row, col, part.size, renderer.viewTurn);
        const pixel = PIXEL_OFFSETS[place.index];
        drawMaskDiamond(ctx, sx + offset.x + place.x + pixel[0], sy + offset.y + place.y + pixel[1], accepted);
      }
    }
  }
}
