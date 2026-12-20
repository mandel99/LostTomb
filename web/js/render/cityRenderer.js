/**
 * Draws the isometric city map on a canvas from a parsed saved game, with the game's own sprites.
 *
 * Draw order: first every tile without a building (ground, full sprites), then the building bodies, then the
 * diamond tops of the buildings, each pass from the back of the view to the front, as the native city pass
 * repeats the top parts above their neighbours. A multi-tile building piece is drawn at its footprint offset.
 * Not drawn yet: the invalid-tile background (a flat colour stands in), animations, and the walker layer,
 * which is left as the `walkerPass` hook.
 */
import { locateRuntimeImage } from "../core/startup.js";
import { SG3_LAYER, footprintTiles } from "../assets/sg3.js";

/** Horizontal step between footprint tiles and the rows of one terrain diamond. */
const TILE_STEP = 60;
const DIAMOND_ROWS = 30;
import {
  MAP_SIDE,
  cameraPlacingTile,
  tileFromProjectedCell,
  DIAMOND_LEFT,
  DIAMOND_TOP,
  FOOTPRINT_CODE_MASK,
  FOOTPRINT_OFFSETS,
  gridIndex,
  insideMap,
  isoOffset,
  isoPoint,
  rotateTile,
  scrollToTiles,
  screenToTile,
  tileCentre,
  unrotateTile,
  visibleDiagonalRange,
} from "./cityGeometry.js";

/** Number of tiles in one city grid. */
const CELL_COUNT = MAP_SIDE * MAP_SIDE;
/** Byte sizes of the grid elements stored in the saved game. */
const BYTES_PER_U8 = 1;
const BYTES_PER_U16 = 2;
const BYTES_PER_U32 = 4;
/** Image id that marks an empty tile in the images grid. */
const NO_IMAGE = 0;
/** Terrain flags used for the ground colour of the minimap (TerrainFlags.h). */
export const TerrainFlag = Object.freeze({
  tree: 1,
  rock: 2,
  water: 4,
  building: 8,
  garden: 32,
  road: 64,
  canal: 256,
  meadow: 2048,
  rubble: 4096,
  wall: 16384,
});

/**
 * Fill behind the city. Tiles outside the land have no image in the saved grid; the native game paints an
 * invalid-tile background there, which is not decoded yet, so a flat colour stands in for it.
 */
export const EMPTY_GROUND_COLOUR = "#b8925a";

/** Passes of one frame: ground tiles, building bodies, building tops. */
const PassKind = Object.freeze({ ground: "ground", body: "body", top: "top" });

/** Image status values in the bitmap cache. */
const ImageState = Object.freeze({ loading: "loading", ready: "ready", failed: "failed" });

/**
 * Reads a grid section into a typed array of CELL_COUNT entries.
 * @param {{data: Uint8Array} | undefined} section parsed section, or undefined when the save lacks it
 * @param {number} bytesPerCell bytes per element (1, 2 or 4)
 * @param {boolean} signed whether the stored values are signed
 * @returns {Uint8Array | Int16Array | Uint32Array} grid values, zero where the section is missing
 */
function readGrid(section, bytesPerCell, signed) {
  const GridType = bytesPerCell === BYTES_PER_U8 ? Uint8Array : bytesPerCell === BYTES_PER_U16 ? Int16Array : Uint32Array;
  const grid = new GridType(CELL_COUNT);
  if (!section) return grid;
  const bytes = section.data;
  if (bytes.byteLength !== CELL_COUNT * bytesPerCell) {
    throw new RangeError(`grid section holds ${bytes.byteLength} bytes, expected ${CELL_COUNT * bytesPerCell}`);
  }
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  for (let i = 0; i < CELL_COUNT; i++) {
    if (bytesPerCell === BYTES_PER_U8) grid[i] = view.getUint8(i);
    else if (bytesPerCell === BYTES_PER_U16) grid[i] = signed ? view.getInt16(i * 2, true) : view.getUint16(i * 2, true);
    else grid[i] = view.getUint32(i * 4, true);
  }
  return grid;
}

/**
 * Reads the first little-endian u32 of a one-value section.
 * @param {{data: Uint8Array} | undefined} section parsed section
 * @param {number} fallback value used when the section is missing
 * @returns {number} the stored value
 */
function readSingleU32(section, fallback) {
  if (!section || section.data.byteLength < BYTES_PER_U32) return fallback;
  return new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength).getUint32(0, true);
}

/** Edge flag of the tile from which a tile's image is drawn (CityDrawGround draws only these tiles). */
const DRAW_TILE_FLAG = 64;

