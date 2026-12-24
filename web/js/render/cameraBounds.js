/**
 * Camera limits of the city view, as the native CityViewCalculateMapBounds and CityViewCheckCameraBoundaries
 * compute them: the projected cells that hold map tiles give the extent, and the view may not leave it.
 * Pure math, no DOM or canvas.
 */
import {
  MAP_SIDE,
  PROJECTION_COLUMNS,
  PROJECTION_ROWS,
  gridIndex,
  isoPoint,
  projectedCell,
  projectedPosition,
  rotateTile,
  unrotateTile,
} from "./cityGeometry.js";

/** Screen row where the native city view starts, under the top bar (CityViewTop of CityView.h). */
export const VIEW_TOP = 30;

/** Native CityProjectionCenterX: the projected row probed for the column limits. */
const PROBE_ROW = 228;
/** Native CityProjectionCenterY: the projected column probed for the row limits. */
const PROBE_COLUMN = 115;
/** Native outside-map terrain bit (TerrainFlags), set on grid tiles that are not part of the city. */
const OUTSIDE_MAP_BIT = 1 << 19;

/** Map index per projected cell for each orientation (-1 when no map tile projects there). */
const cellTables = new Map();

/**
 * Returns the map index of each projected cell for an orientation, built once per orientation.
 * @param {number} orientation one of Orientation
 * @returns {Int32Array} grid index per projected cell (row * PROJECTION_COLUMNS + column), -1 when empty
 */
function cellTable(orientation) {
  let table = cellTables.get(orientation);
  if (table) return table;
  table = new Int32Array(PROJECTION_ROWS * PROJECTION_COLUMNS).fill(-1);
  for (let y = 0; y < MAP_SIDE; y++) {
    for (let x = 0; x < MAP_SIDE; x++) {
      const cell = projectedCell(x, y, orientation);
      table[cell.row * PROJECTION_COLUMNS + cell.column] = gridIndex(x, y);
    }
  }
  cellTables.set(orientation, table);
  return table;
}

/**
 * Map tile of a projected cell (the native city cell table).
 * @param {number} row projected row
 * @param {number} column projected column
 * @param {number} orientation one of Orientation
 * @returns {number} grid index of the tile, or -1 when the cell is outside the table or holds no tile
 */
export function cellTile(row, column, orientation) {
  if (row < 0 || row >= PROJECTION_ROWS || column < 0 || column >= PROJECTION_COLUMNS) return -1;
  return cellTable(orientation)[row * PROJECTION_COLUMNS + column];
}

/**
 * Computes the native view limits for an orientation: a projected cell is valid when it holds a map tile that is
 * not outside the city. Columns are probed along the row PROBE_ROW, rows along the column PROBE_COLUMN.
 * @param {number} orientation one of Orientation
 * @param {(index: number) => boolean} isOnMap tells whether a grid index is part of the city
 * @returns {{minRow: number, maxRow: number, minColumn: number, maxColumn: number}} limits of the camera cells
 */
export function viewBounds(orientation, isOnMap) {
  const table = cellTable(orientation);
  const valid = (row, column) => {
    const index = table[row * PROJECTION_COLUMNS + column];
    return index >= 0 && isOnMap(index);
  };
  let scan = 0;
  while (scan < PROJECTION_COLUMNS - 1 && !valid(PROBE_ROW, scan)) scan++;
  const minColumn = scan + 1;
  scan = PROJECTION_COLUMNS - 1;
  while (scan > 0 && !valid(PROBE_ROW, scan)) scan--;
  const maxColumn = scan - 1;
  scan = 0;
  while (scan < MAP_SIDE && !valid(scan * 2, PROBE_COLUMN)) scan++;
  const minRow = (scan * 2 + 1) & ~1;
  scan = MAP_SIDE - 1;
  while (scan > 0 && !valid(scan * 2, PROBE_COLUMN)) scan--;
  const maxRow = (scan * 2 - 1) & ~1;
  return { minRow, maxRow, minColumn, maxColumn };
}

/** Cells the wider limits of the editor add on each side of the map (native CityViewCheckCameraBoundaries). */
const WIDE_LEFT = 2;
const WIDE_RIGHT = 3;
const WIDE_ROWS = 5;

/**
 * Limits of the editor once Alt+D widens them, so the view reaches past the edge of the map. The first row stays even, as
 * the cameraY mask leaves it, and not below row 0, where the native mask makes a negative row a huge one.
 * @param {{minRow: number, maxRow: number, minColumn: number, maxColumn: number}} bounds limits from viewBounds
 * @returns {{minRow: number, maxRow: number, minColumn: number, maxColumn: number}} the wider limits
 */
export function widenedBounds(bounds) {
  return {
    minRow: Math.max(0, (bounds.minRow - WIDE_ROWS) & ~1),
    maxRow: bounds.maxRow + WIDE_ROWS,
    minColumn: Math.max(0, bounds.minColumn - WIDE_LEFT),
    maxColumn: bounds.maxColumn + WIDE_RIGHT,
  };
}

/**
 * Builds the isOnMap test of a terrain grid: a grid index is on the map unless its terrain has the outside bit.
 * @param {Uint32Array|null} terrain terrain flags per grid index, or null before a city is loaded
 * @returns {(index: number) => boolean} the test
 */
export function terrainOnMap(terrain) {
  return (index) => !(terrain && (terrain[index] & OUTSIDE_MAP_BIT));
}

