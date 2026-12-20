/**
 * Walker figure images: which image group a walker type draws, and the image offset inside that group for the
 * facing and the animation frame. Port of the walk-image formula of the roaming service walkers
 * (game/walker/ServiceRoamersLive.c, RoamerWithHomeWalker): the image is the group's first image plus
 * animationFrame * DIRECTION_COUNT plus the facing relative to the city orientation.
 * Original owners: game/walker/ServiceRoamersLive.c (AnimationFrames, Directions and the walk groups of the
 * roamer actions), game/walker/WalkerTypeIds.h (type numbers), game/assets/ImageGroups.h (group numbers).
 *
 * Only the roaming service types whose walk group is verified are listed. Other types keep the imageId that
 * their record already holds until their walk groups are ported.
 */
import { walkerFacing } from "./walkers.js";
import { ResourceId } from "./buildMenu.js";

/** Facings of a walking figure: eight consecutive images per animation frame (WalkerMotionIds.h). */
export const WALKER_DIRECTION_COUNT = 8;
/** Animation frames of a walking figure before it wraps to frame 0 (AnimationFrames, ServiceRoamersLive.c). */
export const WALKER_ANIMATION_FRAMES = 12;
/** Facing order inside one animation frame: image offset = frame * 8 + facing, facings 0 (top) to 7 (top left). */
export const WALKER_DIRECTION_ORDER = Object.freeze([0, 1, 2, 3, 4, 5, 6, 7]);

/** Walker type numbers of the roaming service figures (WalkerTypeIds.h). */
export const WalkerTypeNumber = Object.freeze({
  laborSeeker: 5,
  dentist: 31,
  physician: 32,
  apothecary: 33,
  embalmer: 34,
  teacher: 29,
  librarian: 30,
  missionary: 64,
  cartPusher: 4,
  warehouseman: 9,
  marketBuyer: 39,
  marketTrader: 26,
});

/** Native walk image groups of the roamer actions (the numbers passed to RoamerWithHomeWalker). */
export const WalkerImageGroup = Object.freeze({
  laborSeekerWalk: 245,
  /* The missionary (ShortRoam) walks with group 245 as well. */
  teacherWalk: 96,
  librarianWalk: 240,
  dentistWalk: 221,
  physicianWalk: 110,
  apothecaryWalk: 219,
  embalmerWalk: 234,
  /* Cart pusher and warehouseman walk with the same group; the cart pusher dies with its own group. */
  cartPusherWalk: 82,
  cartPusherDeath: 83,
  warehousemanWalk: 82,
  marketBuyerWalk: 55,
  marketBuyerCorpse: 56,
});

/** Laborer image groups (game/assets/ImageGroups.h: ImageGroupLaborer*); the laborer draws them by action, see laborerWalkers.js. */
export const LaborerImageGroup = Object.freeze({
  walk: 155,
  corpse: 156,
  work: 157,
  haul: 160,
});

/** Base image group of the cart sprites of the early resources; the resource id is added to it (CartResourceSpriteGroup). */
export const CART_SPRITE_GROUP_BASE = 116;

/**
 * Native image groups of the player soldiers (game/assets/ImageGroups.h: ImageGroupArcherWalk, InfantryWalk,
 * ChariotWalk and their Alternate variants) and of the legion standard (ImageGroupStandardFlag, StandardPole).
 * The walk groups hold 12 frames of 8 facings; the walk image is group + frame * 8 + facing (SoldierLive.c).
 */
export const SoldierImageGroup = Object.freeze({
  walk: Object.freeze({ archer: 100, infantry: 103, charioteer: 106 }),
  alternateWalk: Object.freeze({ archer: 253, infantry: 257, charioteer: 266 }),
});

/** Standard bearer image groups: the flag (ImageGroupStandardFlag) and the pole (ImageGroupStandardPole). */
export const StandardBearerImageGroup = Object.freeze({ flag: 323, pole: 395 });

/**
 * Walk image group and frame count per walker type. A type that is absent here has no verified group.
 * @type {Readonly<Record<number, {group: number, frames: number, directions: number}>>}
 */
