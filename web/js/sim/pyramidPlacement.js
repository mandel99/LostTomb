/**
 * Pyramid and mastaba placement: the preview predicate (native PyramidPreviewIsAllowed in game/monuments/PyramidPreview.c)
 * over the sample and strip tables, the part layout and block totals per size, and the site registration with
 * monuments.js. Tables come from pyramidPlacementData.js (generated from the native tables).
 * Style and size come from the city state (pyramidStyle set by the scenario, pyramidSize set by the size selector,
 * which starts at the native value 4). Orientation is the quarter turn 0..3 (Orientation in render/cityGeometry.js),
 * derived from the native city orientation (0, 2, 4, 6) by pyramidQuarterOf: the native half index is the same value.
 * The complex-temple segment check (PyramidMapSegmentUpdate, read-only mode 0) and the diamond ring search
 * (PyramidPreviewFindPlace) are ported here. The outside test and the ring bounds use the native diamond of the
 * map size (mapGeometry.js). Placement writes the part records and tiles through
 * pyramidPartPlan; the per-part worker and block work after placement and the pyramid's own stone delivery are not
 * ported yet.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { MONUMENT_BLOCKED_MASK } from "./monumentPlacement.js";
import { TERRAIN_ROAD } from "./constructionRequirements.js";
import { createMonumentSite, MonumentKind } from "./monuments.js";
import { mapGridGeometry, gridSizeReachesOutside } from "./mapGeometry.js";
import {
  PYRAMID_PART_COUNTS, MASTABA_PART_COUNTS, PYRAMID_PIECE_OFFSETS, MASTABA_PIECE_XY, PYRAMID_STRIP_COUNTS,
  MASTABA_STRIP_COUNTS, PYRAMID_STRIP_OFFSETS, MASTABA_STRIP_OFFSETS, PYRAMID_SAMPLE_OFFSETS, PYRAMID_BLOCK_TOTALS,
  MASTABA_BLOCK_TOTALS, PYRAMID_PART_LAYOUTS, MASTABA_PART_LAYOUTS, PYRAMID_COMPLEX_TEMPLE_OFFSETS, PYRAMID_RING_RADII,
} from "./pyramidPlacementData.js";

/** Size variant the size selector starts at (native selectedSize initial value). */
export const PYRAMID_DEFAULT_SIZE = 4;
/**
 * Samples per part the preview tests: native previewCount is PreviewSampleSquares[2] = 4 on the city surface
 * (game/scenario/MissionScene.c). The sample table holds 36 offsets per orientation; only the first four are read.
 */
export const PYRAMID_PREVIEW_SAMPLES = 4;
/** Entry tile offset from the root tile per size variant (native words 529..533 of pyramidPlacementWords). */
const PYRAMID_ENTRY_OFFSETS = Object.freeze([1368, 1822, 2276, 2730, 3184]);
/** Mastaba entry tile offset per size variant (native words 534..536; variants 3 and 4 lie beyond the table). */
const MASTABA_ENTRY_OFFSETS = Object.freeze([1366, 1822, 2276]);
/** Pyramid style of each monument definition row 1 to 20 (native monumentDefinitions kind 1; row 0 is empty). */
const PYRAMID_ROW_STYLES = Object.freeze([1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5, 5]);
/** Default pyramid style when the scenario goals name no pyramid (native ScenarioGetPyramidStyle fallback). */
const DEFAULT_PYRAMID_STYLE = 4;
/** Default diamond geometry: the full grid, used when a spec carries no map size. */
const FULL_GEOMETRY = mapGridGeometry(MAP_SIDE, MAP_SIDE);
/** Tile offsets of the 2 x 2 footprint of one pyramid part (native PyramidStampFootprint at size 2). */
const PART_FOOTPRINT = Object.freeze([[0, 0], [1, 0], [0, 1], [1, 1]]);
/** Terrain bits that stop a segment walk (native reject mask of PyramidMapSegmentUpdate, modes 0 to 2). */
const SEGMENT_REJECT_MASK = 4009744238;
/** Terrain bits that end a segment walk on a valid terminal (native terminal mask of PyramidMapSegmentUpdate). */
const SEGMENT_TERMINAL_MASK = 4227858299;
/** Native TerrainFlagWater: both tiles beside a segment terminal must carry it. */
const TERRAIN_WATER = 4;
/** Longest segment walk in tiles (native span limit of PyramidMapSegmentUpdate). */
const SEGMENT_MAX_SPAN = 20;
/** Mastaba style value (native PyramidStyle five), which has no complex temple. */
const MASTABA_STYLE = 5;

/** Pyramid style values (native PyramidStyle in game/monuments/Definitions.h). */
export const PyramidStyle = Object.freeze({ bent: 1, mudbrick: 2, stepped: 3, pyramid: 4, mastaba: 5 });

/** Failure bits of pyramidPreviewIsAllowed (native failureFlags: sample 1, complex temple 2, strip 4). */
export const PyramidFailure = Object.freeze({ sample: 1, complexTemple: 2, strip: 4 });

