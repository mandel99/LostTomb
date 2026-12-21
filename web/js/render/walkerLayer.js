/**
 * Walker (figure) layer of the city map. Port of the native CityDrawWalker (game/rendering/WalkerDraw.c).
 *
 * The native record already holds the figure's image: `imageId` is set by the walker's own code, which picks
 * the figure type's image group, the facing and the animation frame. The draw step only positions that image:
 * it shifts the image by the figure's pixel progress across its tile, the height of the figure, and the image's
 * sprite offset, then draws it at the tile's diamond.
 *
 * Not ported yet (see the report of the walker layer): carts and multi-part figures, pyramid walkers, and the
 * depth order with the high walkers of the native city pass. The layer is drawn after the buildings.
 *
 * Walker fields read here, by their native names: type, state, direction, previousDirection, imageId, x, y,
 * progressOnTile, isOnRoad, currentHeight, useCrossCountry, crossCountryX, crossCountryY, missileDamage.
 */
import { WalkerState } from "../sim/cityState.js";
import { locateRuntimeImage } from "../core/startup.js";
import { Orientation } from "./cityGeometry.js";
import { SG3_LAYER } from "../assets/sg3.js";
import { walkerImage } from "../sim/walkerImages.js";
import { groupRuntimeId } from "../sim/buildingImages.js";
import { ensureTileChain } from "../sim/tileChain.js";


/** Columns of the map grid (index = row * GRID_SIZE + column). */
const GRID_SIZE = 228;
/** Longest tile chain that is followed (the chain keeps at most 20 places; this stops a broken loop). */
const CHAIN_GUARD = 64;
/** Load states of a walker sprite in the per-renderer cache. */
const SpriteState = Object.freeze({ loading: "loading", ready: "ready", failed: "failed" });
/** Walker sprite caches, one per city renderer, so the renderer itself is not changed. */
const spriteCaches = new WeakMap();

/** Facings of a figure, counted clockwise from the top (WalkerMotionIds.h). */
export const DIRECTION_COUNT = 8;
/** Facing used when the record holds no valid direction (WalkerDirectionTop). */
export const DIRECTION_TOP = 0;
/** Pixel steps of one progress value on a tile (16 steps per facing). */
export const PROGRESS_STEPS = 16;
/** Figure x and y base offsets inside its tile, in pixels, before the progress offset is added. */
export const FIGURE_PIXEL_X = 2;
export const FIGURE_BASE_Y = 10;
/** Base y of a tall figure, and its extra lift while it walks on a road. */
export const TALL_FIGURE_BASE_Y = 12;
export const ROAD_RAISE_Y = 5;
/** Tiles per cross-country step cycle; the cross-country position is taken modulo this. */
export const CROSS_COUNTRY_TILE = 15;

/** Walker type ids that are drawn with the tall base (WalkerTypeIds.h). */
export const TALL_FIGURE_TYPES = Object.freeze([
  1, 11, 12, 13, 43, 44, 45, 54, 55, 56, 82, 83, 84, 99, 102, 103, 104, 106, 109,
]);

/** Pixel x offset per progress step, for facings 0 to 7; rows of 32 values (two facings each). */
const PROGRESS_X = Object.freeze([
  2, 4, 6, 8, 10, 12, 14, 16, -12, -10, -8, -6, -4, -2, 0, 0, 4, 8, 12, 16, 20, 24, 28, 32, -24, -20, -16, -12, -8, -4, 0, 0,
  2, 4, 6, 8, 10, 12, 14, 16, -12, -10, -8, -6, -4, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  -2, -4, -6, -8, -10, -12, -14, -16, 12, 10, 8, 6, 4, 2, 0, 0, -4, -8, -12, -16, -20, -24, -28, -32, 24, 20, 16, 12, 8, 4, 0, 0,
  -2, -4, -6, -8, -10, -12, -14, -16, 12, 10, 8, 6, 4, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
]);

