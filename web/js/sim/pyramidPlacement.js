/**
 * Pyramid and mastaba placement: the preview predicate (native PyramidPreviewIsAllowed in game/monuments/PyramidPreview.c)
 * over the sample and strip tables, the part layout and block totals per size, and the site registration with
 * monuments.js. Tables come from pyramidPlacementData.js (generated from the native tables).
 * Style and orientation are inputs: the native pyramidStyle global and surface orientation are not in the web city
 * state, so callers pass them. Orientation is the Orientation value 0..3, which is the native half-orientation index.
 * Not ported yet: the complex-temple segment check of the preview (PyramidHasComplexTemple and PyramidMapSegmentUpdate,
 * failure flag 2), the ring search PyramidPreviewFindPlace, the per-part worker and block work after placement, and
 * the pyramid's own stone delivery.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { MONUMENT_BLOCKED_MASK, MONUMENT_MARGIN } from "./monumentPlacement.js";
import { TERRAIN_ROAD } from "./constructionRequirements.js";
import { createMonumentSite, MonumentKind } from "./monuments.js";
import {
  PYRAMID_PART_COUNTS, MASTABA_PART_COUNTS, PYRAMID_PIECE_OFFSETS, MASTABA_PIECE_XY, PYRAMID_STRIP_COUNTS,
  MASTABA_STRIP_COUNTS, PYRAMID_STRIP_OFFSETS, MASTABA_STRIP_OFFSETS, PYRAMID_SAMPLE_OFFSETS, PYRAMID_BLOCK_TOTALS,
  MASTABA_BLOCK_TOTALS, PYRAMID_PART_LAYOUTS, MASTABA_PART_LAYOUTS,
} from "./pyramidPlacementData.js";

/** Pyramid style values (native PyramidStyle in game/monuments/Definitions.h). */
export const PyramidStyle = Object.freeze({ bent: 1, mudbrick: 2, stepped: 3, pyramid: 4, mastaba: 5 });

/** Failure bits of pyramidPreviewIsAllowed (native failureFlags; bit 2 belongs to the complex-temple check, not ported). */
export const PyramidFailure = Object.freeze({ sample: 1, strip: 4 });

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
 * Native MapGridSizeReachesOutside with the monument margin: tells whether a linear tile lies outside the usable map.
 * Column and row use the truncating division of the native code, so negative linear tiles give negative coordinates.
 * @param {number} linear linear tile index (may be negative for an offset off the map)
 * @returns {boolean} true when the tile is inside the margin or beyond the map edge
 */
function reachesOutside(linear) {
  const x = linear % MAP_SIDE;
  const y = Math.trunc(linear / MAP_SIDE);
  const last = MAP_SIDE - MONUMENT_MARGIN;
  return x < MONUMENT_MARGIN || y < MONUMENT_MARGIN || x >= last || y >= last;
}

/**
 * Preview test of a pyramid or mastaba at an anchor (native PyramidPreviewIsAllowed, without the complex-temple check):
 * every part must stay inside the margin at each of its samples, its sample tiles must carry no monument-blocking
 * bit, and the strip beside the monument must carry no blocking bit except road.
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
  const center = anchorY * MAP_SIDE + anchorX;
  const parts = pyramidPartCount(style, size);
  const blocked = MONUMENT_BLOCKED_MASK;
  let failureFlags = 0;
  for (let row = 0; row < parts; row++) {
    const cell = center + pyramidPieceOffset(style, row);
    for (let n = 0; n < sampleCount; n++) {
      if (reachesOutside(cell)) return { ok: false, failureFlags, outside: true };
      const tile = cell + pyramidSampleOffset(orientation, n);
      if ((grids.terrain[tile] ?? 0) & blocked) failureFlags |= PyramidFailure.sample;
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