/**
 * Tells whether a style is a mastaba, which uses the mastaba tables instead of the pyramid tables.
 * @param {number} style PyramidStyle value
 * @returns {boolean} true for the mastaba style
 */
export function isMastabaStyle(style) {
  return style === PyramidStyle.mastaba;
}

/**
 * Number of parts of a size variant (native PyramidPartCounts: mastaba tables for the mastaba style).
 * @param {number} style PyramidStyle value
 * @param {number} size size variant index
 * @returns {number} the part count, 0 for an unknown size
 */
export function pyramidPartCount(style, size) {
  const counts = isMastabaStyle(style) ? MASTABA_PART_COUNTS : PYRAMID_PART_COUNTS;
  return counts[size] ?? 0;
}

/**
 * Preview cell offset of one part row, relative to the anchor tile (native pieceOffsets for pyramids, and the
 * styleFivePieceXy pair converted to a linear offset for mastabas).
 * @param {number} style PyramidStyle value
 * @param {number} row part row
 * @returns {number} the linear tile offset
 */
export function pyramidPieceOffset(style, row) {
  if (!isMastabaStyle(style)) return PYRAMID_PIECE_OFFSETS[row];
  const [x, y] = MASTABA_PIECE_XY[row];
  return y * MAP_SIDE + x;
}

/**
 * Strip tile count and start offset of a size variant (native stripCounts and stripOffsets, or the mastaba ones).
 * @param {number} style PyramidStyle value
 * @param {number} size size variant index
 * @returns {{count: number, offset: number}} the strip: count tiles starting at anchor + offset
 */
export function pyramidStrip(style, size) {
  if (isMastabaStyle(style)) return { count: MASTABA_STRIP_COUNTS[size] ?? 0, offset: MASTABA_STRIP_OFFSETS[size] ?? 0 };
  return { count: PYRAMID_STRIP_COUNTS[size] ?? 0, offset: PYRAMID_STRIP_OFFSETS[size] ?? 0 };
}

/**
 * Sample tile offset for one sample of a part, by orientation (native pyramidSampleOffsets[orientation][sample]).
 * @param {number} orientation Orientation value 0..3
 * @param {number} sample sample index 0..35
 * @returns {number} the linear tile offset
 */
export function pyramidSampleOffset(orientation, sample) {
  return PYRAMID_SAMPLE_OFFSETS[orientation][sample];
}

/**
 * Geometry of a spec: the diamond bounds of its map, or the full grid when the spec carries none.
 * @param {{geometry?: Object}} spec placement spec
 * @returns {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} the bounds
 */
function geometryOf(spec) {
  return spec?.geometry ?? FULL_GEOMETRY;
}

/**
 * Native Outside helper of the segment walk: the square of size 3 at a column and row, shifted by an extra amount,
 * tested against the diamond (absolute tiles, as the native relative frame plus the diamond minimum).
 * @param {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} g diamond bounds
 * @param {number} x column, may be negative
 * @param {number} y row, may be negative
 * @param {number} extra extra shift of both coordinates (0 or 1 in the segment walk)
 * @returns {boolean} true when the square reaches the diamond edge
 */
function outsideShifted(g, x, y, extra) {
  return gridSizeReachesOutside(g, x + extra, y + extra, 3);
}

/**
 * Tells whether a pyramid of this style and size has a complex temple (native PyramidHasComplexTemple): every style
 * except the mastaba, for the sizes that have a complex temple offset.
 * @param {number} style PyramidStyle value
 * @param {number} size size variant index
 * @returns {boolean} true when the preview must run the complex-temple segment check
 */
export function pyramidHasComplexTemple(style, size) {
  return style !== MASTABA_STYLE && (PYRAMID_COMPLEX_TEMPLE_OFFSETS[size] ?? 0) !== 0;
}

/**
 * Converts a native city orientation (0, 2, 4, 6 as stored in the save) to the quarter turn 0..3 used by the tables
 * (native surface orientation divided by two).
 * @param {number} cityOrientation native city orientation value
 * @returns {number} quarter turn 0..3
 */
export function pyramidQuarterOf(cityOrientation) {
  return (Math.trunc(cityOrientation / 2) & 3) >>> 0;
}

/**
 * Tells whether one 2x2 block at a cell touches a segment reject bit (native reject test on cell+1, cell+228, cell+229).
 * @param {ArrayLike<number>} terrain terrain flag words
 * @param {number} cell linear tile of the block's top-left corner
 * @returns {boolean} true when a neighbouring tile carries a reject bit
 */
function segmentBlockRejected(terrain, cell) {
  return ((terrain[cell + 1] ?? 0) & SEGMENT_REJECT_MASK) !== 0 ||
    ((terrain[cell + 228] ?? 0) & SEGMENT_REJECT_MASK) !== 0 ||
    ((terrain[cell + 229] ?? 0) & SEGMENT_REJECT_MASK) !== 0;
}

