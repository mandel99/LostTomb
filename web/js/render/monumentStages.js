/**
 * Construction-stage lift of pyramid parts (native PyramidDrawPart in game/rendering/PyramidDraw.c): a part that is
 * still being built is drawn raised by the height of its layer, which is 90 pixels per layer, or the bent-pyramid
 * height table for the bent style. The lift is applied to the top of the part's tile by the city renderer's
 * monumentLift hook (cityRenderer.js) for the tiles that the pyramid part hook leaves to the ordinary draw. The whole part, with
 * its ramps and walkers, is drawn by render/pyramidDraw.js.
 */
import { BuildingType } from "../sim/buildMenu.js";

/** Pyramid style value of the bent pyramid (native PyramidStyleBent). */
const BENT_STYLE = 1;
/** Pyramid style value of the mastaba (native PyramidStyleMastaba). */
const MASTABA_STYLE = 5;
/** Pixels per layer of a regular pyramid part (native layer * 90). */
const LAYER_HEIGHT = 90;
/** Stage below which a part is lifted (native b->stage < 2). */
const LIFTED_STAGE_LIMIT = 2;
/** Subtype below which a part is always lifted (native subtype < 4: the corner and side parts of the base). */
const BASE_PART_LIMIT = 4;
/** Bent-pyramid layer heights by size variant and layer (native bentHeights, index layer + variant * 6). */
const BENT_LAYER_HEIGHTS = Object.freeze([
  0, 90, 0, 0, 0, 0, 0, 90, 135, 180, 0, 0, 0, 90, 180, 225,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
]);

/**
 * Height in pixels of a pyramid part's layer (native PyramidDrawPart: the bent table for the bent style, layer * 90
 * otherwise).
 * @param {number} style PyramidStyle value
 * @param {number} sizeVariant size variant index of the monument
 * @param {number} layer layer of the part being drawn
 * @returns {number} the height in pixels, 0 for an unknown bent entry
 */
export function pyramidLayerHeight(style, sizeVariant, layer) {
  if (style === BENT_STYLE) return BENT_LAYER_HEIGHTS[layer + sizeVariant * 6] ?? 0;
  return layer * LAYER_HEIGHT;
}

/**
 * Upward lift of a pyramid part's top in pixels (native PyramidDrawPart: the part is raised only while its stage is
 * below 2 and it has work done, is a mastaba, or is a base part). The work row and column are the layer and block
 * fields of the native draw record (its layer and block bytes); a record without them is at layer 0.
 * @param {Object | null | undefined} record building record of the tile
 * @param {number} style PyramidStyle value of the city
 * @returns {number} the lift in pixels, 0 when the part is drawn in place or is not a pyramid part
 */
export function pyramidPartLift(record, style) {
  if (!record || record.buildingType !== BuildingType.Pyramid) return 0;
  const stage = record.pyramidWorkPhase ?? 0;
  const layer = record.pyramidWorkRow ?? 0;
  const blocks = record.pyramidWorkColumn ?? 0;
  const raised = stage || layer || blocks || style === MASTABA_STYLE || record.subtype < BASE_PART_LIMIT;
  if (!(stage < LIFTED_STAGE_LIMIT && raised)) return 0;
  return pyramidLayerHeight(style, record.pyramidSizeVariant ?? 0, layer);
}

/**
 * The monumentLift hook of the city renderer for one grid tile: the lift of the pyramid part that stands on it.
 * @param {{buildings: Array<Object>, pyramidStyle?: number}} state city state with the building records
 * @param {ArrayLike<number>} buildingIds the renderer's building id per grid tile
 * @param {number} index grid index of the tile
 * @returns {number} the lift in pixels, 0 for tiles without a pyramid part
 */
export function monumentLiftAt(state, buildingIds, index) {
  const id = buildingIds?.[index] ?? 0;
  if (id === 0) return 0;
  return pyramidPartLift(state.buildings?.[id], state.pyramidStyle ?? 0);
}
