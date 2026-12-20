/**
 * Sidebar minimap of the city, drawn as the native Minimap.c does it. The map is read through the projection the
 * saved camera uses (231 columns by 457 rows). Each projected cell is two canvas pixels wide and one pixel tall,
 * odd rows shift one pixel left (the native phase), and the view rectangle of the main map is outlined.
 */
import { MAP_SIDE, PROJECTION_COLUMNS, PROJECTION_ROWS, gridIndex, insideMap, projectedCell, screenToTile } from "./cityGeometry.js";
import { TerrainFlag } from "./cityRenderer.js";

/** Native terrain bits that TerrainFlag does not name (game/map/TerrainFlags.h), as bit shifts. */
const Bit = Object.freeze({
  shrub: 1 << 4,
  outsideMap: 1 << 19,
  floodplain: 1 << 16,
  marshland: 1 << 18,
  dune: 1 << 25,
  monumentSite: 1 << 28,
  monumentFloor: 1 << 30,
});

/** Edge bit that marks a tile whose building is drawn (Minimap.c tests this bit of the edges grid). */
const EDGE_DRAW_BUILDING = 1 << 6;

/** Native sidebar view: widthTiles and heightTiles of the 1024-pixel screen with the sidebar. */
const DEFAULT_VIEWPORT = Object.freeze({ widthTiles: 14, heightTiles: 50 });

/** Kinds of walker on a tile, as given by `minimap.state.walkerKinds`. */
export const WalkerKind = Object.freeze({ none: 0, walker: 1, hostile: 2, animal: 3 });

/** Kinds of building, as given by `minimap.state.buildingKinds` (indexed by building id). */
export const BuildingKind = Object.freeze({ generic: 0, house: 1, civic: 2, industry: 3, farm: 4, storage: 5, service: 6, ruin: 7 });

/**
 * Packs red, green and blue (0 to 255) into a red-green-blue number number.
 * @param {number} r red channel
 * @param {number} g green channel
 * @param {number} b blue channel
 * @returns {number} colour as red-green-blue number
 */
function rgb(r, g, b) {
  return (r << 16) | (g << 8) | b;
}

/**
 * Colours of the minimap as red-green-blue number. Walkers use the 16-bit pixel pairs of MinimapDraw (background red, the
 * climate-0 highlight for hostiles, black for animals); the terrain colours stand in for the sprite images
 * Minimap.c copies, which the web port does not decode yet.
 */
export const MinimapColour = Object.freeze({
  sand: rgb(226, 180, 122),
  building: rgb(138, 124, 99),
  water: rgb(57, 97, 98),
  canal: rgb(60, 143, 176),
  road: rgb(90, 90, 90),
  tree: rgb(47, 93, 42),
  rock: rgb(107, 94, 78),
  meadow: rgb(125, 162, 74),
  garden: rgb(155, 185, 90),
  monument: rgb(201, 161, 74),
  dune: rgb(224, 201, 143),
  wall: rgb(156, 143, 122),
  black: rgb(0, 0, 0),
  walker: rgb(247, 0, 0),
  hostile: rgb(24, 0, 255),
});

/** Colour of the view rectangle: the 16-bit view colour of MinimapDraw expanded to 8 bits per channel. */
const VIEW_RECT_COLOUR = rgb(231, 227, 90);

/** Colour of each building kind, indexed by BuildingKind. */
const BuildingKindColour = Object.freeze([
  MinimapColour.building, rgb(201, 166, 107), rgb(224, 211, 168), rgb(122, 82, 48),
  rgb(155, 185, 90), rgb(140, 110, 58), rgb(95, 143, 160), rgb(58, 58, 58),
]);

/**
 * Picks the ground colour of a tile from its terrain flags, in the order Minimap.c tests them.
 * @param {number} flags terrain flags of the tile
 * @returns {number} colour as red-green-blue number
 */
