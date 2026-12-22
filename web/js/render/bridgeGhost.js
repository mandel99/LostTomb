/**
 * Construction preview of the bridges (native CityBuildingGhost Bridge of game/rendering/CityBuildingGhost.c). The
 * water span under the cursor is probed (native MapFindShortWaterSpan through GhostBridgeProbe). A refused span, a
 * large bridge shorter than five tiles or a treasury at the credit limit shows the placement mask at the first tile,
 * green when the span has a length, and a red mask at the last tile of a span of two or more. Otherwise the bridge
 * pieces are drawn in the valid tint along the span: the small bridge from its plain pictures (the first one also
 * masks the screen under it), the large bridge from its isometric pictures, whose ground diamond alone is drawn, with
 * its first piece, the one before the last and its peak at their native offsets. In the top and left views the drawn
 * pieces are drawn again from the last to the first, so the nearer pieces cover the farther ones.
 */
import { TILE_HALF_HEIGHT, TILE_HALF_WIDTH } from "./cityGeometry.js";
import { drawMaskDiamond, drawMaskedPicture } from "./constructionGhost.js";
import { SG3_LAYER } from "../assets/sg3.js";
import { BuildingType } from "../sim/buildMenu.js";
import { probeWaterSpan } from "../sim/waterBridges.js";

/** Image group of the bridge pictures (native ImageGroupBridge). */
const BRIDGE_GROUP = 560;
/** Valid tint of the ghost pictures (RGB565). */
const VALID_TINT = 8163;
/** Treasury at or below which the ghost shows the masks (native treasury <= -5000). */
const CREDIT_LIMIT_TREASURY = -5000;
/** Shortest large bridge (native length < 5 refuses it). */
const MIN_LARGE_LENGTH = 5;
/** Pixels a piece moves per tile along the span (native tileHalfWidth and tileHalfHeight of Step). */
const STEP_X = 29;
const STEP_Y = 15;
/** Height of a bridge piece above its tile (native tileHeight). */
const BRIDGE_HEIGHT = 30;
/** View-relative directions of the span (native Orientation values). */
const Direction = Object.freeze({ top: 0, right: 2, bottom: 4, left: 6 });
/** First picture of the small bridge by direction (native first piece). */
const SMALL_FIRST = Object.freeze({ 0: 3, 2: 0, 4: 5, 6: 2 });
/** Last picture of the small bridge by direction (native last piece). */
const SMALL_LAST = Object.freeze({ 0: 5, 2: 2, 4: 3, 6: 0 });
/** First large bridge picture and its offset by direction. */
const LARGE_FIRST = Object.freeze({ 0: [11, -3, -50], 2: [6, -1, -12], 4: [9, -30, -12], 6: [8, -23, -53] });
/** Large bridge picture before the last piece and its offset by direction. */
const LARGE_BEFORE_LAST = Object.freeze({ 0: [9, 1, -24], 2: [8, 7, -39], 4: [11, -34, -35], 6: [6, -29, -22] });

/**
 * Whether a building type draws the bridge preview.
 * @param {number} type building type
 * @returns {boolean} true for the small and large bridges
 */
export function isBridgeGhostType(type) {
  return type === BuildingType.SmallBridge || type === BuildingType.LargeBridge;
}

/**
 * Moves a screen point one tile along the span (native Step).
 * @param {number} direction view-relative direction
 * @param {{x: number, y: number}} at point to move
 * @returns {void}
 */
function step(direction, at) {
  if (direction === Direction.top) { at.x += STEP_X; at.y -= STEP_Y; }
  else if (direction === Direction.right) { at.x += STEP_X; at.y += STEP_Y; }
  else if (direction === Direction.bottom) { at.x -= STEP_X; at.y += STEP_Y; }
  else if (direction === Direction.left) { at.x -= STEP_X; at.y -= STEP_Y; }
}

/**
 * Peak piece of a large bridge by its length (native peak choice).
 * @param {number} length span length in tiles
 * @returns {number} the piece index that draws the peak picture
 */
