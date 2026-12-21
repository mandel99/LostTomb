/**
 * Scenario entry point test of the construction checks (native ConstructionAreaHasEntryPoint, game/map/TerrainQueries.c).
 */

/**
 * Tells whether a rectangle of tiles holds one of the scenario entry points (native ConstructionAreaHasEntryPoint):
 * the four primary and the four secondary points are tested against the corners ordered low to high.
 * @param {{primaryX?: number[], primaryY?: number[], secondaryX?: number[], secondaryY?: number[]} | null | undefined} entries
 *   the scenario entry points (native shortEntry and wideEntry), or none
 * @param {number} x1 first column
 * @param {number} y1 first row
 * @param {number} x2 second column
 * @param {number} y2 second row
 * @returns {boolean} true when an entry point lies inside the rectangle
 */
export function areaHasEntryPoint(entries, x1, y1, x2, y2) {
  if (!entries) return false;
  const left = Math.min(x1, x2);
  const right = Math.max(x1, x2);
  const top = Math.min(y1, y2);
  const bottom = Math.max(y1, y2);
  return pointsInside(entries.primaryX, entries.primaryY, left, top, right, bottom) ||
    pointsInside(entries.secondaryX, entries.secondaryY, left, top, right, bottom);
}

/**
 * Tells whether any of the entry point pairs lies inside the rectangle.
 * @param {number[] | undefined} xs entry columns
 * @param {number[] | undefined} ys entry rows
 * @param {number} left smallest column
 * @param {number} top smallest row
 * @param {number} right largest column
 * @param {number} bottom largest row
 * @returns {boolean} true when a pair lies inside
 */
function pointsInside(xs, ys, left, top, right, bottom) {
  for (let i = 0; i < 4; i++) {
    const x = xs?.[i];
    const y = ys?.[i];
    if (x !== undefined && y !== undefined && x >= left && x <= right && y >= top && y <= bottom) return true;
  }
  return false;
}
