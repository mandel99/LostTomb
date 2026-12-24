/**
 * Sidebar minimap of the city, drawn as the native Minimap.c does it. The map is read through the projection the
 * saved camera uses (231 columns by 457 rows). Each projected cell is two canvas pixels wide and one pixel tall,
 * odd rows shift one pixel left (the native phase), and the view rectangle of the main map is outlined.
 */
import { MAP_SIDE, PROJECTION_COLUMNS, PROJECTION_ROWS, gridIndex, insideMap, projectedCell } from "./cityGeometry.js";
import { TerrainFlag } from "./cityRenderer.js";
import { locateTagImage } from "../core/startup.js";
import { cornerCell, viewBounds, terrainOnMap } from "./cameraBounds.js";
import { MINIMAP_TYPE_IMAGES } from "./minimapData.js";
import { minimapOverlayLevel, overlayPictureOffset } from "./minimapMetrics.js";
import { buildingTypeOverlayTileIndex, OVERLAYS } from "./overlays.js";
import { LandKind, minimapWalkerLandKind, minimapWalkerOtherKind, minimapWalkerShipKind } from "./minimapWalkers.js";

/** Native terrain bits that TerrainFlag does not name (game/map/TerrainFlags.h), as bit shifts. */
/** Columns and rows the frame of the view loses under the wider camera limits of the editor (Minimap.c editorView). */
const WIDE_FRAME_COLUMNS = 2;
const WIDE_FRAME_ROWS = 6;
/** Smallest map image value that counts as a valid tile for the projection extents (CityValidImageGridMinimum). */
const VALID_IMAGE_MINIMUM = 6;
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
 * climate-0 highlight for hostiles, black for animals); the terrain colours are drawn only until the sprite images
 * Minimap.c copies (the minimap picture groups) have loaded.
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

/** Highlight colour of hostile walkers by climate (MinimapDraw, 16-bit colours expanded to 8 bits per channel). */
const HOSTILE_COLOUR = Object.freeze({ 0: rgb(24, 0, 255), 1: rgb(123, 0, 0), other: rgb(8, 0, 123) });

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

/** Image groups of the minimap cells (ImageGroups.h) with the number of pictures loaded from each group's first one. */
const CellGroup = Object.freeze({
  land: { tag: 410, count: 8 },
  rock: { tag: 411, count: 4 },
  trees: { tag: 412, count: 8 },
  water: { tag: 414, count: 4 },
  road: { tag: 415, count: 4 },
  building: { tag: 416, count: 5 },
  house: { tag: 417, count: 5 },
  garden: { tag: 420, count: 10 },
  black: { tag: 421, count: 1 },
  dune: { tag: 480, count: 4 },
  special: { tag: 492, count: 70 },
  overlay: { tag: 418, count: 61 },
});

/** Terrain bits the cell picture choice (TerrainImage in Minimap.c) tests, as numbers named by TerrainFlags.h. */
const Cell = Object.freeze({
  tree: 1 << 0, rock: 1 << 1, water: 1 << 2, building: 1 << 3, shrub: 1 << 4, garden: 1 << 5, road: 1 << 6,
  canal: 1 << 8, elevation: 1 << 9, meadow: 1 << 11, wall: 1 << 14, gatehouse: 1 << 15, floodplain: 1 << 16, marshland: 1 << 18,
  dune: 1 << 25, monumentSite: 1 << 28, monumentFloor: 1 << 30,
});
/** Offsets inside the special group of the minimap images (garden, monument site and wall cells). */
const Special = Object.freeze({ garden: 50, monument: 55, wall: 60 });
/** Low bits of the footprints grid that hold the building's footprint size. */
const FOOTPRINT_MASK = 15;
/** Building type of the water lift, drawn with the picture before the garden group (MinimapDrawBuilding). */
const WATER_LIFT = 90;
/** Building types drawn with the road picture when they stand on a road (Booth, Bandstand, Pavilion, FestivalSquare). */
const ROAD_VENUES = new Set([30, 31, 33, 209]);
/** Ruin tint word of a building under a ruin timer (native MinimapDrawBuilding tint, a 5-6-5 mask) and the plain draw type that applies it. */
const RUIN_TINT = 63587;
const PLAIN_DRAW_TYPE = 0;
/**
 * Pixel columns of the canvas left of the minimap box: the native raw pair copies are not clipped, so the odd rows put
 * their first pixel one column left of the box (and leave the last column of the box unpainted).
 */
