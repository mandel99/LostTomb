/**
 * Draws the isometric city map on a canvas from a parsed saved game, with the game's own sprites.
 *
 * Draw order: first every tile without a building (ground, full sprites), then the building bodies, then the
 * diamond tops of the buildings, each pass from the back of the view to the front, as the native city pass
 * repeats the top parts above their neighbours. A multi-tile building piece is drawn at its footprint offset.
 * Ground pass (CityDrawGround / DrawNormalTile): water tiles cycle through their animation frames on the millisecond
 * clock of the frame (see `advanceFrame`), footprint bit 16 draws the cleared-land image, royal tomb images in the window
 * from +48 to +72 of the monument image are left to the tomb pass, and cells holding the invalid-tile value draw
 * their own image. Sprite animations of buildings are advanced by `advanceFrame` and drawn by `#drawAnimation`.
 * The walker layer is left as the `walkerPass` hook.
 */
import { locateRuntimeImage, locateTagImage } from "../core/startup.js";
import { SG3_LAYER, footprintTiles } from "../assets/sg3.js";
import { BUILDING_CAPACITY, BUILDING_RECORD_SIZE, BuildingField } from "../sim/cityState.js";
import { BuildingType } from "../sim/buildMenu.js";
import { buildingAnimationOffset } from "./buildingAnimationOffset.js";
import { colourGlyph } from "../ui/gameFont.js";
import { boatAnimationSprite, hasBoatAnimation } from "./boatAnimations.js";
import { granarySprites, stockSprites, storageYardTopSprites, topSprites } from "./buildingDetails.js";

/** Horizontal step between footprint tiles and the rows of one terrain diamond. */
const TILE_STEP = 60;
const DIAMOND_ROWS = 30;
import {
  MAP_SIDE,
  Orientation,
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
  projectedCell,
  tileFromProjectedCell,
  screenToTile,
  TILE_HALF_HEIGHT,
  TILE_HALF_WIDTH,
  tileCentre,
  unrotateTile,
  visibleDiagonalRange,
} from "./cityGeometry.js";
import { VIEW_TOP, cameraForCorner, clampCamera, cornerCell, settleCamera, terrainOnMap, viewBounds, widenedBounds } from "./cameraBounds.js";
import { croppedDiamondRepeats } from "./croppedDiamond.js";
import { countSlotDue, passesFor, waterStepDue } from "./animationClock.js";
import { cheatSession } from "../sim/cheatSession.js";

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
 * Fill of a view that was never drawn at its present size (a display change clears the native surfaces). The native city
 * frame clears nothing: a tile without a picture keeps the pixels the frames before it left there.
 */
export const EMPTY_GROUND_COLOUR = "black";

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
/** Image groups of ImageGroups.h that the ground pass uses. */
export const GroundGroup = Object.freeze({
  bridge: 560,
  riverbank: 516,
  clearedLand: 517,
  deepWater: 558,
  deepWaterBlood: 718,
  monumentRock: 743,
});
/** Water cycles of DrawNormalTile: shallow water steps 1 image in 6 frames, deep water steps 15 in 6 frames. */
export const WaterCycle = Object.freeze({
  shallow: Object.freeze({ step: 1, span: 6 }),
  deep: Object.freeze({ step: 15, span: 90 }),
});
/** Terrain bits that clear land lacks: everything but groundwater, meadow, well access, floodplain, irrigation and monument site (TerrainMaskNotClear). */
const TERRAIN_MASK_NOT_CLEAR = (~(128 | 2048 | 8192 | 65536 | 16777216 | 268435456)) >>> 0;
/** Terrain flag of deep water (TerrainFlags.h). */
const TERRAIN_DEEP_WATER = 67108864;
/** Footprint bit that replaces the ground image with the cleared-land image (CityGround.c). */
const CLEARED_FOOTPRINT_BIT = 16;
/** Cell values from this number up are invalid tiles; the image id is the value minus this bias (CityView.c). */
const INVALID_TILE_BIAS = 268369920;
/**
 * Map edge picture (CityView.c): a projection cell outside the map draws the first image of image group 498, the
 * invalid tile seed of CityViewProjectionReset.
 */
const MAP_EDGE_GROUP = 498;
/** Projection cells the ground scan visits: 457 screen rows of 231 cells (CityProjectionWidth and Height). */
const PROJECTION_ROWS = 457;
const PROJECTION_COLUMNS = 231;
/**
 * Projection cell offsets of the rotated tile (a, b) per orientation (LocalProjectionTraversal): the row is
 * a + b + row offset and the doubled column a - b + column offset (top and bottom 1 and 230, right and left 3 and 228).
 */
const PROJECTION_OFFSETS = Object.freeze({ even: Object.freeze({ row: 1, column: 230 }), odd: Object.freeze({ row: 3, column: 228 }) });
/** Images from this offset to the next one after the monument image are skipped by the ground pass. */
const TOMB_SKIP_FROM = 48;
const TOMB_SKIP_TO = 72;
/** Terrain bits of a cliff tile: rock with the monument rock bit (TerrainMaskMonumentRock). */
const CLIFF_MASK = 2 | 536870912;
/** Rows the top pass scans below the view once it drew a pyramid part or an Abu Simbel part, less the usual four (CityDrawTop). */
const PYRAMID_EXTRA_ROWS = 28;
const ABU_SIMBEL_EXTRA_ROWS = 76;
/** Rows below the view that the native top pass still scans, and the rounding error allowed in the camera row. */
const TOP_ROWS_BELOW = 9;
const ROW_TOLERANCE = 0.001;
/** House disease markers of the normal view (CityTop DrawBase): the image group by disease state and the place on the tile. */
const HOUSE_DISEASE_GROUPS = Object.freeze({ 1: 366, 2: 742 });
const HOUSE_DISEASE_OFFSET = Object.freeze({ dx: 18, dy: -32 });
/** Steps in rotated tiles to the two tiles above a tile on the screen (CityTop UpperIsOccluded). */
const UPPER_TILES = Object.freeze([[-1, 0], [0, -1]]);
/**
 * Steps the ground pass tests instead: its row toggle has already changed, so it reads the pair of the other row kind
 * (CityGround DrawNormalTile), one tile too far right on the even diagonals and too far left on the odd ones.
 */
const GROUND_UPPER_TILES = Object.freeze({ even: Object.freeze([[0, -1], [1, -2]]), odd: Object.freeze([[-2, 1], [-1, 0]]) });
/** Rows the plateau top images of a monument rock rise above their tile (CityTop DrawBase: y - 150). */
const TOMB_PLATEAU_LIFT = 150;
/** Animation slots of the native frame state (AnimationFrameState.h) and the tick gap between slots. */
export const ANIMATION_SLOT_COUNT = 51;
export const ANIMATION_STAGGER_TICKS = 20;
/** Bit of a 32-bit tick that marks the sign when two ticks are compared. */
const TICK_SIGN_BIT = 2147483648;
/** Sprite byte bit that stores the reverse direction of a reversible animation (BuildingAnimationOffset.c). */
const SPRITE_REVERSE_BIT = 128;
/** Mask of the frame number in a sprite byte. */
const SPRITE_FRAME_MASK = 127;
/** Image group of the bandstand gate (CityTop/BuildingAnimations.c); other bandstand images use the stage group. */
const BANDSTAND_GATE_SOURCE_GROUP = 361;
/** Footprint code of the tile at which a 3x3 farm draws its crops (CityTop DrawBase: footprint 2). */
const FARM_FOOTPRINT_CODE = 2;

/**
 * Compares two 32-bit game ticks the way the native frame state does, so the comparison survives the wrap.
 * @param {number} currentTick the tick now
 * @param {number} deadline the tick from which an update is due
 * @returns {boolean} true when `currentTick` has reached `deadline`
 */
export function tickAtOrAfter(currentTick, deadline) {
  const current = currentTick >>> 0;
  const due = deadline >>> 0;
  if (((current ^ due) & TICK_SIGN_BIT) !== 0) return (due & TICK_SIGN_BIT) !== 0;
  return current >= due;
}

/**
 * Marks which animation slots are due this tick (AnimationFrameStateUpdate): slot n is due every
 * ANIMATION_STAGGER_TICKS * n ticks after its last update, and a due slot records the current tick.
 * @param {{lastUpdateTick: Uint32Array, updateDue: Uint8Array}} state slot state, changed in place
 * @param {number} currentTick the game tick of this frame
 * @returns {void}
 */
export function advanceAnimationSlots(state, currentTick) {
  for (let slot = 0; slot < ANIMATION_SLOT_COUNT; slot++) state.updateDue[slot] = 0;
  for (let slot = 0; slot < ANIMATION_SLOT_COUNT; slot++) {
    const deadline = (state.lastUpdateTick[slot] + slot * ANIMATION_STAGGER_TICKS) >>> 0;
    if (tickAtOrAfter(currentTick, deadline)) {
      state.updateDue[slot] = 1;
      state.lastUpdateTick[slot] = currentTick >>> 0;
    }
  }
}

/**
 * Returns the next frame image of a water tile (CityGround.c DrawNormalTile). An image outside the cycle
 * [base, base + step * 6) stays as it is; inside it, the image steps on and wraps back by the span.
 * @param {number} image current runtime image id of the tile
 * @param {number} base first runtime image of the water variant
 * @param {{step: number, span: number}} cycle WaterCycle.shallow or WaterCycle.deep
 * @returns {number} the image id for this frame
 */
export function nextWaterImage(image, base, cycle) {
  const last = base - 1 + cycle.step * 6;
  if (image < base || image > last) return image;
  let next = image + cycle.step;
  if (next > last) next -= cycle.span;
  return next;
}

/**
 * Advances one building sprite byte (AdvanceSprite in BuildingAnimationOffset.c). A reversible animation runs
 * forward to its last frame, then backward to the first; other animations wrap from the last frame to the first.
 * @param {number} sprite stored sprite byte: frame number, with the reverse bit set while running backward
 * @param {{sprites: number, canReverse: boolean}} animation frame count and reverse flag of the image's record
 * @param {boolean} shouldAdvance whether the animation speed slot is due this tick
 * @returns {number} the sprite byte to store; a not-due sprite keeps its frame without the reverse bit
 */
export function advanceSpriteFrame(sprite, animation, shouldAdvance) {
  if (!shouldAdvance) return sprite & SPRITE_FRAME_MASK;
  const frames = animation.sprites;
  if (!animation.canReverse) {
    const next = sprite + 1;
    return next > frames ? 1 : next;
  }
  let frame = sprite & SPRITE_FRAME_MASK;
  let reverse = (sprite & SPRITE_REVERSE_BIT) !== 0;
  if (!reverse) {
    frame += 1;
    if (frame > frames) {
      frame = frames;
      reverse = true;
    }
  } else {
    frame -= 1;
    if (frame < 1) {
      frame = 1;
      reverse = false;
    }
  }
  return frame | (reverse ? SPRITE_REVERSE_BIT : 0);
}

/**
 * Reads the building type of every record of a saved game's buildings section (the building table is indexed
 * by building id; id 0 is unused and stays 0).
 * @param {{data: Uint8Array} | undefined} section the buildings section, or undefined when the save lacks it
 * @returns {Uint16Array} building type per building id
 */