/**
 * Read-only walk of the complex-temple segment (native PyramidMapSegmentUpdate in mode 0): from (x, y) the walk moves
 * east in steps of two tiles while the 2x2 blocks stay free, and the last block must sit on two water tiles to be a
 * valid terminal. The walk never writes the grids.
 * @param {{terrain: ArrayLike<number>}} grids grid object with the terrain flag words
 * @param {number} x start column, may be outside the map
 * @param {number} y start row, may be outside the map
 * @param {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} [g] diamond
 *   bounds of the map (the full grid by default)
 * @returns {number} the terminal linear tile, or 0 when the segment is not valid
 */
export function segmentTerminalTile(grids, x, y, g = FULL_GEOMETRY) {
  const terrain = grids.terrain;
  if (outsideShifted(g, x, y, 0) || outsideShifted(g, x, y, 1)) return 0;
  let cell = y * MAP_SIDE + x;
  if (segmentBlockRejected(terrain, cell)) return 0;
  let span = 0;
  let cx = x + 2;
  cell += 2;
  if (outsideShifted(g, cx, y, 0)) return 0;
  for (;;) {
    if (outsideShifted(g, cx, y, 1)) return 0;
    if (segmentBlockRejected(terrain, cell)) break;
    span += 1;
    if (span > SEGMENT_MAX_SPAN) return 0;
    // Native row limit: the walk stops once the row reaches the diamond's last row.
    if (y >= g.yMax) return 0;
    cell += 2;
    cx += 2;
    if (outsideShifted(g, cx, y, 0)) return 0;
  }
  if (span === 0) return 0;
  const value = terrain[cell + 1] ?? 0;
  if ((value & SEGMENT_TERMINAL_MASK) !== 0 || ((terrain[cell + 228] ?? 0) & SEGMENT_REJECT_MASK) !== 0) return 0;
  const record = terrain[cell + 229] ?? 0;
  if ((record & SEGMENT_TERMINAL_MASK) !== 0 || (value & TERRAIN_WATER) === 0 || (record & TERRAIN_WATER) === 0) return 0;
  if (outsideShifted(g, cx, y, 0) || outsideShifted(g, cx, y, 1)) return 0;
  return cell;
}

/** Terrain bits that stop a segment walk in the building-search modes 3 to 6 (native reject mask of PyramidMapSegmentUpdate). */
const SEGMENT_SEARCH_REJECT_MASK = 4009744230;
/** Terrain bits that end a segment walk on a valid terminal in the modes 3 to 6 (native terminal mask). */
const SEGMENT_SEARCH_TERMINAL_MASK = 3959422835;
/** Building kinds the missing-tile search reports (native codes 218, 219 and 220: mortuary temple, causeway, valley temple). */
export const SegmentPieceKind = Object.freeze({ mortuaryTemple: 218, causeway: 219, valleyTemple: 220 });

/**
 * Whether a 2x2 block of the segment walk is blocked in the building-search modes (native reject test on the three tiles
 * beside the block's corner).
 * @param {ArrayLike<number>} terrain terrain flag words
 * @param {number} cell linear tile of the block's top-left corner
 * @returns {boolean} true when a neighbouring tile carries a reject bit
 */
function searchBlockRejected(terrain, cell) {
  return ((terrain[cell + 1] ?? 0) & SEGMENT_SEARCH_REJECT_MASK) !== 0 ||
    ((terrain[cell + 228] ?? 0) & SEGMENT_SEARCH_REJECT_MASK) !== 0 ||
    ((terrain[cell + 229] ?? 0) & SEGMENT_SEARCH_REJECT_MASK) !== 0;
}

/**
 * Walk of the complex-temple segment in the missing-piece search (native PyramidMapSegmentUpdate in mode 3, which sets
 * the placement block's missingTile and missingType): the first 2x2 block of the walk is the mortuary temple, the blocks
 * walked east are the causeway and the terminal block on the water is the valley temple. The first block without a
 * building ends the walk and is reported. The walk never writes the grids.
 * @param {{terrain: ArrayLike<number>, buildingIds: ArrayLike<number>}} grids grid object with terrain flags and building ids
 * @param {number} x start column, may be outside the map
 * @param {number} y start row, may be outside the map
 * @param {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} [g] diamond bounds
 * @returns {{tile: number, kind: number}} the linear tile and piece kind of the first missing block, or tile 0 when none
 */
