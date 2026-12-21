/**
 * Mausoleum part table and per-view description (native mausoleumParts in game/monuments/MausoleumParts.c and
 * MausoleumPartDescribe in game/monuments/MausoleumProjection.c). The mausoleum is 116 parts: part 0 is the root
 * and parts 1 to 115 are linked records. Each row is the tile offset {dx, dy}, the square side and the part kind of
 * the top view. Other views re-describe the rows: a reflection inside the 22 by 8 box and a swap of the two offsets.
 * Rows are [dx, dy, size, kind]; the kind is native drawing data kept as written.
 */

/** Views of the mausoleum: the four quarter turns, written as native orientation values (0, 2, 4, 6). */
export const MausoleumView = Object.freeze({ top: 0, right: 2, bottom: 4, left: 6 });

/** Number of parts of a mausoleum (native MausoleumPartCount). */
export const MAUSOLEUM_PART_COUNT = 116;

/** Width of the mausoleum box in tiles (native MausoleumBoxWidth). */
const MAUSOLEUM_BOX_WIDTH = 22;

/** Depth of the mausoleum box in tiles (native MausoleumBoxDepth). */
const MAUSOLEUM_BOX_DEPTH = 8;

/** Stone the mausoleum needs: 240 blocks of sandstone (native placement amount 24000, 100 units per block). */
export const MAUSOLEUM_STONE = 240;

/** Top-view part rows of the mausoleum, in native part order: [dx, dy, size, kind]. */
export const MAUSOLEUM_PART_ROWS = Object.freeze([
  [2, 2, 4, 0],
  [6, 2, 4, 1],
  [10, 2, 4, 2],
  [14, 2, 4, 3],
  [0, 0, 1, 65540],
  [1, 0, 1, 4],
  [0, 1, 1, 4],
  [1, 1, 1, 4],
  [0, 2, 1, 4],
  [1, 2, 1, 4],
  [0, 3, 1, 4],
  [1, 3, 1, 4],
  [0, 4, 1, 4],
  [1, 4, 1, 4],
  [0, 5, 1, 4],
  [1, 5, 1, 4],
  [0, 6, 1, 4],
  [1, 6, 1, 4],
  [0, 7, 1, 65540],
  [1, 7, 1, 4],
  [2, 1, 1, 4356],
  [3, 1, 1, 4],
  [2, 6, 1, 16644],
  [3, 6, 1, 4],
  [6, 1, 1, 4612],
  [7, 1, 1, 4],
  [6, 6, 1, 16900],
  [7, 6, 1, 4],
  [10, 1, 1, 5124],
  [11, 1, 1, 4],
  [10, 6, 1, 17412],
  [11, 6, 1, 4],
  [14, 1, 1, 6148],
  [15, 1, 1, 4],
  [14, 6, 1, 18436],
  [15, 6, 1, 4],
  [18, 1, 1, 4],
  [18, 2, 1, 4],
  [18, 5, 1, 4],
  [18, 6, 1, 4],
  [4, 0, 1, 5],
  [5, 0, 1, 5],
  [4, 1, 1, 5],
  [5, 1, 1, 8453],
  [4, 6, 1, 5],
  [5, 6, 1, 33029],
  [4, 7, 1, 5],
  [5, 7, 1, 5],
  [8, 0, 1, 5],
  [9, 0, 1, 5],
  [8, 1, 1, 5],
  [9, 1, 1, 8709],
  [8, 6, 1, 5],
  [9, 6, 1, 33285],
  [8, 7, 1, 5],
  [9, 7, 1, 5],
  [12, 0, 1, 5],
  [13, 0, 1, 5],
  [12, 1, 1, 5],
  [13, 1, 1, 9221],
  [12, 6, 1, 5],
  [13, 6, 1, 33797],
  [12, 7, 1, 5],
  [13, 7, 1, 5],
  [16, 0, 1, 5],
  [17, 0, 1, 5],
  [16, 1, 1, 5],
  [17, 1, 1, 10245],
  [16, 6, 1, 5],
  [17, 6, 1, 34821],
  [16, 7, 1, 5],
  [17, 7, 1, 5],
  [18, 3, 1, 5],
  [19, 3, 1, 5],
  [20, 3, 1, 5],
  [21, 3, 1, 5],
  [18, 4, 1, 5],
  [19, 4, 1, 5],
  [20, 4, 1, 5],
  [21, 4, 1, 5],
  [19, 1, 1, 10],
  [19, 2, 1, 11],
  [20, 1, 1, 10],
  [20, 2, 1, 11],
  [21, 1, 1, 10],
  [21, 2, 1, 11],
  [19, 5, 1, 12],
  [19, 6, 1, 13],
  [20, 5, 1, 12],
  [20, 6, 1, 13],
  [21, 5, 1, 12],
  [21, 6, 1, 13],
  [2, 0, 1, 8],
  [3, 0, 1, 8],
  [6, 0, 1, 8],
  [7, 0, 1, 8],
  [10, 0, 1, 8],
  [11, 0, 1, 8],
  [14, 0, 1, 8],
  [15, 0, 1, 8],
  [2, 7, 1, 9],
  [3, 7, 1, 9],
  [6, 7, 1, 9],
  [7, 7, 1, 9],
  [10, 7, 1, 9],
  [11, 7, 1, 9],
  [14, 7, 1, 9],
  [15, 7, 1, 9],
  [18, 0, 1, 6],
  [20, 0, 1, 6],
  [18, 7, 1, 6],
  [20, 7, 1, 6],
  [19, 0, 1, 7],
  [21, 0, 1, 65543],
  [19, 7, 1, 7],
  [21, 7, 1, 65543],
]);

