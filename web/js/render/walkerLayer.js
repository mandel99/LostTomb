/**
 * Walker (figure) layer of the city map. Port of the native CityDrawWalker (game/rendering/WalkerDraw.c).
 *
 * The native record already holds the figure's image: `imageId` is set by the walker's own code, which picks
 * the figure type's image group, the facing and the animation frame. The draw step only positions that image:
 * it shifts the image by the figure's pixel progress across its tile, the height of the figure, and the image's
 * sprite offset, then draws it at the tile's diamond.
 *
 * Carts, spear shadows, ship sails, the standard bearer's pole, health bar and legion icon and the map flag with its number
 * are drawn with their figure (native CityDrawWalker switch). Pyramid walkers are placed by pyramidDraw.js (native
 * PyramidWalkerPixelOffset). The row passes draw the walkers of each tile (drawTileWalkers); the walkers whose height
 * timer runs are drawn again over the finished city (drawHighTileWalkers, native CityDrawHighWalkers).
 *
 * Walker fields read here, by their native names: type, state, direction, previousDirection, imageId, x, y,
 * progressOnTile, isOnRoad, currentHeight, useCrossCountry, crossCountryX, crossCountryY, missileDamage.
 */
import { WalkerState } from "../sim/cityState.js";
import { locateRuntimeImage } from "../core/startup.js";
import { DIAMOND_LEFT, Orientation } from "./cityGeometry.js";
import { SG3_LAYER } from "../assets/sg3.js";
import { walkerImage, walkerImageGroups, cartSpriteGroup, WALKER_ANIMATION_FRAMES, WALKER_DIRECTION_COUNT } from "../sim/walkerImages.js";
import { groupRuntimeId } from "../sim/buildingImages.js";
import { ensureTileChain, isOnTile } from "../sim/tileChain.js";
import { drawFlagNumber } from "./flagNumber.js";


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
/** Half of the 58-pixel tile width, the native tileHalfWidth a figure is shifted by from the tile's left edge. */
const VIEWPORT_HALF_WIDTH = 29;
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
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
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
  // A pyramid walker stands at its work position: the step progress and height do not apply (native pyramidWalkMode >= 1).
  if ((walker.monumentWalkMode ?? 0) >= 1) return { x: FIGURE_PIXEL_X, y: baseY(walker) };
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
 * The native takes the figure offset from the tile's origin plus half of the tile size; the half width is one pixel less
 * than the drawn centre.
 * @param {{sx: number, sy: number}} centre canvas centre of the walker's tile (TILE_HALF_* are already included)
 * @param {{x: number, y: number}} offset figure offset from figureOffset
 * @param {{offsetX: number, offsetY: number}} sprite sprite offsets of the figure image
 * @returns {{left: number, top: number}} top-left corner in backing-store pixels
 */