/**
 * Projected cell of the view's top-left corner for a camera, the native cameraY (row) and cameraX (column).
 * The canvas centre is the camera tile, so the corner depends on the canvas size; the view starts VIEW_TOP pixels
 * below the canvas top.
 * @param {{x: number, y: number}} camera camera tile (fractions allowed)
 * @param {number} orientation one of Orientation
 * @param {number} width canvas width in pixels
 * @param {number} height canvas height in pixels
 * @param {number} [viewTop] canvas pixels above the native view, fewer or more in a zoomed view
 * @returns {{row: number, column: number}} projected position of the top-left corner (not rounded)
 */
export function cornerCell(camera, orientation, width, height, viewTop = VIEW_TOP) {
  const cam = rotateTile(camera.x, camera.y, orientation);
  const p = isoPoint(-width / 2, viewTop - height / 2, cam.a, cam.b);
  const tile = unrotateTile(p.a, p.b, orientation);
  return projectedPosition(tile.x, tile.y, orientation);
}

/**
 * Moves a camera by a shift in projected rows and columns. The projection is affine, so the shift is solved
 * exactly as a 2 by 2 system in map tiles.
 * @param {{x: number, y: number}} camera camera tile
 * @param {number} orientation one of Orientation
 * @param {number} dRow shift in projected rows
 * @param {number} dColumn shift in projected columns
 * @returns {{x: number, y: number}} the shifted camera tile
 */
function shiftCamera(camera, orientation, dRow, dColumn) {
  const origin = projectedPosition(0, 0, orientation);
  const along = projectedPosition(1, 0, orientation);
  const down = projectedPosition(0, 1, orientation);
  const a = along.row - origin.row;
  const b = down.row - origin.row;
  const c = along.column - origin.column;
  const d = down.column - origin.column;
  const det = a * d - b * c;
  return {
    x: camera.x + (d * dRow - b * dColumn) / det,
    y: camera.y + (-c * dRow + a * dColumn) / det,
  };
}

/**
 * Camera tile whose view has the given projected cell at its top-left corner, the way the native view is placed
 * from the saved cameraY (row) and cameraX (column). The projection is affine, so one shift from any camera is exact.
 * @param {number} row projected row of the corner cell
 * @param {number} column projected column of the corner cell
 * @param {number} orientation one of Orientation
 * @param {number} width canvas width in pixels
 * @param {number} height canvas height in pixels
 * @param {number} [viewTop] canvas pixels above the native view, fewer or more in a zoomed view
 * @returns {{x: number, y: number}} the camera tile
 */
export function cameraForCorner(row, column, orientation, width, height, viewTop = VIEW_TOP) {
  const start = { x: MAP_SIDE / 2, y: MAP_SIDE / 2 };
  const corner = cornerCell(start, orientation, width, height, viewTop);
  return shiftCamera(start, orientation, row - corner.row, column - corner.column);
}

/**
 * Clamps a camera tile so the native view (top-left cell plus widthTiles columns and heightTiles rows) stays
 * inside the native limits. Top and left are applied first, then bottom and right, as
 * CityViewCheckCameraBoundaries does. The result is continuous; a view already inside is returned unchanged.
 * @param {{x: number, y: number}} camera camera tile (fractions allowed)
 * @param {number} orientation one of Orientation
 * @param {{minRow: number, maxRow: number, minColumn: number, maxColumn: number}} bounds limits from viewBounds
 * @param {number} width canvas width in pixels
 * @param {number} height canvas height in pixels
 * @param {{widthTiles: number, heightTiles: number}} viewport native view size in cells
 * @param {number} [viewTop] canvas pixels above the native view, fewer or more in a zoomed view
 * @returns {{x: number, y: number}} the clamped camera tile
 */
export function clampCamera(camera, orientation, bounds, width, height, viewport, viewTop = VIEW_TOP) {
  const corner = cornerCell(camera, orientation, width, height, viewTop);
  let dRow = 0;
  let dColumn = 0;
  if (corner.row < bounds.minRow) dRow = bounds.minRow - corner.row;
  if (corner.column < bounds.minColumn) dColumn = bounds.minColumn - corner.column;
  // The native keeps the camera row even after the limits (the cameraY mask), so a view of an odd height stops a row earlier.
  const lastRow = (bounds.maxRow - viewport.heightTiles) & ~1;
  if (corner.row + dRow > lastRow) dRow = lastRow - corner.row;
  if (corner.column + dColumn + viewport.widthTiles > bounds.maxColumn) {
    dColumn = bounds.maxColumn - viewport.widthTiles - corner.column;
  }
  if (dRow === 0 && dColumn === 0) return camera;
  return shiftCamera(camera, orientation, dRow, dColumn);
}

/**
 * Puts the camera on the native cell grid once a gesture ends: the top-left cell is floored to a whole column
 * and an even row (the native cameraY mask), then the camera is clamped again.
 * @param {{x: number, y: number}} camera camera tile
 * @param {number} orientation one of Orientation
 * @param {{minRow: number, maxRow: number, minColumn: number, maxColumn: number}} bounds limits from viewBounds
 * @param {number} width canvas width in pixels
 * @param {number} height canvas height in pixels
 * @param {{widthTiles: number, heightTiles: number}} viewport native view size in cells
 * @param {number} [viewTop] canvas pixels above the native view, fewer or more in a zoomed view
 * @returns {{x: number, y: number}} the settled camera tile
 */
export function settleCamera(camera, orientation, bounds, width, height, viewport, viewTop = VIEW_TOP) {
  const clamped = clampCamera(camera, orientation, bounds, width, height, viewport, viewTop);
  const corner = cornerCell(clamped, orientation, width, height, viewTop);
  const row = Math.floor(corner.row) & ~1;
  const column = Math.floor(corner.column);
  const moved = shiftCamera(clamped, orientation, row - corner.row, column - corner.column);
  return clampCamera(moved, orientation, bounds, width, height, viewport, viewTop);
}
