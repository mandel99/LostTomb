/**
 * Sidebar minimap of the city, drawn as the native Minimap.c does it. The map is read through the projection the
 * saved camera uses (231 columns by 457 rows). Each projected cell is two canvas pixels wide and one pixel tall,
 * the box scrolls around the camera when the projection is larger than the box, and the white rectangle marks the
 * part of the city the main view shows.
 */
import { MAP_SIDE, PROJECTION_COLUMNS, PROJECTION_ROWS, gridIndex, insideMap, projectedCell } from "./cityGeometry.js";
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

/** Colours of the minimap as 0xRRGGBB. */
export const MinimapColour = Object.freeze({
  sand: 0xd2b27a,
  building: 0x8a7c63,
  water: 0x2e6fa8,
  canal: 0x3c8fb0,
  road: 0x5a5a5a,
  tree: 0x2f5d2a,
  rock: 0x6b5e4e,
  meadow: 0x7da24a,
  garden: 0x9bb95a,
  monument: 0xc9a14a,
  dune: 0xe0c98f,
  wall: 0x9c8f7a,
  black: 0x000000,
  walker: 0xf2d16b,
  hostile: 0xe03c31,
  outline: 0xffffff,
});

/** Colour of each building kind, indexed by BuildingKind. */
const BuildingKindColour = Object.freeze([
  MinimapColour.building, 0xc9a66b, 0xe0d3a8, 0x7a5230, 0x9bb95a, 0x8c6e3a, 0x5f8fa0, 0x3a3a3a,
]);

/**
 * Picks the ground colour of a tile from its terrain flags, in the order Minimap.c tests them.
 * @param {number} flags terrain flags of the tile
 * @returns {number} colour as 0xRRGGBB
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
 * @returns {number} colour as 0xRRGGBB
 */
export function tileColour(buildingId, flags) {
  if (buildingId > 0) return MinimapColour.building;
  return terrainColour(flags);
}

/** Draws and handles clicks for the minimap of a CityRenderer. */
export class Minimap {
  /** Click handler bound once in the constructor. */
  #onClick;
  /** Projection of the map for the orientation last drawn, see #projection. */
  #cache = null;
  /** Projection origin and cell grid of the last draw, used to map clicks back to tiles. */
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
   * Draws the city's ground, buildings and walkers, then the white outline of the visible area.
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
    this.ctx.putImageData(image, 0, 0);
    this.#outline(frame);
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
   * Returns the projection of the whole map for an orientation, building it once per orientation.
   * @param {number} orientation one of Orientation
   * @returns {{orientation: number, cells: Int32Array, minRow: number, maxRow: number, minColumn: number, maxColumn: number}}
   *   cell grid holding the map index per projected cell (-1 when empty) and the extent of the projected map
   */
  #projection(orientation) {
    if (this.#cache?.orientation === orientation) return this.#cache;
    const cells = new Int32Array(PROJECTION_ROWS * PROJECTION_COLUMNS).fill(-1);
    let minRow = Infinity, maxRow = -Infinity, minColumn = Infinity, maxColumn = -Infinity;
    for (let y = 0; y < MAP_SIDE; y++) {
      for (let x = 0; x < MAP_SIDE; x++) {
        const cell = projectedCell(x, y, orientation);
        cells[cell.row * PROJECTION_COLUMNS + cell.column] = gridIndex(x, y);
        minRow = Math.min(minRow, cell.row);
        maxRow = Math.max(maxRow, cell.row);
        minColumn = Math.min(minColumn, cell.column);
        maxColumn = Math.max(maxColumn, cell.column);
      }
    }
    this.#cache = { orientation, cells, minRow, maxRow, minColumn, maxColumn };
    return this.#cache;
  }

  /**
   * Places the box over the projection the way CityView's projection origin does: centred on the camera, then
   * clamped to the projected map, and kept even in its row origin.
   * @param {number} columns box width in projected cells
   * @param {number} rows box height in pixels, one per projected row
   * @returns {{x: number, y: number, projection: object, camColumn: number, camRow: number}} origin and camera cell
   */
  #buildFrame(columns, rows) {
    const orientation = this.renderer.orientation;
    const projection = this.#projection(orientation);
    const camera = projectedCell(Math.floor(this.renderer.camera.x), Math.floor(this.renderer.camera.y), orientation);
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
    return { x, y, projection, camColumn: camera.column, camRow: camera.row };
  }

  /**
   * Writes one colour per box pixel: walkers over buildings over terrain, as Minimap.c layers them.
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
      for (let col = 0; col < columns; col++) {
        const tile = this.#tileAt(frame, col, row);
        const colour = tile < 0 ? MinimapColour.black : this.#tileColourAt(tile, state, renderer);
        if (colour === null) continue;
        for (let dx = 0; dx < 2; dx++) {
          const p = (row * width + col * 2 + dx) * 4;
          data[p] = (colour >> 16) & 255;
          data[p + 1] = (colour >> 8) & 255;
          data[p + 2] = colour & 255;
          data[p + 3] = 255;
        }
      }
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
   * @returns {number|null} colour as 0xRRGGBB, or null when the tile paints nothing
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
   * Outlines the part of the city the main view shows, in box pixels.
   * @param {object} frame origin and camera cell from #buildFrame
   * @returns {void}
   */
  #outline(frame) {
    const { widthTiles, heightTiles } = this.viewport;
    const rx = Math.max(0, (frame.camColumn - frame.x) * 2);
    const ry = frame.camRow - frame.y;
    const ctx = this.ctx;
    ctx.strokeStyle = `#${MinimapColour.outline.toString(16).padStart(6, "0")}`;
    ctx.lineWidth = 1;
    ctx.strokeRect(rx + 0.5, ry + 0.5, widthTiles * 2, heightTiles);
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
    const tile = this.#tileAt(this.#frame, Math.floor(px / 2), py);
    if (tile < 0) return;
    const x = tile % MAP_SIDE;
    const y = (tile - x) / MAP_SIDE;
    if (insideMap(x, y)) this.pickCallback({ x, y });
  }
}
