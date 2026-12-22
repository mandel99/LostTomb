/**
 * Small walker actions without movement of their own: the schoolchild, the worker, the seagulls, the protester, the
 * explosion cloud, the fishing spot and the static image walker. Each update runs one tick of one walker;
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/RecordQueries.c (SchoolchildUpdate, WorkerUpdate, FigureSeagullsAction,
 * ProtestorAction), game/walker/ExplosionLive.c (WalkerExplosionActionLive), game/walker/FishingSpotLive.c
 * (WalkerFishingSpotActionLive), game/walker/ServiceRoamersLive.c (WalkerStaticImageActionLive) and their bindings
 * in game/platform/WindowsSimulation.c (the image groups and the walkerActions table).
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { TerrainUsage } from "../routeSearch.js";
import { setImage } from "./common.js";
import { corpseWaitTick } from "../military/combat.js";
import { walkerCrossCountryAdvance } from "../military/projectiles.js";
import { MIGRANT_CORPSE_OFFSETS } from "../walkerImages.js";
import { crtRandom } from "../gods.js";

/** Walker type ids of the small walkers (WalkerTypeIds.h). */
export const MinorWalkerType = Object.freeze({
  explosion: 6,
  protester: 22,
  schoolchild: 28,
  worker: 35,
  staticImage: 63,
  seagulls: 65,
  fishingSpot: 95,
});

/** Native action state of a dying walker. */
const DYING = 4;
/** Image group of the schoolchild (spriteTags 588 of SchoolchildAction) and the ticks it lives. */
const SCHOOLCHILD_GROUP = 588;
const SCHOOLCHILD_TICKS = 21;
/** Roam length of a worker (WorkerUpdate). */
const WORKER_ROAM = 384;
/** Walk and corpse image groups of the protester (miscGroups 71 and 72), its frames and its ticks. */
const PROTESTER_GROUP = 71;
const PROTESTER_CORPSE_GROUP = 72;
const PROTESTER_FRAMES = 64;
const PROTESTER_TICKS = 200;
/** Facings of a walker image. */
const DIRECTIONS = 8;
/** Explosion clouds: the large and the small cloud group, frames and ticks per frame (ExplosionLive.c). */
const LARGE_CLOUD = Object.freeze({ group: 589, frames: 20 });
const SMALL_CLOUD = Object.freeze({ group: 582, frames: 15, ticks: 3 });
/** Fishing spot image group, animation frames and the base of its rest (FishingSpotLive.c). */
const FISHING_SPOT_GROUP = 585;
const FISHING_SPOT_FRAMES = 24;
const FISHING_SPOT_BASE_REST = 25;
/** Image group of the static image walker (ImageGroupStaticWalker). */
const STATIC_IMAGE_GROUP = 62;

/**
 * One tick of a schoolchild (native SchoolchildUpdate): it counts its ticks, is removed after 21, and draws the frame
 * of its tick count.
 * @param {Object} state city state
 * @param {Object} walker schoolchild walker record
 * @returns {void}
 */
function updateSchoolchild(state, walker) {
  const previous = walker.waitTicks ?? 0;
  walker.waitTicks = ((previous + 1) << 16) >> 16;
  if (previous > SCHOOLCHILD_TICKS) walker.state = WalkerState.Dead;
  setImage(walker, SCHOOLCHILD_GROUP, walker.waitTicks + 1);
}

/**
 * One tick of a worker (native WorkerUpdate): road walker with the long roam that dies when its home no longer lists it.
 * @param {Object} state city state with buildings
 * @param {Object} walker worker walker record
 * @returns {void}
 */
function updateWorker(state, walker) {
  const home = state.buildings[walker.buildingId];
  walker.terrainUsage = TerrainUsage.roads;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = WORKER_ROAM;
  if (!home || home.state !== BuildingState.InUse || home.walkerId !== walker.id) walker.state = WalkerState.Dead;
}

/**
 * One tick of the seagulls (native FigureSeagullsAction): a ghost that may cross any terrain.
 * @param {Object} state city state
 * @param {Object} walker seagulls walker record
 * @returns {void}
 */
function updateSeagulls(state, walker) {
  walker.terrainUsage = TerrainUsage.any;
  walker.isGhost = 1;
  walker.useCrossCountry = 1;
}