export function segmentMissingTile(grids, x, y, g = FULL_GEOMETRY) {
  const terrain = grids.terrain;
  const ids = grids.buildingIds;
  const none = { tile: 0, kind: 0 };
  if (outsideShifted(g, x, y, 0) || outsideShifted(g, x, y, 1)) return none;
  let cell = y * MAP_SIDE + x;
  if (searchBlockRejected(terrain, cell)) return none;
  if (!ids[cell]) return { tile: cell, kind: SegmentPieceKind.mortuaryTemple };
  let span = 0;
  let cx = x + 2;
  cell += 2;
  if (outsideShifted(g, cx, y, 0)) return none;
  for (;;) {
    if (outsideShifted(g, cx, y, 1)) return none;
    if (searchBlockRejected(terrain, cell)) break;
    if (!ids[cell]) return { tile: cell, kind: SegmentPieceKind.causeway };
    span += 1;
    if (span > SEGMENT_MAX_SPAN) return none;
    if (y >= g.yMax) return none;
    cell += 2;
    cx += 2;
    if (outsideShifted(g, cx, y, 0)) return none;
  }
  if (span === 0) return none;
  const value = terrain[cell + 1] ?? 0;
  if ((value & SEGMENT_SEARCH_TERMINAL_MASK) !== 0 || ((terrain[cell + 228] ?? 0) & SEGMENT_SEARCH_REJECT_MASK) !== 0) return none;
  const record = terrain[cell + 229] ?? 0;
  if ((record & SEGMENT_SEARCH_TERMINAL_MASK) !== 0 || (value & TERRAIN_WATER) === 0 || (record & TERRAIN_WATER) === 0) return none;
  if (outsideShifted(g, cx, y, 0) || outsideShifted(g, cx, y, 1)) return none;
  return ids[cell] ? none : { tile: cell, kind: SegmentPieceKind.valleyTemple };
}

/**
 * Pyramid that owns a part of its complex (InfoPyramidFromComplex): the first pyramid whose complex-temple segment
 * crosses the building.
 * @param {{buildings: Array<Object>, grids: Object, pyramidStyle?: number, mapWidth: number, mapHeight: number}} state city state
 * @param {number} buildingId mortuary temple, causeway or valley temple
 * @returns {number} the first part of the pyramid, or the building itself when no segment crosses it
 */
export function pyramidOfComplex(state, buildingId) {
  const style = state.pyramidStyle ?? 0;
  /* The missing-piece walk stops at the first block without a building; here only the searched building counts as missing. */
  const others = state.grids.buildingIds.map((id) => (id === buildingId ? 0 : 1));
  const geometry = mapGridGeometry(state.mapWidth, state.mapHeight);
  for (let id = 1; id < state.buildings.length; id += 1) {
    const root = state.buildings[id];
    if (!root || root.state === BuildingState.Unused || root.buildingType !== BuildingType.Pyramid) continue;
    const size = root.pyramidSizeVariant ?? 0;
    if (pyramidHasComplexTemple(style, size)) {
      const tile = root.gridOffset + PYRAMID_COMPLEX_TEMPLE_OFFSETS[size];
      const hit = segmentMissingTile({ terrain: state.grids.terrain, buildingIds: others }, tile % MAP_SIDE, Math.trunc(tile / MAP_SIDE), geometry);
      if (hit.tile !== 0) return id;
    }
    id += Math.max(1, pyramidPartCount(style, size)) - 1;
  }
  return buildingId;
}

/** Terrain bit of a monument site tile (native TerrainFlagMonumentSite). */
const TERRAIN_MONUMENT_SITE = 268435456;
/** Segment update modes that write the grids (native PyramidMapSegmentUpdate modes 2 and 4). */
export const SegmentUpdateMode = Object.freeze({ place: 2, refresh: 4, clear: 5 });
/** Terrain bits a cleared segment block keeps (native TerrainMaskKeptOnClear and TerrainFlagWater). */
const SEGMENT_CLEAR_KEPT = 512 | 1024 | 128 | 2048 | 8192 | 65536 | 262144 | 16777216 | 33554432 | TERRAIN_WATER;

/**
 * Marks the 2 x 2 block at a cell as monument site ground (native TerrainOr of PyramidMapSegmentUpdate).
 * @param {{terrain: Uint32Array}} grids grid object
 * @param {number} cell linear tile of the block's top-left corner
 * @returns {void}
 */
function markSegmentBlock(grids, cell) {
  for (const tile of [cell, cell + 1, cell + MAP_SIDE, cell + MAP_SIDE + 1]) grids.terrain[tile] = ((grids.terrain[tile] ?? 0) | TERRAIN_MONUMENT_SITE) >>> 0;
}

/**
 * Blocks the complex-temple segment preview draws (native PyramidMapSegmentUpdate mode 1): the first block once its
 * tiles pass, every block the walk east crosses, and the terminal block on the water when the walk reaches one. A walk
 * that stops early keeps the blocks drawn so far.
 * @param {{terrain: ArrayLike<number>}} grids grid object with the terrain flag words
 * @param {number} x start column
 * @param {number} y start row
 * @param {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} [g] diamond bounds
 * @returns {Array<{x: number, y: number}>} the first tile of each drawn block, in drawing order
 */
