/**
 * Pyramid ramp descriptor table (native LaborerFindPyramidRampJob and PyramidBuildRamp read the ramp rows of the
 * pinned entrance table, game/monuments/PyramidEntranceTables.c words 0..1199). Each size variant has a row of 48
 * descriptors of five fields; only the first rampCount[variant] descriptors of a row are live (native rampCounts).
 *
 * Field meaning: part is the part offset from the root that carries the ramp, firstHeight and secondHeight are the
 * block levels at which the two ramp heights are raised, and firstLink and secondLink are the part offsets of the
 * linked piece (used only by the stepped pyramid, style 3).
 */

/** Live ramp descriptors per size variant (native rampCounts, the descriptor count of each variant). */
export const PYRAMID_RAMP_COUNTS = Object.freeze([6, 12, 18, 24, 30]);

/** Descriptors per size variant row in the native table (native ramps[variant][48]). */
export const PYRAMID_RAMP_ROW_LENGTH = 48;

/** Field order of one descriptor in the table rows. */
export const PyramidRampField = Object.freeze({
  part: 0,
  firstHeight: 1,
  secondHeight: 2,
  firstLink: 3,
  secondLink: 4,
});

/**
 * Live ramp descriptors of each size variant, as [part, firstHeight, secondHeight, firstLink, secondLink] rows.
 * Built from the native table rows, so the outer index is the size variant.
 */
export const PYRAMID_RAMP_TABLE = Object.freeze([
  Object.freeze([
    [13, 1, 0, 0, 0], [14, 2, 0, 15, 0], [11, 3, 0, 0, 0],
    [9, 4, 0, 7, 0], [6, 5, 0, 0, 0], [5, 6, 0, 0, 0],
  ]),
  Object.freeze([
    [31, 1, 0, 0, 0], [32, 2, 0, 0, 0], [33, 3, 0, 0, 0],
    [34, 4, 0, 35, 0], [29, 5, 0, 0, 0], [27, 6, 0, 0, 0],
    [9, 7, 0, 7, 0], [6, 8, 0, 0, 0], [5, 9, 0, 0, 0],
    [8, 10, 0, 0, 0], [10, 11, 0, 12, 0], [13, 12, 0, 0, 0],
  ]),
  Object.freeze([
    [57, 1, 0, 0, 0], [58, 2, 0, 0, 0], [59, 3, 0, 0, 0],
    [60, 4, 0, 0, 0], [61, 5, 0, 0, 0], [62, 6, 0, 0, 0],
    [29, 7, 0, 0, 0], [27, 8, 0, 0, 0], [25, 9, 0, 0, 0],
    [23, 10, 0, 21, 0], [20, 11, 0, 0, 0], [19, 12, 0, 0, 0],
    [5, 13, 0, 4, 0], [8, 14, 0, 0, 0], [10, 15, 0, 0, 0],
    [13, 16, 0, 0, 0], [14, 17, 0, 15, 0], [11, 18, 0, 0, 0],
  ]),
  Object.freeze([
    [91, 1, 0, 0, 0], [92, 2, 0, 0, 0], [93, 3, 0, 0, 0],
    [94, 4, 0, 0, 0], [95, 5, 0, 0, 0], [96, 6, 0, 0, 0],
    [62, 7, 0, 63, 0], [55, 8, 0, 0, 0], [53, 9, 0, 0, 0],
    [51, 10, 0, 0, 0], [49, 11, 0, 0, 0], [47, 12, 0, 0, 0],
    [20, 13, 0, 0, 0], [19, 14, 0, 0, 0], [18, 15, 0, 0, 0],
    [17, 16, 0, 16, 0], [22, 17, 0, 0, 0], [24, 18, 0, 0, 0],
    [10, 19, 0, 12, 0], [13, 20, 0, 0, 0], [14, 21, 0, 0, 0],
    [11, 22, 0, 0, 0], [9, 23, 0, 7, 0], [6, 24, 0, 0, 0],
  ]),
  Object.freeze([
    [133, 1, 0, 0, 0], [134, 2, 0, 0, 0], [135, 3, 0, 0, 0],
    [136, 4, 0, 0, 0], [137, 5, 0, 0, 0], [138, 6, 0, 0, 0],
    [96, 7, 0, 0, 0], [97, 8, 0, 0, 0], [98, 9, 0, 0, 0],
    [89, 10, 0, 0, 0], [87, 11, 0, 0, 0], [85, 12, 0, 0, 0],
    [51, 13, 0, 0, 0], [49, 14, 0, 0, 0], [47, 15, 0, 0, 0],
    [45, 16, 0, 43, 0], [42, 17, 0, 0, 0], [41, 18, 0, 0, 0],
    [19, 19, 0, 0, 0], [18, 20, 0, 0, 0], [17, 21, 0, 0, 0],
    [22, 22, 0, 0, 0], [24, 23, 0, 0, 0], [26, 24, 0, 0, 0],
    [13, 25, 0, 0, 0], [14, 26, 0, 15, 0], [11, 27, 0, 0, 0],
    [9, 28, 0, 7, 0], [6, 29, 0, 0, 0], [5, 30, 0, 0, 0],
  ]),
]);

/**
 * Live ramp descriptors of one size variant as records (the claim scan of claimPyramidWorkPart reads `part`).
 * @param {number} variant pyramid size variant (0 to 4)
 * @returns {Array<{part: number, firstHeight: number, secondHeight: number, firstLink: number, secondLink: number}>}
 *   the descriptors in table order, or an empty list for a variant without a row
 */
export function pyramidRampEntries(variant) {
  const rows = PYRAMID_RAMP_TABLE[variant] ?? [];
  return rows.map((row) => ({
    part: row[PyramidRampField.part],
    firstHeight: row[PyramidRampField.firstHeight],
    secondHeight: row[PyramidRampField.secondHeight],
    firstLink: row[PyramidRampField.firstLink],
    secondLink: row[PyramidRampField.secondLink],
  }));
}