/**
 * Reflects a part inside the mausoleum box (native ReflectPartInBox): the offsets are mirrored so that the part keeps
 * its size and the box edges.
 * @param {{dx: number, dy: number, size: number}} part part record, changed in place
 * @returns {void}
 */
function reflectPartInBox(part) {
  part.dx = MAUSOLEUM_BOX_WIDTH - part.dx - part.size;
  part.dy = MAUSOLEUM_BOX_DEPTH - part.dy - part.size;
}

/**
 * Describes one mausoleum part for a view and a placement orientation (native MausoleumPartDescribe). When the
 * orientation is a side view (right or left) the part is reflected for the bottom and left views and its offsets are
 * swapped. For a front orientation (top or bottom) the part is reflected for the bottom and right views only.
 * @param {number} part part index 0..115 (0 is the root)
 * @param {number} view view orientation, one of MausoleumView (the camera view)
 * @param {number} orientation placement orientation, one of MausoleumView
 * @returns {{dx: number, dy: number, size: number, kind: number}} the part described for that view and orientation
 */
export function mausoleumPartDescribe(part, view, orientation) {
  const [dx, dy, size, kind] = MAUSOLEUM_PART_ROWS[part];
  const d = { dx, dy, size, kind };
  if (orientation !== MausoleumView.top && orientation !== MausoleumView.bottom) {
    if (view === MausoleumView.bottom || view === MausoleumView.left) reflectPartInBox(d);
    const oldX = d.dx;
    d.dx = d.dy;
    d.dy = oldX;
    return d;
  }
  if (view === MausoleumView.bottom || view === MausoleumView.right) reflectPartInBox(d);
  return d;
}

/**
 * Describes all mausoleum parts for a view and an orientation, in native order.
 * @param {number} view view orientation (MausoleumView)
 * @param {number} orientation placement orientation (MausoleumView)
 * @returns {Array<{dx: number, dy: number, size: number, kind: number}>} the 116 described parts
 */
export function mausoleumParts(view, orientation) {
  return MAUSOLEUM_PART_ROWS.map((_, index) => mausoleumPartDescribe(index, view, orientation));
}