/** Draws the city of a loaded saved game onto a canvas. */
export class CityRenderer {
  /**
   * @param {HTMLCanvasElement} canvas target canvas; its backing-store size is the drawing area
   * @param {{sprites: import("../assets/spriteCache.js").SpriteCache, runtimeImages: Array}} context game context
   *   that holds the sprite cache and the runtime image table (see core/startup.js)
   */
  constructor(canvas, context) {
    this.canvas = canvas;
    this.ctx = canvas.getContext("2d");
    this.sprites = context.sprites;
    this.runtimeImages = context.runtimeImages ?? [];
    /** Called with no arguments when a sprite finishes loading, so the owner can draw again. */
    this.onImageReady = null;
    /** Optional hook `(ctx, renderer) => void` that draws walkers after the buildings. */
    this.walkerPass = null;
    this.images = null;
    this.buildingIds = null;
    this.footprints = null;
    this.terrain = null;
    this.edges = null;
    this.orientation = 0;
    this.camera = { x: MAP_SIDE / 2, y: MAP_SIDE / 2 };
    this.bitmaps = new Map();
    this.disposed = false;
  }

  /**
   * Decodes the grids this renderer needs from a parsed saved game or scenario.
   * @param {{sections: Object<string, {data: Uint8Array}>}} parsed result of parseSaveGame or parseScenarioFile
   * @returns {Promise<void>} resolves once the grids are ready to draw
   */
  async load(parsed) {
    const s = parsed.sections;
    this.images = readGrid(s.images, BYTES_PER_U32, false);
    this.buildingIds = readGrid(s.buildingIds, BYTES_PER_U16, true);
    this.footprints = readGrid(s.footprints, BYTES_PER_U8, false);
    this.terrain = readGrid(s.terrain, BYTES_PER_U32, false);
    this.edges = readGrid(s.edges, BYTES_PER_U8, false);
    this.orientation = readSingleU32(s.cityOrientation, 0);
    this.camera = this.#savedCamera(readSingleU32(s.cameraY, 0), readSingleU32(s.cameraX, 0));
  }

