/**
 * Pixel position of a work step on a pyramid part (native MonumentPartCoordinates, game/monuments/Stages.c, with the tables of
 * PyramidCoordinateTablesInit in game/monuments/PyramidImages.c) and the position of a walking worker between two work
 * positions (native PyramidWalkerPixelOffset, game/rendering/PyramidWalkerDraw.c). The part draw (render/pyramidDraw.js) and the
 * walker draw use them for the walkers that climb the pyramid.
 */
import {
  REGULAR_OFFSETS, STYLE_THREE_OFFSETS, RAMP_PART_OFFSETS, STYLE_THREE_MAIN_OVERRIDES,
  STYLE_ONE_HEIGHTS,
} from "./pyramidCoordinateData.js";
import { PYRAMID_PART_SHAPES, MASTABA_PART_SHAPES } from "./pyramidShapeData.js";

/** Pyramid style values that change the coordinates (native PyramidStyle: bent 1, ramp shaped 3, mastaba 5). */
const STYLE_BENT = 1;
const STYLE_RAMP_SHAPED = 3;
const STYLE_MASTABA = 5;
/** Parts per size variant of the two tables (native 144 regular and 36 mastaba entries). */
const REGULAR_PARTS = 144;
const MASTABA_PARTS = 36;
/** Work steps per shape and the pixels one layer lifts (native 6 steps, 90 per tier). */
const STEPS_PER_SHAPE = 6;
const TIER_HEIGHT = 90;
/** Orientation codes: below 4 and below 8 are the two turning groups, 8 is the work shape of a part still being layered. */
const GROUP_ONE_END = 4;
const GROUP_TWO_END = 8;
const LAYERING_ORIENTATION = 8;
const ORIENTATION_LIMIT = 9;
/** Final shift every position receives (native +1, +19) and the extra shift of the ramp style (native +5, +8). */
const FINAL_SHIFT_X = 1;
const FINAL_SHIFT_Y = 19;
const RAMP_SHIFT_X = 5;
const RAMP_SHIFT_Y = 8;
/** Position of a worker that has no step yet (native 0, 15). */
const NO_STEP_Y = 15;

/** The ramp style pairs of the main parts: the second pair of each slot starts as a copy of the first, then the overrides apply. */
const STYLE_THREE_MAIN = (() => {
  const pairs = STYLE_THREE_OFFSETS.slice();
  for (const [slot, x, y] of STYLE_THREE_MAIN_OVERRIDES) {
    pairs[slot * 2] = x;
    pairs[slot * 2 + 1] = y;
  }
  return pairs;
})();

/**
 * Position of work step `step` on a pyramid part, relative to the part's tile origin (native MonumentPartCoordinates).
 * @param {Object[]} buildings building records
 * @param {number} buildingId part record id
 * @param {number} step work step (1-based; below 1 is the foot of the pyramid)
 * @param {number} pyramidStyle PyramidStyle value
 * @param {number} tileHalfWidth viewport tile half width in pixels
 * @param {number} tileHalfHeight viewport tile half height in pixels
 * @param {number} viewOrientation map orientation in native units (0, 2, 4, 6)
 * @returns {{x: number, y: number}} pixel offset
 */