const LEFT_OVERFLOW = 1;
/** Pixels the click box starts left of the drawn box: MinimapSidebarClick takes the sidebar edge + 8, SidebarDrawMinimap draws at + 13. */
const CLICK_BOX_SHIFT = 5;
/** Mouse buttons of a pointer event that move the view. */
const LEFT_BUTTON = 0;
const RIGHT_BUTTON = 2;
/** Offset of the city defenses wall picture inside the overlay group (MinimapDraw). */
const OVERLAY_WALL = 5;
/** Terrain bits of the plain, brick and stone walls (TerrainMaskAnyWall). */
const ANY_WALL = (1 << 14) | (1 << 22) | (1 << 23);
/** Footprint sizes drawn as one picture of the building's footprint group (MinimapDrawBuilding). */
const MAX_SINGLE_FOOTPRINT = 4;
const FOUR_PICTURE_FOOTPRINT = 5;
/** Offsets of the four pictures drawn for the big footprint (MinimapDrawBuilding). */
const BIG_FOOTPRINT = Object.freeze([[3, -5], [3, 1], [0, -2], [6, -2]]);

/**
 * Green channel of a minimap cell pixel as the native pair copy shows it: the 5-bit green of the picture sits in
 * the 6-bit green of the screen format with its low bit clear.
 * @param {number} green 8-bit green decoded from the 5-bit value
 * @returns {number} 8-bit green of the 6-bit value
 */
function expandPairGreen(green) {
  const six = (green >> 3) << 1;
  return (six << 2) | (six >> 4);
}

/**
 * ANDs a 5-6-5 mask over one pixel of the buffer (native mask blit): the channels are cut to 5, 6 and 5 bits, masked and widened.
 * @param {Uint8ClampedArray} data pixel buffer
 * @param {number} at index of the pixel's red byte
 * @param {number} mask 5-6-5 mask word
 * @returns {void}
 */
function maskPixel(data, at, mask) {
  const red = (data[at] >> 3) & ((mask >> 11) & 31);
  const green = (data[at + 1] >> 2) & ((mask >> 5) & 63);
  const blue = (data[at + 2] >> 3) & (mask & 31);
  data[at] = (red << 3) | (red >> 2);
  data[at + 1] = (green << 2) | (green >> 4);
  data[at + 2] = (blue << 3) | (blue >> 2);
}

/** Draws and handles clicks for the minimap of a CityRenderer. */
export class Minimap {
  /** Click handler bound once in the constructor. */
  #onClick;
  /** Pointer press handler bound once in the constructor. */
  #onPress;
  /** Whether the press of the coming click already picked its tile. */
  #pressPicked = false;
  /** Projection of the map for the orientation and terrain last drawn, see #projection. */
  #cache = null;
  /** Box origin and projection of the last draw, used to map clicks back to tiles. */
  #frame = null;