export function figureTopLeft(centre, offset, sprite) {
  return {
    left: centre.sx - DIAMOND_LEFT + VIEWPORT_HALF_WIDTH + offset.x - sprite.offsetX,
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
 * Returns a figure image with its sprite offsets. A picture whose library is in memory (preloadWalkerSprites opens the
 * figure libraries) is decoded on its first use, so a figure never misses a frame. Otherwise the load starts, null is
 * returned until the picture is decoded, and the renderer's onImageReady is called when it arrives.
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
  const record = { state: SpriteState.loading, sprite: null, ready: null };
  cache.set(imageId, record);
  const location = locateRuntimeImage(renderer.runtimeImages, imageId);
  if (!location) {
    record.state = SpriteState.failed;
    return null;
  }
  let now = null;
  try {
    now = renderer.sprites.bitmapNow?.(location.library, location.imageIndex) ?? null;
  } catch {
    // An image without a size cannot be decoded; the native draws nothing for it.
    record.state = SpriteState.failed;
    return null;
  }
  if (now) {
    const { animation, width, height } = now.record;
    record.sprite = { bitmap: now.bitmap, offsetX: animation.offsetX, offsetY: animation.offsetY, width, height };
    record.state = SpriteState.ready;
    return record.sprite;
  }
  record.ready = Promise.all([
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
      const { animation, width, height } = sg3.images[location.imageIndex];
      record.sprite = { bitmap, offsetX: animation.offsetX, offsetY: animation.offsetY, width, height };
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

/** Walker type ids of the cart draw cases (WalkerTypeIds.h). */
const CartType = Object.freeze({
  immigrant: 1, emigrant: 2, deliveryMan: 4, warehouseman: 9, charioteer: 13, docker: 38, enemyChariot: 45, egyptianChariot: 56,
  nativeTrader: 58, javelin: 60, standardBearer: 14, mapFlag: 36, spear: 71, hunterSpear: 74, transport: 77, warship: 78, frog: 106,
});
/** Pixels a cart sits above the figure base (native CartRaiseY), a spear shadow below it (MissileShadowY) and a sail above (SailRaiseY). */
const CART_RAISE_Y = 10;
const MISSILE_SHADOW_Y = 10;
const SAIL_RAISE_Y = 24;
/** Image facing of the bottom-right direction, which draws the figure before its cart (WalkerDirectionBottomRight). */
const FACING_BOTTOM_RIGHT = 3;
/** Image groups of the legion icons (ImageGroupLegionStandard) and the standard bearer's health bars (ImageGroupLegionHealth). */
const LEGION_STANDARD_GROUP = 396;
const LEGION_HEALTH_GROUP = 493;
/** Pixel offset of a map flag's number from the flag's draw position, and the health bar divisor and base (native WalkerDraw.c). */
const FLAG_NUMBER_X = 9;
const FLAG_NUMBER_Y = 14;
const HEALTH_STRENGTH_ROUND = 3;
const HEALTH_STRENGTH_STEP = 5;
const HEALTH_BAR_BASE = 20;

/**
 * Number shown on a map flag from the flag's resource id (native FlagNumber): the flags are numbered per group of ids.
 * @param {number} id walker resourceId of the flag
 * @returns {number} number to draw, 0 for none
 */
export function flagNumber(id) {
  if (id >= 4 && id <= 12) return id - 3;
  if (id >= 14 && id <= 21) return id - 13;
  if (id >= 22 && id <= 25) return id - 21;
  if (id >= 26 && id <= 29) return id - 25;
  if (id >= 30 && id <= 32) return id - 29;
  if (id >= 50 && id <= 65) return id - 49;
  return 0;
}

/**
 * Runtime image id of the cart or shadow a walker draws with: the picture of its load (group and offset set by the cart
 * code) or the runtime image id the walker code stored in cartImageId.
 * @param {Object} renderer the city renderer
 * @param {Object} walker walker record
 * @param {Map<number, number|null>} baseCache group base per group number
 * @returns {number} runtime image id, 0 when the walker has no cart
 */
function cartRuntimeImageId(renderer, walker, baseCache) {
  if (!walker.cartImageId) return 0;
  if (!walker.cartImage) return walker.cartImageId > 1 ? walker.cartImageId : 0;
  const { group, offset } = walker.cartImage;
  if (!baseCache.has(group)) baseCache.set(group, groupRuntimeId({ imageTags: renderer.imageTags, runtimeImages: renderer.runtimeImages }, group));
  const base = baseCache.get(group);
  return base === null ? 0 : base + offset;
}

/**
 * Runtime image id of the first image of an image group, cached per draw pass.
 * @param {Object} renderer the city renderer
 * @param {number} group image group number
 * @param {Map<number, number|null>} baseCache group base per group number
 * @returns {number|null} first runtime image id, or null when the group is not loaded
 */
function legionGroupBase(renderer, group, baseCache) {
  if (!baseCache.has(group)) baseCache.set(group, groupRuntimeId({ imageTags: renderer.imageTags, runtimeImages: renderer.runtimeImages }, group));
  return baseCache.get(group);
}

/** Walker type of a ballista (WalkerTypeIds.h) and the pixels its javelin starts above the machine's height (CityDrawWalker). */
const BALLISTA_TYPE = 62;
const BALLISTA_JAVELIN_RAISE = 18;

/**
 * Pixels a flying javelin is raised when a ballista shot it (CityDrawWalker): the machine's own height and a fixed part.
 * The javelin's building id holds the walker id of its shooter.
 * @param {{walkers?: Array<Object>}} state city state
 * @param {Object} walker walker record
 * @returns {number} pixels upwards, 0 for every other walker
 */
export function ballistaRaise(state, walker) {
  if (walker.type !== CartType.javelin || !walker.useCrossCountry) return 0;
  const shooter = state?.walkers?.[walker.buildingId];
  return shooter?.type === BALLISTA_TYPE ? BALLISTA_JAVELIN_RAISE + (shooter.currentHeight ?? 0) : 0;
}

/**
 * Draws one walker figure at its tile when its image is decoded. While the renderer has a selected walker, only that
 * walker is drawn and its corner is kept in `selectedCorner` (native selectedX and selectedY).
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer
 * @param {Object} renderer the city renderer
 * @param {{formations: Array<Object>}} state city state (the standard bearer reads its formation)
 * @param {Object} walker walker record
 * @param {Map<number, number|null>} baseCache group base per group number, shared by one draw pass
 * @param {{sx: number, sy: number}|null} [centreOverride] tile centre to draw from instead of the walker's tile (the pyramid
 *   walkers, whose position comes from their work position)
 * @returns {void}
 */
export function drawFigure(ctx, renderer, state, walker, baseCache, centreOverride = null) {
  const imageId = walkerRuntimeImageId(renderer, walker, baseCache, renderer.orientation);
  if (imageId <= 0) return;
  const sprite = walkerSprite(renderer, imageId);
  if (!sprite) return;
  const facing = imageFacing(figureFacing(walker), renderer.orientation);
  // Map x and y are relative to the map's start; the renderer works in grid columns and rows.
  const centre = centreOverride ?? renderer.tileCentre(walker.gridOffset % GRID_SIZE, Math.trunc(walker.gridOffset / GRID_SIZE));
  const offset = figureOffset(walker, facing, renderer.viewTurn);
  offset.y -= ballistaRaise(state, walker);
  const { left, top } = figureTopLeft(centre, offset, sprite);
  if (renderer.selectedWalker) {
    if (walker !== renderer.selectedWalker) return;
    renderer.selectedCorner = { left, top };
  }
  const cartId = cartRuntimeImageId(renderer, walker, baseCache);
  const cart = cartId > 0 ? walkerSprite(renderer, cartId) : null;
  if (!cart) {
    // Without a cart picture (none, or still loading) the spear case still draws nothing before its shadow is ready.
    ctx.drawImage(sprite.bitmap, Math.round(left), Math.round(top));
    return;
  }
  const figure = (lift = 0) => ctx.drawImage(sprite.bitmap, Math.round(left), Math.round(top + lift));
  const drawAt = (picture, x, y) => ctx.drawImage(picture.bitmap, Math.round(x), Math.round(y));
  const drawCart = (x, y) => ctx.drawImage(cart.bitmap, Math.round(x), Math.round(y));
  // Native cartX and cartY: the figure base without its own sprite offset, the cart's sprite offset and the raise.
  const cartX = centre.sx - DIAMOND_LEFT + VIEWPORT_HALF_WIDTH + offset.x - FIGURE_PIXEL_X - cart.offsetX;
  const cartY = centre.sy + offset.y - CART_RAISE_Y - cart.offsetY;
  const offsetX = walker.cartOffsetX ?? 0;
  const offsetY = walker.cartOffsetY ?? 0;
  switch (walker.type) {
    case CartType.standardBearer: {
      const formation = state.formations?.[walker.formationIndex];
      if (!formation || formation.requestEventId >= 0) return;
      const standardBase = legionGroupBase(renderer, LEGION_STANDARD_GROUP, baseCache);
      const icon = standardBase === null ? null : walkerSprite(renderer, standardBase + formation.legionId);
      if (formation.shipWalkerId) {
        if (icon) drawAt(icon, left, top - cart.height);
        return;
      }
      figure();
      const healthBase = legionGroupBase(renderer, LEGION_HEALTH_GROUP, baseCache);
      const health = healthBase === null ? null
        : walkerSprite(renderer, healthBase - Math.trunc((formation.strength + HEALTH_STRENGTH_ROUND) / HEALTH_STRENGTH_STEP) + HEALTH_BAR_BASE);
      if (health) drawAt(health, left, top);
      drawAt(cart, left, top - cart.height);
      if (icon) drawAt(icon, left, top - icon.height - cart.height);
      return;
    }
    case CartType.mapFlag:
      if (walker.x < 0 || walker.y < 0) return;
      {
        const lift = walker.animationFrame & 1 ? -1 : 0;
        figure(lift);
        drawAt(cart, left, top + lift - cart.height);
        const number = flagNumber(walker.resourceId);
        if (number) drawFlagNumber(ctx, renderer, number, left + FLAG_NUMBER_X, top + lift + FLAG_NUMBER_Y);
      }
      return;
    case CartType.deliveryMan:
    case CartType.docker:
    case CartType.warehouseman: {
      // The native adds the city orientation (0, 2, 4 or 6), not the quarter turn.
      let facing = (walker.direction | 0) + renderer.orientation;
      if (facing >= DIRECTION_COUNT) facing -= DIRECTION_COUNT;
      if (facing === FACING_BOTTOM_RIGHT) {
        figure();
        drawCart(offsetX + cartX, offsetY + cartY);
      } else {
        drawCart(offsetX + cartX, offsetY + cartY);
        figure();
      }
      return;
    }
    case CartType.immigrant: case CartType.emigrant: case CartType.frog: case CartType.nativeTrader:
    case CartType.charioteer: case CartType.egyptianChariot: case CartType.enemyChariot:
      if (offsetY >= 0) {
        figure();
        drawCart(offsetX + left, offsetY + top);
      } else {
        drawCart(offsetX + left, offsetY + top);
        figure();
      }
      return;
    case CartType.hunterSpear: case CartType.javelin: case CartType.spear:
      drawCart(left, top + MISSILE_SHADOW_Y);
      figure();
      return;
    case CartType.transport: case CartType.warship:
      figure();
      drawCart(offsetX + cartX, offsetY + cartY - SAIL_RAISE_Y);
      return;
    default:
      figure();
  }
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
 * @param {(walker: Object) => boolean} [shown] false for a walker the current overlay leaves out
 * @returns {void}
 */
export function drawTileWalkers(ctx, renderer, state, tile, baseCache, drawn, shown = null) {
  const chain = ensureTileChain(state);
  let id = chain?.gridHeads[tile] ?? 0;
  for (let guard = 0; id > 0 && guard < CHAIN_GUARD; guard++) {
    const walker = state.walkers[id];
    if (!walker) return;
    if (walker.state === WalkerState.Alive && !walker.isGhost && (walker.monumentWalkMode ?? 0) === 0 && walker.gridOffset === tile) {
      if (!shown || shown(walker)) drawFigure(ctx, renderer, state, walker, baseCache);
      drawn.add(walker);
    }
    id = walker.nextWalkerIdOnSameTile ?? 0;
  }
}

/**
 * Draws the walkers of one tile whose height timer runs, over the finished city (native CityDrawHighWalkers: the
 * tile chain is walked and every walker with heightAdjustedTicks set is drawn, the ghost of a wall sentry included).
 * This pass has no walker selection (native InfoRenderSelectedScene passes 0), so a selected walker is set aside.
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer
 * @param {Object} renderer the city renderer
 * @param {{walkers: Array<Object>}} state city state
 * @param {number} tile grid index of the tile
 * @param {((walker: Object) => boolean) | null} [shown] false for a walker the current overlay leaves out
 * @returns {void}
 */
export function drawHighTileWalkers(ctx, renderer, state, tile, shown = null) {
  const selected = renderer.selectedWalker;
  const chain = ensureTileChain(state);
  let id = chain?.gridHeads[tile] ?? 0;
  for (let guard = 0; id > 0 && guard < CHAIN_GUARD; guard++) {
    const walker = state.walkers[id];
    if (!walker) return;
    if (walker.state === WalkerState.Alive && (walker.heightAdjustedTicks ?? 0) !== 0 && walker.gridOffset === tile
      && (!shown || shown(walker))) {
      renderer.selectedWalker = null;
      drawFigure(ctx, renderer, state, walker, new Map());
      renderer.selectedWalker = selected;
    }
    id = walker.nextWalkerIdOnSameTile ?? 0;
  }
}

/** Walker type of the fish shoals (WalkerTypeIds.h FishWalker). */
const FISH_WALKER_TYPE = 95;

/**
 * Draws every alive walker after the buildings. Figures whose image is not decoded yet are skipped; the
 * renderer's onImageReady redraws them once the sprite arrives. Walkers that the row passes already drew
 * (drawTileWalkers, listed in `drawn`) are skipped.
 * @param {CanvasRenderingContext2D} ctx canvas context of the city renderer
 * @param {{tileCentre: Function, sprites: Object, runtimeImages: Array, imageTags: Array, onImageReady: (Function|null), disposed: boolean, orientation: number}} renderer the city renderer
 * @param {{walkers: Array<Object>}} state city state from createCityState
 * @param {Set<Object>} [drawn] walkers drawn already in this frame
 * @param {(walker: Object) => boolean} [shown] false for a walker the current overlay leaves out
 * @returns {void}
 */
export function drawWalkers(ctx, renderer, state, drawn = new Set(), shown = null) {
  const baseCache = new Map();
  const chain = state?.walkers ? ensureTileChain(state) : null;
  for (const walker of state?.walkers ?? []) {
    if (walker.state !== WalkerState.Alive || drawn.has(walker)) continue;
    // A walker with a monument walk mode is drawn by the pyramid part it works on (render/pyramidDraw.js), never here.
    if ((walker.monumentWalkMode ?? 0) !== 0) continue;
    /* A ghost is drawn only by the high layer, when its height timer runs (drawHighTileWalkers). */
    if (walker.isGhost) continue;
    /* A fish shoal off its tile list (the river of blood took it off) is not drawn, as the native tile walk skips it. */
    if (walker.type === FISH_WALKER_TYPE && chain && !isOnTile(chain, walker)) continue;
    if (shown && !shown(walker)) continue;
    drawFigure(ctx, renderer, state, walker, baseCache);
  }
}

/**
 * Names of the loaded figure libraries: the main, second main, ambient, Egyptian and enemy sprites. They are the
 * libraries after the first one that carry no system images (skip 0).
 * @param {Array<{name: string, count: number, skip: number}>} runtimeImages runtime image table
 * @returns {string[]} library names
 */
export function figureLibraries(runtimeImages) {
  return runtimeImages.filter((entry, slot) => slot > 0 && entry.count > 0 && entry.skip === 0).map((entry) => entry.name);
}

/** Number of cart resource ids whose cart groups are preloaded (resource ids start at 0 for the default cart). */
const CART_RESOURCE_COUNT = 40;
/** Images in a cart group (three load classes of eight images). */
const CART_GROUP_IMAGES = 24;

/**
 * Makes every figure picture the city can show available before the view opens (the native loading step holds all walker
 * images). The figure libraries are read into memory, so their pictures are decoded on first use within the frame that
 * draws them. Of the walk groups of the walker table, the groups of the walkers alive now and the cart groups, only the
 * pictures whose files are not in memory are decoded here, because those would miss their first frame.
 * @param {Object} renderer the city renderer
 * @param {Array<Object>} walkers walker records of the loaded city
 * @param {number} orientation city orientation
 * @returns {Promise<void>} resolves when all pictures are decoded
 */
export async function preloadWalkerSprites(renderer, walkers, orientation) {
  await Promise.all(figureLibraries(renderer.runtimeImages).map((name) => renderer.sprites.open?.(name)?.catch(() => {})));
  const groups = new Map();
  for (const entry of Object.values(walkerImageGroups)) groups.set(entry.group, entry.frames * entry.directions);
  for (const walker of walkers ?? []) {
    if (!walker || walker.state !== WalkerState.Alive) continue;
    const image = walkerImage(walker, { orientation });
    if (image && !groups.has(image.group)) groups.set(image.group, WALKER_ANIMATION_FRAMES * WALKER_DIRECTION_COUNT);
    if (walker.cartImage && !groups.has(walker.cartImage.group)) groups.set(walker.cartImage.group, CART_GROUP_IMAGES);
  }
  for (let resource = 0; resource <= CART_RESOURCE_COUNT; resource++) groups.set(cartSpriteGroup(resource), CART_GROUP_IMAGES);
  const ids = [];
  for (const [group, count] of groups) {
    const base = groupRuntimeId({ imageTags: renderer.imageTags, runtimeImages: renderer.runtimeImages }, group);
    for (let offset = 0; base !== null && offset < count; offset++) ids.push(base + offset);
  }
  for (const walker of walkers ?? []) if (walker?.state === WalkerState.Alive && walker.imageId > 0) ids.push(walker.imageId);
  const waiting = ids.filter((id) => {
    const location = locateRuntimeImage(renderer.runtimeImages, id);
    return location && !renderer.sprites.isInMemory?.(location.library, location.imageIndex);
  });
  const batch = 24;
  for (let at = 0; at < waiting.length && !renderer.disposed; at += batch) {
    await Promise.all(waiting.slice(at, at + batch).map((id) => {
      walkerSprite(renderer, id);
      return spriteCaches.get(renderer)?.get(id)?.ready ?? null;
    }));
  }
}