export function terrainColour(flags) {
  if (flags & Bit.monumentFloor) return MinimapColour.building;
  if (flags & Bit.monumentSite) return MinimapColour.monument;
  if (flags & TerrainFlag.garden) return MinimapColour.garden;
  if (flags & TerrainFlag.water) return MinimapColour.water;
  if (flags & (TerrainFlag.tree | Bit.shrub)) return MinimapColour.tree;
  if (flags & TerrainFlag.rock) return MinimapColour.rock;
  if (flags & Bit.dune) return MinimapColour.dune;
  if (flags & TerrainFlag.wall) return MinimapColour.wall;
  if (flags & TerrainFlag.canal) return MinimapColour.canal;
  if (flags & TerrainFlag.road) return MinimapColour.road;
  if (flags & (TerrainFlag.meadow | Bit.floodplain | Bit.marshland)) return MinimapColour.meadow;
  return MinimapColour.sand;
}

/**
 * Picks the minimap colour of one grid tile: a building first, otherwise the terrain.
 * @param {number} buildingId building index of the tile (0 when empty)
 * @param {number} flags terrain flags of the tile
 * @returns {number} colour as red-green-blue number
 */
export function tileColour(buildingId, flags) {
  if (buildingId > 0) return MinimapColour.building;
  return terrainColour(flags);
}

/** Draws and handles clicks for the minimap of a CityRenderer. */
export class Minimap {
  /** Click handler bound once in the constructor. */
  #onClick;
  /** Projection of the map for the orientation and terrain last drawn, see #projection. */
  #cache = null;
  /** Box origin and projection of the last draw, used to map clicks back to tiles. */
  #frame = null;

  /**
   * @param {HTMLCanvasElement} canvas minimap canvas, drawn at its own pixel size (146 by 111 in the sidebar)
   * @param {import("./cityRenderer.js").CityRenderer} renderer renderer whose loaded city is shown
   */
  constructor(canvas, renderer) {
    this.canvas = canvas;
    this.ctx = canvas.getContext("2d");
    this.renderer = renderer;
    this.pickCallback = null;
    /** Optional `{ walkerKinds, buildingKinds }` from the owner; without it no walkers are drawn. */
    this.state = null;
    /** Optional `{ widthTiles, heightTiles }` of the main view; defaults to the native sidebar view. */
    this.viewport = DEFAULT_VIEWPORT;
    this.#onClick = (event) => this.#pick(event);
    canvas.addEventListener("click", this.#onClick);
  }

  /**
   * Draws the city's ground, buildings, walkers and the view rectangle as the native minimap does.
   * @returns {void}
   */
  draw() {
    const { renderer } = this;
    if (!renderer.images) return;
    const columns = Math.floor(this.canvas.width / 2);
    const rows = this.canvas.height;
    const frame = this.#buildFrame(columns, rows);
    this.#frame = frame;
    const image = this.ctx.createImageData(this.canvas.width, this.canvas.height);
    this.#paintCells(image, frame, columns, rows);
    this.#paintViewRect(image, frame, columns, rows);
    this.ctx.putImageData(image, 0, 0);
  }

  /**
   * Sets the function called with the map tile `{x, y}` after a click on the minimap.
   * @param {(tile: {x: number, y: number}) => void} cb callback; replaces the previous one
   * @returns {void}
   */
  onPick(cb) {
    this.pickCallback = cb;
  }

  /**
   * Stops listening for clicks and drops the callback.
   * @returns {void}
   */
  dispose() {
    this.canvas.removeEventListener("click", this.#onClick);
    this.pickCallback = null;
  }

  /**
   * Returns the projection for an orientation and terrain grid, building it once per pair. Only tiles inside the
   * map count towards the extents, as the native lookup stores only valid cells.
   * @param {number} orientation one of Orientation
   * @param {Uint32Array|null} terrain terrain flags of the map, or null before a city is loaded
   * @returns {{cells: Int32Array, minRow: number, maxRow: number, minColumn: number, maxColumn: number}}
   *   map index per projected cell (-1 when empty) and the extent of the projected map
   */
  #projection(orientation, terrain) {
    if (this.#cache && this.#cache.orientation === orientation && this.#cache.terrain === terrain) return this.#cache;
    const cells = new Int32Array(PROJECTION_ROWS * PROJECTION_COLUMNS).fill(-1);
    let minRow = Infinity, maxRow = -Infinity, minColumn = Infinity, maxColumn = -Infinity;
    for (let y = 0; y < MAP_SIDE; y++) {
      for (let x = 0; x < MAP_SIDE; x++) {
        const cell = projectedCell(x, y, orientation);
        cells[cell.row * PROJECTION_COLUMNS + cell.column] = gridIndex(x, y);
        if (terrain && (terrain[gridIndex(x, y)] & Bit.outsideMap)) continue;
        minRow = Math.min(minRow, cell.row);
        maxRow = Math.max(maxRow, cell.row);
        minColumn = Math.min(minColumn, cell.column);
        maxColumn = Math.max(maxColumn, cell.column);
      }
    }
    this.#cache = { orientation, terrain, cells, minRow, maxRow, minColumn, maxColumn };
    return this.#cache;
  }

  /**
   * Projected cell of the top-left corner of the main view, the native cameraX (column) and cameraY (row).
   * Falls back to the camera's own cell when the corner lies off the city grid.
   * @returns {{row: number, column: number}} projected cell of the view's top-left corner
   */
  #viewCell() {
    const { renderer } = this;
    const orientation = renderer.orientation;
    const tile = renderer.canvas
      ? screenToTile(0, 0, renderer.canvas.width, renderer.canvas.height, renderer.camera, orientation)
      : null;
    if (tile) return projectedCell(tile.x, tile.y, orientation);
    return projectedCell(Math.floor(renderer.camera.x), Math.floor(renderer.camera.y), orientation);
  }

  /**
   * Places the box over the projection the way MinimapCalculateProjectionOrigin does: centred on the view's
   * corner cell when the projected map is larger than the box, clamped to the projected map, and kept even in
   * its row origin. Otherwise the box sits in the middle of the projection.
   * @param {number} columns box width in projected cells
   * @param {number} rows box height in pixels, one per projected row
   * @returns {{x: number, y: number, projection: object, camera: {row: number, column: number}}} origin and view cell
   */
  #buildFrame(columns, rows) {
    const { renderer } = this;
    const projection = this.#projection(renderer.orientation, renderer.terrain ?? null);
    const camera = this.#viewCell();
    const { widthTiles, heightTiles } = this.viewport;
    const roomX = projection.maxColumn - projection.minColumn - columns;
    const roomY = projection.maxRow - projection.minRow - rows;
    let x = Math.trunc((PROJECTION_COLUMNS - columns) / 2);
    let y = Math.trunc((PROJECTION_ROWS - rows) / 2);
    if (roomX >= 0) {
      x = Math.trunc(widthTiles / 2) - Math.trunc(columns / 2) + camera.column;
      x = Math.max(projection.minColumn, Math.min(x, projection.maxColumn - columns));
    }
    if (roomY >= 0) {
      y = Math.trunc(heightTiles / 2) - Math.trunc(rows / 2) + camera.row;
      y = Math.max(projection.minRow, Math.min(y, projection.maxRow - rows));
    }
    y -= y % 2;
    return { x, y, projection, camera };
  }

