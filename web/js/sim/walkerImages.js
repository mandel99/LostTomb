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
});

/**
 * Walk image group and frame count per walker type. A type that is absent here has no verified group.
 * @type {Readonly<Record<number, {group: number, frames: number, directions: number}>>}
 */
export const walkerImageGroups = Object.freeze({
  [WalkerTypeNumber.laborSeeker]: { group: WalkerImageGroup.laborSeekerWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.teacher]: { group: WalkerImageGroup.teacherWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.librarian]: { group: WalkerImageGroup.librarianWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.dentist]: { group: WalkerImageGroup.dentistWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.physician]: { group: WalkerImageGroup.physicianWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.apothecary]: { group: WalkerImageGroup.apothecaryWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.embalmer]: { group: WalkerImageGroup.embalmerWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
  [WalkerTypeNumber.missionary]: { group: WalkerImageGroup.laborSeekerWalk, frames: WALKER_ANIMATION_FRAMES, directions: WALKER_DIRECTION_COUNT },
});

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
 * @param {{type: number, direction: number, previousDirection: number, animationFrame: number}} walker walker record fields
 * @param {{orientation?: number}} [context] city context; orientation defaults to 0
 * @returns {{group: number, offset: number} | null} group and offset, or null when the type has no verified group
 */
export function walkerImage(walker, context = {}) {
  const entry = walkerImageGroups[walker.type];
  if (!entry) return null;
  const orientation = context.orientation ?? 0;
  const frame = walker.animationFrame % entry.frames;
  const facing = walkerImageFacing(walkerFacing(walker), orientation);
  return { group: entry.group, offset: frame * entry.directions + facing };
}