  /**
   * Converts the saved view to a camera. The saved cameraY and cameraX are the projected cell of the view's
   * top-left cell (rows and columns of the native projection, not map tiles). That cell is placed at the
   * top-left corner of the canvas, as the native pass starts its rows and columns there.
   * @param {number} cellRow saved cameraY (projected row)
   * @param {number} cellColumn saved cameraX (projected column)
   * @returns {{x: number, y: number}} camera in map tiles, the map centre when the cell is not on the map
   */
  #savedCamera(cellRow, cellColumn) {
    const tile = tileFromProjectedCell(cellRow, cellColumn, this.orientation);
    if (!tile) return { x: MAP_SIDE / 2, y: MAP_SIDE / 2 };
    const { width, height } = this.#size();
    return cameraPlacingTile(tile, DIAMOND_LEFT - width / 2, DIAMOND_TOP - height / 2, this.orientation);
  }

  /**
   * Moves the camera to a map tile; the tile at the canvas centre.
   * @param {number} x map column (fractions allowed)
   * @param {number} y map row (fractions allowed)
   * @returns {void}
   */
  setCamera(x, y) {
    this.camera = { x, y };
  }

  /**
   * Scrolls the view by pixels, like window.scrollBy: a positive dx shows the part right of the view.
   * @param {number} dx horizontal scroll in pixels
   * @param {number} dy vertical scroll in pixels
   * @returns {void}
   */
  scrollBy(dx, dy) {
    const move = scrollToTiles(dx, dy, this.orientation);
    this.camera = { x: this.camera.x + move.x, y: this.camera.y + move.y };
  }

  /**
   * Draws the ground, then the buildings, then the walkers hook. Sprites not yet decoded are requested and
   * drawn on a later call (see `onImageReady`).
   * @returns {void}
   */
  draw() {
    if (this.disposed || !this.images) return;
    const { width, height } = this.#size();
    this.ctx.fillStyle = EMPTY_GROUND_COLOUR;
    this.ctx.fillRect(0, 0, width, height);
    this.#drawPass(width, height, PassKind.ground);
    this.#drawPass(width, height, PassKind.top);
    if (this.walkerPass) this.walkerPass(this.ctx, this);
  }

  /**
   * Finds the map tile under a backing-store pixel.
   * @param {number} px x in backing-store (game) pixels
   * @param {number} py y in backing-store (game) pixels
   * @returns {{x: number, y: number} | null} the tile, or null outside the city grid or before load()
   */
  tileAt(px, py) {
    if (!this.images) return null;
    const { width, height } = this.#size();
    return screenToTile(px, py, width, height, this.camera, this.orientation);
  }

  /**
   * Returns the canvas position of a tile's diamond centre.
   * @param {number} x map column
   * @param {number} y map row
   * @returns {{sx: number, sy: number}} centre in backing-store pixels (may lie off the canvas)
   */
  tileCentre(x, y) {
    const { width, height } = this.#size();
    return tileCentre(x, y, width, height, this.camera, this.orientation);
  }

  /**
   * Returns the four canvas corners as fractional map tiles, for outlining the view on the minimap.
   * @returns {Array<{x: number, y: number}>} corners in top-left, top-right, bottom-right, bottom-left order
   */
  visibleQuad() {
    const { width, height } = this.#size();
    const cam = rotateTile(this.camera.x, this.camera.y, this.orientation);
    const corners = [[0, 0], [width, 0], [width, height], [0, height]];
    return corners.map(([px, py]) => {
      const p = isoPoint(px - width / 2, py - height / 2, cam.a, cam.b);
      return unrotateTile(p.a, p.b, this.orientation);
    });
  }

  /**
   * Releases decoded sprites and grids. The renderer must not be used afterwards.
   * @returns {void}
   */
  dispose() {
    for (const entry of this.bitmaps.values()) entry.bitmap?.close?.();
    this.bitmaps.clear();
    this.images = null;
    this.buildingIds = null;
    this.footprints = null;
    this.terrain = null;
    this.onImageReady = null;
    this.walkerPass = null;
    this.disposed = true;
  }

  /**
   * Canvas drawing size in backing-store (game) pixels.
   * @returns {{width: number, height: number}} size of the canvas backing store
   */
  #size() {
    return { width: this.canvas.width, height: this.canvas.height };
  }

  /**
   * Draws one pass of the view, back to front: ground tiles, building bodies, or building tops.
   * @param {number} width canvas width
   * @param {number} height canvas height
   * @param {string} pass one of PassKind
   * @returns {void}
   */
  #drawPass(width, height, pass) {
    const cam = rotateTile(this.camera.x, this.camera.y, this.orientation);
    const baseA = Math.round(cam.a);
    const baseB = Math.round(cam.b);
    const range = visibleDiagonalRange(width, height);
    for (let sum = range.minSum; sum <= range.maxSum; sum++) {
      for (let diff = range.minDiff; diff <= range.maxDiff; diff++) {
        if (((sum + diff) & 1) !== 0) continue;
        const a = baseA + (sum + diff) / 2;
        const b = baseB + (sum - diff) / 2;
        const tile = unrotateTile(a, b, this.orientation);
        if (!insideMap(tile.x, tile.y)) continue;
        const index = gridIndex(tile.x, tile.y);
        if ((this.edges[index] & DRAW_TILE_FLAG) === 0) continue;
        const { sx, sy } = this.#centreOf(a, b, cam);
        this.#drawTile(index, sx, sy, pass === PassKind.ground ? SG3_LAYER.body : SG3_LAYER.top);
      }
    }
  }

  /**
   * Canvas centre of a rotated tile, given the rotated camera.
   * @param {number} a rotated column
   * @param {number} b rotated row
   * @param {{a: number, b: number}} cam rotated camera tile
   * @returns {{sx: number, sy: number}} centre in backing-store pixels
   */
  #centreOf(a, b, cam) {
    const { width, height } = this.#size();
    const { dx, dy } = isoOffset(a, b, cam.a, cam.b);
    return { sx: width / 2 + dx, sy: height / 2 + dy };
  }

  /**
   * Draws one layer of the image of a grid tile at its diamond. A footprint piece is shifted by its offset.
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @param {string} layer one of SG3_LAYER
   * @returns {void}
   */
  #drawTile(index, sx, sy, layer) {
    const imageId = this.images[index];
    if (imageId === NO_IMAGE) return;
    const bitmap = this.#bitmap(imageId, layer);
    if (!bitmap) return;
    // FootprintPosition: the footprint's top tile lies `foot` tiles up and right of the drawing tile; the image
    // is placed so that its bottom 30 * n rows are the footprint (ImageDraw, ImageDrawIsometricTop).
    const foot = this.footprints[index] & FOOTPRINT_CODE_MASK;
    const offset = foot === 0 ? { dx: 0, dy: 0 } : FOOTPRINT_OFFSETS[foot];
    if (!offset) return;
    const tiles = footprintTiles(bitmap.width);
    const topTileLeft = sx - DIAMOND_LEFT + offset.dx;
    const topTileTop = sy - DIAMOND_TOP - offset.dy;
    const left = topTileLeft - (tiles - 1) * (TILE_STEP / 2);
    const top = topTileTop - (bitmap.height - tiles * DIAMOND_ROWS);
    this.ctx.drawImage(bitmap, Math.round(left), Math.round(top));
  }

  /**
   * Returns the decoded bitmap of one layer of a runtime image id, starting its decode when first needed.
   * @param {number} imageId runtime image id from the images grid
   * @param {string} layer one of SG3_LAYER
   * @returns {ImageBitmap | null} the bitmap, or null while loading or when the layer is empty or missing
   */
  #bitmap(imageId, layer) {
    const key = `${imageId}:${layer}`;
    const entry = this.bitmaps.get(key);
    if (entry) return entry.state === ImageState.ready ? entry.bitmap : null;
    const location = locateRuntimeImage(this.runtimeImages, imageId);
    if (!location) {
      this.bitmaps.set(key, { state: ImageState.failed, bitmap: null });
      return null;
    }
    const record = { state: ImageState.loading, bitmap: null };
    this.bitmaps.set(key, record);
    this.sprites.bitmap(location.library, location.imageIndex, layer).then(
      (bitmap) => {
        if (!bitmap) {
          record.state = ImageState.failed;
          return;
        }
        if (this.disposed) return bitmap.close?.();
        record.bitmap = bitmap;
        record.state = ImageState.ready;
        this.onImageReady?.();
      },
      () => {
        // Sprites that cannot be decoded leave their tile empty.
        record.state = ImageState.failed;
      },
    );
    return null;
  }
}