/** Pixel y offset per progress step, same layout as PROGRESS_X. */
const PROGRESS_Y = Object.freeze([
  -1, -2, -3, -4, -5, -6, -7, -8, 6, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  1, 2, 3, 4, 5, 6, 7, 8, -6, -5, -4, -3, -2, -1, 0, 0, 2, 4, 6, 8, 10, 12, 14, 16, -12, -10, -8, -6, -4, -2, 0, 0,
  1, 2, 3, 4, 5, 6, 7, 8, -6, -5, -4, -3, -2, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  -1, -2, -3, -4, -5, -6, -7, -8, 6, 5, 4, 3, 2, 1, 0, 0, -2, -4, -6, -8, -10, -12, -14, -16, 12, 10, 8, 6, 4, 2, 0, 0,
]);

/**
 * Whether a walker type is drawn with the tall base.
 * @param {number} type walker type id (WalkerRecord.type)
 * @returns {boolean} true for the tall figures (infantry, archers, chariots, animals, mummies)
 */
export function isTallFigure(type) {
  return TALL_FIGURE_TYPES.includes(type);
}

/**
 * Picks the facing a figure is drawn with: its current direction, else its previous one, else the top.
 * @param {{direction: number, previousDirection: number}} walker walker record fields
 * @returns {number} facing in 0 to DIRECTION_COUNT - 1, before the city orientation is applied
 */
export function figureFacing(walker) {
  if (walker.direction < DIRECTION_COUNT) return walker.direction;
  if (walker.previousDirection < DIRECTION_COUNT) return walker.previousDirection;
  return DIRECTION_TOP;
}

/**
 * Turns a facing into the facing of the image, relative to the city orientation (the native subtracts the
 * orientation and adds DIRECTION_COUNT when the result is negative).
 * @param {number} facing facing from figureFacing
 * @param {number} orientation city orientation (Orientation value)
 * @returns {number} facing in 0 to DIRECTION_COUNT - 1
 */
export function imageFacing(facing, orientation) {
  const relative = facing - orientation;
  return relative < 0 ? relative + DIRECTION_COUNT : relative;
}

/**
 * Looks up the pixel progress of a figure on its tile for a facing.
 * @param {number} facing image facing (0 to 7)
 * @param {number} progress progress on the tile (0 to PROGRESS_STEPS - 1 within a facing)
 * @returns {{x: number, y: number}} pixel offset of the progress step
 */
export function progressOffset(facing, progress) {
  const step = facing * PROGRESS_STEPS + progress;
  return { x: PROGRESS_X[step] ?? 0, y: PROGRESS_Y[step] ?? 0 };
}

/**
 * Pixel offset of a cross-country figure (a walker that leaves the road grid), before the screen position.
 * @param {{crossCountryX: number, crossCountryY: number, missileDamage: number}} walker walker record fields
 * @param {number} orientation city orientation (Orientation value)
 * @returns {{x: number, y: number}} pixel offset from the tile origin to the figure base
 */
export function crossCountryOffset(walker, orientation) {
  const cx = walker.crossCountryX % CROSS_COUNTRY_TILE;
  const cy = walker.crossCountryY % CROSS_COUNTRY_TILE;
  let x = 0;
  let y = 0;
  if (orientation === Orientation.top) { x = 2 * (cx - cy); y = cx + cy; }
  else if (orientation === Orientation.right) { x = 2 * (cx + cy); y = -(cx - cy); }
  else if (orientation === Orientation.bottom) { x = -2 * (cx - cy); y = -(cx + cy); }
  else if (orientation === Orientation.left) { x = -2 * (cx + cy); y = cx - cy; }
  return { x, y: y - walker.missileDamage };
}

/**
 * Pixel offset of a walker inside its tile, before the sprite offset: the native base, the progress step
 * and the figure height. Pyramid walkers and cross-country figures use their own offsets.
 * @param {Object} walker walker record fields
 * @param {number} facing image facing (0 to 7)
 * @param {number} orientation city orientation (Orientation value)
 * @returns {{x: number, y: number}} pixel offset from the tile's centre
 */
export function figureOffset(walker, facing, orientation) {
  if (walker.useCrossCountry) {
    const base = crossCountryOffset(walker, orientation);
    return { x: FIGURE_PIXEL_X + base.x, y: baseY(walker) + base.y };
  }
  const progress = progressOffset(facing, walker.progressOnTile);
  return {
    x: FIGURE_PIXEL_X + progress.x,
    y: baseY(walker) + progress.y - walker.currentHeight,
  };
}

