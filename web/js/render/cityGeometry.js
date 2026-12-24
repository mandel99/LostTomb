/**
 * Pure tile and screen math of the isometric city map. No DOM, no canvas: everything here is testable in Node.
 *
 * Coordinates:
 * - map tile (x, y): column x and row y of the 228 x 228 city grid; grid index = y * MAP_SIDE + x.
 * - rotated tile (a, b): the map turned by the city orientation so that the view is always "north up".
 * - screen (px, py): pixels of the city canvas. One tile is a 58 x 30 diamond; its centre sits at
 *   (a - b) * TILE_HALF_WIDTH and (a + b) * TILE_HALF_HEIGHT pixels from the camera's centre.
 */

/** Side of the square city grid in tiles. */
export const MAP_SIDE = 228;
/** Horizontal and vertical half-steps of one isometric tile in pixels. */
export const TILE_HALF_WIDTH = 30;
export const TILE_HALF_HEIGHT = 15;
/** Offset from a diamond's centre to its top-left corner (the drawn image origin). */
export const DIAMOND_LEFT = 30;
export const DIAMOND_TOP = 15;

/** City orientation values stored in the save's cityOrientation section (OrientationIds.h). */
export const Orientation = Object.freeze({ top: 0, right: 1, bottom: 2, left: 3 });

/**
 * Pixel offsets of multi-tile footprint pieces, indexed by the footprint code (1 to 5) stored in the low
 * nibble of the footprints grid. The piece's image is drawn at (x + dx, y - dy) from the tile origin.
 */
export const FOOTPRINT_OFFSETS = Object.freeze([
  null,
  Object.freeze({ dx: 30, dy: 15 }),
  Object.freeze({ dx: 60, dy: 30 }),
  Object.freeze({ dx: 90, dy: 45 }),
  Object.freeze({ dx: 120, dy: 60 }),
  Object.freeze({ dx: 150, dy: 75 }),
]);

/** Mask of the footprint code inside the footprints grid byte. */
export const FOOTPRINT_CODE_MASK = 15;

/**
 * Returns the grid index of map tile (x, y).
 * @param {number} x column, 0 to MAP_SIDE - 1
 * @param {number} y row, 0 to MAP_SIDE - 1
 * @returns {number} index into the 228 x 228 grids
 */
export function gridIndex(x, y) {
  return y * MAP_SIDE + x;
}

/**
 * Returns the map tile of a grid index.
 * @param {number} index grid index
 * @returns {{x: number, y: number}} map tile
 */
export function gridXY(index) {
  return { x: index % MAP_SIDE, y: Math.floor(index / MAP_SIDE) };
}

/**
 * Returns the grid index of a map tile as native records address it: gridStart + y * MAP_SIDE + x. Building,
 * walker and route coordinates are map coordinates; the grids are indexed absolutely.
 * @param {number} x map column relative to the scenario's first tile
 * @param {number} y map row relative to the scenario's first tile
 * @param {number} [gridStart] grid index of the scenario's first tile (state.gridStart); 0 when unknown
 * @returns {number} index into the grids
 */
export function mapTileGridIndex(x, y, gridStart = 0) {
  return gridStart + y * MAP_SIDE + x;
}

/**
 * Returns the grid tile (column, row) of a map tile: the map tile shifted by the grid position of the
 * scenario's first tile, which sits at column gridStart % MAP_SIDE and row floor(gridStart / MAP_SIDE).
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} [gridStart] grid index of the scenario's first tile; 0 when unknown
 * @returns {{x: number, y: number}} grid tile
 */
export function gridTileOfMap(x, y, gridStart = 0) {
  return { x: x + (gridStart % MAP_SIDE), y: y + Math.floor(gridStart / MAP_SIDE) };
}

/**
 * Returns the map tile of a grid tile, the inverse of gridTileOfMap.
 * @param {number} x grid column
 * @param {number} y grid row
 * @param {number} [gridStart] grid index of the scenario's first tile; 0 when unknown
 * @returns {{x: number, y: number}} map tile relative to the scenario's first tile
 */
export function mapTileOfGrid(x, y, gridStart = 0) {
  return { x: x - (gridStart % MAP_SIDE), y: y - Math.floor(gridStart / MAP_SIDE) };
}