export function segmentPreviewBlocks(grids, x, y, g = FULL_GEOMETRY) {
  const drawn = [];
  const terrain = grids.terrain;
  const blocked = (cell) => ((terrain[cell + 1] ?? 0) & SEGMENT_REJECT_MASK) !== 0 ||
    ((terrain[cell + MAP_SIDE] ?? 0) & SEGMENT_REJECT_MASK) !== 0 || ((terrain[cell + MAP_SIDE + 1] ?? 0) & SEGMENT_REJECT_MASK) !== 0;
  if (outsideShifted(g, x, y, 0) || outsideShifted(g, x, y, 1)) return drawn;
  let cell = y * MAP_SIDE + x;
  if (blocked(cell)) return drawn;
  drawn.push({ x, y });
  let span = 0;
  let cx = x + 2;
  cell += 2;
  if (outsideShifted(g, cx, y, 0)) return drawn;
  for (;;) {
    if (outsideShifted(g, cx, y, 1)) return drawn;
    if (blocked(cell)) break;
    drawn.push({ x: cx, y });
    span += 1;
    if (span > SEGMENT_MAX_SPAN) return drawn;
    if (y >= g.yMax) return drawn;
    cell += 2;
    cx += 2;
    if (outsideShifted(g, cx, y, 0)) return drawn;
  }
  if (span === 0) return drawn;
  const value = terrain[cell + 1] ?? 0;
  if ((value & SEGMENT_TERMINAL_MASK) !== 0 || ((terrain[cell + MAP_SIDE] ?? 0) & SEGMENT_REJECT_MASK) !== 0) return drawn;
  const record = terrain[cell + MAP_SIDE + 1] ?? 0;
  if ((record & SEGMENT_TERMINAL_MASK) !== 0 || (value & TERRAIN_WATER) === 0 || (record & TERRAIN_WATER) === 0) return drawn;
  if (outsideShifted(g, cx, y, 0) || outsideShifted(g, cx, y, 1)) return drawn;
  drawn.push({ x: cx, y });
  return drawn;
}

/**
 * Writes the complex-temple segment ground (native PyramidMapSegmentUpdate, mode 2 at placement and mode 4 after a part
 * picture refresh): from (x, y) the walk moves east in steps of two tiles like segmentTerminalTile; the first block gets
 * the monument floor picture on its four tiles, the blocks walked get the monument site flag, and the terminal block on the
 * water gets the flag and the floor picture on two tiles (the terminal tile is the result either way). Mode 4 leaves a block alone when a building stands on its first
 * tile, and uses the building-search terrain masks. Mode 5 (a pyramid demolition) passes the building on the first tile of each
 * block, the terminal included, to onBuilding, and drops a block without one back to the ground bits it keeps on clear.
 * @param {{terrain: Uint32Array, images: ArrayLike<number>, buildingIds: ArrayLike<number>}} grids grid object
 * @param {number} x start column
 * @param {number} y start row
 * @param {number} mode SegmentUpdateMode value
 * @param {number} floorImage first image of the monument floor group (native ImageGroupMonumentFloor)
 * @param {{xMin: number, yMin: number, xMax: number, yMax: number, xCenter: number, yCenter: number}} [g] diamond bounds
 * @param {(buildingId: number) => void} [onBuilding] mode 5: called with the building on the first tile of a block
 * @returns {number} the terminal linear tile, or 0 when the walk did not reach a valid terminal
 */
export function segmentUpdate(grids, x, y, mode, floorImage, g = FULL_GEOMETRY, onBuilding = null) {
  const clear = mode === SegmentUpdateMode.clear;
  const refresh = mode === SegmentUpdateMode.refresh || clear;
  const clearBlock = (cell) => {
    const id = grids.buildingIds[cell];
    if (id) {
      onBuilding?.(id);
      return;
    }
    for (const tile of [cell, cell + 1, cell + MAP_SIDE, cell + MAP_SIDE + 1]) grids.terrain[tile] = ((grids.terrain[tile] ?? 0) & SEGMENT_CLEAR_KEPT) >>> 0;
  };
  const reject = refresh ? SEGMENT_SEARCH_REJECT_MASK : SEGMENT_REJECT_MASK;
  const terminalMask = refresh ? SEGMENT_SEARCH_TERMINAL_MASK : SEGMENT_TERMINAL_MASK;
  const terrain = grids.terrain;
  const blocked = (cell) => ((terrain[cell + 1] ?? 0) & reject) !== 0 || ((terrain[cell + MAP_SIDE] ?? 0) & reject) !== 0 ||
    ((terrain[cell + MAP_SIDE + 1] ?? 0) & reject) !== 0;
  const floor = (cell) => { grids.images[cell] = floorImage; };
  if (outsideShifted(g, x, y, 0) || outsideShifted(g, x, y, 1)) return 0;
  let cell = y * MAP_SIDE + x;
  if (blocked(cell)) return 0;
  if (clear) clearBlock(cell);
  else if (!refresh || !grids.buildingIds[cell]) {
    markSegmentBlock(grids, cell);
    for (const tile of [cell, cell + 1, cell + MAP_SIDE, cell + MAP_SIDE + 1]) floor(tile);
  }
  let span = 0;
  let cx = x + 2;
  cell += 2;
  if (outsideShifted(g, cx, y, 0)) return 0;
  for (;;) {
    if (outsideShifted(g, cx, y, 1)) return 0;
    if (blocked(cell)) break;
    if (clear) clearBlock(cell);
    else if (!refresh || !grids.buildingIds[cell]) markSegmentBlock(grids, cell);
    span += 1;
    if (span > SEGMENT_MAX_SPAN) return 0;
    if (y >= g.yMax) return 0;
    cell += 2;
    cx += 2;
    if (outsideShifted(g, cx, y, 0)) return 0;
  }
  if (span === 0) return 0;
  const value = terrain[cell + 1] ?? 0;
  if ((value & terminalMask) !== 0 || ((terrain[cell + MAP_SIDE] ?? 0) & reject) !== 0) return 0;
  const record = terrain[cell + MAP_SIDE + 1] ?? 0;
  if ((record & terminalMask) !== 0 || (value & TERRAIN_WATER) === 0 || (record & TERRAIN_WATER) === 0) return 0;
  if (outsideShifted(g, cx, y, 0) || outsideShifted(g, cx, y, 1)) return 0;
  if (clear) clearBlock(cell);
  else if (!refresh || !grids.buildingIds[cell]) {
    markSegmentBlock(grids, cell);
    floor(cell);
    floor(cell + MAP_SIDE);
  }
  return cell;
}

