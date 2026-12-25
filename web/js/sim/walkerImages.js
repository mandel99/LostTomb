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

/** Builder image groups: the rows of the native image group table that the carpenter, bricklayer and stone mason actions
 * read (the walkImage, deathImage, workImage and carryImage cells of game/walker/CarpenterLive.h); the carpenter has no
 * carry group. The original's saved games hold these pictures: a walking stone mason draws from group 189. */
export const BuilderImageGroup = Object.freeze({
  carpenter: Object.freeze({ walk: 184, corpse: 185, work: 186 }),
  bricklayer: Object.freeze({ walk: 148, corpse: 149, work: 150, carry: 151 }),
  stonemason: Object.freeze({ walk: 189, corpse: 190, work: 191, carry: 194 }),
  tombArtisan: Object.freeze({ walk: 694, corpse: 695, work: 697 }),
});

/** Sled puller image groups (native SledPullerLive: pullImage is the laborer haul group, walkImage the puller walk group).
 * A puller on side 1 draws haul, a puller on side 0 draws walk. */
export const SledPullerImageGroup = Object.freeze({ haul: LaborerImageGroup.haul, walk: 161 });

/** Sled image groups per stone resource: [moving, standing] (native SledImageGroup of game/walker/SledLive.c). */
export const SLED_IMAGE_GROUPS = Object.freeze({
  [ResourceId.PlainStone]: [213, 206],
  [ResourceId.Limestone]: [214, 207],
  [ResourceId.Granite]: [215, 208],
  [ResourceId.Copper]: [218, 686],
  [ResourceId.Sandstone]: [217, 210],
  [ResourceId.Lamps]: [218, 698],
  [ResourceId.Marble]: [216, 209],
  default: [218, 211],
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
  38: { group: 165, frames: 12, directions: 8 },
  /* Market trader walk group (ImageGroupMarketTraderWalk) and the delivery boy carrier sprite (ImageGroupCarrierSprite). */
  26: { group: 57, frames: 12, directions: 8 },
  66: { group: 48, frames: 12, directions: 8 },
  /* Immigrant, emigrant and homeless walk groups (MigrantActionsLive.c: GroupImmigrantWalk, GroupEmigrantWalk, GroupHomelessWalk). */
  1: { group: 53, frames: 12, directions: 8 },
  2: { group: 41, frames: 12, directions: 8 },
  3: { group: 51, frames: 12, directions: 8 },
});

/**
 * Corpse group of the migrant walkers (MigrantActionsLive.c: GroupImmigrantCorpse, GroupEmigrantCorpse,
 * GroupHomelessCorpse), by walker type; they draw it while dying on dry land (CorpseImage).
 * @type {Readonly<Record<number, number>>}
 */
const MIGRANT_CORPSE_GROUPS = Object.freeze({ 1: 54, 2: 42, 3: 52 });

/** Corpse image group of each service roamer (native corpseGroup of the WalkerServiceAction table), by type id. */
const SERVICE_CORPSE_GROUPS = Object.freeze({ 5: 246, 29: 97, 30: 241, 31: 222, 32: 111, 33: 220, 34: 235, 64: 246, 87: 99 });

/** Corpse frame offset per two wait steps of a dying migrant (corpseOffsets of MigrantActionsLive.c, index (waitTicks / 2) & 63). */
export const MIGRANT_CORPSE_OFFSETS = Object.freeze([
  0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
  5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
  6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
]);

/** Cart offset of each facing as x and y (the native cartOffsets table of the cart pushers, the traders and the emigrant). */
export const CART_OFFSETS = Object.freeze([
  [13, -7], [18, -1], [12, 7], [0, 11], [-13, 6], [-18, -1], [-13, -7], [0, -12],
]);

/** Action state of a dying walker (WalkerActionDying in WalkerActionIds.h). */
const WALKER_ACTION_DYING = 4;

/**
 * Walk image group and frame count per walker type: the service and cargo types of the base table plus the ported types.
 * @type {Readonly<Record<number, {group: number, frames: number, directions: number}>>}
 */
export const walkerImageGroups = Object.freeze({ ...BASE_WALKER_IMAGE_GROUPS, ...PORTED_WALKER_IMAGE_GROUPS });

/**
 * Image groups of the locust swarm: the flying swarm and the eating swarm (ImageGroups of LocustLive.c, SwarmGroup and
 * EatGroup) and the animation frame count. The locust update sets imageId itself, so these are not in walkerImageGroups.
 * @type {Readonly<{swarm: number, eat: number, frames: number}>}
 */