/**
 * Base y of a figure: tall figures start lower in the tile, and a tall figure on a road is offset by
 * ROAD_RAISE_Y more (the native adds it to y).
 * @param {{type: number, isOnRoad: number}} walker walker record fields
 * @returns {number} base y in pixels
 */
function baseY(walker) {
  if (!isTallFigure(walker.type)) return FIGURE_BASE_Y;
  return TALL_FIGURE_BASE_Y + (walker.isOnRoad ? ROAD_RAISE_Y : 0);
}

/**
 * Top-left canvas position at which to draw a figure image.
 * The tile centre is shifted by the native tile half-size, so the figure offset is taken from the centre.
 * @param {{sx: number, sy: number}} centre canvas centre of the walker's tile (TILE_HALF_* are already included)
 * @param {{x: number, y: number}} offset figure offset from figureOffset
 * @param {{offsetX: number, offsetY: number}} sprite sprite offsets of the figure image
 * @returns {{left: number, top: number}} top-left corner in backing-store pixels
 */
export function figureTopLeft(centre, offset, sprite) {
  return {
    left: centre.sx + offset.x - sprite.offsetX,
    top: centre.sy + offset.y - sprite.offsetY,
  };
}

/**
 * Whether a walker record can be drawn: alive, placed on the map, holding an image and not a ghost. A ghost is a
 * soldier away in the kingdom (awayInKingdom) or another walker that is out of the city; native CityTop and CityGround
 * skip the ghosts (isGhost != 0).
 * @param {{state: number, imageId: number, isGhost?: number}} walker walker record fields
 * @returns {boolean} true when the walker should be drawn
 */
export function isDrawableWalker(walker) {
  return walker.state === WalkerState.Alive && walker.imageId > 0 && !walker.isGhost;
}

/**
 * Returns a figure image with its sprite offsets, starting the load on first use. The image is returned
 * once both its bitmap and its library record are decoded; until then null is returned, and the renderer's
 * onImageReady is called when it arrives.
 * @param {{sprites: Object, runtimeImages: Array, onImageReady: (Function|null), disposed: boolean}} renderer city renderer
 * @param {number} imageId runtime image id of the walker record
 * @returns {{bitmap: ImageBitmap, offsetX: number, offsetY: number} | null} the sprite, or null while loading
 */
export function walkerSprite(renderer, imageId) {
  let cache = spriteCaches.get(renderer);
  if (!cache) {
    cache = new Map();
    spriteCaches.set(renderer, cache);
  }
  const entry = cache.get(imageId);
  if (entry) return entry.state === SpriteState.ready ? entry.sprite : null;
  const record = { state: SpriteState.loading, sprite: null };
  cache.set(imageId, record);
  const location = locateRuntimeImage(renderer.runtimeImages, imageId);
  if (!location) {
    record.state = SpriteState.failed;
    return null;
  }
  Promise.all([
    renderer.sprites.library(location.library),
    renderer.sprites.bitmap(location.library, location.imageIndex, SG3_LAYER.full),
  ]).then(
    ([sg3, bitmap]) => {
      if (!bitmap) {
        record.state = SpriteState.failed;
        return;
      }
      if (renderer.disposed) {
        bitmap.close?.();
        return;
      }
      const { offsetX, offsetY } = sg3.images[location.imageIndex].animation;
      record.sprite = { bitmap, offsetX, offsetY };
      record.state = SpriteState.ready;
      renderer.onImageReady?.();
    },
    () => {
      record.state = SpriteState.failed;
    },
  );
  return null;
}

/**
 * Runtime image id a walker draws with. A type with a verified walk group (walkerImages.js) takes its group's
 * first runtime image plus the group offset for its facing and frame; other types keep the imageId of their record.
 * @param {{imageTags: Array, runtimeImages: Array}} renderer city renderer holding the image tables
 * @param {Object} walker walker record fields
 * @param {Map<number, number|null>} baseCache group base per group number, shared by one draw pass
 * @param {number} orientation city orientation (Orientation value)
 * @returns {number} runtime image id, or 0 when the walker has no image
 */
