/**
 * Coordinate tables of the pyramid work positions (native PyramidCoordinateTablesInit, game/monuments/PyramidImages.c, from the pinned
 * initial data in game/monuments/PyramidImageData.c). They are read by MonumentPartCoordinates (game/monuments/Stages.c), which places
 * the stone masons, bricklayers and laborers on the pyramid parts. Generated from the C tables; the first word of the part entries is in
 * pyramidShapeData.js.
 */

/** Second word of each regular part entry: five size variants of 144 parts (index = size * 144 + part), the orientation the coordinates read. */
export const REGULAR_ORIENTATIONS = Object.freeze([
  1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  4, 4, 4, 4, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
]);

/** Second word of each mastaba part entry: three size variants of 36 parts (index = size * 36 + part). */
export const MASTABA_ORIENTATIONS = Object.freeze([
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,
]);

/** Work position offsets of the regular styles: nine shapes of six steps, x then y per step (native regularOffsets). */
export const REGULAR_OFFSETS = Object.freeze([
  0, -42, 0, -47, 0, -52, 0, -57, 0, -62, 0, -67,
  -49, -18, -29, -32, -9, -47, 13, -63, 33, -77, 52, -92,
  0, 10, 0, -18, 0, -43, 0, -68, 0, -94, 0, -118,
  51, -18, 30, -32, 10, -47, -12, -62, -32, -77, -52, -92,
  -22, -31, -12, -41, 0, -51, 11, -61, 18, -70, 29, -80,
  -28, -5, -17, -25, -6, -44, 7, -64, 15, -85, 25, -104,
  28, -6, 18, -26, 9, -47, -4, -66, -15, -86, -27, -105,
  26, -30, 15, -39, 4, -48, -7, -58, -18, -69, -27, -79,
  0, -17, 0, -32, 0, -47, 0, -62, 0, -77, 0, -92,
]);

/** Work position offsets of the ramp style: nine shapes of six steps, x then y per step (native styleThreeOffsets, first pair). */
export const STYLE_THREE_OFFSETS = Object.freeze([
  0, -42, 0, -47, 0, -52, 0, -57, 0, -62, 0, -67,
  -49, -18, -29, -32, -9, -47, 13, -63, 33, -77, 52, -92,
  0, 10, 0, -18, 0, -43, 0, -68, 0, -94, 0, -118,
  51, -18, 30, -32, 10, -47, -12, -62, -32, -77, -52, -92,
  -22, -31, -12, -41, 0, -51, 11, -61, 18, -70, 29, -80,
  -28, -5, -13, -35, -9, -53, 4, -66, 19, -96, 23, -114,
  28, -6, 12, -37, 10, -53, -4, -66, -20, -97, -22, -113,
  26, -30, 15, -39, 4, -48, -7, -58, -18, -69, -27, -79,
  0, -17, 0, -32, 0, -47, 0, -62, 0, -77, 0, -92,
]);

/** Offset of the main part of each shape, x then y (native mainPartOffsets, from workerBase). */
export const MAIN_PART_OFFSETS = Object.freeze([
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -17, 29, -4, 22, 0, 0, -16, 36,
]);

/** Ramp style slots whose pair differs on a main part: [slot, x, y] (native styleThreeMainOverrides). */
export const STYLE_THREE_MAIN_OVERRIDES = Object.freeze([
  Object.freeze([6, -69, -23]),
  Object.freeze([7, -49, -37]),
  Object.freeze([8, -29, -52]),
  Object.freeze([9, -7, -68]),
  Object.freeze([10, 13, -82]),
  Object.freeze([11, 32, -97]),
  Object.freeze([31, -20, -22]),
  Object.freeze([32, -14, -37]),
  Object.freeze([34, 12, -83]),
  Object.freeze([35, 18, -98]),
  Object.freeze([37, 23, -26]),
  Object.freeze([38, 21, -42]),
  Object.freeze([40, -9, -86]),
  Object.freeze([41, -11, -102]),
]);

/** Layer heights of the bent pyramid by size variant and layer (native styleOneHeights, index layer + size * 6). */
export const STYLE_ONE_HEIGHTS = Object.freeze([
  0, 90, 0, 0, 0, 0, 0, 90, 135, 180, 0, 0, 0, 90, 180, 225,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
]);