/**
 * Preview test of a pyramid or mastaba at an anchor (native PyramidPreviewIsAllowed): every part must stay inside the
 * margin at each of its samples, its sample tiles must carry no monument-blocking bit, a complex temple needs a valid
 * segment terminal, and the strip beside the monument must carry no blocking bit except road.
 * @param {{terrain: ArrayLike<number>}} grids grid object with the terrain flag words
 * @param {number} anchorX anchor column
 * @param {number} anchorY anchor row
 * @param {{style: number, size: number, orientation: number, sampleCount: number}} spec style, size variant,
 *   Orientation value 0..3 and the number of samples per part (native previewCount, at most 36)
 * @returns {{ok: boolean, failureFlags: number, outside: boolean}} ok when the site passes; failureFlags holds the
 *   PyramidFailure bits seen; outside is true when a part reached outside the margin
 */
export function pyramidPreviewIsAllowed(grids, anchorX, anchorY, spec) {
  const { style, size, orientation, sampleCount } = spec;
  const g = geometryOf(spec);
  const center = anchorY * MAP_SIDE + anchorX;
  const parts = pyramidPartCount(style, size);
  const blocked = MONUMENT_BLOCKED_MASK;
  let failureFlags = 0;
  for (let row = 0; row < parts; row++) {
    const cell = center + pyramidPieceOffset(style, row);
    for (let n = 0; n < sampleCount; n++) {
      if (gridSizeReachesOutside(g, signedRemainder(cell), Math.trunc(cell / MAP_SIDE), 3)) {
        return { ok: false, failureFlags, outside: true };
      }
      const tile = cell + pyramidSampleOffset(orientation, n);
      if ((grids.terrain[tile] ?? 0) & blocked) failureFlags |= PyramidFailure.sample;
    }
  }
  if (pyramidHasComplexTemple(style, size)) {
    const relative = center + PYRAMID_COMPLEX_TEMPLE_OFFSETS[size];
    if (segmentTerminalTile(grids, signedRemainder(relative), Math.trunc(relative / MAP_SIDE), g) === 0) {
      failureFlags |= PyramidFailure.complexTemple;
    }
  }
  const strip = pyramidStrip(style, size);
  const stripBlocked = (blocked & ~TERRAIN_ROAD) >>> 0;
  for (let n = 0; n < strip.count; n++) {
    const tile = center + strip.offset + n;
    if ((grids.terrain[tile] ?? 0) & stripBlocked) failureFlags |= PyramidFailure.strip;
  }
  return { ok: failureFlags === 0, failureFlags, outside: false };
}

/**
 * Column of a signed linear tile with the C remainder sign (a negative tile keeps a negative column).
 * @param {number} linear linear tile index
 * @returns {number} the column
 */
function signedRemainder(linear) {
  return linear % MAP_SIDE;
}

/**
 * Diamond ring tiles around a center tile in native visit order (native MapVisitDiamondRings over the map bounds).
 * Ring r visits the tiles at distance r of the diamond; the diamond bounds of the map clip the rings.
 * @param {number} center linear center tile
 * @param {number} radius number of rings to visit
 * @param {{xMin: number, yMin: number, xMax: number, yMax: number}} [g] diamond bounds (the full grid by default)
 * @returns {Array<{tile: number, x: number, y: number}>} the visited tiles, nearer rings first
 */
export function diamondRingTiles(center, radius, g = FULL_GEOMETRY) {
  const out = [];
  const xMin = g.xMin;
  const yMin = g.yMin;
  const xMax = g.xMax;
  const yMax = g.yMax;
  let rawTop = Math.trunc(center / MAP_SIDE);
  let rawBottom = rawTop;
  const diagonal = (center % MAP_SIDE) - rawTop;
  const push = (x, y) => out.push({ tile: y * MAP_SIDE + x, x, y });
  for (let ring = 0; ring < radius; ring++, rawTop--, rawBottom++) {
    let left = diagonal + rawTop;
    let right = diagonal + rawBottom;
    let top = rawTop;
    let bottom = rawBottom;
    const leftInside = left >= xMin;
    const rightInside = right <= xMax;
    const topInside = top >= yMin;
    const bottomInside = bottom <= yMax;
    if (!leftInside) left = xMin;
    if (!rightInside) right = xMax;
    if (!topInside) top = yMin;
    if (!bottomInside) bottom = yMax;
    if (topInside || bottomInside) {
      for (let x = left; x <= right; x++) {
        if (topInside) push(x, top);
        if (bottomInside && top < bottom) push(x, bottom);
      }
    }
    if (leftInside || rightInside) {
      for (let y = top + 1; y <= bottom - 1; y++) {
        if (leftInside) push(left, y);
        if (rightInside && left < right) push(right, y);
      }
    }
  }
  return out;
}