  /**
   * Writes one colour per box pixel: walkers over buildings over terrain, as Minimap.c layers them. Odd rows
   * shift one pixel left, the native phase; pixels left of the box are not written.
   * @param {ImageData} image pixel buffer of the whole canvas
   * @param {object} frame origin and projection from #buildFrame
   * @param {number} columns box width in projected cells
   * @param {number} rows box height in pixels
   * @returns {void}
   */
  #paintCells(image, frame, columns, rows) {
    const { renderer, state } = this;
    const data = image.data;
    const width = this.canvas.width;
    for (let row = 0; row < rows; row++) {
      const shift = row & 1 ? -1 : 0;
      for (let col = 0; col < columns; col++) {
        const tile = this.#tileAt(frame, col, row);
        const colour = tile < 0 ? MinimapColour.black : this.#tileColourAt(tile, state, renderer);
        if (colour === null) continue;
        for (let dx = 0; dx < 2; dx++) {
          const px = col * 2 + shift + dx;
          if (px < 0 || px >= width) continue;
          const p = (row * width + px) * 4;
          data[p] = (colour >> 16) & 255;
          data[p + 1] = (colour >> 8) & 255;
          data[p + 2] = colour & 255;
          data[p + 3] = 255;
        }
      }
    }
  }

  /**
   * Outlines the part of the city the main view shows, as MinimapDraw does: the camera offset from the box origin
   * in two pixels per column, the view size of the viewport in pixels.
   * @param {ImageData} image pixel buffer of the whole canvas
   * @param {object} frame origin and camera cell from #buildFrame
   * @param {number} columns box width in projected cells
   * @param {number} rows box height in pixels
   * @returns {void}
   */
  #paintViewRect(image, frame, columns, rows) {
    const { widthTiles, heightTiles } = this.viewport;
    const width = this.canvas.width;
    const height = this.canvas.height;
    const left = Math.max(0, (frame.camera.column - frame.x) * 2);
    const top = frame.camera.row - frame.y;
    const right = Math.min(width - 1, left + widthTiles * 2 - 1);
    const bottom = Math.min(Math.min(height, rows) - 1, top + heightTiles - 1);
    const data = image.data;
    const put = (px, py) => {
      if (px < 0 || py < 0 || px >= width || py >= height) return;
      const p = (py * width + px) * 4;
      data[p] = (VIEW_RECT_COLOUR >> 16) & 255;
      data[p + 1] = (VIEW_RECT_COLOUR >> 8) & 255;
      data[p + 2] = VIEW_RECT_COLOUR & 255;
      data[p + 3] = 255;
    };
    for (let px = left; px <= right; px++) {
      put(px, top);
      put(px, bottom);
    }
    for (let py = top; py <= bottom; py++) {
      put(left, py);
      put(right, py);
    }
  }

  /**
   * Finds the map index of the projected cell under one box cell.
   * @param {object} frame origin and projection from #buildFrame
   * @param {number} col box cell column (two pixels per cell)
   * @param {number} row box pixel row
   * @returns {number} map index, or -1 when no map tile projects there
   */
  #tileAt(frame, col, row) {
    const scanX = frame.x + col;
    const scanY = frame.y + row;
    if (scanX < 0 || scanX >= PROJECTION_COLUMNS || scanY < 0 || scanY >= PROJECTION_ROWS) return -1;
    return frame.projection.cells[scanY * PROJECTION_COLUMNS + scanX];
  }

  /**
   * Chooses the colour of one map tile: walkers, then the building, then the terrain.
   * @param {number} tile map index of the tile
   * @param {object|null} state optional walker and building kinds
   * @param {object} renderer renderer holding the grids
   * @returns {number|null} colour as red-green-blue number, or null when the tile paints nothing
   */
  #tileColourAt(tile, state, renderer) {
    const flags = renderer.terrain ? renderer.terrain[tile] : 0;
    if (flags & Bit.outsideMap) return MinimapColour.black;
    const walker = state?.walkerKinds ? state.walkerKinds[tile] : WalkerKind.none;
    if (walker === WalkerKind.animal) return MinimapColour.black;
    if (walker === WalkerKind.hostile) return MinimapColour.hostile;
    if (walker === WalkerKind.walker) return MinimapColour.walker;
    const buildingId = renderer.buildingIds ? renderer.buildingIds[tile] : 0;
    if ((flags & TerrainFlag.building) && buildingId > 0) {
      if (!renderer.edges || (renderer.edges[tile] & EDGE_DRAW_BUILDING) === 0) return null;
      const kind = state?.buildingKinds ? state.buildingKinds[buildingId] : BuildingKind.generic;
      return BuildingKindColour[kind] ?? MinimapColour.building;
    }
    return terrainColour(flags);
  }

  /**
   * Converts a click position into a map tile of the last drawn frame and reports it.
   * @param {MouseEvent} event click event on the minimap canvas
   * @returns {void}
   */
  #pick(event) {
    if (!this.pickCallback || !this.renderer.images || !this.#frame) return;
    const rect = this.canvas.getBoundingClientRect();
    const px = Math.floor(((event.clientX - rect.left) / rect.width) * this.canvas.width);
    const py = Math.floor(((event.clientY - rect.top) / rect.height) * this.canvas.height);
    const shift = py & 1 ? -1 : 0;
    const tile = this.#tileAt(this.#frame, Math.floor((px - shift) / 2), py);
    if (tile < 0) return;
    const x = tile % MAP_SIDE;
    const y = (tile - x) / MAP_SIDE;
    if (insideMap(x, y)) this.pickCallback({ x, y });
  }
}