export const LOCUST_IMAGE_GROUPS = Object.freeze({ swarm: 689, eat: 691, frames: 6 });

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
  if (walker.imageGroup) return { group: walker.imageGroup, offset: walker.imageOffset ?? 0 };
  return walkTableImage(walker, context.orientation ?? 0);
}

/**
 * Walk picture of a walker whose action stores none: the corpse frames while it dies, else the walk frame of its type for
 * its facing (the image tail of the roaming service walkers, the cart pushers and the bazaar walkers).
 * @param {{type: number, direction: number, previousDirection: number, animationFrame: number, actionState?: number, waitTicks?: number}} walker walker record fields
 * @param {number} orientation city orientation
 * @returns {{group: number, offset: number} | null} group and offset, or null when the type has no walk group here
 */
function walkTableImage(walker, orientation) {
  const entry = walkerImageGroups[walker.type];
  if (!entry) return null;
  const corpseGroup = MIGRANT_CORPSE_GROUPS[walker.type] ?? SERVICE_CORPSE_GROUPS[walker.type];
  if (corpseGroup && walker.actionState === WALKER_ACTION_DYING) {
    return { group: corpseGroup, offset: MIGRANT_CORPSE_OFFSETS[(Math.trunc((walker.waitTicks ?? 0) / 2)) & 63] };
  }
  const frame = walker.animationFrame % entry.frames;
  const facing = walkerImageFacing(walkerFacing(walker), orientation);
  return { group: entry.group, offset: frame * entry.directions + facing };
}

/** Value of imageId while a walker's action runs: an action that stores no picture leaves it (updateWalkers). */
export const IMAGE_UNSET = -1;
/** Value of imageId of a picture chosen as group and offset (setImage) until storeWalkerImages resolves it. */
export const IMAGE_PENDING = -2;
/**
 * Walker types whose action stores every picture itself: a tick that stores none keeps the last picture, because the native
 * action returns before its image tail (the herd animals that choose where to graze, HerdActionsLive.c).
 */
const SELF_IMAGED_TYPES = Object.freeze(new Set([69, 70]));

/**
 * Sets the picture a walker's action chose: an image group and an offset inside it. The image tail of the walker tick
 * (storeWalkerImages) turns them into the runtime image id that the native action writes. Group 0 hides the walker
 * (native imageId 0).
 * @param {Object} walker walker record (imageGroup, imageOffset and imageId are updated)
 * @param {number} group image group number (game/assets/ImageGroups.h), 0 for no picture
 * @param {number} offset image offset inside the group
 * @returns {void}
 */
export function setImage(walker, group, offset) {
  walker.imageGroup = group;
  walker.imageOffset = offset;
  walker.imageId = group ? IMAGE_PENDING : 0;
}
/** Value of cartImageId of a cart picture kept as group and offset (cartImage) until storeWalkerImages resolves it. */
export const CART_IMAGE_PENDING = 1;

/**
 * First runtime image of an image group through the host's lookup, remembered for one pass over the walkers.
 * @param {{groupBaseOf?: ((group: number) => number|null)|null}} state city state
 * @param {number} group image group number
 * @param {Map<number, number|null>} bases group bases resolved in this pass
 * @returns {number|null} first runtime image id, or null when no loaded library holds the group
 */
function passGroupBase(state, group, bases) {
  if (!bases.has(group)) bases.set(group, state.groupBaseOf ? state.groupBaseOf(group) ?? null : null);
  return bases.get(group);
}

/**
 * Stores the pictures of a walker after its action. The native action routines end by writing a runtime image id into
 * imageId and cartImageId, and the city draws those ids (zero draws nothing). An action that wrote no image id itself draws
 * the group and offset it chose (setImage) or the walk image of its type; a cart picture kept as group and offset becomes
 * its runtime image id. A picture whose group no loaded library holds keeps the id the record held.
 * @param {{groupBaseOf?: ((group: number) => number|null)|null, orientation?: number}} state city state
 * @param {Object} walker walker record (imageId and cartImageId are updated)
 * @param {number} stored image id the record held before the action
 * @param {Map<number, number|null>} bases group bases resolved in this pass
 * @returns {void}
 */