  /**
   * @param {HTMLCanvasElement} canvas minimap canvas, one column wider than the box (147 by 111 in the sidebar), see LEFT_OVERFLOW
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
    // The native minimap reacts once to the press of either mouse button (MinimapSidebarClick), not to its release or
    // to a held button. A finger picks with its tap.
    this.#onPress = (event) => {
      this.#pressPicked = event.pointerType === "mouse" && (event.button === LEFT_BUTTON || event.button === RIGHT_BUTTON);
      if (this.#pressPicked) this.#pick(event);
    };
    this.#onClick = (event) => {
      if (!this.#pressPicked) this.#pick(event);
      this.#pressPicked = false;
    };
    canvas.addEventListener("pointerdown", this.#onPress);
    canvas.addEventListener("click", this.#onClick);
    /** Pictures of the cell groups, set by `attach` (null: plain colours are drawn). */
    this.pictures = null;
    /** SG3 draw type of each loaded picture, by group name (the ruin tint masks only plain pictures). */
    this.drawTypes = null;
    /** Buildings of the city by id, set by `attach`. */
    this.buildings = null;
    /** Supplies the city state (active building counts, grids, walkers), set by the city screen. */
    this.cityState = null;
    /**
     * Optional `() => {walkers, formations, buildings, heads, overlay, climate}` of the city: walkers by id, formations
     * by id, buildings by id, the walker id grid, the current overlay and the scenario climate. Without it no
     * walkers are drawn by #paintPictures.
     */
    this.walkerSource = null;
    /** Draws the map cells beyond the reach of the view too (native showAll, the F12 key). */
    this.showAll = false;
  }

  /**
   * Loads the 2x1 cell pictures the native minimap copies and the buildings whose kind picks the picture,
   * then redraws. Until the pictures are ready plain colours are drawn (host loading order, not native behaviour).
   * @param {object} context game context holding the sprite cache and the image tags
   * @param {object[]|null} buildings building records by id
   * @param {() => void} [onReady] called once the pictures are loaded
   * @returns {Promise<void>} resolves when the pictures are loaded
   */
  async attach(context, buildings, onReady) {
    this.buildings = buildings;
    const pictures = {};
    const drawTypes = {};
    for (const [name, { tag, count }] of Object.entries(CellGroup)) {
      const first = locateTagImage(context.imageTags, tag);
      pictures[name] = first
        ? await Promise.all(Array.from({ length: count }, (_, offset) => context.sprites.decode(first.library, first.imageIndex + offset).catch(() => null)))
        : [];
      const library = first ? await context.sprites.library(first.library) : null;
      drawTypes[name] = Array.from({ length: count }, (_, offset) => library?.images[first.imageIndex + offset]?.type ?? -1);
    }
    const garden = locateTagImage(context.imageTags, CellGroup.garden.tag, -1);
    pictures.waterLift = [garden ? await context.sprites.decode(garden.library, garden.imageIndex).catch(() => null) : null];
    const gardenLibrary = garden ? await context.sprites.library(garden.library) : null;
    drawTypes.waterLift = [gardenLibrary?.images[garden.imageIndex]?.type ?? -1];
    this.pictures = pictures;
    this.drawTypes = drawTypes;
    onReady?.();
  }

  /**
   * Draws the city's ground, buildings, walkers and the view rectangle as the native minimap does.
   * @returns {void}
   */
  draw() {
    const { renderer } = this;
    if (!renderer.images) return;
    const columns = Math.floor((this.canvas.width - LEFT_OVERFLOW) / 2);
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
   * Stops listening for presses and clicks and drops the callback.
   * @returns {void}
   */
  dispose() {
    this.canvas.removeEventListener("pointerdown", this.#onPress);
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
    const images = this.renderer.images ?? null;
    if (this.#cache && this.#cache.orientation === orientation && this.#cache.terrain === terrain && this.#cache.images === images) return this.#cache;
    const cells = new Int32Array(PROJECTION_ROWS * PROJECTION_COLUMNS).fill(-1);
    let minRow = Infinity, maxRow = -Infinity, minColumn = Infinity, maxColumn = -Infinity;
    for (let y = 0; y < MAP_SIDE; y++) {
      for (let x = 0; x < MAP_SIDE; x++) {
        const cell = projectedCell(x, y, orientation);
        cells[cell.row * PROJECTION_COLUMNS + cell.column] = gridIndex(x, y);
        // Native CityViewCalculateLookup: a cell counts for the extents when its map image is a valid image (at least 6).
        if (images && images[gridIndex(x, y)] < VALID_IMAGE_MINIMUM) continue;
        if (!images && terrain && (terrain[gridIndex(x, y)] & Bit.outsideMap)) continue;
        minRow = Math.min(minRow, cell.row);
        maxRow = Math.max(maxRow, cell.row);
        minColumn = Math.min(minColumn, cell.column);
        maxColumn = Math.max(maxColumn, cell.column);
      }
    }
    this.#cache = { orientation, terrain, images, cells, minRow, maxRow, minColumn, maxColumn };
    return this.#cache;
  }

  /**
   * Projected cell of the top-left corner of the main view below the top bar, the native cameraX (column) and cameraY (row).
   * Falls back to the camera's own cell when the corner lies off the city grid.
   * @returns {{row: number, column: number}} projected cell of the view's top-left corner
   */
  #viewCell() {
    const { renderer } = this;
    if (renderer.canvas) {
      const corner = cornerCell(renderer.camera, renderer.viewTurn, renderer.canvas.width, renderer.canvas.height, renderer.viewTop);
      return { row: Math.floor(corner.row) & ~1, rawRow: Math.floor(corner.row), column: Math.floor(corner.column) };
    }
    return projectedCell(Math.floor(renderer.camera.x), Math.floor(renderer.camera.y), renderer.viewTurn);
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
    const projection = this.#projection(renderer.viewTurn, renderer.terrain ?? null);
    const camera = this.#viewCell();
    const { widthTiles, heightTiles } = this.renderer.viewport ?? this.viewport;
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
   * shift one pixel left, the native phase.
   * @param {ImageData} image pixel buffer of the whole canvas
   * @param {object} frame origin and projection from #buildFrame
   * @param {number} columns box width in projected cells
   * @param {number} rows box height in pixels
   * @returns {void}
   */
  #paintCells(image, frame, columns, rows) {
    if (this.pictures) {
      this.#paintPictures(image, frame, columns, rows);
      return;
    }
    const { renderer, state } = this;
    const data = image.data;
    const width = this.canvas.width;
    for (let row = 0; row < rows; row++) {
      const shift = row & 1 ? -1 : 0;
      for (let col = 0; col < columns; col++) {
        const tile = this.#cellAt(frame, col, row);
        if (tile === undefined) continue;
        const colour = tile < 0 ? MinimapColour.black : this.#tileColourAt(tile, state, renderer);
        if (colour === null) continue;
        for (let dx = 0; dx < 2; dx++) {
          const px = col * 2 + shift + dx + LEFT_OVERFLOW;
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
   * Copies the native cell pictures into the pixel buffer in the scan order of MinimapDraw: black outside the
   * visible map, a building's pictures where its tile is drawn, otherwise the terrain picture (TerrainImage).
   * Walker marks come from `walkerSource`.
   * @param {ImageData} image pixel buffer of the whole canvas
   * @param {object} frame origin and projection from #buildFrame
   * @param {number} columns box width in projected cells
   * @param {number} rows box height in pixels
   * @returns {void}
   */
  #paintPictures(image, frame, columns, rows) {
    const { renderer } = this;
    const bounds = viewBounds(renderer.viewTurn, terrainOnMap(renderer.terrain ?? null));
    const lastRow = (bounds.maxRow - 1) & ~1;
    const walkerContext = this.walkerSource?.() ?? null;
    const overlay = walkerContext?.overlay ?? OVERLAYS.None;
    for (let row = 0; row < rows; row++) {
      const shift = row & 1 ? -1 : 0;
      for (let col = 0; col < columns; col++) {
        const x = col * 2 + shift;
        const scanX = frame.x + col;
        const scanY = frame.y + row;
        const tile = this.#cellAt(frame, col, row);
        if (tile === undefined) continue;
        if (tile < 0) {
          // An unmapped projection position is black in Minimap.c (cell value -1 reads as an out-of-range tile).
          this.#blit(image, this.pictures.black[0], x, row, true);
          continue;
        }
        const flags = renderer.terrain ? renderer.terrain[tile] : 0;
        const beyondView = scanX < bounds.minColumn || scanY < bounds.minRow || scanX > bounds.maxColumn || scanY > lastRow;
        if ((flags & Bit.outsideMap) || (!this.showAll && beyondView)) {
          this.#blit(image, this.pictures.black[0], x, row, true);
          continue;
        }
        if (walkerContext && this.#paintWalkerPair(image, walkerContext, tile, x, row)) continue;
        const building = renderer.buildingIds ? renderer.buildingIds[tile] : 0;
        if ((flags & Cell.building) && building !== 0) {
          if (!renderer.edges || (renderer.edges[tile] & EDGE_DRAW_BUILDING) === 0) continue;
          if (this.#paintBuilding(image, building, tile, x, row, overlay)) continue;
          this.#blit(image, this.pictures.special[(flags & Cell.monumentSite) ? Special.monument : Special.wall], x, row, true);
          continue;
        }
        if ((flags & ANY_WALL) !== 0 && overlay === OVERLAYS.CityDefenses) {
          this.#blit(image, this.pictures.overlay[OVERLAY_WALL], x, row, true);
          continue;
        }
        this.#blit(image, this.#terrainPicture(flags, renderer.random?.[tile] ?? 0, renderer.tileDirection?.[tile] ?? 0), x, row, true);
      }
    }
  }

  /**
   * Draws the two-pixel walker mark of a tile as MinimapDraw does: the walker colour, the climate highlight for
   * hostile soldiers and ships, black for dangerous animals; a tile without a shown walker draws nothing.
   * @param {ImageData} image pixel buffer of the whole canvas
   * @param {{walkers: Array<Object>, formations: Array<Object>, buildings: Array<Object>, heads: Int16Array, overlay: number, climate: number, city: Object}} context city walkers
   * @param {number} tile map index of the tile
   * @param {number} x pixel column of the cell
   * @param {number} y pixel row of the cell
   * @returns {boolean} true when the tile shows a walker (its terrain is not drawn)
   */
  #paintWalkerPair(image, context, tile, x, y) {
    const head = context.heads?.[tile] ?? 0;
    if (head === 0) return false;
    const first = minimapWalkerLandKind(context.walkers, context.formations, head);
    const second = minimapWalkerShipKind(context.walkers, head);
    const third = minimapWalkerOtherKind(context.overlay, context.walkers, context.buildings, head, context.city);
    if (!first && !second && !third) return false;
    let colour = MinimapColour.walker;
    if (first === LandKind.hostile || (first === 0 && second === 2)) colour = HOSTILE_COLOUR[context.climate] ?? HOSTILE_COLOUR.other;
    else if (first === LandKind.animal) colour = MinimapColour.black;
    const width = this.canvas.width;
    for (let dx = 0; dx < 2; dx++) {
      const px = x + dx + LEFT_OVERFLOW;
      if (px < 0 || px >= width || y < 0 || y >= this.canvas.height) continue;
      const p = (y * width + px) * 4;
      image.data[p] = (colour >> 16) & 255;
      image.data[p + 1] = (colour >> 8) & 255;
      image.data[p + 2] = colour & 255;
      image.data[p + 3] = 255;
    }
    return true;
  }

  /**
   * Picture of a terrain tile (TerrainImage in Minimap.c): the first matching rule wins.
   * @param {number} flags terrain flags
   * @param {number} random random byte of the tile
   * @param {number} extra bridge piece of the tile (the native building-damage grid)
   * @returns {object} the 2x1 picture
   */
  #terrainPicture(flags, random, extra) {
    const p = this.pictures;
    if ((flags & (Cell.monumentFloor | Cell.water | Cell.road)) !== 0 && extra) return p.building[0];
    if (flags & Cell.monumentSite) return p.special[Special.monument];
    if (flags & Cell.garden) return p.special[Special.garden];
    if (flags & Cell.water) return p.rock[random & 3];
    if (flags & (Cell.tree | Cell.shrub)) return p.trees[random & 3];
    if (flags & Cell.rock) return p.water[random & 3];
    if (flags & Cell.dune) return p.dune[random & 3];
    if (flags & Cell.elevation) return p.water[random & 3];
    if (flags & (Cell.monumentFloor | Cell.road)) return p.building[0];
    if (flags & Cell.canal) return p.garden[0];
    if (flags & Cell.wall) return p.special[Special.wall];
    if (flags & (Cell.floodplain | Cell.meadow)) return p.road[random & 3];
    if (flags & Cell.marshland) return p.trees[random & 4];
    return p.land[random & 7];
  }

  /**
   * Draws the pictures of a building tile (MinimapDrawBuilding without an overlay): the house or the kind picture
   * of the building type, one picture for a single tile and the footprint pictures for larger ones.
   * @param {ImageData} image pixel buffer
   * @param {number} id building id
   * @param {number} tile map index of the tile
   * @param {number} x pixel column of the cell
   * @param {number} y pixel row of the cell
   * @param {number} [overlay] current overlay; an overlay without a metric in the native switch (minimapMetrics.js returns null) draws the plain picture
   * @returns {boolean} false when the building type has no picture
   */
  #paintBuilding(image, id, tile, x, y, overlay = OVERLAYS.None) {
    const record = this.buildings?.[id];
    if (!record) return false;
    const p = this.pictures;
    let base = { name: "house", offset: 0 };
    let tint = 0;
    const level = overlay === OVERLAYS.None || overlay === OVERLAYS.HideCliffs ? null
      : minimapOverlayLevel(overlay, record, { edge: this.renderer.edges?.[tile] ?? 0, orientation: this.renderer.orientation ?? 0, terrain: this.renderer.terrain?.[tile] ?? 0, active: this.cityState?.()?.activeBuildings, state: this.cityState?.(), id, gridOffset: tile });
    if (level !== null) {
      base = { name: "overlay", offset: overlayPictureOffset(level) };
    } else {
      if (record.houseSize === 0) {
        if (record.buildingType === WATER_LIFT) base = { name: "waterLift", offset: 0 };
        else {
          const kind = buildingTypeOverlayTileIndex(MINIMAP_TYPE_IMAGES, record.buildingType, MINIMAP_TYPE_IMAGES.length);
          if (kind < 0) return false;
          base = { name: "special", offset: kind * 5 };
        }
      }
      // A building under a ruin timer is masked with the ruin tint (MinimapDrawBuilding sets the tint word).
      tint = (record.ruinTimer ?? 0) !== 0 ? RUIN_TINT : 0;
    }
    // Venues standing on a road use the road building picture (MinimapDrawBuilding).
    if (ROAD_VENUES.has(record.buildingType) && ((this.renderer.terrain?.[tile] ?? 0) & Cell.road) !== 0) base = { name: "building", offset: 0 };
    const footprint = (this.renderer.footprints?.[tile] ?? 0) & FOOTPRINT_MASK;
    const sprite = (offset, dx, dy) => {
      const picture = p[base.name][base.offset + offset];
      this.#blit(image, picture, x + dx, y + dy, false, this.drawTypes?.[base.name]?.[base.offset + offset] === PLAIN_DRAW_TYPE ? tint : 0);
    };
    if (footprint === 0) this.#blit(image, p[base.name][base.offset], x, y, true);
    else if (footprint <= MAX_SINGLE_FOOTPRINT) sprite(footprint, 0, -footprint);
    else if (footprint === FOUR_PICTURE_FOOTPRINT) for (const [dx, dy] of BIG_FOOTPRINT) sprite(2, dx, dy);
    return true;
  }

  /**
   * Copies a picture into the buffer with its top-left at (x, y); transparent pixels keep the buffer.
   * @param {ImageData} image pixel buffer of the whole canvas
   * @param {{width: number, height: number, data: Uint8ClampedArray}|null} picture picture to copy
   * @param {number} x left pixel inside the box
   * @param {number} y top pixel
   * @param {boolean} raw true for the unclipped pixel-pair copy of the native minimap (the green channel is the 5-bit value shifted into 6 bits)
   * @param {number} [tint] 5-6-5 mask ANDed over each drawn pixel (the native mask blit of a plain picture), 0 for none
   * @returns {void}
   */
  #blit(image, picture, x, y, raw = false, tint = 0) {
    if (!picture) return;
    const width = this.canvas.width;
    const height = this.canvas.height;
    for (let row = 0; row < picture.height; row++) {
      for (let col = 0; col < picture.width; col++) {
        const px = x + col + LEFT_OVERFLOW;
        const py = y + row;
        if (px < (raw ? 0 : LEFT_OVERFLOW) || py < 0 || px >= width || py >= height) continue;
        const source = (row * picture.width + col) * 4;
        if (picture.data[source + 3] === 0) continue;
        const target = (py * width + px) * 4;
        image.data[target] = picture.data[source];
        image.data[target + 1] = raw ? expandPairGreen(picture.data[source + 1]) : picture.data[source + 1];
        image.data[target + 2] = picture.data[source + 2];
        image.data[target + 3] = 255;
        if (tint !== 0) maskPixel(image.data, target, tint);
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
    const viewport = this.renderer.viewport ?? this.viewport;
    // The wider limits of the editor (Alt+D) draw a smaller frame: two columns and six rows less.
    const wide = this.renderer.wideBounds === true;
    const widthTiles = viewport.widthTiles - (wide ? WIDE_FRAME_COLUMNS : 0);
    const heightTiles = viewport.heightTiles - (wide ? WIDE_FRAME_ROWS : 0);
    const width = this.canvas.width;
    const height = this.canvas.height;
    const left = Math.max(0, (frame.camera.column - frame.x) * 2) + LEFT_OVERFLOW;
    // MinimapDraw subtracts the unmasked cameraY from the origin, so the rectangle keeps an odd camera row.
    const top = (frame.camera.rawRow ?? frame.camera.row) - frame.y;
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
   * Reads the projected cell under one box cell. Returns undefined outside the projection (Minimap.c draws nothing
   * there), -1 for a projection position no map tile reaches (drawn black), otherwise the map index.
   * @param {object} frame origin and projection from #buildFrame
   * @param {number} col box cell column
   * @param {number} row box pixel row
   * @returns {number|undefined} map index, -1 for an unmapped position, or undefined outside the projection
   */
  #cellAt(frame, col, row) {
    const scanX = frame.x + col;
    const scanY = frame.y + row;
    if (scanX < 0 || scanX >= PROJECTION_COLUMNS || scanY < 0 || scanY >= PROJECTION_ROWS) return undefined;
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
    const px = Math.floor(((event.clientX - rect.left) / rect.width) * this.canvas.width) - LEFT_OVERFLOW + CLICK_BOX_SHIFT;
    const py = Math.floor(((event.clientY - rect.top) / rect.height) * this.canvas.height);
    const shift = py & 1 ? -1 : 0;
    const tile = this.#tileAt(this.#frame, Math.floor((px - shift) / 2), py);
    // Native MinimapMouseGrid: tile 0 and a cell whose map image is no valid image (outside the playable map) pick nothing.
    if (tile <= 0 || this.renderer.images[tile] < VALID_IMAGE_MINIMUM) return;
    const x = tile % MAP_SIDE;
    const y = (tile - x) / MAP_SIDE;
    if (insideMap(x, y)) this.pickCallback({ x, y });
  }
}