const BASE_WALKER_IMAGE_GROUPS = Object.freeze({
  [WalkerTypeNumber.laborSeeker]: { group: WalkerImageGroup.laborSeekerWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.teacher]: { group: WalkerImageGroup.teacherWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.librarian]: { group: WalkerImageGroup.librarianWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.dentist]: { group: WalkerImageGroup.dentistWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.physician]: { group: WalkerImageGroup.physicianWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.apothecary]: { group: WalkerImageGroup.apothecaryWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.embalmer]: { group: WalkerImageGroup.embalmerWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.missionary]: { group: WalkerImageGroup.laborSeekerWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.cartPusher]: { group: WalkerImageGroup.cartPusherWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.warehouseman]: { group: WalkerImageGroup.warehousemanWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.marketBuyer]: { group: WalkerImageGroup.marketBuyerWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
});

/**
 * Walk image group, frame count and facing count of the walker types ported in walkerTypes/*.js. The numbers are the
 * walk groups of the native action routines (game/walker/*Live.c, the ImageGroups of game/assets/ImageGroups.h) and
 * the images of the walker table of game/platform/WindowsSimulation.c. Types whose group depends on the state or the
 * palette (festival priest, hunter, fishing boat) keep their group in walker.imageGroup, set by their update.
 * Frame counts: 12 walk frames for the walking figures (EntertainerLive.c, TraderLive.c, LumberjackLive.c, ...); the
 * frog and the bird keep their own frame counts in their updates (FrogLive.c, BirdLive.c), so they are not listed here.
 * @type {Readonly<Record<number, {group: number, frames: number, directions: number}>>}
 */
const PORTED_WALKER_IMAGE_GROUPS = Object.freeze({
  15: { group: 169, frames: 12, directions: 8 },
  16: { group: 230, frames: 12, directions: 8 },
  17: { group: 167, frames: 12, directions: 8 },
  18: { group: 171, frames: 12, directions: 8 },
  105: { group: 679, frames: 12, directions: 8 },
  69: { group: 195, frames: 12, directions: 8 },
  70: { group: 607, frames: 12, directions: 8 },
  73: { group: 223, frames: 12, directions: 8 },
  19: { group: 597, frames: 12, directions: 8 },
  58: { group: 82, frames: 12, directions: 8 },
  21: { group: 91, frames: 12, directions: 8 },
  75: { group: 112, frames: 12, directions: 8 },
  90: { group: 76, frames: 12, directions: 8 },
  23: { group: 71, frames: 12, directions: 8 },
  24: { group: 687, frames: 12, directions: 8 },
  11: { group: 100, frames: 12, directions: 8 },
  12: { group: 103, frames: 12, directions: 8 },
  13: { group: 106, frames: 12, directions: 8 },
  88: { group: 59, frames: 12, directions: 8 },
  89: { group: 251, frames: 12, directions: 8 },
  25: { group: 173, frames: 12, directions: 8 },
});

/**
 * Walk image group and frame count per walker type: the service and cargo types of the base table plus the ported types.
 * @type {Readonly<Record<number, {group: number, frames: number, directions: number}>>}
 */
export const walkerImageGroups = Object.freeze({ ...BASE_WALKER_IMAGE_GROUPS, ...PORTED_WALKER_IMAGE_GROUPS });

/**
 * Turns a walker facing into the image facing relative to the city orientation (the native subtracts the
 * orientation and adds DIRECTION_COUNT when the result is negative).
 * @param {number} facing facing 0 to 7 from walkerFacing
 * @param {number} orientation city orientation (Orientation value 0 to 7)
 * @returns {number} image facing 0 to 7
 */
export function walkerImageFacing(facing, orientation) {
  const relative = facing - orientation;
  return relative < 0 ? relative + WALKER_DIRECTION_COUNT : relative;
}

/**
 * Returns the image group and image offset a walker draws with, for its type, facing and animation frame.
 * The caller adds the group's runtime base image to the offset.
 * @param {{type: number, direction: number, previousDirection: number, animationFrame: number, imageGroup?: number, imageOffset?: number}} walker walker record fields; imageGroup and imageOffset, when an update set them, win over the table
 * @param {{orientation?: number}} [context] city context; orientation defaults to 0
 * @returns {{group: number, offset: number} | null} group and offset, or null when the type has no verified group
 */
export function walkerImage(walker, context = {}) {
  const orientation = context.orientation ?? 0;
  if (walker.imageGroup) return { group: walker.imageGroup, offset: walker.imageOffset ?? 0 };
  const entry = walkerImageGroups[walker.type];
  if (!entry) return null;
  const frame = walker.animationFrame % entry.frames;
  const facing = walkerImageFacing(walkerFacing(walker), orientation);
  return { group: entry.group, offset: frame * entry.directions + facing };
}

/**
 * Sprite group of the cart carrying a resource (native CartResourceSpriteGroup): resources 1 to Granite use
 * the base group plus the resource id, the others have their own groups, and unknown resources use the base group.
 * @param {number} resource resource id
 * @returns {number} the cart image group
 */
export function cartSpriteGroup(resource) {
  if (resource >= 1 && resource <= ResourceId.Granite) return CART_SPRITE_GROUP_BASE + resource;
  switch (resource) {
    case ResourceId.Chariots: return 144;
    case ResourceId.Copper: return 146;
    case ResourceId.Sandstone: return 147;
    case ResourceId.Oil: return 674;
    case ResourceId.Henna: return 675;
    case ResourceId.Paint: return 676;
    case ResourceId.Lamps: return 677;
    case ResourceId.Marble: return 678;
    default: return CART_SPRITE_GROUP_BASE;
  }
}

/**
 * Picks the cart image of a walker (native WalkerCartImageLive, cart pusher branch): the load size selects the
 * image offset (up to 200 units offset 0, up to 400 offset 8, above offset 16); the stone resources always use
 * offset 0. An empty cart has no image of its own and returns null (the caller draws the default cart).
 * @param {{carriedAmount?: number, resourceId?: number}} walker walker load fields
 * @returns {{group: number, offset: number}|null} cart image group and offset, or null for an empty cart
 */
export function cartImageFor(walker) {
  const amount = walker.carriedAmount ?? 0;
  const resource = walker.resourceId ?? 0;
  if (amount <= 0) return null;
  let offset = amount <= CART_LIGHT_LOAD ? 0 : amount <= CART_MEDIUM_LOAD ? CART_MEDIUM_OFFSET : CART_HEAVY_OFFSET;
  if (STONE_RESOURCES.includes(resource)) offset = 0;
  return { group: cartSpriteGroup(resource), offset };
}

/** Load up to which the cart uses the first image of its group. */
const CART_LIGHT_LOAD = 200;
/** Load up to which the cart uses the medium image offset. */
const CART_MEDIUM_LOAD = 400;
/** Image offset of a medium load (the group holds eight images per load class). */
const CART_MEDIUM_OFFSET = 8;
/** Image offset of a heavy load. */
const CART_HEAVY_OFFSET = 16;
/** Stone resources (Bricks, PlainStone, Limestone, Granite, Sandstone, Marble) always draw the first image. */
export const STONE_RESOURCES = Object.freeze([ResourceId.Bricks, ResourceId.PlainStone, ResourceId.Limestone,
  ResourceId.Granite, ResourceId.Sandstone, ResourceId.Marble]);