/**
 * Tells whether a map tile lies inside the city grid.
 * @param {number} x column
 * @param {number} y row
 * @returns {boolean} true for tiles on the grid
 */
export function insideMap(x, y) {
  return Number.isInteger(x) && Number.isInteger(y) && x >= 0 && y >= 0 && x < MAP_SIDE && y < MAP_SIDE;
}

/**
 * Turns map tile coordinates by the city orientation (clockwise quarter turns).
 * Works on fractional coordinates too, so it can be used for the camera.
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} orientation one of Orientation
 * @returns {{a: number, b: number}} rotated tile
 */
export function rotateTile(x, y, orientation) {
  const last = MAP_SIDE - 1;
  switch (orientation) {
    case Orientation.right: return { a: y, b: last - x };
    case Orientation.bottom: return { a: last - x, b: last - y };
    case Orientation.left: return { a: last - y, b: x };
    default: return { a: x, b: y };
  }
}

/**
 * Inverse of rotateTile.
 * @param {number} a rotated column
 * @param {number} b rotated row
 * @param {number} orientation one of Orientation
 * @returns {{x: number, y: number}} map tile
 */
export function unrotateTile(a, b, orientation) {
  const last = MAP_SIDE - 1;
  switch (orientation) {
    case Orientation.right: return { x: last - b, y: a };
    case Orientation.bottom: return { x: last - a, y: last - b };
    case Orientation.left: return { x: b, y: last - a };
    default: return { x: a, y: b };
  }
}

/**
 * Screen position of a diamond centre, relative to the canvas centre, for a rotated tile.
 * @param {number} a rotated column of the tile
 * @param {number} b rotated row of the tile
 * @param {number} camA rotated column of the camera tile
 * @param {number} camB rotated row of the camera tile
 * @returns {{dx: number, dy: number}} offset of the diamond centre from the canvas centre
 */
export function isoOffset(a, b, camA, camB) {
  const da = a - camA;
  const db = b - camB;
  return { dx: (da - db) * TILE_HALF_WIDTH, dy: (da + db) * TILE_HALF_HEIGHT };
}

/**
 * Inverse of isoOffset: the fractional rotated tile under a point, relative to the canvas centre.
 * @param {number} dx pixels right of the canvas centre
 * @param {number} dy pixels below the canvas centre
 * @param {number} camA rotated column of the camera tile
 * @param {number} camB rotated row of the camera tile
 * @returns {{a: number, b: number}} fractional rotated tile
 */
export function isoPoint(dx, dy, camA, camB) {
  const p = dx / TILE_HALF_WIDTH;
  const q = dy / TILE_HALF_HEIGHT;
  return { a: camA + (p + q) / 2, b: camB + (q - p) / 2 };
}

/**
 * Lattice cell under a pixel (native LocalCityViewPixelsToGridOffset): the pixel falls in a block of half a tile by half a
 * tile, and the remainders tell on which side of the diagonal it lies, so the pixels of the edges go where the original
 * puts them. Even rows hold the diamonds centred on odd half widths, odd rows those centred on even ones.
 * @param {number} x whole pixels right of the left end of a diamond of an even row
 * @param {number} y whole pixels below the centre of that diamond
 * @returns {{row: number, column: number}} projected row and column from that diamond, which is cell 0, 0
 */
export function pixelCell(x, y) {
  let row = Math.floor(y / TILE_HALF_HEIGHT);
  const wide = Math.floor(x / TILE_HALF_WIDTH);
  const down = y - row * TILE_HALF_HEIGHT;
  const right = Math.floor((x - wide * TILE_HALF_WIDTH) / 2);
  let column = Math.floor(wide / 2);
  const rowOdd = (row & 1) !== 0;
  const wideOdd = (wide & 1) !== 0;
  if (rowOdd === wideOdd) {
    if (right < down) row += 1;
    else if (wideOdd && rowOdd) column += 1;
  } else if (down + right >= TILE_HALF_HEIGHT - 1) {
    row += 1;
    if (wideOdd && !rowOdd) column += 1;
  }
  return { row, column };
}

