/**
 * Sled and sled puller helpers for hauling stone to monument sites: which leaders keep a sled behind them, the gap a
 * sled keeps while following, the sled's image group per resource and the facing index.
 * Original owners: game/walker/SledLive.c (WalkerSledActionLive, SledImageGroup) and game/walker/SledPullerLive.c.
 */
import { SLED_IMAGE_GROUPS } from "./walkerImages.js";

/** Walker types of the sled chain (walker/WalkerTypeIds.h). */
export const SledWalkerType = Object.freeze({ laborer: 85, sled: 86, sledPuller: 96 });

/** Laborer actions that keep a sled behind them (native SledLeaderKeepsSled, walker/WalkerActionIds.h). */
const LABORER_SLED_ACTIONS = Object.freeze(new Set([17, 18, 19, 20, 23, 34, 35, 31, 26, 29, 30, 36]));
/** Laborer actions that keep a puller behind them (native SledLeaderKeepsPuller: as the sled list, without hauling to a tomb). */
const LABORER_PULLER_ACTIONS = Object.freeze(new Set([17, 18, 19, 20, 23, 34, 35, 31, 26, 29, 30]));
/** Walker actions while waiting for and riding a ferry (walker/WalkerMotionIds.h). */
const FERRY_ACTIONS = Object.freeze(new Set([6, 7]));

/** Sled puller action that follows its leader (SledActionFollowing) and sled actions (SledWaiting, SledUnloading). */
export const SledAction = Object.freeze({ following: 8, waiting: 6, unloading: 29 });

/** Gap used by a sled that is not unloading (native default of WalkerSledActionLive). */
const DEFAULT_FOLLOW_GAP = 12;
/** Gap used by a sled puller that is not unloading its sled (native default of WalkerSledPullerActionLive). */
const DEFAULT_PULLER_FOLLOW_GAP = 7;

/**
 * Whether a walker keeps its sled behind it (native SledLeaderKeepsSled): a laborer while hauling or waiting at a
 * monument, a sled puller that is itself following.
 * @param {{type: number, actionState: number}} leader the walker a sled follows
 * @returns {boolean} true when the sled stays attached
 */
export function leaderKeepsSled(leader) {
  if (leader.type === SledWalkerType.laborer) {
    return LABORER_SLED_ACTIONS.has(leader.actionState) || FERRY_ACTIONS.has(leader.actionState);
  }
  return leader.type === SledWalkerType.sledPuller && leader.actionState === SledAction.following;
}

/**
 * Whether a walker keeps its sled puller behind it (native SledLeaderKeepsPuller): a laborer while hauling or waiting
 * at a monument (not while hauling to a tomb), a sled puller that is itself following.
 * @param {{type: number, actionState: number}} leader the walker a puller follows
 * @returns {boolean} true when the puller stays attached
 */
export function leaderKeepsPuller(leader) {
  if (leader.type === SledWalkerType.laborer) {
    return LABORER_PULLER_ACTIONS.has(leader.actionState) || FERRY_ACTIONS.has(leader.actionState);
  }
  return leader.type === SledWalkerType.sledPuller && leader.actionState === SledAction.following;
}

/**
 * Follow gap of a sled behind its leader (native WalkerSledActionLive). A sled that is unloading keeps a gap from its
 * queue position, clamped to one to twelve; any other moving sled uses twelve.
 * @param {number} sledAction action state of the sled
 * @param {number} position queue position of the puller
 * @param {number} waitTicks wait counter of the sled
 * @returns {number} gap in tiles
 */
export function sledFollowGap(sledAction, position, waitTicks) {
  if (sledAction !== SledAction.unloading) return DEFAULT_FOLLOW_GAP;
  const gap = position * 7 - waitTicks + 5;
  return Math.min(DEFAULT_FOLLOW_GAP, Math.max(1, gap));
}

/**
 * Follow gap of a sled puller behind its leader (native WalkerSledPullerActionLive). A puller while its sled unloads
 * keeps a gap from its queue position, clamped to one to seven; otherwise seven.
 * @param {number} sledAction action state of the sled the puller pulls
 * @param {number} position queue position of the puller
 * @param {number} waitTicks wait counter of the sled
 * @returns {number} gap in tiles
 */
export function pullerFollowGap(sledAction, position, waitTicks) {
  if (sledAction !== SledAction.unloading) return DEFAULT_PULLER_FOLLOW_GAP;
  return Math.min(DEFAULT_PULLER_FOLLOW_GAP, Math.max(1, position * 7 - waitTicks));
}

/**
 * Sled image group for a resource (native SledImageGroup): the moving group and the standing group of each cargo.
 * Lamps and copper share one moving group; the default cargo uses the copper moving group.
 * @param {number} resource ResourceId carried by the sled
 * @param {boolean} moving true when the sled walks loaded toward its target
 * @returns {number} native image group number
 */
export function sledImageGroup(resource, moving) {
  const pair = SLED_IMAGE_GROUPS[resource] ?? SLED_IMAGE_GROUPS.default;
  return moving ? pair[0] : pair[1];
}

/**
 * Facing index of a walker image (native direction arithmetic): the walker direction relative to the view
 * orientation, wrapped into the eight facings.
 * @param {number} direction walker direction, 0 to 7
 * @param {number} orientation view orientation, 0 to 7
 * @returns {number} facing index, 0 to 7
 */
export function sledFacing(direction, orientation) {
  const facing = direction - orientation;
  return facing < 0 ? facing + 8 : facing;
}