/**
 * One tick of a protester (native ProtestorAction): it animates in place for 200 ticks, then is removed; a dying
 * protester runs the corpse wait and draws its corpse.
 * @param {Object} state city state
 * @param {Object} walker protester walker record
 * @returns {void}
 */
function updateProtester(state, walker) {
  walker.terrainUsage = TerrainUsage.roads;
  walker.animationFrame = (walker.animationFrame + 1) & 255;
  if (walker.animationFrame >= PROTESTER_FRAMES) walker.animationFrame = 0;
  walker.cartImageId = 0;
  if (walker.actionState === DYING) corpseWaitTick(state, walker);
  walker.waitTicks = ((walker.waitTicks + 1) << 16) >> 16;
  if (walker.waitTicks > PROTESTER_TICKS) {
    walker.state = WalkerState.Dead;
    walker.animationFrame = 0;
  }
  if (walker.actionState === DYING) {
    setImage(walker, PROTESTER_CORPSE_GROUP, MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2)]);
  } else {
    setImage(walker, PROTESTER_GROUP, walker.animationFrame * DIRECTIONS);
  }
}

/**
 * One tick of an explosion cloud (native WalkerExplosionActionLive): a large cloud (a ship's explosion, shipOrder set)
 * or a small one plays its frames while it drifts along its cross-country setup, then is removed.
 * @param {Object} state city state
 * @param {Object} walker explosion walker record
 * @returns {void}
 */
function updateExplosion(state, walker) {
  walker.useCrossCountry = 1;
  const large = (walker.shipOrder ?? 0) !== 0;
  const cloud = large ? LARGE_CLOUD : SMALL_CLOUD;
  const ticks = large ? (walker.id & 1) + 1 : SMALL_CLOUD.ticks;
  walker.progressOnTile = (((walker.progressOnTile ?? 0) + 1) << 24) >> 24;
  if (walker.progressOnTile >= ticks * cloud.frames) walker.state = WalkerState.Dead;
  walkerCrossCountryAdvance(state, walker, walker.crossCountrySetup?.speedMultiplier ?? 0);
  setImage(walker, cloud.group, Math.trunc(walker.progressOnTile / ticks));
}

/**
 * One tick of a fishing spot (native WalkerFishingSpotActionLive): it plays its 24 frames, drawing a new random rest
 * on each, then rests on the last frame for 25 ticks plus that rest before it starts again.
 * @param {Object} state city state with rng and crtRandom
 * @param {Object} walker fishing spot walker record
 * @returns {void}
 */
function updateFishingSpot(state, walker) {
  walker.isGhost = 0;
  walker.isBoat = 1;
  walker.cartImageId = 0;
  if (walker.animationFrame >= FISHING_SPOT_FRAMES) {
    walker.animationFrame = FISHING_SPOT_FRAMES;
    walker.waitTicks += 1;
    if (walker.waitTicks >= (walker.fishingRestTicks ?? 0) + FISHING_SPOT_BASE_REST) {
      walker.waitTicks = 0;
      walker.animationFrame = 0;
    }
  } else {
    walker.animationFrame += 1;
    state.rng?.advance();
    walker.fishingRestTicks = (crtRandom(state) % 100) & 255;
  }
  setImage(walker, FISHING_SPOT_GROUP, walker.animationFrame);
}

/**
 * One tick of a static image walker (native WalkerStaticImageActionLive): it always draws the first static image.
 * @param {Object} state city state
 * @param {Object} walker static image walker record
 * @returns {void}
 */
function updateStaticImage(state, walker) {
  setImage(walker, STATIC_IMAGE_GROUP, 0);
}

/** Walker types whose native action is the empty action (WalkerActionNone): none, chariot racer and funeral walker. */
const NO_ACTION_TYPES = Object.freeze([0, 72, 94]);

/**
 * The empty action of the types without behaviour (native WalkerActionNone, a single return): the walker stays as it is.
 * @returns {void}
 */
function noAction() {}

/**
 * Update function per small walker type id.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [MinorWalkerType.explosion]: updateExplosion,
  [MinorWalkerType.protester]: updateProtester,
  [MinorWalkerType.schoolchild]: updateSchoolchild,
  [MinorWalkerType.worker]: updateWorker,
  [MinorWalkerType.staticImage]: updateStaticImage,
  [MinorWalkerType.seagulls]: updateSeagulls,
  [MinorWalkerType.fishingSpot]: updateFishingSpot,
  ...Object.fromEntries(NO_ACTION_TYPES.map((type) => [type, noAction])),
});