/**
 * Finds the map tile under a canvas pixel.
 * @param {number} px canvas x in pixels
 * @param {number} py canvas y in pixels
 * @param {number} canvasWidth canvas width in pixels
 * @param {number} canvasHeight canvas height in pixels
 * @param {{x: number, y: number}} camera camera tile in map coordinates
 * @param {number} orientation one of Orientation
 * @returns {{x: number, y: number} | null} map tile, or null outside the city grid
 */
export function screenToTile(px, py, canvasWidth, canvasHeight, camera, orientation) {
  const cam = rotateTile(camera.x, camera.y, orientation);
  const origin = { a: Math.round(cam.a), b: Math.round(cam.b) };
  const centre = isoOffset(origin.a, origin.b, cam.a, cam.b);
  const left = Math.round(canvasWidth / 2 + centre.dx) - TILE_HALF_WIDTH;
  const { row, column } = pixelCell(Math.floor(px) - left, Math.floor(py) - Math.round(canvasHeight / 2 + centre.dy));
  // Half widths from the first diamond's centre to the found one: an odd row starts half a tile to the left.
  const half = column * 2 - (row & 1);
  const map = unrotateTile(origin.a + (row + half) / 2, origin.b + (row - half) / 2, orientation);
  return insideMap(map.x, map.y) ? map : null;
}

/**
 * Screen position of a map tile's diamond centre on the canvas.
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} canvasWidth canvas width in pixels
 * @param {number} canvasHeight canvas height in pixels
 * @param {{x: number, y: number}} camera camera tile in map coordinates
 * @param {number} orientation one of Orientation
 * @returns {{sx: number, sy: number}} diamond centre in pixels
 */
export function tileCentre(x, y, canvasWidth, canvasHeight, camera, orientation) {
  const cam = rotateTile(camera.x, camera.y, orientation);
  const t = rotateTile(x, y, orientation);
  const { dx, dy } = isoOffset(t.a, t.b, cam.a, cam.b);
  return { sx: canvasWidth / 2 + dx, sy: canvasHeight / 2 + dy };
}

/**
 * Converts a pixel scroll into a camera move in map tiles. Like window.scrollBy, a positive dx moves the
 * viewport right, so the drawn content moves left; the caller gets the camera's change in map tiles.
 * @param {number} dx horizontal scroll in pixels
 * @param {number} dy vertical scroll in pixels
 * @param {number} orientation one of Orientation
 * @returns {{x: number, y: number}} camera move in map tiles
 */
export function scrollToTiles(dx, dy, orientation) {
  const p = dx / TILE_HALF_WIDTH;
  const q = dy / TILE_HALF_HEIGHT;
  const deltaA = (p + q) / 2;
  const deltaB = (q - p) / 2;
  // The rotation is linear plus a constant, so the change of a tile is the linear part alone.
  const moved = unrotateTile(deltaA, deltaB, orientation);
  const origin = unrotateTile(0, 0, orientation);
  return { x: moved.x - origin.x, y: moved.y - origin.y };
}

/**
 * Native margins of the city draw loops beyond the view (CityDrawBase and CityDrawTop scan the projected cells from
 * four columns left of the camera to two right of the view, and from eight rows above to ten below), so a building
 * whose drawing tile lies just off the screen still draws its visible part. One column is two diagonal steps.
 */
const DRAW_MARGIN = Object.freeze({ left: 8, right: 4, top: 8, bottom: 10 });

/**
 * Returns the range of rotated diagonals needed to cover a canvas, with the native draw margins.
 * Tiles are visited in increasing a + b so that nearer diamonds are drawn last.
 * @param {number} canvasWidth canvas width in pixels
 * @param {number} canvasHeight canvas height in pixels
 * @returns {{minSum: number, maxSum: number, minDiff: number, maxDiff: number}} bounds of (a + b) and (a - b)
 */
export function visibleDiagonalRange(canvasWidth, canvasHeight) {
  const halfW = canvasWidth / 2 + TILE_HALF_WIDTH;
  const halfH = canvasHeight / 2 + TILE_HALF_HEIGHT;
  return {
    minDiff: Math.floor(-halfW / TILE_HALF_WIDTH) - DRAW_MARGIN.left,
    maxDiff: Math.ceil(halfW / TILE_HALF_WIDTH) + DRAW_MARGIN.right,
    minSum: Math.floor(-halfH / TILE_HALF_HEIGHT) - DRAW_MARGIN.top,
    maxSum: Math.ceil(halfH / TILE_HALF_HEIGHT) + DRAW_MARGIN.bottom,
  };
}

