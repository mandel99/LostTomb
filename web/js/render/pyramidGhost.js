/**
 * Construction preview of the pyramids and mastabas (native PyramidDrawPreviewLive of
 * game/monuments/PlacementPreviewLive.c). Every part of the size variant draws its sample masks at its screen place
 * (native pyramidPreviewParts): red when the part reaches the map edge, a sample tile carries a monument-blocking bit
 * or the treasury is at the credit limit, else green. A pyramid with a complex temple then draws its segment to the
 * river (native PyramidMapSegmentUpdate mode 1), green when the whole site passes (native PyramidPreviewIsAllowed),
 * and every strip tile beside the monument that carries a blocking bit other than road draws one red mask.
 */
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS } from "./sphinxGhost.js";
import { MAP_SIDE } from "./cityGeometry.js";
import { MONUMENT_BLOCKED_MASK } from "../sim/monumentPlacement.js";
import { TERRAIN_ROAD } from "../sim/constructionRequirements.js";
import { gridSizeReachesOutside } from "../sim/mapGeometry.js";
import {
  PYRAMID_COMPLEX_TEMPLE_OFFSETS,
} from "../sim/pyramidPlacementData.js";
import {
  isMastabaStyle, pyramidHasComplexTemple, pyramidPartCount, pyramidPieceOffset, pyramidPreviewIsAllowed,
  pyramidSampleOffset, pyramidStrip, segmentPreviewBlocks,
} from "../sim/pyramidPlacement.js";
import {
  MASTABA_PREVIEW_FIRST_ROW, MASTABA_PREVIEW_ROWS, PREVIEW_PART_FIELDS, PYRAMID_PREVIEW_PARTS, PYRAMID_PREVIEW_ROWS,
} from "../sim/pyramidPreviewData.js";

/** Horizontal pixel step of a part column (native tileWidth plus two). */
const PART_STEP_X = 60;
/** Vertical pixel step of a part row (native tileHeight). */
const PART_STEP_Y = 30;
/** Treasury at or below which every sample is red (native treasury <= -5000). */
const CREDIT_LIMIT_TREASURY = -5000;
/** Side of the square a part must keep inside the map (native Outside size). */
const OUTSIDE_SIZE = 3;

/**
 * Screen place and piece index of one preview part (native pyramidPreviewParts row).
 * @param {number} style PyramidStyle value
 * @param {number} size size variant index
 * @param {number} viewTurn view orientation in quarter turns, 0 to 3
 * @param {number} part part number
 * @returns {{x: number, y: number, index: number}} the column and row in part steps and the piece index
 */
export function pyramidPreviewPart(style, size, viewTurn, part) {
  const row = isMastabaStyle(style)
    ? MASTABA_PREVIEW_FIRST_ROW + (size * 4 + viewTurn) * MASTABA_PREVIEW_ROWS + part
    : (size * 4 + viewTurn) * PYRAMID_PREVIEW_ROWS + part;
  const at = row * PREVIEW_PART_FIELDS;
  return { x: PYRAMID_PREVIEW_PARTS[at], y: PYRAMID_PREVIEW_PARTS[at + 1], index: PYRAMID_PREVIEW_PARTS[at + 2] };
}

/**
 * Draws the pyramid ghost at the cursor tile.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, viewTurn: number}} renderer city renderer
 * @param {Object} state city state with grids and city.treasury
 * @param {{x: number, y: number}} anchor cursor tile (grid coordinates)
 * @param {{style: number, size: number, sampleCount: number, geometry: Object}} spec pyramid spec (pyramidSpecOf)
 * @returns {void}
 */
export function drawPyramidGhost(ctx, renderer, state, anchor, spec) {
  const terrain = state.grids.terrain;
  const viewTurn = renderer.viewTurn;
  const { style, size } = spec;
  const poor = (state.city?.treasury ?? 0) <= CREDIT_LIMIT_TREASURY;
  const centre = anchor.y * MAP_SIDE + anchor.x;
  const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
  const count = pyramidPartCount(style, size);
  for (let i = 0; i < count; i++) {
    const part = pyramidPreviewPart(style, size, viewTurn, i);
    const cell = centre + pyramidPieceOffset(style, part.index);
    const x = part.x * PART_STEP_X + sx;
    const y = part.y * PART_STEP_Y + sy;
    const outside = gridSizeReachesOutside(spec.geometry, cell % MAP_SIDE, Math.trunc(cell / MAP_SIDE), OUTSIDE_SIZE);
    for (let j = 0; j < spec.sampleCount; j++) {
      const blocked = (terrain[cell + pyramidSampleOffset(viewTurn, j)] ?? 0) & MONUMENT_BLOCKED_MASK;
      drawMaskDiamond(ctx, x + PIXEL_OFFSETS[j][0], y + PIXEL_OFFSETS[j][1], !(outside || blocked || poor));
    }
  }
  if (pyramidHasComplexTemple(style, size)) {
    const valid = pyramidPreviewIsAllowed(state.grids, anchor.x, anchor.y, { ...spec, orientation: viewTurn }).ok;
    const start = centre + PYRAMID_COMPLEX_TEMPLE_OFFSETS[size];
    for (const block of segmentPreviewBlocks(state.grids, start % MAP_SIDE, Math.trunc(start / MAP_SIDE), spec.geometry)) {
      const at = renderer.tileCentre(block.x, block.y);
      for (let j = 0; j < spec.sampleCount; j++) {
        drawMaskDiamond(ctx, at.sx + PIXEL_OFFSETS[j][0], at.sy + PIXEL_OFFSETS[j][1], valid);
      }
    }
  }
  const strip = pyramidStrip(style, size);
  const stripBlocked = (MONUMENT_BLOCKED_MASK & ~TERRAIN_ROAD) >>> 0;
  for (let i = 0; i < strip.count; i++) {
    const cell = centre + strip.offset + i;
    if (!((terrain[cell] ?? 0) & stripBlocked)) continue;
    const at = renderer.tileCentre(cell % MAP_SIDE, Math.trunc(cell / MAP_SIDE));
    drawMaskDiamond(ctx, at.sx, at.sy, false);
  }
}