export function walkerRuntimeImageId(renderer, walker, baseCache, orientation) {
  const image = walkerImage(walker, { orientation });
  if (!image) return walker.imageId;
  if (!baseCache.has(image.group)) {
    baseCache.set(image.group, groupRuntimeId({ imageTags: renderer.imageTags, runtimeImages: renderer.runtimeImages }, image.group));
  }
  const base = baseCache.get(image.group);
  return base === null ? walker.imageId : base + image.offset;
}

/**
 * Draws one walker figure at its tile when its image is decoded.
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer
 * @param {Object} renderer the city renderer
 * @param {Object} walker walker record
 * @param {Map<number, number|null>} baseCache group base per group number, shared by one draw pass
 * @returns {void}
 */
function drawFigure(ctx, renderer, walker, baseCache) {
  const imageId = walkerRuntimeImageId(renderer, walker, baseCache, renderer.orientation);
  if (imageId <= 0) return;
  const sprite = walkerSprite(renderer, imageId);
  if (!sprite) return;
  const facing = imageFacing(figureFacing(walker), renderer.orientation);
  // Map x and y are relative to the map's start; the renderer works in grid columns and rows.
  const centre = renderer.tileCentre(walker.gridOffset % GRID_SIZE, Math.trunc(walker.gridOffset / GRID_SIZE));
  const offset = figureOffset(walker, facing, renderer.orientation);
  const { left, top } = figureTopLeft(centre, offset, sprite);
  ctx.drawImage(sprite.bitmap, Math.round(left), Math.round(top));
}

/**
 * Draws the walkers standing on one tile in the order of the tile chain (native CityDrawTop walker loops: a walker that
 * is not a ghost and has no monument walk mode is drawn, following nextWalkerIdOnSameTile from the walkerIds head).
 * Drawn walkers are added to `drawn`, so the later whole-city pass skips them.
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer
 * @param {Object} renderer the city renderer
 * @param {{walkers: Array<Object>}} state city state
 * @param {number} tile grid index of the tile
 * @param {Map<number, number|null>} baseCache group base per group number, shared by one draw pass
 * @param {Set<Object>} drawn walkers already drawn in this frame
 * @returns {void}
 */
export function drawTileWalkers(ctx, renderer, state, tile, baseCache, drawn) {
  const chain = ensureTileChain(state);
  let id = chain?.gridHeads[tile] ?? 0;
  for (let guard = 0; id > 0 && guard < CHAIN_GUARD; guard++) {
    const walker = state.walkers[id];
    if (!walker) return;
    if (walker.state === WalkerState.Alive && !walker.isGhost && (walker.monumentWalkMode ?? 0) === 0 && walker.gridOffset === tile) {
      drawFigure(ctx, renderer, walker, baseCache);
      drawn.add(walker);
    }
    id = walker.nextWalkerIdOnSameTile ?? 0;
  }
}

/**
 * Draws every alive walker after the buildings. Figures whose image is not decoded yet are skipped; the
 * renderer's onImageReady redraws them once the sprite arrives. Walkers that the row passes already drew
 * (drawTileWalkers, listed in `drawn`) are skipped.
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer
 * @param {{tileCentre: Function, sprites: Object, runtimeImages: Array, imageTags: Array, onImageReady: (Function|null), disposed: boolean, orientation: number}} renderer the city renderer
 * @param {{walkers: Array<Object>}} state city state from createCityState
 * @param {Set<Object>} [drawn] walkers drawn already in this frame
 * @returns {void}
 */
export function drawWalkers(ctx, renderer, state, drawn = new Set()) {
  const baseCache = new Map();
  for (const walker of state?.walkers ?? []) {
    if (walker.state !== WalkerState.Alive || drawn.has(walker)) continue;
    /* Native CityObjectLayers draws a ghost with a height timer (a wall sentry) on the high layer. */
    if (walker.isGhost && !(walker.heightAdjustedTicks > 0)) continue;
    drawFigure(ctx, renderer, walker, baseCache);
  }
}