export function monumentPartCoordinates(buildings, buildingId, step, pyramidStyle, tileHalfWidth, tileHalfHeight, viewOrientation) {
  const building = buildings[buildingId];
  if (step < 1) return { x: 0, y: NO_STEP_Y };
  const tier = Math.trunc((step - 1) / STEPS_PER_SHAPE);
  const height = pyramidStyle === STYLE_BENT
    ? STYLE_ONE_HEIGHTS[tier + building.pyramidSizeVariant * STEPS_PER_SHAPE] : tier * TIER_HEIGHT;
  let x = tileHalfWidth + 1;
  let y = -(tileHalfHeight + height);
  let orientation;
  if (pyramidStyle === STYLE_MASTABA) orientation = MASTABA_PART_SHAPES[building.subtype + building.pyramidSizeVariant * MASTABA_PARTS];
  else orientation = PYRAMID_PART_SHAPES[building.subtype + building.pyramidSizeVariant * REGULAR_PARTS];
  const rotation = Math.trunc(viewOrientation / 2);
  if (orientation < GROUP_ONE_END) {
    orientation += rotation;
    if (orientation >= GROUP_ONE_END) orientation -= GROUP_ONE_END;
  } else if (orientation < GROUP_TWO_END) {
    orientation += rotation;
    if (orientation >= GROUP_TWO_END) orientation -= GROUP_ONE_END;
  }
  if (orientation < ORIENTATION_LIMIT) {
    if (building.pyramidWorkRow < building.pyramidTargetLayers) orientation = LAYERING_ORIENTATION;
    const slot = ((step - 1) % STEPS_PER_SHAPE) + orientation * STEPS_PER_SHAPE;
    // The record cell is shared: on a pyramid part it holds the ramp picture, so the shift belongs to the parts with a ramp.
    const hasRamp = (building.pyramidWorkerImage ?? 0) !== 0;
    if (pyramidStyle === STYLE_RAMP_SHAPED) {
      const pairs = hasRamp ? STYLE_THREE_MAIN : STYLE_THREE_OFFSETS;
      x += pairs[slot * 2] + RAMP_SHIFT_X + FINAL_SHIFT_X;
      y += pairs[slot * 2 + 1] + RAMP_SHIFT_Y + FINAL_SHIFT_Y;
      return { x, y };
    }
    x += REGULAR_OFFSETS[slot * 2];
    y += REGULAR_OFFSETS[slot * 2 + 1];
    if (hasRamp) {
      x += RAMP_PART_OFFSETS[orientation * 2];
      y += RAMP_PART_OFFSETS[orientation * 2 + 1];
    }
  }
  return { x: x + FINAL_SHIFT_X, y: y + FINAL_SHIFT_Y };
}

/**
 * Tile that anchors a part's work positions (native Anchor in PyramidWalkerDraw.c): the part tile moved by one for three of
 * the four views.
 * @param {{x: number, y: number}} building part record
 * @param {number} viewOrientation map orientation in native units (0, 2, 4, 6)
 * @returns {{x: number, y: number}} tile
 */
function anchorTile(building, viewOrientation) {
  let { x, y } = building;
  switch (viewOrientation) {
    case 0: y += 1; break;
    case 4: x += 1; break;
    case 6: x += 1; y += 1; break;
    default: break;
  }
  return { x, y };
}

/**
 * Screen position of a pyramid walker between two work positions (native PyramidWalkerPixelOffset): from the position it left
 * (the road access of the main part when it has none) to the position it walks to, by the share of the travel done.
 * @param {Object} view {buildings, project(x, y), pyramidStyle, tileHalfWidth, tileHalfHeight, viewOrientation} where project
 *   gives the pixel origin of a map tile
 * @param {Object} walker walker record (monumentFromBuilding, monumentFromPosition, monumentToBuilding, monumentToPosition, monumentTravelProgress,
 *   monumentTravelLength)
 * @returns {{x: number, y: number}} origin position in pixels
 */
export function pyramidWalkerPixelOffset(view, walker) {
  const { buildings, project, pyramidStyle, tileHalfWidth, tileHalfHeight, viewOrientation } = view;
  const part = (id, height) => monumentPartCoordinates(buildings, id, height, pyramidStyle, tileHalfWidth, tileHalfHeight, viewOrientation);
  // The native record reads the part and step it came from from its cross-country pair, which the travel names monumentFrom*.
  const previous = walker.monumentFromBuilding;
  const previousHeight = walker.monumentFromPosition;
  const target = walker.monumentToBuilding;
  const height = walker.monumentToPosition;
  let from;
  if (previous === 0 || previous === target) {
    const main = buildings[target - buildings[target].subtype];
    from = project(main.roadAccessX, main.roadAccessY);
  } else {
    const offset = part(previous, previousHeight);
    const anchor = anchorTile(buildings[previous], viewOrientation);
    const origin = project(anchor.x, anchor.y);
    from = { x: offset.x + origin.x, y: offset.y + origin.y };
  }
  const anchor = anchorTile(buildings[target], viewOrientation);
  const offset = part(target, height);
  const origin = project(anchor.x, anchor.y);
  const toX = offset.x + origin.x;
  const toY = offset.y + origin.y;
  const progress = walker.monumentTravelProgress;
  const total = walker.monumentTravelLength;
  if (progress < total) {
    return { x: Math.trunc(((toX - from.x) * progress) / total) + from.x, y: Math.trunc(((toY - from.y) * progress) / total) + from.y };
  }
  return { x: toX, y: toY };
}