export function largeBridgePeak(length) {
  if (length === 9 || length === 10) return 4;
  if (length === 11 || length === 12) return 5;
  if (length === 13 || length === 14) return 6;
  if (length === 15 || length === 16) return 7;
  return 8;
}

/**
 * Picture and offset of one middle piece of a large bridge (native loop body after the first piece).
 * @param {number} index piece index along the span
 * @param {number} length span length
 * @param {number} direction view-relative direction
 * @returns {[number, number, number] | null} the picture and its x and y offset, or null when the piece draws nothing
 */
export function largeBridgePiece(index, length, direction) {
  if (index === 1 || index === length - 1) return null;
  if (index === length - 2) return LARGE_BEFORE_LAST[direction];
  const along = direction === Direction.top || direction === Direction.bottom;
  if (index === largeBridgePeak(length)) return along ? [13, 0, -38] : [12, 7, -38];
  return along ? [10, 0, -37] : [7, 7, -38];
}

/**
 * Draws the bridge ghost at the cursor tile.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {Object} renderer city renderer (tileCentre, viewTurn, groupRuntimeId, drawPlainImage, drawIsometricLayer, tint)
 * @param {Object} state city state with grids and city.treasury
 * @param {{x: number, y: number}} anchor cursor tile
 * @param {number} type BuildingType.SmallBridge or BuildingType.LargeBridge
 * @returns {void}
 */
export function drawBridgeGhost(ctx, renderer, state, anchor, type) {
  const span = probeWaterSpan(state.grids, anchor.x, anchor.y);
  let direction = span.direction - (state.grids.orientation ?? renderer.viewTurn * 2);
  if (direction < 0) direction += 8;
  const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
  const at = { x: sx - TILE_HALF_WIDTH, y: sy - TILE_HALF_HEIGHT };
  const invalid = (type === BuildingType.LargeBridge && span.length < MIN_LARGE_LENGTH) || span.end === 0;
  if ((state.city?.treasury ?? 0) <= CREDIT_LIMIT_TREASURY || invalid) {
    drawMaskDiamond(ctx, at.x + TILE_HALF_WIDTH, at.y + TILE_HALF_HEIGHT, span.length >= 1);
    if (span.length < 2) return;
    for (let i = 1; i < span.length; i++) step(direction, at);
    drawMaskDiamond(ctx, at.x + TILE_HALF_WIDTH, at.y + TILE_HALF_HEIGHT, false);
    return;
  }
  const base = renderer.groupRuntimeId(BRIDGE_GROUP);
  if (base === null) return;
  at.y -= BRIDGE_HEIGHT;
  const queue = [];
  const large = type === BuildingType.LargeBridge;
  const draw = (image, x, y) => {
    if (large) renderer.drawIsometricLayer(base + image, x, y, SG3_LAYER.body);
    else renderer.drawPlainImage(base + image, x, y);
    queue.push([image, x, y]);
  };
  renderer.tint = VALID_TINT;
  if (!large) {
    const first = SMALL_FIRST[direction];
    drawMaskedPicture(ctx, renderer, base + first, at.x, at.y, true);
    draw(first, at.x, at.y);
    for (let index = 1; index < span.length; index++) {
      step(direction, at);
      const image = index === span.length - 1 ? SMALL_LAST[direction]
        : direction === Direction.top || direction === Direction.bottom ? 4 : 1;
      draw(image, at.x, at.y);
    }
  } else {
    const [image, dx, dy] = LARGE_FIRST[direction];
    draw(image, at.x + dx, at.y + dy);
    for (let index = 1; index < span.length; index++) {
      step(direction, at);
      const piece = largeBridgePiece(index, span.length, direction);
      if (piece) draw(piece[0], at.x + piece[1], at.y + piece[2]);
    }
  }
  if (direction === Direction.top || direction === Direction.left) {
    for (let i = queue.length - 1; i >= 0; i--) {
      const [image, x, y] = queue[i];
      if (large) renderer.drawIsometricLayer(base + image, x, y, SG3_LAYER.body);
      else renderer.drawPlainImage(base + image, x, y);
    }
  }
  renderer.tint = 0;
}
