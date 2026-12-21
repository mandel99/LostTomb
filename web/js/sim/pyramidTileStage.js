/**
 * Levelling stage of a pyramid tile and the wait it needs (native PyramidEffectiveTileStage in
 * game/monuments/PyramidTileQuery.c and PyramidTileStorageCapacity in game/monuments/Stages.c). The special stage tables are
 * the native pyramidRegularSpecial and pyramidMastabaSpecial tables of game/monuments/PyramidImageData.c: per size variant
 * the part and the tile offset of the corner a part levels in its special stage.
 *
 * Record fields read: buildingType, gridOffset, subtype, pyramidSizeVariant, pyramidWorkPhase and pyramidPrepMask.
 */
import { BuildingType } from "./buildMenu.js";
import { PyramidStyle } from "./pyramidPlacement.js";

/** Row length of the city grid, the tile offset of the next row. */
const GRID_ROW = 228;
/** Stage at which a part levels one special corner only (native stage 3). */
const SPECIAL_STAGE = 3;
/** Stage reported for a tile that is not a corner of its part, and for the other corners of a special stage. */
const DEFAULT_STAGE = 2;
/** First and last stage whose tiles make a laborer wait (native PyramidTileStorageCapacity range). */
const WAIT_STAGE_FIRST = 2;
const WAIT_STAGE_LAST = 12;
/** Ticks a laborer waits on a tile of a wait stage (native PyramidTileStorageCapacity result). */
export const LEVEL_WAIT_TICKS = 50;

/** Corner masks of a part by the tile offset of the corner from the part tile. */
const CORNER_MASK_BY_OFFSET = Object.freeze(new Map([[0, 1], [1, 2], [GRID_ROW, 4], [GRID_ROW + 1, 8]]));

/** Special stage entries [part, tile offset] of each size variant of the pyramid styles (native pyramidRegularSpecial). */
export const REGULAR_SPECIAL = Object.freeze([
  Object.freeze([[4, 0], [7, 1], [12, 228], [15, 229]]),
  Object.freeze([[16, 0], [21, 1], [30, 228], [35, 229]]),
  Object.freeze([[36, 0], [43, 1], [56, 228], [63, 229]]),
  Object.freeze([[64, 0], [73, 1], [90, 228], [99, 229]]),
  Object.freeze([[100, 0], [104, 0], [107, 1], [111, 1], [118, 0], [119, 1], [124, 228], [125, 229], [132, 228], [136, 228],
    [139, 229], [143, 229]]),
]);

/** Special stage entries [part, tile offset] of each size variant of the mastaba style (native pyramidMastabaSpecial). */
export const MASTABA_SPECIAL = Object.freeze([
  Object.freeze([[1, 0], [2, 1], [8, 228], [9, 229]]),
  Object.freeze([[10, 0], [12, 1], [18, 228], [20, 229]]),
  Object.freeze([[21, 0], [24, 1], [32, 228], [35, 229]]),
]);

/**
 * Levelling stage of a tile of a pyramid (native PyramidEffectiveTileStage).
 * @param {{buildings: Array<Object>, grids?: {buildingIds?: ArrayLike<number>}, pyramidStyle?: number}} state city state
 * @param {number} cell grid index of the tile
 * @returns {number} the stage, or -1 when the tile holds no pyramid part
 */
export function effectiveTileStage(state, cell) {
  const buildingId = state.grids?.buildingIds?.[cell] ?? 0;
  const building = buildingId === 0 ? null : state.buildings[buildingId];
  if (!building || building.buildingType !== BuildingType.Pyramid) return -1;
  const mask = CORNER_MASK_BY_OFFSET.get(cell - building.gridOffset);
  if (mask === undefined) return DEFAULT_STAGE;
  const stage = building.pyramidWorkPhase;
  if (stage === SPECIAL_STAGE) {
    const tables = (state.pyramidStyle ?? 0) === PyramidStyle.mastaba ? MASTABA_SPECIAL : REGULAR_SPECIAL;
    const entries = tables[building.pyramidSizeVariant] ?? [];
    for (const [part, tileOffset] of entries) {
      if (part === building.subtype) return cell === building.gridOffset + tileOffset ? SPECIAL_STAGE : DEFAULT_STAGE;
    }
    return DEFAULT_STAGE;
  }
  if (((building.pyramidPrepMask ?? 0) & mask) !== 0) return stage;
  return stage - 1 === SPECIAL_STAGE ? DEFAULT_STAGE : stage - 1;
}

/**
 * Ticks a laborer waits on a tile before it levels its corner (native PyramidTileStorageCapacity).
 * @param {Object} state city state with buildings, grids and pyramidStyle
 * @param {number} cell grid index of the tile the laborer stands on
 * @returns {number} the wait in ticks: 50 on a tile of stage 2 to 12, otherwise 0
 */
export function levelWaitTicks(state, cell) {
  const stage = effectiveTileStage(state, cell);
  return stage >= WAIT_STAGE_FIRST && stage <= WAIT_STAGE_LAST ? LEVEL_WAIT_TICKS : 0;
}