/** Size of the projected cell grid of the saved camera: `rows` (cameraY) by `columns` (cameraX). */
export const PROJECTION_ROWS = 457;
export const PROJECTION_COLUMNS = 231;

/**
 * Projection traversal per orientation, as the native city lookup walks the map: a map tile (column x,
 * row y) lands at projected row X = startX + y * rowStepX + x * columnStepX and projected column
 * Y = floor((startDoubledY + y * rowStepDoubledY + x * columnStepDoubledY) / 2).
 */
const PROJECTION_TRAVERSAL = Object.freeze({
  [Orientation.top]: Object.freeze({ startX: 1, rowStepX: 1, columnStepX: 1, startD: 230, rowStepD: -1, columnStepD: 1 }),
  [Orientation.right]: Object.freeze({ startX: 230, rowStepX: 1, columnStepX: -1, startD: 1, rowStepD: 1, columnStepD: 1 }),
  [Orientation.bottom]: Object.freeze({ startX: 455, rowStepX: -1, columnStepX: -1, startD: 230, rowStepD: 1, columnStepD: -1 }),
  [Orientation.left]: Object.freeze({ startX: 230, rowStepX: -1, columnStepX: 1, startD: 455, rowStepD: -1, columnStepD: -1 }),
});

/**
 * Projected cell of a map tile, as used by the saved camera (cameraY is the row, cameraX the column).
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} orientation one of Orientation
 * @returns {{row: number, column: number}} projected cell
 */
export function projectedCell(x, y, orientation) {
  const t = PROJECTION_TRAVERSAL[orientation] ?? PROJECTION_TRAVERSAL[Orientation.top];
  return {
    row: t.startX + y * t.rowStepX + x * t.columnStepX,
    column: Math.floor((t.startD + y * t.rowStepD + x * t.columnStepD) / 2),
  };
}

/**
 * Unrounded projected position of a map tile, for fractional tiles (the camera corners). Its floor is the
 * projected cell of projectedCell, so bounds on cells hold for these values too.
 * @param {number} x map column (fractions allowed)
 * @param {number} y map row (fractions allowed)
 * @param {number} orientation one of Orientation
 * @returns {{row: number, column: number}} projected position, not rounded
 */
export function projectedPosition(x, y, orientation) {
  const t = PROJECTION_TRAVERSAL[orientation] ?? PROJECTION_TRAVERSAL[Orientation.top];
  return {
    row: t.startX + y * t.rowStepX + x * t.columnStepX,
    column: (t.startD + y * t.rowStepD + x * t.columnStepD) / 2,
  };
}

/**
 * Finds the map tile whose projected cell is (row, column), the inverse of projectedCell.
 * @param {number} row projected row (saved cameraY)
 * @param {number} column projected column (saved cameraX)
 * @param {number} orientation one of Orientation
 * @returns {{x: number, y: number} | null} the map tile, or null when no map tile projects there
 */
export function tileFromProjectedCell(row, column, orientation) {
  for (let y = 0; y < MAP_SIDE; y++) {
    for (let x = 0; x < MAP_SIDE; x++) {
      const cell = projectedCell(x, y, orientation);
      if (cell.row === row && cell.column === column) return { x, y };
    }
  }
  return null;
}

/**
 * Camera tile that puts a map tile's diamond centre at a given offset from the canvas centre.
 * @param {{x: number, y: number}} tile map tile to place
 * @param {number} dx pixels right of the canvas centre
 * @param {number} dy pixels below the canvas centre
 * @param {number} orientation one of Orientation
 * @returns {{x: number, y: number}} camera in map tiles (may be fractional)
 */
export function cameraPlacingTile(tile, dx, dy, orientation) {
  const d = isoPoint(dx, dy, 0, 0);
  const t = rotateTile(tile.x, tile.y, orientation);
  return unrotateTile(t.a - d.a, t.b - d.b, orientation);
}