/**
 * Ring search for a pyramid site (native PyramidPreviewFindPlace): visits the diamond rings around the selected tile
 * and returns the first anchor whose preview passes. The ring radius is the size variant's radius.
 * @param {{terrain: ArrayLike<number>}} grids grid object with the terrain flag words
 * @param {number} selectedTile linear tile the player points at
 * @param {{style: number, size: number, orientation: number, sampleCount: number}} spec placement spec
 * @returns {{x: number, y: number, tile: number} | null} the anchor, or null when no ring tile passes
 */
export function pyramidFindPlace(grids, selectedTile, spec) {
  const radius = PYRAMID_RING_RADII[spec.size] ?? 0;
  for (const ring of diamondRingTiles(selectedTile, radius, geometryOf(spec))) {
    if (pyramidPreviewIsAllowed(grids, ring.x, ring.y, spec).ok) return { x: ring.x, y: ring.y, tile: ring.tile };
  }
  return null;
}

/**
 * Anchor of a pyramid under the cursor (native CityViewMouseSelect and PyramidPreviewUpdate): the cursor tile, unless a
 * diamond ring search finds a site that passes first. Without a pyramid spec the cursor tile stays the anchor.
 * @param {{terrain: ArrayLike<number>}} grids grid object with the terrain flag words
 * @param {number} x cursor column
 * @param {number} y cursor row
 * @param {Object | null} spec pyramid placement spec, or null when the tool is not a pyramid
 * @returns {{x: number, y: number}} the anchor tile
 */
export function pyramidMouseAnchor(grids, x, y, spec) {
  if (!spec) return { x, y };
  const found = pyramidFindPlace(grids, MAP_SIDE * y + x, spec);
  return found ? { x: found.x, y: found.y } : { x, y };
}

/**
 * Tiles a pyramid covers at an anchor for the placement preview: each part is a 2x2 block at its preview cell (native
 * Draw of the preview). Tiles off the map are skipped, and a tile is listed once.
 * @param {number} anchorX anchor column
 * @param {number} anchorY anchor row
 * @param {{style: number, size: number}} spec style and size variant
 * @returns {Array<{x: number, y: number}>} the covered map tiles, in part order
 */
export function pyramidFootprintTiles(anchorX, anchorY, spec) {
  const center = anchorY * MAP_SIDE + anchorX;
  const seen = new Set();
  const tiles = [];
  const parts = pyramidPartCount(spec.style, spec.size);
  for (let row = 0; row < parts; row++) {
    const cell = center + pyramidPieceOffset(spec.style, row);
    for (const delta of [0, 1, MAP_SIDE, MAP_SIDE + 1]) {
      const linear = cell + delta;
      const y = Math.floor(linear / MAP_SIDE);
      const x = linear - y * MAP_SIDE;
      if (x < 0 || x >= MAP_SIDE || y < 0 || y >= MAP_SIDE || seen.has(linear)) continue;
      seen.add(linear);
      tiles.push({ x, y });
    }
  }
  return tiles;
}

/**
 * Placement spec of the city's pyramid from the city state: the style the scenario set, the size the selector holds,
 * and the quarter turn of the city view. Returns null when the scenario has no pyramid style (value 1 to 5).
 * @param {{pyramidStyle?: number, pyramidSize?: number, cityOrientation?: number}} state city state fields
 * @returns {{style: number, size: number, orientation: number, sampleCount: number} | null} the spec, or null
 */
export function pyramidSpecOf(state) {
  const style = state?.pyramidStyle ?? 0;
  if (!(style >= PyramidStyle.bent && style <= PyramidStyle.mastaba)) return null;
  return {
    style,
    size: state.pyramidSize ?? PYRAMID_DEFAULT_SIZE,
    orientation: pyramidQuarterOf(state.cityOrientation ?? 0),
    sampleCount: PYRAMID_PREVIEW_SAMPLES,
    geometry: mapGridGeometry(state.mapWidth, state.mapHeight),
  };
}

/**
 * Pyramid style the scenario goals select (native ScenarioGetPyramidStyle): the first goal definition id in slots 0 to
 * 2 that is a pyramid row gives its style; with none the style is the pyramid (4).
 * @param {ArrayLike<number> | undefined} goalDefinitionIds the three monument goal definition ids of the save
 * @returns {number} PyramidStyle value
 */