export function decodeBuildingTypes(section) {
  const types = new Uint16Array(BUILDING_CAPACITY);
  if (!section) return types;
  const count = Math.min(BUILDING_CAPACITY, Math.floor(section.data.byteLength / BUILDING_RECORD_SIZE));
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  for (let id = 0; id < count; id++) {
    types[id] = view.getInt16(id * BUILDING_RECORD_SIZE + BuildingField.buildingType.offset, true);
  }
  return types;
}

/**
 * Lists the animated sprites drawn over a building (DetailAnimation in CityTop.c and BuildingDraw*Animation in
 * BuildingAnimations.c). Each entry names an image group, the image in it is `frame - 1` after the group's first
 * image, and the offset of the sprite from the tile's top-left corner.
 * @param {number} type building type (BuildingType)
 * @param {number} baseImage runtime image id of the building's base image
 * @param {number | null} gateImage runtime id of the first bandstand-gate image, or null when unknown
 * @returns {Array<{group: number, dx: number, dy: number}>} sprites to draw; empty for types without animation
 */
export function animationPlacesFor(type, baseImage, gateImage) {
  switch (type) {
    case BuildingType.Granary:
    case BuildingType.GranaryUp:
      return [{ group: 624, dx: 113, dy: 3 }];
    case BuildingType.StorageYard:
    case BuildingType.StorageYardUp:
      return [{ group: 628, dx: 22, dy: 24 }];
    case BuildingType.GoldMine:
    case BuildingType.GemstoneMine:
    case BuildingType.CopperMine:
      return [{ group: 625, dx: 54, dy: 15 }];
    case BuildingType.StoneQuarry:
    case BuildingType.LimestoneQuarry:
    case BuildingType.GraniteQuarry:
    case BuildingType.SandstoneQuarry:
      return [{ group: 626, dx: 90, dy: 17 }, { group: 627, dx: 40, dy: 20 }];
    case BuildingType.Bandstand:
      return baseImage === gateImage ? [{ group: 586, dx: 52, dy: -3 }] : [{ group: 587, dx: 20, dy: 0 }];
    case BuildingType.Conservatory:
      return [{ group: 587, dx: 82, dy: 14 }];
    case BuildingType.Booth:
      return [{ group: 584, dx: 29, dy: 14 }];
    case BuildingType.Pavilion:
      return [{ group: 583, dx: 64, dy: 0 }];
    case BuildingType.DanceSchool:
      return [{ group: 583, dx: 108, dy: 1 }];
    default:
      return [];
  }
}

/**
 * Building types whose animation DetailAnimation draws in its own branch (group sprites or walker-driven sprites); every
 * other animated building uses the generic branch that draws the base image plus the frame (see #drawAnimation).
 */
const OWN_ANIMATION_BRANCH_TYPES = new Set([
  BuildingType.Granary, BuildingType.GranaryUp, BuildingType.StorageYard, BuildingType.StorageYardUp,
  BuildingType.WaterLift, BuildingType.Dock, BuildingType.DockUp, BuildingType.Shipwright, BuildingType.FishingWharf,
  BuildingType.GoldMine, BuildingType.GemstoneMine, BuildingType.CopperMine, BuildingType.StoneQuarry,
  BuildingType.LimestoneQuarry, BuildingType.GraniteQuarry, BuildingType.SandstoneQuarry, BuildingType.Bandstand,
  BuildingType.Conservatory, BuildingType.Booth, BuildingType.Pavilion, BuildingType.DanceSchool,
]);
/** Footprint codes above this value draw no generic animation (DetailAnimation default branch). */
const MAX_GENERIC_FOOTPRINT = 5;
/** Pixels from the diamond top to the footprint base of a generic animation, and the extra pixels per footprint step. */
const GENERIC_BASE_Y = 30;
const GENERIC_STEP_Y = 15;

/**
 * Returns the position of the generic animation image (DetailAnimation default branch): the base image's sprite offset
 * x, and y from its offset, height and footprint code, relative to the tile's diamond top-left corner.
 * @param {{offsetX: number, offsetY: number, height: number}} record record of the base image
 * @param {number} footprint footprint code of the tile (0 to MAX_GENERIC_FOOTPRINT)
 * @returns {{dx: number, dy: number}} offset from the diamond top-left corner
 */
export function genericAnimationOffset(record, footprint) {
  return { dx: record.offsetX, dy: record.offsetY - record.height + GENERIC_BASE_Y + GENERIC_STEP_Y * footprint };
}

/** Mask of the native focus row (16-bit, even). */
const EVEN_ROW_MASK = 65534;

/** Draws the city of a loaded saved game onto a canvas. */
export class CityRenderer {
  /** Cached native view bounds with the orientation and terrain they were computed for. */
  #boundsKey = null;
  /** Whether the editor view may pass the edge of the map (native extraCameraBounds, Alt+D). */
  wideBounds = false;
  /** Zoom of the view: screen size of a game pixel against the plain view (1). The page sizes the canvas by it. */
  zoom = 1;
  /** Canvas size of the last draw; a new size starts from an empty view. */
  #drawnSize = { width: 0, height: 0 };
  /**
   * Native view size in cells for the canvas, as CityViewSetViewport sets it: the view is widthTiles columns of
   * (tile width + 2 = two half widths) pixels and heightTiles rows of half a tile height below the top bar, so the 838 x 768 view
   * beside the sidebar gives 14 by 50 and a larger or smaller canvas gives the whole cells that fit. The clamp uses it.
   * @returns {{widthTiles: number, heightTiles: number}} view size in cells
   */
  get viewport() {
    const { width, height } = this.#size();
    return this.#cellsOf(width, height, this.viewTop);
  }

  /**
   * Canvas pixels above the native view: the top bar keeps its screen size, so a zoomed view has fewer or more under it.
   * @returns {number} height in game pixels
   */
  get viewTop() {
    return VIEW_TOP / this.zoom;
  }