export function storeWalkerImages(state, walker, stored, bases) {
  let image = null;
  if (walker.imageId === IMAGE_PENDING || (walker.imageId === IMAGE_UNSET && stored === IMAGE_PENDING)) {
    // A picture chosen this tick, or one chosen outside the walker tick that no tick has stored yet.
    image = { group: walker.imageGroup, offset: walker.imageOffset ?? 0 };
  } else if (walker.imageId === IMAGE_UNSET && !SELF_IMAGED_TYPES.has(walker.type)) {
    image = walkTableImage(walker, state.orientation ?? 0);
  }
  if (walker.imageId === IMAGE_UNSET || walker.imageId === IMAGE_PENDING) {
    const base = image ? passGroupBase(state, image.group, bases) : null;
    walker.imageId = base === null ? Math.max(stored, 0) : base + image.offset;
  }
  if (walker.cartImageId === CART_IMAGE_PENDING && walker.cartImage) {
    const base = passGroupBase(state, walker.cartImage.group, bases);
    if (base !== null) walker.cartImageId = base + walker.cartImage.offset;
  }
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

/**
 * Image groups of the enemy and kingdom soldiers (game/assets/ImageGroups.h: ImageGroupKingdomArcher, Infantry,
 * Chariot and their attack groups) and of the chariot cart sprite (the CartGroup of EnemySoldierLive.c). Each soldier
 * group is followed by its death group (+1) and fight group (+2).
 */
export const EnemySoldierImageGroup = Object.freeze({
  kingdomArcher: 649, kingdomArcherAttack: 651, kingdomInfantry: 653, kingdomChariot: 656, kingdomChariotAttack: 658,
  chariotCart: 152,
});

/** Image groups of the spear sprites: the hunter spear and its shadow, the enemy spear and its shadow (ImageGroups.h). */
export const SpearImageGroup = Object.freeze({ hunterSpear: 39, hunterSpearShadow: 40, enemySpear: 621, enemySpearShadow: 620 });

/** Spear sprite groups as a list, for the group bases the hosts resolve (hostConfig.js). */
export const SPEAR_IMAGE_GROUPS = Object.freeze(Object.values(SpearImageGroup));

/** Ship sprite groups as the native host passes them (WindowsSimulation.c BindShips): the warship uses the carpenter
 * walk, corpse and work groups for its sail, sink and idle sprites; the transport ship uses its own groups and the swept
 * groups; both share the sinking ship wreck and the selection marker. */
export const ShipImageGroup = Object.freeze({
  warshipSail: 180, warshipSink: 181, warshipIdle: 182, transportSail: 73, transportSink: 74, transportIdle: 75,
  transportSailSwept: 702, transportSinkSwept: 703, transportIdleSwept: 704,
  sinkingShip: 588, shipMarker: 495,
});

/** Ship sprite groups as a list, for the group bases the hosts resolve (hostConfig.js). */
export const SHIP_IMAGE_GROUPS = Object.freeze(Object.values(ShipImageGroup));

/** Image groups of the Bedouin infantry: walk, corpse and attack (ImageGroupBedouinWalk, Corpse and Attack of ImageGroups.h). */
export const BEDOUIN_IMAGE_GROUPS = Object.freeze({ walk: 590, death: 591, fight: 592 });

/** Image groups that the enemy, Bedouin and kingdom soldiers read, including their death and fight groups (for hostConfig). */
export const ENEMY_SOLDIER_IMAGE_GROUPS = Object.freeze([
  ...[100, 103, 106, 253, 257, 266, 649, 653, 656].flatMap((group) => [group, group + 1, group + 2]),
  EnemySoldierImageGroup.chariotCart, ...Object.values(BEDOUIN_IMAGE_GROUPS),
]);

/** Corpse frame offset per wait step of a dying soldier (walkerCorpseOffsets in WindowsSimulation.c; index waitTicks / 2). */
export const ENEMY_CORPSE_OFFSETS = Object.freeze([
  0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
  5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
  6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
]);

/** Missile frame offset per combat step of a volley (walkerMissileOffsets; index combatDelay / 2, zero past the table). */
export const ENEMY_MISSILE_OFFSETS = Object.freeze([
  0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5,
  ...new Array(112).fill(0),
]);

/** Image counts of the one-sheet enemy groups: fight images (12 frames of 8 directions), corpse images, short corpses. */
export const SHEET_FIGHT_IMAGES = 96;
/** Image group of the indigenous native guard: the alternate infantry walk (native ImageGroupInfantryWalkAlternate). */
export const NATIVE_SENTRY_IMAGE_GROUP = 257;
export const SHEET_CORPSE_IMAGES = 144;
export const SHORT_SHEET_CORPSE_IMAGES = 104;

/** Facing that marks a soldier's fight pose (SoldierFightFacing in EnemySoldierLive.c). */
export const SOLDIER_FIGHT_FACING = 11;

/** Action states that the sheet images read (WalkerActionIds.h): dying, fighting, and the enemy regrouping state. */
const SHEET_DYING_ACTION = 4;
const SHEET_FIGHTING_ACTION = 5;
const SHEET_REGROUPING_ACTION = 9;

/** Clamps a wait or combat counter to a corpse or missile table index. */
function tableIndex(value, length) {
  return Math.min(Math.trunc(value / 2), length - 1);
}

/**
 * Fight image of a soldier of a walk group (native FightImage): the first twelve combat steps use the direction only,
 * then each pair of steps moves one frame of eight directions.
 * @param {number} combatDelay the soldier's combat delay (frame)
 * @param {number} direction image direction 0 to 7
 * @param {number} fight first image of the fight group
 * @returns {number} image id
 */
export function fightSoldierImage(combatDelay, direction, fight) {
  if (combatDelay < 12) return direction + fight;
  return direction + Math.trunc((combatDelay - 12) / 2) * 8 + fight;
}

/**
 * Dying image of a soldier of a walk group (native SoldierImage dying branch): the death group plus the corpse offset.
 * @param {number} waitTicks the dying walker's wait counter
 * @param {number} death first image of the death group
 * @returns {number} image id
 */
export function dyingSoldierImage(waitTicks, death) {
  return death + ENEMY_CORPSE_OFFSETS[tableIndex(waitTicks, ENEMY_CORPSE_OFFSETS.length)];
}

/**
 * Volley image of a regrouping archer of a walk group (native SoldierImage volley branch): the missile offset of its
 * combat step, eight directions per frame, on the fight group.
 * @param {number} combatDelay the archer's combat delay
 * @param {number} direction image direction 0 to 7
 * @param {number} fight first image of the fight group
 * @returns {number} image id
 */
export function volleySoldierImage(combatDelay, direction, fight) {
  return direction + ENEMY_MISSILE_OFFSETS[tableIndex(combatDelay, ENEMY_MISSILE_OFFSETS.length)] * 8 + fight;
}

/**
 * Image of a sheet archer (native SheetArcherImage, types 46 skirmisher and 52 heavy barbarian archer, sheet = the
 * infantry walk alternate group): the fight-facing walk, the fight, the volley, the corpse, or the walk.
 * @param {{direction: number, actionState: number, animationFrame: number, combatDelay: number, waitTicks: number}} walker soldier record
 * @param {number} direction published image direction 0 to 7
 * @param {number} sheet first image of the sheet group
 * @returns {number} image id
 */
export function sheetArcherImage(walker, direction, sheet) {
  if (walker.direction === SOLDIER_FIGHT_FACING) return direction + walker.animationFrame * 8 + sheet;
  if (walker.actionState === SHEET_FIGHTING_ACTION) return direction + sheet;
  if (walker.actionState === SHEET_REGROUPING_ACTION) {
    return direction + ENEMY_MISSILE_OFFSETS[tableIndex(walker.combatDelay, ENEMY_MISSILE_OFFSETS.length)] * 8 +
      SHEET_FIGHT_IMAGES + sheet;
  }
  if (walker.actionState === SHEET_DYING_ACTION) {
    return ENEMY_CORPSE_OFFSETS[tableIndex(walker.waitTicks, ENEMY_CORPSE_OFFSETS.length)] + sheet + SHEET_CORPSE_IMAGES;
  }
  return direction + walker.animationFrame * 8 + sheet;
}

/**
 * Image of a sheet heavy infantryman (native WalkerEnemyHeavyInfantryActionLive, type 48; sheet = the chariot walk
 * alternate group): the fight walk, the corpse, or the walk.
 * @param {{direction: number, actionState: number, animationFrame: number, waitTicks: number}} walker soldier record
 * @param {number} direction published image direction 0 to 7
 * @param {number} sheet first image of the sheet group
 * @returns {number} image id
 */
export function sheetHeavyInfantryImage(walker, direction, sheet) {
  if (walker.direction === SOLDIER_FIGHT_FACING || walker.actionState === SHEET_FIGHTING_ACTION) {
    return direction + (walker.animationFrame >> 1) * 8 + SHEET_FIGHT_IMAGES + sheet;
  }
  if (walker.actionState === SHEET_DYING_ACTION) {
    return ENEMY_CORPSE_OFFSETS[tableIndex(walker.waitTicks, ENEMY_CORPSE_OFFSETS.length)] + sheet + SHEET_CORPSE_IMAGES;
  }
  return direction + walker.animationFrame * 8 + sheet;
}

/**
 * Image of a sheet heavy archer (native WalkerEnemyHeavyArcherActionLive, type 47; sheet = the infantry walk alternate
 * group): the short corpse of a dying soldier that is not in its fight facing, else the walk.
 * @param {{direction: number, actionState: number, animationFrame: number, waitTicks: number}} walker soldier record
 * @param {number} direction published image direction 0 to 7
 * @param {number} sheet first image of the sheet group
 * @returns {number} image id
 */
export function sheetHeavyArcherImage(walker, direction, sheet) {
  if (walker.direction !== SOLDIER_FIGHT_FACING && walker.actionState === SHEET_DYING_ACTION) {
    return ENEMY_CORPSE_OFFSETS[tableIndex(walker.waitTicks, ENEMY_CORPSE_OFFSETS.length)] + sheet + SHORT_SHEET_CORPSE_IMAGES;
  }
  return direction + walker.animationFrame * 8 + sheet;
}

/**
 * Frame of the charioteer charge image by attack step (native soldierFrameTables, table 1 of SoldierLive.c, read at
 * attackImageOffset / 2). The charge image is the charge group plus frame * 8 plus the direction.
 */
export const CHARIOT_CHARGE_FRAMES = Object.freeze([
  0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 1, 2, 3, 4, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
]);

/** Image groups of the charioteer attack (native ImageGroupChariotAttack and its alternate). */
export const ChariotAttackImageGroup = Object.freeze({ main: 108, alternate: 268 });

/**
 * Image offset of a charging charioteer within its attack group (native SoldierImage charge branch, action 20): the
 * charge frame of the attack step plus the direction. A walker without an attack step keeps the walk image.
 * @param {number} attackImageOffset attack step of the walker (0 means none)
 * @param {number} direction image direction 0 to 7
 * @returns {number} offset from the group's first image, or -1 when the walker has no attack step
 */
export function chariotChargeOffset(attackImageOffset, direction) {
  if (attackImageOffset === 0) return -1;
  const step = Math.min(attackImageOffset >> 1, CHARIOT_CHARGE_FRAMES.length - 1);
  return CHARIOT_CHARGE_FRAMES[step] * 8 + direction;
}

/** Image groups of the ferry boat (native ImageGroupFerrySail, FerrySink, FerryIdle, the swept groups and the wreck). */
export const FERRY_IMAGE_GROUPS = Object.freeze({
  sail: 177,
  sink: 178,
  idle: 179,
  sailSwept: 705,
  sinkSwept: 706,
  idleSwept: 707,
  wreck: 588,
});

/** Frames of the ferry sinking animation and of the wreck (native SinkFrames and WreckFrames). */
export const FERRY_IMAGE_FRAMES = Object.freeze({ sink: 33, wreck: 22 });

/** Ferry action states that mean sailing (native FerryActionToFarDock and FerryActionToHomeDock). */
const FERRY_SAILING_ACTIONS = Object.freeze({ first: 9, last: 10 });

/** Walker action of a sinking boat (native WalkerActionDying). */
const FERRY_DYING_ACTION = 4;

/**
 * Picks the image of a ferry boat (native FerryImage). The facing is the walker's direction, or its previous one
 * when the direction is not a facing, turned by the view orientation. A dying boat shows the sinking frames and then
 * the wreck; a sailing boat shows the sail frames by its animation frame; an idle boat shows the idle facing.
 * @param {{direction: number, previousDirection: number, actionState: number, animationFrame: number, waitTicks: number}} walker boat record fields
 * @param {number} orientation view orientation, a WalkerDirection value 0 to 7
 * @param {boolean} swept true when a map sweep has passed the boat, which selects the swept groups
 * @returns {{group: number, offset: number}} the image group and the image offset in it
 */
export function ferryBoatImage(walker, orientation, swept) {
  const facing = walker.direction >= 8 ? walker.previousDirection : walker.direction;
  let imageDirection = facing - orientation;
  if (imageDirection < 0) imageDirection += 8;
  const groups = FERRY_IMAGE_GROUPS;
  if (walker.actionState === FERRY_DYING_ACTION) {
    if (walker.waitTicks < FERRY_IMAGE_FRAMES.sink) {
      return { group: swept ? groups.sinkSwept : groups.sink, offset: Math.trunc(walker.waitTicks / 3) + Math.trunc(imageDirection / 8) };
    }
    return { group: groups.wreck, offset: Math.min(walker.waitTicks - FERRY_IMAGE_FRAMES.sink, FERRY_IMAGE_FRAMES.wreck) };
  }
  if (walker.actionState >= FERRY_SAILING_ACTIONS.first && walker.actionState <= FERRY_SAILING_ACTIONS.last) {
    return { group: swept ? groups.sailSwept : groups.sail, offset: Math.trunc(walker.animationFrame / 3) * 8 + imageDirection };
  }
  return { group: swept ? groups.idleSwept : groups.idle, offset: imageDirection };
}
