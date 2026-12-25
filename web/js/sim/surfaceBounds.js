/**
 * Map rectangle and diamond row spans that the surface image passes loop over (native MapGridInitialize rows and the
 * clipping of every MapRefresh* pass). The passes of MapRefreshAllTiles visit the map rectangle of the scenario
 * (width x height tiles from gridStart), except rocks, dunes and gardens, which visit the diamond rows. A tile outside
 * the rectangle is never written, and the Set*Image neighbourhood rewrites start only at a centre inside the diamond.
 * Without attached bounds the passes visit the whole grid (the unit tests and the editor-less callers).
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { gridIsInside, gridSizeReachesOutside, mapGridGeometry } from "./mapGeometry.js";

/** Number of tiles of the grid. */
const CELL_COUNT = MAP_SIDE * MAP_SIDE;

/** Bounds that cover the whole grid, used when a scenario size is not attached. */
const FULL_BOUNDS = Object.freeze({
  left: 0, top: 0, right: MAP_SIDE - 1, bottom: MAP_SIDE - 1, whole: true, geometry: null, rows: null,
});

/**
 * Builds the diamond row spans of a scenario (native MapGridInitialize): for each map row the first grid column, the
 * number of tiles and the grid index of the first tile.
 * @param {number} width map width in tiles
 * @param {number} height map height in tiles
 * @returns {Array<{y: number, xStart: number, count: number, start: number}>} one span per map row, y absolute
 */
export function diamondRows(width, height) {
  const g = mapGridGeometry(width, height);
  const rows = [];
  let topHalfLeftX = g.yCenter - g.yMin + g.xMin;
  for (let y = g.yMin; y <= g.yMax; y++, topHalfLeftX--) {
    const leftX = y > g.yCenter ? g.xMin - g.yCenter + y - 1 : topHalfLeftX;
    const count = (g.xCenter - leftX) * 2 + 2;
    rows.push({ y, xStart: leftX, count, start: leftX + y * MAP_SIDE });
  }
  return rows;
}

/**
 * Attaches the map rectangle and the diamond rows of a scenario to the city grids.
 * @param {object} grids the city grids (the map renderer)
 * @param {{mapWidth?: number, mapHeight?: number, gridStart?: number, mapOrigin?: number}} state city state with the scenario size
 * @returns {object} the attached bounds
 */
export function attachSurfaceBounds(grids, state) {
  const width = state.mapWidth;
  const height = state.mapHeight;
  const origin = state.gridStart ?? state.mapOrigin;
  if (!Number.isInteger(width) || !Number.isInteger(height) || !Number.isInteger(origin) || width <= 0 || height <= 0) {
    grids.surfaceBounds = FULL_BOUNDS;
    return FULL_BOUNDS;
  }
  const left = origin % MAP_SIDE;
  const top = Math.floor(origin / MAP_SIDE);
  const bounds = {
    left, top, right: left + width - 1, bottom: top + height - 1, whole: false, width, height, origin,
    geometry: mapGridGeometry(width, height), rows: diamondRows(width, height),
  };
  grids.surfaceBounds = bounds;
  return bounds;
}

/**
 * Returns the bounds of a scenario on the city grids, attaching them only when the grids hold none for this map
 * rectangle: the bounds follow from the map size and its first tile alone, and attachSurfaceBounds builds the diamond
 * rows anew on every call.
 * @param {object} grids the city grids (the map renderer)
 * @param {{mapWidth?: number, mapHeight?: number, gridStart?: number, mapOrigin?: number}} state city state with the scenario size
 * @returns {object} the attached bounds
 */
export function ensureSurfaceBounds(grids, state) {
  const bounds = grids.surfaceBounds;
  if (bounds && bounds.whole === false && bounds.width === state.mapWidth && bounds.height === state.mapHeight
    && bounds.origin === (state.gridStart ?? state.mapOrigin)) return bounds;
  return attachSurfaceBounds(grids, state);
}

/**
 * Returns the bounds attached to the grids, or the whole grid when none are attached.
 * @param {object} grids the city grids
 * @returns {{left: number, top: number, right: number, bottom: number, whole: boolean, geometry: object|null, rows: Array|null}} bounds
 */
export function surfaceBoundsOf(grids) {
  return grids?.surfaceBounds ?? FULL_BOUNDS;
}

/**
 * Tells whether a tile lies inside the map and keeps a margin to the diamond edge (native MapGridSizeReachesOutside is
 * false). Grids without attached bounds keep the margin to the edge of the whole grid.
 * @param {object} grids the city grids
 * @param {number} x grid column
 * @param {number} y grid row
 * @param {number} margin margin in tiles (native 3 for construction)
 * @returns {boolean} true when the tile may be built on
 */
export function keepsEdgeMargin(grids, x, y, margin) {
  const { whole, geometry } = surfaceBoundsOf(grids);
  if (whole) return x >= margin && y >= margin && x < MAP_SIDE - margin && y < MAP_SIDE - margin;
  return gridIsInside(geometry, x, y) && !gridSizeReachesOutside(geometry, x, y, margin);
}

/**
 * Calls a visitor for each tile of the map rectangle in row-major order (the loops of the rectangle passes).
 * @param {object} grids the city grids
 * @param {(index: number, x: number, y: number) => void} visit called with the grid index and the grid column and row
 * @returns {void}
 */