export function pyramidStyleOfGoals(goalDefinitionIds) {
  for (let slot = 0; slot < 3; slot++) {
    const id = goalDefinitionIds?.[slot] ?? 0;
    if (id >= 1 && id <= PYRAMID_ROW_STYLES.length) return PYRAMID_ROW_STYLES[id - 1];
  }
  return DEFAULT_PYRAMID_STYLE;
}

/**
 * Entry tile of a pyramid root at a tile (native PyramidCreateEntryTile): the root tile plus the entry offset of its
 * size variant. Mastaba variants 3 and 4 have no offset in the native table, so they return null.
 * @param {number} rootTile linear tile of the root
 * @param {{style: number, size: number}} spec style and size variant
 * @returns {number | null} the entry linear tile, or null when the variant has no entry offset
 */
export function pyramidEntryTile(rootTile, spec) {
  const table = isMastabaStyle(spec.style) ? MASTABA_ENTRY_OFFSETS : PYRAMID_ENTRY_OFFSETS;
  const offset = table[spec.size];
  return offset === undefined ? null : rootTile + offset;
}

/**
 * Part plan of a pyramid placed with its anchor at (x, y): one entry per part of the size variant, root first, each
 * with its anchor and the 2 x 2 tiles it covers (native PyramidCreateParts: part anchors are the root plus the part
 * offsets), its layout (kind and layers), and the entry tile (native PyramidCreateEntryTile). Tiles off the map are
 * skipped.
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @param {{style: number, size: number}} spec style and size variant
 * @returns {{parts: Array<{part: number, x: number, y: number, tiles: Array<{x: number, y: number}>,
 *   layers: number}>, entry: {x: number, y: number} | null}} the parts and the entry tile
 */
export function pyramidPartPlan(x, y, spec) {
  const center = y * MAP_SIDE + x;
  const parts = [];
  const count = pyramidPartCount(spec.style, spec.size);
  for (let part = 0; part < count; part++) {
    const linear = center + pyramidPieceOffset(spec.style, part);
    const row = Math.round(linear / MAP_SIDE);
    const column = linear - row * MAP_SIDE;
    const layout = pyramidPartLayout(spec.style, spec.size, part);
    const tiles = PART_FOOTPRINT.map(([dx, dy]) => ({ x: column + dx, y: row + dy }))
      .filter((t) => t.x >= 0 && t.y >= 0 && t.x < MAP_SIDE && t.y < MAP_SIDE);
    parts.push({ part, x: column, y: row, tiles, layers: layout?.layers ?? 0 });
  }
  const entry = parts.length > 0 ? pyramidEntryTile(center, spec) : null;
  return {
    parts,
    entry: entry === null ? null : { x: entry % MAP_SIDE, y: Math.trunc(entry / MAP_SIDE) },
  };
}

/**
 * Block total of a pyramid or mastaba: the stone the monument needs (native BlockTotal by style and size variant).
 * @param {number} style PyramidStyle value
 * @param {number} size size variant index
 * @returns {number} block total, 0 for an unknown style or size
 */
export function pyramidBlockTotal(style, size) {
  switch (style) {
    case PyramidStyle.bent: return PYRAMID_BLOCK_TOTALS.bent[size] ?? 0;
    case PyramidStyle.mudbrick: return PYRAMID_BLOCK_TOTALS.mudbrick[size] ?? 0;
    case PyramidStyle.pyramid: return PYRAMID_BLOCK_TOTALS.pyramid[size] ?? 0;
    case PyramidStyle.stepped: return PYRAMID_BLOCK_TOTALS.stepped[size] ?? 0;
    case PyramidStyle.mastaba: return MASTABA_BLOCK_TOTALS[size] ?? 0;
    default: return 0;
  }
}

/**
 * Layout of one part of a size variant: its kind and its layer count (native pyramidLayout / mastabaLayout). The layer
 * count is the target of the part's work (native pyramidTargetLayers).
 * @param {number} style PyramidStyle value
 * @param {number} size size variant index
 * @param {number} part part index within the size variant
 * @returns {{kind: number, layers: number} | null} the layout, or null for an unknown part
 */
export function pyramidPartLayout(style, size, part) {
  const table = isMastabaStyle(style) ? MASTABA_PART_LAYOUTS : PYRAMID_PART_LAYOUTS;
  const entry = table[size]?.[part];
  return entry ? { kind: entry[0], layers: entry[1] } : null;
}

/**
 * Registers a placed pyramid or mastaba as a site in state.monumentSites (see monuments.js). The stone needed is the
 * block total of its style and size.
 * @param {Object} state city state with monumentSites (created when missing)
 * @param {number} buildingId id of the monument's building record
 * @param {{style: number, size: number}} spec style and size variant of the placed monument
 * @returns {Object | null} the new site, or null when the style or size has no stone need
 */
export function registerPyramidSite(state, buildingId, spec) {
  const stone = pyramidBlockTotal(spec.style, spec.size);
  if (!(stone > 0)) return null;
  const kind = isMastabaStyle(spec.style) ? MonumentKind.mastaba : MonumentKind.pyramid;
  const site = createMonumentSite(buildingId, kind, stone);
  state.monumentSites ??= [];
  state.monumentSites.push(site);
  return site;
}