  /**
   * Whole native cells of a canvas size.
   * @param {number} width canvas width in pixels
   * @param {number} height canvas height in pixels
   * @param {number} viewTop canvas pixels above the view
   * @returns {{widthTiles: number, heightTiles: number}} view size in cells
   */
  #cellsOf(width, height, viewTop) {
    return {
      widthTiles: Math.max(1, Math.floor((width + 2) / (TILE_HALF_WIDTH * 2))),
      heightTiles: Math.max(1, Math.floor((height - viewTop) / TILE_HALF_HEIGHT) + 1),
    };
  }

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
    /** Image tags of the loaded libraries, used to find the first image of a native image group. */
    this.imageTags = context.imageTags ?? [];
    /** Called with no arguments when a sprite finishes loading, so the owner can draw again. */
    this.onImageReady = null;
    /** Optional hook `(ctx, renderer) => void` that draws walkers after the buildings. */
    this.walkerPass = null;
    /** Optional hook `(ctx, renderer, gridIndex) => void` that draws the walkers of one tile inside the row passes. */
    this.tileWalkers = null;
    /** Optional hook `(ctx, renderer, gridIndex) => void` that draws the raised walkers of a tile again over the city. */
    this.highWalkers = null;
    /** Debug drawing over every frame (js/render/debugOverlay.js), or null. */
    this.debugPass = null;
    /**
     * Optional hook `(renderer, gridOffset) => imageId | parts | null` (overlays.js overlayTileImage, bound to the active
     * overlay and city state by the owner). A returned image replaces the ground tile; null draws the tile's own picture
     * without tint, water cycle or cleared land. Unset, the normal ground is drawn.
     */
    this.overlayTile = null;
    /** Whether the overlay hook also sees tiles without the draw bit (the desirability overlay does). */
    this.overlayAllTiles = false;
    /**
     * Optional hook `(renderer, gridOffset, x, y) => void` that draws the top or the column of a tile (overlays.js
     * drawOverlayTopTile). When set, the top pass is the overlay one (native CityDrawOverlayTop): the walkers of a row
     * first, then its tops, then the animations of shown buildings. The cliff overlay leaves it unset, because the native
     * draws the normal top pass over the cliff ground, without the cliff tiles.
     */
    this.overlayTop = null;
    /** Optional hook `(gridOffset) => boolean` telling whether the overlay shows the building of a tile (its animation is drawn). */
    this.overlayShown = null;
    /**
     * Optional hook `(gridOffset) => boolean` telling whether something tall stands on a tile (occlusion.js), so the clear
     * tiles below it draw their top layer with the ground.
     */
    this.occludes = null;
    /**
     * Walker record drawn alone while its picture is taken for the walker window, or null (native actor selection of
     * WalkerDraw.c), and the top-left corner its figure was drawn at.
     */
    this.selectedWalker = null;
    this.selectedCorner = null;
    /** Optional hook `(column) => boolean`: true for a projection column the river of blood has passed (sim/mapSweep.js). */
    this.sweepPassed = null;
    /**
     * Optional hook `(renderer, gridOffset) => pixels` giving the upward lift of a building top (monumentStages.js
     * monumentLiftAt for pyramid parts under construction). Unset or 0, the top is drawn in place.
     */
    this.monumentLift = null;
    /**
     * Optional hook `(renderer, gridOffset, originX, originY) => void` that draws the monument stages of a building
     * after its top (monumentDraw.js drawMonumentStages). The origin is the top-left corner of the building's diamond.
     * Called once per building, on its drawing tile only. Unset, nothing extra is drawn.
     */
    this.monumentDraw = null;
    /** Optional farm crop hook (renderer, index, x, y): x and y are the footprint position of a farm (MapDrawFarm). */
    this.farmDraw = null;
    /**
     * Optional hook `(renderer, index, x, y) => boolean` that draws the pyramid part on a base tile whole (render/pyramidDraw.js,
     * native PyramidDrawPart) and returns true; false leaves the tile to the ordinary draw. The origin is the diamond's top-left corner.
     */
    this.pyramidPart = null;
    /**
     * Optional hook `(renderer, gridOffset) => number` returning the tint (RGB565) of the building on a tile: the native
     * demolition marker sets 63587 while the building is drawn (CityGround, CityTop). Zero draws the plain picture.
     */
    this.demolitionTint = null;
    /** Optional hook `(renderer, building) => void` that draws the annex of an upgraded gatehouse (gatehouseAnnex.js). */
    this.gatehouseAnnex = null;
    /** Tint (RGB565) the draws of the current tile apply to their pictures (native ImageDraw tint word); 0 for none. */
    this.tint = 0;
    /** Food list of the frame for the granary piles, read once per frame from animationSource.foods. */
    this.foodList = null;
    this.images = null;
    this.tileDirection = null;
    this.buildingIds = null;
    this.footprints = null;
    this.terrain = null;
    this.edges = null;
    /** Quarter turn of the view, 0 to 3 (Orientation); the native orientation is the orientation getter. */
    this.viewTurn = 0;
    this.camera = { x: MAP_SIDE / 2, y: MAP_SIDE / 2 };
    this.bitmaps = new Map();
    /** Images of named sprite libraries loaded on demand (see drawLibraryImage). */
    this.libraryImages = new Map();
    this.disposed = false;
    /** Slot state of the animation frame (see advanceAnimation). */
    this.animation = { lastUpdateTick: new Uint32Array(ANIMATION_SLOT_COUNT), updateDue: new Uint8Array(ANIMATION_SLOT_COUNT) };
    /** Tick used when advanceAnimation is called without one. */
    this.frameTick = 0;
    /** Clock reading of the previous advanceFrame call (null before the first). */
    this.lastFrameMs = null;
    /** Set by a simulation tick; the next advanceFrame re-reads the building gating. */
    this.gatingDirty = false;
    /** Clock of the water cycle: the reading of its last step (native lastAnimationTick of CityRender). */
    this.water = { lastStepMs: 0 };
    /** Set by advanceFrame when the water clock is due; the next draw() moves the water tiles in view on and clears it. */
    this.waterDue = false;
    /** Animation frame byte of every tile (AdvanceSprite's `c->sprites`); 0 until the first advance. */
    this.spriteFrames = new Uint8Array(CELL_COUNT);
    /** Frame number that BuildingAnimationOffset returned for every tile at the last frame advance (0: no animation). */
    this.animationFrames = new Uint8Array(CELL_COUNT);
    /**
     * Optional owner hooks for the animation gating of buildings (see buildingAnimationOffset.js): `{buildings,
     * laborers(type), isFloodplainFarm(id), housesWaterInRadius(id, radius), isPalace(id), mainBuilding(id)}`. Unset,
     * every animated tile advances when its speed slot is due.
     */
    this.animationSource = null;
    /** Building type per building id, from the buildings section of the save. */
    this.buildingTypes = new Uint16Array(BUILDING_CAPACITY);
    /** Animation record per runtime image id: undefined while loading, null when the image is missing. */
    this.records = new Map();
  }

  /**
   * Without a tick: notes that simulation ticks ran, so the next animation frame reads the building gating (workers,
   * stock) again. With a clock reading: runs one animation frame on it (native AnimationFrameStateUpdate and the sprite
   * pass); building sprite frames advance on the slot of their speed id. The water does not step here: it follows the
   * millisecond clock of advanceFrame, whatever the game speed.
   * @param {number} [tick] clock reading of the animation frame; omitted after simulation ticks
   * @returns {void}
   */
  advanceAnimation(tick) {
    if (tick === undefined) {
      // Simulation tick: the building gating (workers, stock) is re-read on the next animation frame.
      this.gatingDirty = true;
      return;
    }
    advanceAnimationSlots(this.animation, tick >>> 0);
    this.#advanceSprites();
  }

  /**
   * Advances the building animations and the water by real time (GameFrameLive: AnimationFrameStateUpdate with the
   * millisecond clock on every frame; CityRender: the water step), independent of the game speed. Call it once per
   * browser frame. Several draw() calls between two water steps show the same water frame.
   * @param {number} nowMs clock reading in milliseconds (performance.now)
   * @returns {boolean} true when a building or water frame may have changed and the view needs a redraw
   */
  advanceFrame(nowMs) {
    const now = Math.floor(nowMs) >>> 0;
    const counts = countSlotDue(this.animation, this.lastFrameMs, now);
    if (waterStepDue(this.water, this.lastFrameMs, now)) this.waterDue = true;
    this.lastFrameMs = now;
    const passes = Math.max(passesFor(counts), this.gatingDirty ? 1 : 0);
    this.gatingDirty = false;
    for (let pass = 0; pass < passes; pass++) {
      for (let slot = 0; slot < ANIMATION_SLOT_COUNT; slot++) this.animation.updateDue[slot] = counts[slot] > pass ? 1 : 0;
      this.#advanceSprites();
    }
    return passes > 0 || this.waterDue;
  }

  /**
   * Decodes the grids this renderer needs from a parsed saved game or scenario.
   * @param {{sections: Object<string, {data: Uint8Array}>}} parsed result of parseSaveGame or parseScenarioFile
   * @returns {Promise<void>} resolves once the grids are ready to draw
   */
  async load(parsed) {
    const s = parsed.sections;
    this.images = readGrid(s.images, BYTES_PER_U32, false);
    // Bridge piece per tile (native tileDirection, saved as buildingDamage); 1 to 15 are bridge pieces.
    this.tileDirection = readGrid(s.buildingDamage, BYTES_PER_U8, false);
    this.buildingIds = readGrid(s.buildingIds, BYTES_PER_U16, true);
    this.footprints = readGrid(s.footprints, BYTES_PER_U8, false);
    this.terrain = readGrid(s.terrain, BYTES_PER_U32, false);
    this.edges = readGrid(s.edges, BYTES_PER_U8, false);
    // Building type that burned or fell on a tile (native oldTypes view of the buildingTypes chunk), shown by the debug grid.
    this.oldTypes = s.buildingTypes ? readGrid(s.buildingTypes, BYTES_PER_U8, false) : new Uint8Array(CELL_COUNT);
    // Canal water byte per tile (native canalWater); zero in saves without it, until the water lifts wet the canals.
    this.canalWater = readGrid(s.canalWater, BYTES_PER_U8, false);
    // Per-tile random bytes the fire and house steps read; absent in scenarios.
    this.random = s.random ? readGrid(s.random, BYTES_PER_U8, false) : new Uint8Array(this.terrain.length);
    // Per-tile meadow value and fertility the meadow surface pass reads (rotation redraw).
    this.meadow = readGrid(s.meadow, BYTES_PER_U8, false);
    this.fertility = readGrid(s.fertility, BYTES_PER_U8, false);
    // Packed service visit counts per tile, ten 3-bit channels, that thin out crowded crossings (native serviceVisits chunk).
    this.serviceVisits = readGrid(s.serviceVisits, BYTES_PER_U32, false);
    // Signed damage value of the wall tiles that architects lower (native heat chunk, the wallValues grid).
    this.heat = readGrid(s.heat, BYTES_PER_U16, true);
    // Terrain elevation level per tile, which raises the desirability of the buildings on it (native elevation chunk).
    this.elevation = s.elevation ? readGrid(s.elevation, BYTES_PER_U8, false) : new Uint8Array(CELL_COUNT);
    // Signed desirability per tile that the desirability overlay shades (native desirability chunk).
    this.desirability = new Int8Array(readGrid(s.desirability, BYTES_PER_U8, false).buffer);
    // Per-tile variation tag the tree pass reads (255 when the tile has no tag).
    this.variation = s.variation ? readGrid(s.variation, BYTES_PER_U8, false) : new Uint8Array(CELL_COUNT).fill(255);
    // The save holds the native city orientation (0, 2, 4 or 6); the view keeps its quarter turn.
    this.viewTurn = Math.trunc(readSingleU32(s.cityOrientation, 0) / 2);
    // The native keeps the animation frame of a building tile and the bridge piece of a water tile in one saved grid, so a
    // loaded building goes on from its saved frame.
    this.spriteFrames = this.tileDirection;
    this.animationFrames = new Uint8Array(CELL_COUNT);
    this.buildingTypes = decodeBuildingTypes(s.buildings);
    // The saved cell is placed once the canvas has its real size (see #applySavedCamera).
    this.pendingCell = { row: readSingleU32(s.cameraY, 0), column: readSingleU32(s.cameraX, 0) };
  }

  /**
   * Applies the saved view when the canvas has its final size. The saved cell is placed from the canvas
   * size, and at load the canvas still has its default size, so the camera is set on the first draw or lookup.
   * @returns {void}
   */
  #applySavedCamera() {
    if (!this.pendingCell) return;
    // The saved corner stays in force until the camera is moved, so a canvas resize keeps the saved view.
    this.camera = this.#clampedCamera(this.#savedCamera(this.pendingCell.row, this.pendingCell.column));
  }

  /**
   * Converts the saved view to a camera. The saved cameraY and cameraX are the projected cell of the view's
   * top-left cell (rows and columns of the native projection, not map tiles). That cell is placed at the
   * top-left corner of the canvas, as the native pass starts its rows and columns there. The row is rounded down to an even
   * one, as the native CityViewCheckCameraBoundaries does.
   * @param {number} cellRow saved cameraY (projected row)
   * @param {number} cellColumn saved cameraX (projected column)
   * @returns {{x: number, y: number}} camera in map tiles, the map centre when the cell is not on the map
   */
  #savedCamera(cellRow, cellColumn) {
    const { width, height } = this.#size();
    return cameraForCorner(cellRow & EVEN_ROW_MASK, cellColumn, this.viewTurn, width, height, this.viewTop);
  }

  /**
   * Moves the camera to a map tile; the tile at the canvas centre.
   * @param {number} x map column (fractions allowed)
   * @param {number} y map row (fractions allowed)
   * @returns {void}
   */
  setCamera(x, y) {
    this.pendingCell = null;
    this.camera = this.#clampedCamera({ x, y });
  }

  /**
   * Focuses the view on a map tile the way the native CityViewFocusTile does: the view's top-left cell is the tile's projected
   * cell less half the view size (the row rounded down to an even number), then the camera bounds apply.
   * @param {number} x map column of the tile
   * @param {number} y map row of the tile
   * @returns {void}
   */
  focusTile(x, y) {
    const cell = projectedCell(x, y, this.viewTurn);
    const { widthTiles, heightTiles } = this.viewport;
    const row = (cell.row - Math.trunc(heightTiles / 2)) & EVEN_ROW_MASK;
    const column = cell.column - Math.trunc(widthTiles / 2);
    this.pendingCell = null;
    this.camera = this.#clampedCamera(this.#savedCamera(row, column));
  }

  /**
   * Scrolls the view by pixels, like window.scrollBy: a positive dx shows the part right of the view. The view
   * stops at the map edge, as the native camera boundaries do.
   * @param {number} dx horizontal scroll in pixels
   * @param {number} dy vertical scroll in pixels
   * @returns {void}
   */
  scrollBy(dx, dy) {
    this.pendingCell = null;
    const move = scrollToTiles(dx, dy, this.viewTurn);
    this.camera = this.#clampedCamera({ x: this.camera.x + move.x, y: this.camera.y + move.y });
  }

  /**
   * Largest view that still fits inside the native view bounds, so a zoomed-out view never passes the map edge. It is
   * the inverse of `viewport`: the columns and rows between the limits, in pixels, without the rows under the top bar.
   * @returns {{width: number, height: number, top: number} | null} size in game pixels and the height of the top bar in
   *   pixels of the plain view, or null before the terrain is known
   */
  get largestView() {
    if (!this.terrain) return null;
    const bounds = this.#viewBounds();
    return {
      width: (bounds.maxColumn - bounds.minColumn) * TILE_HALF_WIDTH * 2 - 2,
      height: (((bounds.maxRow - bounds.minRow) & ~1) - 3) * TILE_HALF_HEIGHT,
      top: VIEW_TOP,
    };
  }

  /**
   * Top-left cell of the view that the camera chunks of a file keep (whole column, even row). A file knows no zoom, so a
   * zoomed view gives the corner of the plain view about the same centre.
   * @returns {{row: number, column: number}} the cell
   */
  get savedViewCell() {
    if (this.pendingCell && this.zoom === 1) return this.pendingCell;
    const width = Math.round(this.canvas.width * this.zoom);
    const height = Math.round(this.canvas.height * this.zoom);
    let camera = this.camera;
    if (this.zoom !== 1 && this.terrain) {
      camera = clampCamera(camera, this.viewTurn, this.#viewBounds(), width, height, this.#cellsOf(width, height, VIEW_TOP));
    }
    const corner = cornerCell(camera, this.viewTurn, width, height);
    return { row: Math.floor(corner.row) & EVEN_ROW_MASK, column: Math.floor(corner.column) };
  }

  /**
   * Limits a camera to the native view bounds for the current orientation, canvas size and terrain.
   * @param {{x: number, y: number}} camera camera tile (fractions allowed)
   * @returns {{x: number, y: number}} the camera, moved back inside the map edge when needed
   */
  #clampedCamera(camera) {
    if (!this.terrain) return camera;
    const { width, height } = this.#size();
    return clampCamera(camera, this.viewTurn, this.#viewBounds(), width, height, this.viewport, this.viewTop);
  }

  /**
   * Ends a touch gesture: puts the camera on the native cell grid (whole column, even row) inside the limits.
   * The caller redraws.
   * @returns {void}
   */
  settleView() {
    if (!this.terrain) return;
    this.pendingCell = null;
    const { width, height } = this.#size();
    this.camera = settleCamera(this.camera, this.viewTurn, this.#viewBounds(), width, height, this.viewport, this.viewTop);
  }

  /**
   * Native view bounds of the loaded city, computed once per orientation and terrain.
   * @returns {{minRow: number, maxRow: number, minColumn: number, maxColumn: number}} limits of the camera cells
   */
  #viewBounds() {
    const key = this.#boundsKey;
    if (!key || key.orientation !== this.viewTurn || key.terrain !== this.terrain) {
      this.#boundsKey = {
        orientation: this.viewTurn,
        terrain: this.terrain,
        bounds: viewBounds(this.viewTurn, terrainOnMap(this.terrain)),
      };
    }
    return this.wideBounds ? widenedBounds(this.#boundsKey.bounds) : this.#boundsKey.bounds;
  }

  /**
   * Native city orientation of the view (cityOrientation: 0 top, 2 right, 4 bottom, 6 left), the unit of the map passes
   * that read grids.orientation; the drawing code uses the quarter turn viewTurn.
   * @returns {number} the orientation, viewTurn times two
   */
  get orientation() {
    return this.viewTurn * 2;
  }

  /**
   * Turns the city view by quarter turns (CityViewRotateRight, CityViewRotateLeft). The camera keeps its map
   * tile, so the centre stays on the same place. The caller redraws.
   * @param {number} quarterTurns 1 turns the view right (clockwise), -1 left (counter-clockwise)
   * @returns {void}
   */
  rotateView(quarterTurns) {
    this.viewTurn = (((this.viewTurn + quarterTurns) % 4) + 4) % 4;
  }

  /**
   * Turns the view a quarter and keeps the tile at the view centre there (native RotateView of CityViewRotateLeft and
   * CityViewRotateRight): the centre cell of the view (top-left cell plus half the view in tiles) names a map tile,
   * and after the turn the top-left cell is that tile's new cell less half the view, one column further for a left turn
   * and two rows lower for a right turn when the new view is top or bottom. A centre off the map keeps the cell.
   * @param {boolean} left true turns left (native orientation + 2), false turns right (orientation - 2)
   * @returns {void}
   */
  rotateKeepingCentre(left) {
    const { width, height } = this.#size();
    let cell = this.pendingCell;
    if (!cell) {
      const corner = cornerCell(this.camera, this.viewTurn, width, height, this.viewTop);
      cell = { row: Math.floor(corner.row) & EVEN_ROW_MASK, column: Math.floor(corner.column) };
    }
    const { widthTiles, heightTiles } = this.viewport;
    const centre = tileFromProjectedCell(cell.row + Math.trunc(heightTiles / 2), cell.column + Math.trunc(widthTiles / 2), this.viewTurn);
    this.rotateView(left ? 1 : -1);
    let row = cell.row;
    let column = cell.column;
    if (centre) {
      const turned = projectedCell(centre.x, centre.y, this.viewTurn);
      row = turned.row - Math.trunc(heightTiles / 2);
      column = turned.column - Math.trunc(widthTiles / 2);
      const upright = this.viewTurn === Orientation.top || this.viewTurn === Orientation.bottom;
      if (upright && left) column += 1;
      if (upright && !left) row += 2;
    }
    this.pendingCell = { row, column };
    this.camera = this.#clampedCamera(this.#savedCamera(row, column));
  }

  /**
   * Keeps the view cell of a turn inside the limits of the turned map and on an even row (native
   * CityViewCheckCameraBoundaries, which ends every rotation once the map is rebuilt): left and top first, then right and
   * bottom, then the row mask. The caller redraws.
   * @returns {void}
   */
  checkCameraBoundaries() {
    const cell = this.pendingCell;
    if (!cell || !this.terrain) return;
    const bounds = this.#viewBounds();
    const { widthTiles, heightTiles } = this.viewport;
    let { row, column } = cell;
    if (column < bounds.minColumn) column = bounds.minColumn;
    if (row < bounds.minRow) row = bounds.minRow;
    if (column + widthTiles > bounds.maxColumn) column = bounds.maxColumn - widthTiles;
    if (row + heightTiles > bounds.maxRow) row = bounds.maxRow - heightTiles;
    row &= EVEN_ROW_MASK;
    this.pendingCell = { row, column };
    this.camera = this.#clampedCamera(this.#savedCamera(row, column));
  }

  /**
   * Turns the city view back to north up (the Orientation top), as CityRotateCommand does for the middle part
   * of the compass. The caller redraws.
   * @returns {void}
   */
  faceNorth() {
    this.viewTurn = Orientation.top;
  }

  /**
   * Draws the ground, then the buildings, then the walkers hook. Sprites not yet decoded are requested and
   * drawn on a later call (see `onImageReady`).
   * @returns {void}
   */
  draw() {
    if (this.disposed || !this.images) return;
    this.#applySavedCamera();
    this.camera = this.#clampedCamera(this.camera);
    const { width, height } = this.#size();
    if (this.#drawnSize.width !== width || this.#drawnSize.height !== height) {
      this.#drawnSize = { width, height };
      this.ctx.fillStyle = EMPTY_GROUND_COLOUR;
      this.ctx.fillRect(0, 0, width, height);
    }
    const advance = this.waterDue;
    this.waterDue = false;
    this.foodList = null;
    this.#drawPass(width, height, PassKind.ground, advance);
    this.#drawPass(width, height, PassKind.top, false);
    // Native frame order: the placement ghost (drawn by the walker pass hook) comes before the raised walkers.
    if (this.walkerPass) this.walkerPass(this.ctx, this);
    this.#drawHighWalkers(width, height);
    // The debug view: the grid values of the city drawing and the panels of the foreground.
    if (this.debugPass) this.debugPass(this.ctx, this);
  }

  /**
   * Visits the map tiles in view with the top-left pixel of their diamond picture (the scan of native CityDrawGridValues).
   * @param {function(number, number, number): void} visit called with the grid offset, x and y
   * @returns {void}
   */
  visitVisibleTiles(visit) {
    const { width, height } = this.#size();
    const cam = rotateTile(this.camera.x, this.camera.y, this.viewTurn);
    const range = visibleDiagonalRange(width, height);
    for (let sum = range.minSum; sum <= range.maxSum; sum++) {
      for (let diff = range.minDiff; diff <= range.maxDiff; diff++) {
        if (((sum + diff) & 1) !== 0) continue;
        const tile = unrotateTile(Math.round(cam.a) + (sum + diff) / 2, Math.round(cam.b) + (sum - diff) / 2, this.viewTurn);
        if (!insideMap(tile.x, tile.y)) continue;
        const { sx, sy } = this.tileCentre(tile.x, tile.y);
        visit(gridIndex(tile.x, tile.y), Math.round(sx - DIAMOND_LEFT), Math.round(sy - DIAMOND_TOP));
      }
    }
  }

  /**
   * Grid offset of a map tile.
   * @param {number} x map column
   * @param {number} y map row
   * @returns {number} the offset into the city grids
   */
  gridIndexOf(x, y) {
    return gridIndex(x, y);
  }

  /**
   * Height of the map canvas in game pixels, the height of the native screen.
   * @returns {number} height in pixels
   */
  screenHeight() {
    return this.#size().height;
  }

  /**
   * Finds the map tile under a backing-store pixel.
   * @param {number} px x in backing-store (game) pixels
   * @param {number} py y in backing-store (game) pixels
   * @returns {{x: number, y: number} | null} the tile, or null outside the city grid or before load()
   */
  tileAt(px, py) {
    if (!this.images) return null;
    this.#applySavedCamera();
    const { width, height } = this.#size();
    return screenToTile(px, py, width, height, this.camera, this.viewTurn);
  }

  /**
   * Returns the canvas position of a tile's diamond centre.
   * @param {number} x map column
   * @param {number} y map row
   * @returns {{sx: number, sy: number}} centre in backing-store pixels (may lie off the canvas)
   */
  tileCentre(x, y) {
    this.#applySavedCamera();
    const { width, height } = this.#size();
    return tileCentre(x, y, width, height, this.camera, this.viewTurn);
  }

  /**
   * Runtime image id of the first image of a native image group, or null while the group is not loaded.
   * @param {number} group native image group (tag)
   * @returns {number | null} runtime image id
   */
  groupRuntimeId(group) {
    return this.#groupRuntimeId(group);
  }

  /**
   * Drops the decoded pictures and records of a range of runtime image ids, after a sprite library slot took another
   * library (native SpriteLibraryLoadFile into a fixed slot).
   * @param {number} first first runtime image id of the slot
   * @param {number} last last runtime image id of the slot
   * @returns {void}
   */
  invalidateImages(first, last) {
    for (const [key, entry] of this.bitmaps) {
      const id = Number(key.slice(0, key.indexOf(":")));
      if (id < first || id > last) continue;
      entry.bitmap?.close?.();
      this.bitmaps.delete(key);
    }
    for (const id of this.records.keys()) {
      if (id >= first && id <= last) this.records.delete(id);
    }
    this.onImageReady?.();
  }

  /**
   * Height in pixels of a runtime image, or 0 while it is not loaded.
   * @param {number} imageId runtime image id
   * @returns {number} height in pixels
   */
  imageHeight(imageId) {
    return this.#bitmap(imageId, SG3_LAYER.full)?.height ?? 0;
  }

  /**
   * Draws a runtime image with its origin at (x, y) in backing-store pixels, as the native ImageDraw does: the
   * image's own sprite offset is taken off. Nothing is drawn while the image is not loaded.
   * @param {number} imageId runtime image id
   * @param {number} x origin x in backing-store pixels
   * @param {number} y origin y in backing-store pixels
   * @returns {void}
   */
  drawRuntimeImage(imageId, x, y) {
    const record = this.#record(imageId);
    const bitmap = this.#bitmap(imageId, SG3_LAYER.full);
    if (!record || !bitmap) return;
    this.ctx.drawImage(bitmap, Math.round(x - record.offsetX), Math.round(y - record.offsetY));
  }

  /**
   * Draws a plain picture the way ImageDraw places it: its top left at (x, y), with no sprite offset. Honours the
   * current tint.
   * @param {number} imageId runtime image id of a plain picture
   * @param {number} x left in backing-store pixels
   * @param {number} y top in backing-store pixels
   * @returns {void}
   */
  drawPlainImage(imageId, x, y) {
    const bitmap = this.#bitmap(imageId, SG3_LAYER.full);
    if (!bitmap) return;
    this.ctx.drawImage(bitmap, Math.round(x), Math.round(y));
  }

  /**
   * Draws an isometric footprint picture the way ImageDraw places it: (x, y) is the top left of the picture's top tile,
   * its bottom rows hold the footprint (the placement of the images grid, FootprintPosition). Honours the current tint.
   * @param {number} imageId runtime image id of a footprint picture
   * @param {number} x left of the top tile in backing-store pixels
   * @param {number} y top of the top tile in backing-store pixels
   * @returns {void}
   */
  drawFootprintImage(imageId, x, y) {
    const bitmap = this.#bitmap(imageId, SG3_LAYER.full);
    if (!bitmap) return;
    const tiles = footprintTiles(bitmap.width);
    this.#drawFootprintBitmap(bitmap, Math.round(x - (tiles - 1) * (TILE_STEP / 2)), Math.round(y - (bitmap.height - tiles * DIAMOND_ROWS)));
  }

  /**
   * Draws a picture whose bottom rows hold a footprint, then repeats the pixels the native blit draws from the wrong
   * place in a diamond that the left edge of the view crops (croppedDiamond.js).
   * @param {ImageBitmap} bitmap decoded picture with its footprint (the whole picture or its body layer)
   * @param {number} left canvas column of the picture
   * @param {number} top canvas row of the picture
   * @returns {void}
   */
  #drawFootprintBitmap(bitmap, left, top) {
    this.ctx.drawImage(bitmap, left, top);
    for (const run of croppedDiamondRepeats(bitmap.width, bitmap.height, left)) {
      this.ctx.drawImage(bitmap, run.fromX, run.y, run.width, 1, left + run.toX, top + run.y, run.width, 1);
    }
  }

  /**
   * Draws one layer of an isometric picture at a raw origin, the way ImageDraw (body layer) and ImageDrawIsometricTop (top layer)
   * place it without any footprint shift: (x, y) is the top left of the picture's top tile.
   * @param {number} imageId runtime image id
   * @param {number} x left of the top tile in backing-store pixels
   * @param {number} y top of the top tile in backing-store pixels
   * @param {string} layer SG3_LAYER.body or SG3_LAYER.top
   * @returns {void}
   */
  drawIsometricLayer(imageId, x, y, layer) {
    const bitmap = this.#bitmap(imageId, layer);
    if (!bitmap) return;
    const tiles = footprintTiles(bitmap.width);
    const left = Math.round(x - (tiles - 1) * (TILE_STEP / 2));
    const top = Math.round(y - (bitmap.height - tiles * DIAMOND_ROWS));
    if (layer === SG3_LAYER.top) this.ctx.drawImage(bitmap, left, top);
    else this.#drawFootprintBitmap(bitmap, left, top);
  }

  /**
   * Draws the image of a named sprite library (a Data .sg3 file that the game loads on demand, such as the mausoleum
   * block libraries) with its origin at (x, y), as drawRuntimeImage does. The image is the first group's first image
   * less the variant (native SpriteLibraryLoadFile result of MausoleumQueryImage). Nothing is drawn until the image is
   * decoded; onImageReady is called then.
   * @param {string} library sprite library name
   * @param {number} variant 0 or 1, subtracted from the group's first image index
   * @param {number} x origin x in backing-store pixels
   * @param {number} y origin y in backing-store pixels
   * @returns {void}
   */
  drawLibraryImage(library, variant, x, y) {
    const key = `${library}#${variant}`;
    let entry = this.libraryImages.get(key);
    if (!entry) {
      entry = { state: ImageState.loading, bitmap: null, offsetX: 0, offsetY: 0 };
      this.libraryImages.set(key, entry);
      this.sprites.library(library).then((sg3) => {
        const index = (sg3.groups[0]?.firstImage ?? Number.NaN) - variant;
        const animation = sg3.images[index]?.animation;
        if (!animation) throw new RangeError(`${library} has no image ${index}`);
        entry.offsetX = animation.offsetX;
        entry.offsetY = animation.offsetY;
        return this.sprites.bitmap(library, index, SG3_LAYER.full);
      }).then((bitmap) => {
        if (!bitmap) {
          entry.state = ImageState.failed;
          return;
        }
        if (this.disposed) return bitmap.close?.();
        entry.bitmap = bitmap;
        entry.state = ImageState.ready;
        this.onImageReady?.();
      }, () => {
        entry.state = ImageState.failed;
      });
    }
    if (entry.state !== ImageState.ready) return;
    this.ctx.drawImage(entry.bitmap, Math.round(x - entry.offsetX), Math.round(y - entry.offsetY));
  }

  /**
   * Sprite offset of a runtime image (the amount ImageDraw takes off its origin), zero while it is not loaded.
   * @param {number} imageId runtime image id
   * @returns {{x: number, y: number}} the offset in pixels
   */
  spriteOffsetOf(imageId) {
    const record = this.#record(imageId);
    return record ? { x: record.offsetX, y: record.offsetY } : { x: 0, y: 0 };
  }

  /**
   * Returns the four canvas corners as fractional map tiles, for outlining the view on the minimap.
   * @returns {Array<{x: number, y: number}>} corners in top-left, top-right, bottom-right, bottom-left order
   */
  visibleQuad() {
    const { width, height } = this.#size();
    const cam = rotateTile(this.camera.x, this.camera.y, this.viewTurn);
    const corners = [[0, 0], [width, 0], [width, height], [0, height]];
    return corners.map(([px, py]) => {
      const p = isoPoint(px - width / 2, py - height / 2, cam.a, cam.b);
      return unrotateTile(p.a, p.b, this.viewTurn);
    });
  }

  /**
   * Loads the library record of a runtime image (frame count, speed, sprite offset) and waits for it.
   * @param {number} imageId runtime image id
   * @returns {Promise<{sprites: number, speed: number, canReverse: boolean, offsetX: number, offsetY: number, height: number} | null>} the record
   */
  async #loadedRecord(imageId) {
    if (!this.records.has(imageId) || this.records.get(imageId) === undefined) {
      const location = locateRuntimeImage(this.runtimeImages, imageId);
      const sg3 = location ? await this.sprites.library(location.library) : null;
      const image = sg3?.images[location.imageIndex];
      this.records.set(imageId, image ? { ...image.animation, height: image.height } : null);
    }
    return this.records.get(imageId);
  }

  /**
   * Decodes every picture the loaded city draws before the view is shown, as the native loading step holds all of its
   * graphics in memory: the ground and top pictures of each tile image, the frames of animated buildings and their
   * sprite groups, the detail sprites of the buildings, and every frame of the water cycles. Nothing pops in later.
   * @returns {Promise<void>} resolves when all pictures are decoded
   */
  async preload() {
    const wanted = new Map();
    /** Adds one picture to the wanted set. */
    const want = (imageId, layer) => {
      if (imageId > 0 && imageId < INVALID_TILE_BIAS) wanted.set(`${imageId}:${layer}`, [imageId, layer]);
    };
    const distinct = new Set(this.images);
    const gate = this.#groupRuntimeId(BANDSTAND_GATE_SOURCE_GROUP);
    for (const id of distinct) {
      if (id >= INVALID_TILE_BIAS) {
        want(id - INVALID_TILE_BIAS, SG3_LAYER.full);
        continue;
      }
      want(id, SG3_LAYER.body);
      want(id, SG3_LAYER.top);
    }
    want(this.#groupRuntimeId(MAP_EDGE_GROUP) ?? 0, SG3_LAYER.full);
    const water = [[GroundGroup.riverbank, WaterCycle.shallow], [GroundGroup.deepWater, WaterCycle.deep]];
    if (this.sweepPassed) water.push([GroundGroup.deepWaterBlood, WaterCycle.deep]);
    for (const [group, cycle] of water) {
      const base = this.#groupRuntimeId(group);
      if (base !== null) for (let image = base; image < base + cycle.span; image++) want(image, SG3_LAYER.body);
    }
    const records = await Promise.all([...distinct].filter((id) => id > 0 && id < INVALID_TILE_BIAS).map(async (id) => [id, await this.#loadedRecord(id)]));
    const frames = new Map(records.filter(([, record]) => record && record.sprites > 0).map(([id, record]) => [id, record.sprites]));
    for (const [id, count] of frames) for (let frame = 1; frame <= count; frame++) want(id + frame, SG3_LAYER.full);
    for (let index = 0; index < CELL_COUNT; index++) {
      const buildingId = this.buildingIds[index];
      if (buildingId <= 0) continue;
      const building = this.animationSource?.buildings?.[buildingId];
      const type = building?.buildingType ?? this.buildingTypes[buildingId];
      const count = frames.get(this.images[index]) ?? 0;
      const animated = count > 0;
      for (const place of animationPlacesFor(type, this.images[index], gate)) {
        const first = this.#groupRuntimeId(place.group);
        for (let frame = 0; first !== null && frame < count; frame++) want(first + frame, SG3_LAYER.full);
      }
      const sprites = storageYardTopSprites(type).slice();
      if (building) sprites.push(...topSprites(type, building, animated), ...stockSprites(type, building, this.viewTurn));
      for (const sprite of sprites) {
        const first = this.#groupRuntimeId(sprite.group);
        if (first !== null) want(first + sprite.index, SG3_LAYER.full);
      }
    }
    const pictures = [...wanted.values()];
    const batch = 24;
    for (let at = 0; at < pictures.length && !this.disposed; at += batch) {
      await Promise.all(pictures.slice(at, at + batch).map(([imageId, layer]) => {
        this.#bitmap(imageId, layer);
        return this.bitmaps.get(`${imageId}:${layer}`)?.ready ?? null;
      }));
      await Promise.all(pictures.slice(at, at + batch).map(([imageId]) => this.#loadedRecord(imageId)));
    }
  }

  /**
   * Releases decoded sprites and grids. The renderer must not be used afterwards.
   * @returns {void}
   */
  dispose() {
    for (const entry of this.bitmaps.values()) entry.bitmap?.close?.();
    this.bitmaps.clear();
    for (const entry of this.libraryImages.values()) entry.bitmap?.close?.();
    this.libraryImages.clear();
    this.images = null;
    this.buildingIds = null;
    this.footprints = null;
    this.terrain = null;
    this.onImageReady = null;
    this.walkerPass = null;
    this.tileWalkers = null;
    this.highWalkers = null;
    this.debugPass = null;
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
   * @param {boolean} advance whether the water cycles move on this pass (ground pass only)
   * @returns {void}
   */
  #drawPass(width, height, pass, advance) {
    const cam = rotateTile(this.camera.x, this.camera.y, this.viewTurn);
    const baseA = Math.round(cam.a);
    const baseB = Math.round(cam.b);
    const range = visibleDiagonalRange(width, height);
    // The native top pass ends at a fixed row below the view: a cliff or plateau top that starts lower is left out.
    const lowest = pass === PassKind.top ? this.#lastTopRow(width, height, baseA, baseB) : range.maxSum;
    range.maxSum = lowest;
    const overlayTop = pass === PassKind.top && this.overlayTop !== null;
    for (let sum = range.minSum; sum <= range.maxSum; sum++) {
      // Native CityDrawOverlayTop row order: the walkers of the row, then its tops and columns, then its animations.
      if (overlayTop) this.#drawRowWalkers(sum, range, baseA, baseB, cam, null);
      for (let diff = range.minDiff; diff <= range.maxDiff; diff++) {
        if (((sum + diff) & 1) !== 0) continue;
        const a = baseA + (sum + diff) / 2;
        const b = baseB + (sum - diff) / 2;
        const tile = unrotateTile(a, b, this.viewTurn);
        if (!insideMap(tile.x, tile.y)) {
          if (pass === PassKind.ground) this.#drawMapEdge(a, b, cam);
          continue;
        }
        const index = gridIndex(tile.x, tile.y);
        const { sx, sy } = this.#centreOf(a, b, cam);
        if (pass === PassKind.ground) this.#drawGroundTile(index, a, b, sx, sy, advance);
        else if (overlayTop) {
          if (this.#isBridgeTile(index)) this.#drawBridgePiece(index, sx, sy);
          else this.overlayTop(this, index, sx - DIAMOND_LEFT, sy - DIAMOND_TOP);
        } else if ((this.edges[index] & DRAW_TILE_FLAG) !== 0) {
          // The cliff overlay leaves the cliff tiles out of the normal top pass.
          if (this.overlayTile && ((this.terrain[index] & CLIFF_MASK) >>> 0) === CLIFF_MASK) continue;
          this.#drawBaseTop(index, a, b, sx, sy);
          // Native extra rows: a tall monument below the view can reach into it.
          const type = this.#typeAt(index);
          if (type === BuildingType.Pyramid) range.maxSum = Math.max(range.maxSum, lowest + PYRAMID_EXTRA_ROWS);
          else if (type === BuildingType.AbuSimbel) range.maxSum = Math.max(range.maxSum, lowest + ABU_SIMBEL_EXTRA_ROWS);
        }
      }
      if (overlayTop) {
        this.#drawRowAnimations(sum, range, baseA, baseB, cam);
      } else if (pass === PassKind.top) {
        // Native CityDrawTop row order: bases, walkers on built terrain, upper animations, walkers on clear terrain.
        this.#drawRowWalkers(sum, range, baseA, baseB, cam, true);
        this.#drawRowAnimations(sum, range, baseA, baseB, cam);
        this.#drawRowWalkers(sum, range, baseA, baseB, cam, false);
      }
    }
  }

  /**
   * Last row of the native top pass (CityDrawTop and CityDrawOverlayTop scan the view height and TOP_ROWS_BELOW rows below it),
   * as a diagonal sum relative to the camera tile. While the view is dragged between two rows the lower one counts.
   * @param {number} width canvas width
   * @param {number} height canvas height
   * @param {number} baseA camera cell in the first projected axis
   * @param {number} baseB camera cell in the second projected axis
   * @returns {number} the last diagonal sum of the pass
   */
  #lastTopRow(width, height, baseA, baseB) {
    const corner = cornerCell(this.camera, this.viewTurn, width, height, this.viewTop);
    const base = unrotateTile(baseA, baseB, this.viewTurn);
    const first = Math.ceil(corner.row - ROW_TOLERANCE);
    return first + this.viewport.heightTiles + TOP_ROWS_BELOW - projectedCell(base.x, base.y, this.viewTurn).row;
  }

  /**
   * Building type on a tile, from the live records when the owner bound them.
   * @param {number} index grid index of the tile
   * @returns {number} building type, 0 without a building
   */
  #typeAt(index) {
    const id = this.buildingIds[index];
    return this.animationSource?.buildings?.[id]?.buildingType ?? this.buildingTypes[id];
  }

  /**
   * Tells whether one of two tiles above a clear single tile holds something tall (NeighborOccludes for both).
   * @param {number} index grid index of the tile
   * @param {number} a rotated tile a
   * @param {number} b rotated tile b
   * @param {ReadonlyArray<ReadonlyArray<number>>} steps rotated steps to the two tiles
   * @returns {boolean} true when the tile's top layer belongs to the ground pass
   */
  #isOccluded(index, a, b, steps) {
    if (!this.occludes || (this.footprints[index] & FOOTPRINT_CODE_MASK) !== 0) return false;
    if ((this.terrain[index] & TERRAIN_MASK_NOT_CLEAR) !== 0) return false;
    return steps.some(([da, db]) => {
      const tile = unrotateTile(a + da, b + db, this.viewTurn);
      return insideMap(tile.x, tile.y) && this.occludes(gridIndex(tile.x, tile.y));
    });
  }

  /**
   * Draws the ground of one cell: the picture of an invalid cell, the overlay ground (CityDrawOverlayGround) or the
   * normal ground (CityDrawGround).
   * @param {number} index grid index of the tile
   * @param {number} a rotated tile a
   * @param {number} b rotated tile b
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @param {boolean} advance whether the water cycles move on this pass
   * @returns {void}
   */
  #drawGroundTile(index, a, b, sx, sy, advance) {
    if (this.images[index] >= INVALID_TILE_BIAS) {
      this.#drawInvalid(index, sx, sy);
      return;
    }
    if ((this.edges[index] & DRAW_TILE_FLAG) === 0 && !this.overlayAllTiles) return;
    if (this.overlayTile) {
      this.#drawOverlayImage(index, sx, sy, SG3_LAYER.body, this.overlayTile(this, index) ?? this.images[index]);
      return;
    }
    this.tint = this.demolitionTint?.(this, index) ?? 0;
    this.#drawGround(index, a, b, sx, sy, advance);
    this.tint = 0;
  }

  /**
   * Draws the top of one tile in the normal view (CityTop DrawBase): a pyramid part, a raised plateau, or the top layer
   * with the farm crops and the disease marker of a house, then the monument stages.
   * @param {number} index grid index of the tile
   * @param {number} a rotated tile a
   * @param {number} b rotated tile b
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawBaseTop(index, a, b, sx, sy) {
    const lift = this.monumentLift?.(this, index) ?? 0;
    this.tint = this.demolitionTint?.(this, index) ?? 0;
    // A pyramid part is drawn whole by the pyramid part hook (native PyramidDrawPart replaces the base draw).
    if (this.pyramidPart?.(this, index, sx - DIAMOND_LEFT, sy - DIAMOND_TOP)) {
      this.tint = 0;
      return;
    }
    if (this.#isPlateauImage(this.images[index])) {
      // Native DrawBase: ImageDraw then ImageDrawIsometricTop, both 150 rows above the tile, without footprint offset.
      const x = sx - DIAMOND_LEFT;
      const y = sy - DIAMOND_TOP - TOMB_PLATEAU_LIFT;
      this.drawIsometricLayer(this.images[index], x, y, SG3_LAYER.body);
      this.drawIsometricLayer(this.images[index], x, y, SG3_LAYER.top);
    } else {
      if (!this.#isOccluded(index, a, b, UPPER_TILES)) this.#drawTile(index, sx, sy - lift, SG3_LAYER.top, this.images[index]);
      // Native DrawBase: the farm at its footprint tile 2 draws its crops at that footprint position (MapDrawFarm).
      if (this.farmDraw && (this.footprints[index] & FOOTPRINT_CODE_MASK) === FARM_FOOTPRINT_CODE) {
        const at = FOOTPRINT_OFFSETS[FARM_FOOTPRINT_CODE];
        this.farmDraw(this, index, sx - DIAMOND_LEFT + at.dx, sy - DIAMOND_TOP - lift - at.dy);
      }
      this.#drawHouseDisease(index, sx, sy);
    }
    this.monumentDraw?.(this, index, sx - DIAMOND_LEFT, sy - DIAMOND_TOP - lift);
    this.tint = 0;
  }

  /**
   * Draws the sickness or frog marker over a house of the normal view (CityTop DrawBase).
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawHouseDisease(index, sx, sy) {
    const house = this.animationSource?.buildings?.[this.buildingIds[index]];
    if (!house || !house.houseSize || house.buildingType === BuildingType.AbuSimbel) return;
    const group = HOUSE_DISEASE_GROUPS[house.houseDiseaseState];
    const image = group === undefined ? null : this.#groupRuntimeId(group);
    if (image !== null) this.drawPlainImage(image, sx - DIAMOND_LEFT + HOUSE_DISEASE_OFFSET.dx, sy - DIAMOND_TOP + HOUSE_DISEASE_OFFSET.dy);
  }

  /**
   * Draws the raised walkers again over the finished city, row by row (native CityDrawHighWalkers after the top pass:
   * every walker of a tile chain whose height timer runs, a wall sentry stepping up or down, is drawn on top).
   * @param {number} width backing-store width
   * @param {number} height backing-store height
   * @returns {void}
   */
  #drawHighWalkers(width, height) {
    if (!this.highWalkers) return;
    const cam = rotateTile(this.camera.x, this.camera.y, this.viewTurn);
    const baseA = Math.round(cam.a);
    const baseB = Math.round(cam.b);
    const range = visibleDiagonalRange(width, height);
    for (let sum = range.minSum; sum <= range.maxSum; sum++) {
      for (let diff = range.minDiff; diff <= range.maxDiff; diff++) {
        if (((sum + diff) & 1) !== 0) continue;
        const tile = unrotateTile(baseA + (sum + diff) / 2, baseB + (sum - diff) / 2, this.viewTurn);
        if (!insideMap(tile.x, tile.y)) continue;
        this.highWalkers(this.ctx, this, gridIndex(tile.x, tile.y));
      }
    }
  }

  /**
   * Draws the walkers of one row through the tileWalkers hook: the first pass takes the tiles whose terrain has a bit of
   * TerrainMaskNotClear, the second the clear tiles (native CityDrawTop actor loops).
   * @param {number} sum projected row of the diagonal range
   * @param {{minDiff: number, maxDiff: number}} range visible diagonal range
   * @param {number} baseA camera cell in the first projected axis
   * @param {number} baseB camera cell in the second projected axis
   * @param {{a: number, b: number}} cam camera in projected cells
   * @param {boolean | null} notClear true for the tiles with not-clear terrain, false for the clear tiles, null for all
   * @returns {void}
   */
  #drawRowWalkers(sum, range, baseA, baseB, cam, notClear) {
    if (!this.tileWalkers) return;
    for (let diff = range.minDiff; diff <= range.maxDiff; diff++) {
      if (((sum + diff) & 1) !== 0) continue;
      const a = baseA + (sum + diff) / 2;
      const b = baseB + (sum - diff) / 2;
      const tile = unrotateTile(a, b, this.viewTurn);
      if (!insideMap(tile.x, tile.y)) continue;
      const index = gridIndex(tile.x, tile.y);
      if (notClear !== null && ((this.terrain[index] & TERRAIN_MASK_NOT_CLEAR) !== 0) !== notClear) continue;
      this.tileWalkers(this.ctx, this, index);
    }
  }

  /**
   * Draws the building animations of one row after the tops of the whole row (the native CityDrawTop draws the
   * upper animation overlays of a row once its base images are down, so the next base tile of the row cannot cover them).
   * @param {number} sum projected row of the diagonal range
   * @param {{minDiff: number, maxDiff: number}} range visible diagonal range
   * @param {number} baseA camera cell in the first projected axis
   * @param {number} baseB camera cell in the second projected axis
   * @param {{a: number, b: number}} cam camera in projected cells
   * @returns {void}
   */
  #drawRowAnimations(sum, range, baseA, baseB, cam) {
    for (let diff = range.minDiff; diff <= range.maxDiff; diff++) {
      if (((sum + diff) & 1) !== 0) continue;
      const a = baseA + (sum + diff) / 2;
      const b = baseB + (sum - diff) / 2;
      const tile = unrotateTile(a, b, this.viewTurn);
      if (!insideMap(tile.x, tile.y)) continue;
      const index = gridIndex(tile.x, tile.y);
      const { sx, sy } = this.#centreOf(a, b, cam);
      if (!this.overlayTop && this.#isBridgeTile(index)) {
        // Native DrawDetail: the bridge piece needs no draw bit and replaces the other details of the tile.
        this.#drawBridgePiece(index, sx, sy);
        continue;
      }
      if ((this.edges[index] & DRAW_TILE_FLAG) === 0) continue;
      if (this.overlayTop && !(this.overlayShown?.(index) ?? false)) continue;
      this.#drawDetail(index, sx, sy);
    }
  }

  /**
   * Draws the details of one building tile in the native DrawDetail order: fort banner or granary piles and storage
   * yard top, the animation, then the goods stock of the building.
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawDetail(index, sx, sy) {
    this.tint = this.demolitionTint?.(this, index) ?? 0;
    this.#drawDetailBody(index, sx, sy);
    this.tint = 0;
  }

  /**
   * Body of #drawDetail, drawn with the tint of the tile's building.
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawDetailBody(index, sx, sy) {
    const buildingId = this.buildingIds[index];
    const source = this.animationSource;
    const building = buildingId > 0 ? source?.buildings?.[buildingId] : null;
    const type = building?.buildingType ?? this.buildingTypes[buildingId];
    const animated = (this.#record(this.images[index])?.sprites ?? 0) > 0;
    if (this.overlayTop) {
      if (building && animated) this.#drawOverlayDetail(index, sx, sy, building, type);
      return;
    }
    if (building) {
      // CityTop DrawDetail: an upgraded gatehouse without animation draws its annex at the tile with the draw bit.
      if (type === BuildingType.GatehouseUp && !animated && (this.edges[index] & DRAW_TILE_FLAG) !== 0) this.gatehouseAnnex?.(this, building);
      if (type === BuildingType.Granary || type === BuildingType.GranaryUp) {
        this.foodList ??= source?.foods?.() ?? [];
        this.#drawDetailSprites(granarySprites(building, this.foodList), sx, sy);
      }
      this.#drawDetailSprites(topSprites(type, building, animated), sx, sy);
    }
    if (this.animationFrames[index] !== 0) {
      this.#drawAnimation(index, sx, sy);
      // DetailAnimation draws the storage yard top image again over its animation.
      if (building) this.#drawDetailSprites(storageYardTopSprites(type), sx, sy);
    }
    if (building) this.#drawDetailSprites(stockSprites(type, building, this.viewTurn), sx, sy);
  }

  /**
   * Draws the details of a shown building tile with an overlay active (native OverlayTop DrawAnimations): the storage
   * yard top, the granary piles instead of an animation, or the animation, then the goods stock.
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @param {Object} building building record
   * @param {number} type building type
   * @returns {void}
   */
  #drawOverlayDetail(index, sx, sy, building, type) {
    this.#drawDetailSprites(storageYardTopSprites(type), sx, sy);
    if (type === BuildingType.Granary || type === BuildingType.GranaryUp) {
      this.foodList ??= this.animationSource?.foods?.() ?? [];
      this.#drawDetailSprites(granarySprites(building, this.foodList), sx, sy);
      return;
    }
    if (this.animationFrames[index] !== 0) {
      this.#drawAnimation(index, sx, sy);
      this.#drawDetailSprites(storageYardTopSprites(type), sx, sy);
    }
    this.#drawDetailSprites(stockSprites(type, building, this.viewTurn), sx, sy);
  }

  /**
   * Draws group sprites at offsets from the top-left corner of a tile's diamond, without the sprite's own offset.
   * @param {Array<{group: number, index: number, dx: number, dy: number}>} sprites sprites to draw
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawDetailSprites(sprites, sx, sy) {
    for (const sprite of sprites) {
      const first = this.#groupRuntimeId(sprite.group);
      if (first === null) continue;
      const bitmap = this.#bitmap(first + sprite.index, SG3_LAYER.full);
      if (bitmap) this.ctx.drawImage(bitmap, Math.round(sx - DIAMOND_LEFT + sprite.dx), Math.round(sy - DIAMOND_TOP + sprite.dy));
    }
  }

  /**
   * Draws the overlay picture of a tile: a runtime image (shifted like the tile's own image) or parts, each part
   * placed by its pixel offset from the tile origin without the footprint shift.
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @param {string} layer one of SG3_LAYER
   * @param {number | Array<{image: number, dx: number, dy: number}>} overlayImage image id or parts from overlayTile
   * @returns {void}
   */
  #drawOverlayImage(index, sx, sy, layer, overlayImage) {
    if (!Array.isArray(overlayImage)) {
      this.#drawTile(index, sx, sy, layer, overlayImage);
      return;
    }
    for (const part of overlayImage) {
      const bitmap = this.#bitmap(part.image, layer);
      if (!bitmap) continue;
      const tiles = footprintTiles(bitmap.width);
      const left = sx - DIAMOND_LEFT + part.dx - (tiles - 1) * (TILE_STEP / 2);
      const top = sy - DIAMOND_TOP + part.dy - (bitmap.height - tiles * DIAMOND_ROWS);
      if (layer === SG3_LAYER.top) this.ctx.drawImage(bitmap, Math.round(left), Math.round(top));
      else this.#drawFootprintBitmap(bitmap, Math.round(left), Math.round(top));
    }
  }

  /**
   * Draws one ground tile the way DrawNormalTile does: the cleared-land image for footprint bit 16, the water
   * cycle for water tiles without a footprint, the royal tomb window that the tomb pass draws instead, and the top
   * layer of a clear tile below something tall.
   * @param {number} index grid index of the tile
   * @param {number} a rotated tile a
   * @param {number} b rotated tile b
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @param {boolean} advance whether the water cycles move on this pass
   * @returns {void}
   */
  #drawGround(index, a, b, sx, sy, advance) {
    let imageId = this.images[index];
    if ((this.footprints[index] & CLEARED_FOOTPRINT_BIT) !== 0) {
      imageId = this.#groupRuntimeId(GroundGroup.clearedLand) ?? imageId;
    }
    if ((this.footprints[index] & FOOTPRINT_CODE_MASK) === 0) {
      if (advance) imageId = this.#moveWater(index, a, b, imageId);
      if (this.#isPlateauImage(imageId)) return;
    }
    this.#drawTile(index, sx, sy, SG3_LAYER.body, imageId);
    const steps = ((a + b) & 1) === 0 ? GROUND_UPPER_TILES.even : GROUND_UPPER_TILES.odd;
    if (this.#isOccluded(index, a, b, steps)) this.#drawTile(index, sx, sy, SG3_LAYER.top, imageId);
  }

  /**
   * Tells whether an image is a plateau top of a monument rock: the images from 48 to 71 after the first image of the
   * monument rock group, which the ground pass skips and the top pass draws raised (CityGround DrawNormalTile, CityTop DrawBase).
   * @param {number} imageId runtime image id of a grid tile
   * @returns {boolean} true for a plateau image
   */
  #isPlateauImage(imageId) {
    const rock = this.#groupRuntimeId(GroundGroup.monumentRock);
    return rock !== null && imageId >= rock + TOMB_SKIP_FROM && imageId < rock + TOMB_SKIP_TO;
  }

  /**
   * Tells whether a tile is a bridge tile (native DrawDetail): water and road terrain together, with a nonzero piece
   * byte in tileDirection.
   * @param {number} index grid index of the tile
   * @returns {boolean} true when the tile draws a bridge piece instead of its top
   */
  #isBridgeTile(index) {
    const flags = this.terrain[index];
    const bridgeFlags = TerrainFlag.water | TerrainFlag.road;
    return (flags & bridgeFlags) === bridgeFlags && (this.tileDirection?.[index] ?? 0) !== 0;
  }

  /**
   * Draws the bridge piece of a bridge tile (native CityTop DrawDetail): the image is the first image of group 560
   * plus the piece byte minus one, a plain picture whose top is one tile height above the diamond (native y - tileHeight).
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawBridgePiece(index, sx, sy) {
    const base = this.#groupRuntimeId(GroundGroup.bridge);
    if (base === null) return;
    this.drawPlainImage(base + this.tileDirection[index] - 1, sx - DIAMOND_LEFT, sy - DIAMOND_TOP - DIAMOND_ROWS);
  }

  /**
   * Moves a water tile to its next frame and stores it in the images grid (DrawNormalTile). Deep water behind the front
   * of the river of blood uses the blood pictures; the front is tested with the projection column.
   * @param {number} index grid index of the tile
   * @param {number} a rotated tile a
   * @param {number} b rotated tile b
   * @param {number} imageId the tile's current runtime image id
   * @returns {number} the image id to draw this frame
   */
  #moveWater(index, a, b, imageId) {
    const flags = this.terrain[index];
    if ((flags & TerrainFlag.water) === 0) return imageId;
    const deep = (flags & TERRAIN_DEEP_WATER) !== 0;
    let group = GroundGroup.riverbank;
    if (deep) {
      const offsets = (this.viewTurn & 1) === 0 ? PROJECTION_OFFSETS.even : PROJECTION_OFFSETS.odd;
      const column = Math.floor((a - b + offsets.column) / 2);
      group = this.sweepPassed?.(column) ? GroundGroup.deepWaterBlood : GroundGroup.deepWater;
    }
    const base = this.#groupRuntimeId(group);
    if (base === null) return imageId;
    const next = nextWaterImage(imageId, base, deep ? WaterCycle.deep : WaterCycle.shallow);
    if (next !== imageId) this.images[index] = next;
    return next;
  }

  /**
   * Draws the map edge picture at a rotated position outside the map when its projection cell is one the native
   * ground scan visits (CityGround.c draws the seed image of an invalid cell).
   * @param {number} a rotated tile a
   * @param {number} b rotated tile b
   * @param {{a: number, b: number}} cam rotated camera
   * @returns {void}
   */
  #drawMapEdge(a, b, cam) {
    const offsets = (this.viewTurn & 1) === 0 ? PROJECTION_OFFSETS.even : PROJECTION_OFFSETS.odd;
    const row = a + b + offsets.row;
    const column = Math.floor((a - b + offsets.column) / 2);
    if (row < 0 || row >= PROJECTION_ROWS || column < 0 || column >= PROJECTION_COLUMNS) return;
    const { sx, sy } = this.#centreOf(a, b, cam);
    this.#drawEdgePicture(sx, sy);
  }

  /**
   * Draws the map edge picture (the first image of group 498) at the top-left of a diamond.
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawEdgePicture(sx, sy) {
    const image = this.#groupRuntimeId(MAP_EDGE_GROUP);
    if (image === null) return;
    const bitmap = this.#bitmap(image, SG3_LAYER.full);
    if (!bitmap) return;
    this.#drawFootprintBitmap(bitmap, Math.round(sx - DIAMOND_LEFT), Math.round(sy - DIAMOND_TOP));
  }

  /**
   * Draws the image named by an invalid cell value (a cell value of INVALID_TILE_BIAS plus the image id), at
   * the top-left of its diamond.
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawInvalid(index, sx, sy) {
    const bitmap = this.#bitmap(this.images[index] - INVALID_TILE_BIAS, SG3_LAYER.full);
    if (!bitmap) return;
    this.#drawFootprintBitmap(bitmap, Math.round(sx - DIAMOND_LEFT), Math.round(sy - DIAMOND_TOP));
  }

  /**
   * Moves the animation frame of every animated building tile (BuildingAnimationOffset, run for the main tile of each
   * building whose base image is animated). With the owner hooks (animationSource) the native gating by workers, stock
   * and shows decides the frame; without them every animated tile advances when its speed slot is due.
   * @returns {void}
   */
  #advanceSprites() {
    if (!this.images) return;
    const context = this.animationSource ? this.#animationContext(this.animationSource) : null;
    for (let index = 0; index < CELL_COUNT; index++) {
      const imageId = this.images[index];
      const animation = imageId === NO_IMAGE ? null : this.#record(imageId);
      if (!animation || !(animation.sprites > 0)) {
        this.animationFrames[index] = 0;
        continue;
      }
      if (context) {
        if ((this.edges[index] & DRAW_TILE_FLAG) === 0) {
          this.animationFrames[index] = 0;
          continue;
        }
        const frames = buildingAnimationOffset(context, imageId, index);
        this.animationFrames[index] = Math.min(frames, animation.sprites);
        continue;
      }
      const due = this.animation.updateDue[animation.speed] === 1;
      this.spriteFrames[index] = advanceSpriteFrame(this.spriteFrames[index], animation, due);
      this.animationFrames[index] = this.spriteFrames[index] & SPRITE_FRAME_MASK;
    }
  }

  /**
   * Builds the context of buildingAnimationOffset from the owner hooks and this renderer's grids.
   * @param {Object} source the animationSource hooks
   * @returns {import("./buildingAnimationOffset.js").AnimationOffsetContext} the context
   */
  #animationContext(source) {
    return {
      buildingIds: this.buildingIds,
      sprites: this.spriteFrames,
      buildings: source.buildings,
      record: (image) => this.#record(image),
      shouldAdvance: (speed) => this.animation.updateDue[speed] === 1,
      advance: advanceSpriteFrame,
      laborers: source.laborers,
      isFloodplainFarm: source.isFloodplainFarm,
      housesWaterInRadius: source.housesWaterInRadius,
      isPalace: source.isPalace,
      mainBuilding: source.mainBuilding,
      cheatAllowAll: cheatSession.allowAll,
    };
  }

  /**
   * Draws the animation sprites of one building tile over its diamond (DetailAnimation). Buildings with their own group
   * sprites use animationPlacesFor; the other animated buildings draw the base image plus the frame number at the
   * position of genericAnimationOffset. Nothing is drawn while the frame is 0, the sprite images load, or for the
  
 * boat-dependent branches (docks, shipwrights, fishing wharves, water lifts) that boatAnimations.js places.
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @returns {void}
   */
  #drawAnimation(index, sx, sy) {
    const frame = this.animationFrames[index];
    if (frame === 0) return;
    const buildingId = this.buildingIds[index];
    const source = this.animationSource;
    const type = source?.buildings?.[buildingId]?.buildingType ?? this.buildingTypes[buildingId];
    if (source?.isFloodplainFarm?.(buildingId)) return;
    if (hasBoatAnimation(type)) {
      const sprite = boatAnimationSprite({
        type, image: this.images[index], frame, boatWalkerId: source?.buildings?.[buildingId]?.boatWalkerId ?? 0,
        first: (group) => this.#groupRuntimeId(group), walkers: source?.walkers ?? [],
      });
      const record = sprite ? this.#record(sprite.image) : null;
      const bitmap = sprite ? this.#bitmap(sprite.image, SG3_LAYER.full) : null;
      if (record && bitmap) {
        this.ctx.drawImage(
          bitmap,
          Math.round(sx - DIAMOND_LEFT + sprite.dx - record.offsetX),
          Math.round(sy - DIAMOND_TOP + sprite.dy - record.offsetY),
        );
      }
      return;
    }
    const gate = this.#groupRuntimeId(BANDSTAND_GATE_SOURCE_GROUP);
    const places = animationPlacesFor(type, this.images[index], gate);
    for (const place of places) {
      const first = this.#groupRuntimeId(place.group);
      if (first === null) continue;
      const imageId = first + frame - 1;
      const record = this.#record(imageId);
      const bitmap = this.#bitmap(imageId, SG3_LAYER.full);
      if (!record || !bitmap) continue;
      this.ctx.drawImage(
        bitmap,
        Math.round(sx - DIAMOND_LEFT + place.dx - record.offsetX),
        Math.round(sy - DIAMOND_TOP + place.dy - record.offsetY),
      );
    }
    if (places.length === 0 && !OWN_ANIMATION_BRANCH_TYPES.has(type)) this.#drawGenericAnimation(index, sx, sy, frame);
  }

  /**
   * Draws the generic animation of a building tile: the image after the base image by the frame number (DetailAnimation
   * default branch), for footprint codes up to MAX_GENERIC_FOOTPRINT.
   * @param {number} index grid index of the tile
   * @param {number} sx diamond centre x in backing-store pixels
   * @param {number} sy diamond centre y in backing-store pixels
   * @param {number} frame frame number from BuildingAnimationOffset
   * @returns {void}
   */
  #drawGenericAnimation(index, sx, sy, frame) {
    const footprint = this.footprints[index] & FOOTPRINT_CODE_MASK;
    if (footprint > MAX_GENERIC_FOOTPRINT) return;
    const base = this.images[index];
    const record = this.#record(base);
    const imageId = base + frame;
    const bitmap = this.#bitmap(imageId, SG3_LAYER.full);
    if (!record || !bitmap) return;
    const place = genericAnimationOffset(record, footprint);
    this.ctx.drawImage(bitmap, Math.round(sx - DIAMOND_LEFT + place.dx), Math.round(sy - DIAMOND_TOP + place.dy));
  }

  /**
   * Returns the animation record of a runtime image (its frame count, speed and sprite offset), reading the
   * library the first time. The record is undefined until it loads; onImageReady is called then.
   * @param {number} imageId runtime image id
   * @returns {{sprites: number, speed: number, canReverse: boolean, offsetX: number, offsetY: number, height: number} | null | undefined}
   *   the record, null when the image has none, or undefined while loading
   */
  #record(imageId) {
    if (this.records.has(imageId)) return this.records.get(imageId);
    const location = locateRuntimeImage(this.runtimeImages, imageId);
    if (!location) {
      this.records.set(imageId, null);
      return null;
    }
    this.records.set(imageId, undefined);
    this.sprites.library(location.library).then(
      (sg3) => {
        const image = sg3.images[location.imageIndex];
        this.records.set(imageId, image ? { ...image.animation, height: image.height } : null);
        if (!this.disposed) this.onImageReady?.();
      },
      () => this.records.set(imageId, null),
    );
    return undefined;
  }

  /**
   * Returns the runtime image id of the first image of a native image group, found through the image tags.
   * @param {number} group group number from GroundGroup
   * @returns {number | null} the runtime image id, or null when no loaded library holds the group
   */
  #groupRuntimeId(group) {
    const tag = locateTagImage(this.imageTags, group);
    if (!tag) return null;
    const entry = this.runtimeImages.find(
      (item) => item.name === tag.library && item.count > 0 &&
        tag.imageIndex >= item.skip && tag.imageIndex < item.skip + item.count,
    );
    return entry ? entry.first + tag.imageIndex - entry.skip : null;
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
   * @param {number} imageId runtime image id to draw (the grid value, or an animated or cleared image)
   * @returns {void}
   */
  #drawTile(index, sx, sy, layer, imageId) {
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
    if (layer === SG3_LAYER.top) this.ctx.drawImage(bitmap, Math.round(left), Math.round(top));
    else this.#drawFootprintBitmap(bitmap, Math.round(left), Math.round(top));
  }

  /**
   * Decodes one layer of an image with the tint word applied: the mask blit keeps each channel's bits that the tint
   * holds (native ImageBlitCompressedMask), as the placement ghost does.
   * @param {{library: string, imageIndex: number}} location library and image index
   * @param {string} layer one of SG3_LAYER
   * @param {number} tint tint colour in RGB565
   * @returns {Promise<ImageBitmap | null>} the tinted bitmap, or null when the layer is empty
   */
  async #tintedBitmap(location, layer, tint) {
    const image = await this.sprites.decode(location.library, location.imageIndex, layer);
    if (!image) return null;
    const tinted = colourGlyph(image, tint, false);
    return createImageBitmap(new ImageData(tinted.data, tinted.width, tinted.height));
  }

  /**
   * Returns the decoded bitmap of one layer of a runtime image id, starting its decode when first needed.
   * @param {number} imageId runtime image id from the images grid
   * @param {string} layer one of SG3_LAYER
   * @returns {ImageBitmap | null} the bitmap, or null while loading or when the layer is empty or missing
   */
  #bitmap(imageId, layer) {
    const tint = this.tint;
    const key = tint === 0 ? `${imageId}:${layer}` : `${imageId}:${layer}:${tint}`;
    const entry = this.bitmaps.get(key);
    if (entry) return entry.state === ImageState.ready ? entry.bitmap : null;
    const location = locateRuntimeImage(this.runtimeImages, imageId);
    if (!location) {
      this.bitmaps.set(key, { state: ImageState.failed, bitmap: null });
      return null;
    }
    const record = { state: ImageState.loading, bitmap: null, ready: null };
    this.bitmaps.set(key, record);
    const decoded = tint === 0
      ? this.sprites.bitmap(location.library, location.imageIndex, layer)
      : this.#tintedBitmap(location, layer, tint);
    record.ready = decoded.then(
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