export function forEachRectTile(grids, visit) {
  const b = surfaceBoundsOf(grids);
  for (let y = b.top; y <= b.bottom; y++) {
    for (let x = b.left; x <= b.right; x++) visit(y * MAP_SIDE + x, x, y);
  }
}

/**
 * Calls a visitor for each tile of a rectangle clipped to the map rectangle, row by row (the loops of MapRefreshWater and
 * MapRefreshMarshland: the corners are clamped to zero and to the last column and row). Without a rectangle the whole map
 * rectangle is visited. A list of rectangles visits each tile of their union once, row by row (the passes a flood step
 * runs around each of its tiles).
 * @param {object} grids the city grids
 * @param {{left: number, top: number, right: number, bottom: number} | Array<{left: number, top: number, right: number, bottom: number}> | null | undefined} rect
 *   the corners, inclusive, or a list of rectangles
 * @param {(index: number, x: number, y: number) => void} visit called with the grid index and the grid column and row
 * @returns {void}
 */
export function forEachClippedRectTile(grids, rect, visit) {
  if (!rect) {
    forEachRectTile(grids, visit);
    return;
  }
  if (Array.isArray(rect)) {
    const reached = new Set();
    for (const one of rect) forEachClippedRectTile(grids, one, (index) => reached.add(index));
    for (const index of Int32Array.from(reached).sort()) visit(index, index % MAP_SIDE, Math.trunc(index / MAP_SIDE));
    return;
  }
  const b = surfaceBoundsOf(grids);
  const top = Math.max(b.top, rect.top);
  const bottom = Math.min(b.bottom, rect.bottom);
  const left = Math.max(b.left, rect.left);
  const right = Math.min(b.right, rect.right);
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) visit(y * MAP_SIDE + x, x, y);
  }
}

/**
 * Calls a visitor for each tile of the diamond rows in row order (the loops of the rock, dune and garden passes).
 * Without attached bounds every grid tile is visited.
 * @param {object} grids the city grids
 * @param {(index: number, x: number, y: number) => void} visit called with the grid index and the grid column and row
 * @returns {void}
 */
export function forEachDiamondTile(grids, visit) {
  const b = surfaceBoundsOf(grids);
  if (b.rows === null) {
    forEachRectTile(grids, visit);
    return;
  }
  for (const span of b.rows) {
    for (let i = 0; i < span.count; i++) visit(span.start + i, span.xStart + i, span.y);
  }
}

/**
 * Tells whether a grid tile lies inside the map rectangle.
 * @param {object} grids the city grids
 * @param {number} x grid column
 * @param {number} y grid row
 * @returns {boolean} true inside the rectangle
 */
export function inSurfaceRect(grids, x, y) {
  const b = surfaceBoundsOf(grids);
  return x >= b.left && x <= b.right && y >= b.top && y <= b.bottom;
}

/**
 * Tells whether a grid tile lies inside the diamond (native MapGridIsInside); without bounds every tile does.
 * @param {object} grids the city grids
 * @param {number} x grid column
 * @param {number} y grid row
 * @returns {boolean} true inside the diamond
 */
export function inSurfaceDiamond(grids, x, y) {
  const b = surfaceBoundsOf(grids);
  return b.geometry === null ? true : gridIsInside(b.geometry, x, y);
}

/**
 * Calls a visitor for each tile of the 3x3 block around a tile, clipped to the map rectangle, row by row (the block of
 * the native Set*Image functions, whose centre must lie inside the diamond; a centre outside it visits nothing).
 * @param {object} grids the city grids
 * @param {number} x grid column of the centre
 * @param {number} y grid row of the centre
 * @param {(index: number, x: number, y: number) => void} visit called once per tile of the block
 * @returns {void}
 */
export function forEachAroundCentre(grids, x, y, visit) {
  if (!inSurfaceDiamond(grids, x, y)) return;
  const b = surfaceBoundsOf(grids);
  for (let row = Math.max(b.top, y - 1); row <= Math.min(b.bottom, y + 1); row++) {
    for (let col = Math.max(b.left, x - 1); col <= Math.min(b.right, x + 1); col++) visit(row * MAP_SIDE + col, col, row);
  }
}

/**
 * Marks the tiles that the Set*Image neighbourhood rewrites reach: every tile of the 3x3 block (clipped to the map
 * rectangle) around a rectangle tile that passes the centre test and lies inside the diamond.
 * @param {object} grids the city grids
 * @param {(index: number) => boolean} isCentre the centre test of the pass loop
 * @param {{left: number, top: number, right: number, bottom: number} | null} [rect] grid corners of a region pass (the
 *   centres are taken from it, clipped to the map rectangle); without it the whole map rectangle
 * @returns {Uint8Array} one flag per grid tile, 1 where a block reaches it
 */
export function neighbourhoodMask(grids, isCentre, rect = null) {
  const mask = new Uint8Array(CELL_COUNT);
  forEachClippedRectTile(grids, rect, (index, x, y) => {
    if (!isCentre(index)) return;
    forEachAroundCentre(grids, x, y, (at) => {
      mask[at] = 1;
    });
  });
  return mask;
}
