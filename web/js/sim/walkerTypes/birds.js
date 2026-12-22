/**
 * Birds: flocks of birds graze near their herd, fly off when they are alarmed and die in a short animation.
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/BirdLive.c (WalkerBirdActionLive, Graze, Fly, Flee; FlyGroup 153, DeathGroup 154),
 * game/walker/AnimalChoices.c (the spot search, see herdAnimals.js).
 *
 * The melee is the WalkerMelee tick of combat.js; the die sound is state.walkerHooks.die or
 * the request of sim/walkerSoundRequests.js. The reaction is sim/animalReact.js; the flight uses the doubled speed mode.
 */
import { WalkerDirection, removeHeldRoute } from "../walkers.js";
import { setDead, setImage, moveWalker } from "./common.js";
import { corpseWaitTick, meleeTick } from "../military/combat.js";
import { walkerKindSound } from "../walkerSoundRequests.js";
import { reactHerdAnimal } from "../animalReact.js";
import { buildingOf } from "../storage.js";
import { BuildingState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { AnimalAction, countAnimal, findAnimalSpot, ANIMAL_SPOT_OFFSETS, TERRAIN_USAGE_ANIMAL } from "./herdAnimals.js";

/** Walker type id of the birds (game/walker/WalkerTypeIds.h Birds). */
export const BIRD_TYPE = 68;

/** Image group of the flying bird (native FlyGroup). */
const FLY_GROUP = 153;
/** Image group of the dying bird (native DeathGroup). */
const DEATH_GROUP = 154;
/** Frames of the flight animation of a bird before it wraps (native animationFrame limit). */
const FLY_FRAMES = 50;
/** Animation frames per flight picture (native image step, animationFrame / 2). */
const FLY_STEP = 2;
/** Ticks a bird rests after it lands (native waitTicks of 150 to 299). */
const REST_BASE_TICKS = 150;
/** Random span of the rest after landing. */
const REST_SPAN_TICKS = 150;
/** Ticks of a killed bird before the death animation starts. */
const KILLED_LIMIT = 500;
/** Death frames shown before the body is removed (native waitTicks of 25). */
const DEATH_FRAMES = 25;
/** Motion states shared with the animals (WalkerMotionIds.h dying 4 and fighting 5). */
const DYING = 4;
const FIGHTING = 5;

/**
 * Makes a bird wait at its herd for a while and then sets out for a spot near the herd (native Graze).
 * @param {Object} state city state with rng and formations (optional)
 * @param {Object} walker bird walker record
 * @returns {void}
 */
function graze(state, walker) {
  walker.waitTicks -= 1;
  if (walker.waitTicks > 0) return;
  const formation = state.formations?.[walker.formationIndex];
  const value = state.rng.advance().random1_15Bit;
  if (!formation) {
    walker.waitTicks = 100;
    return;
  }
  const spot = findAnimalSpot(state, formation.homeX, formation.homeY, value & 15, walker.x, walker.y);
  if (spot >= 0 && spot < ANIMAL_SPOT_OFFSETS.length) {
    walker.destinationX = ANIMAL_SPOT_OFFSETS[spot][0] + formation.homeX;
    walker.destinationY = ANIMAL_SPOT_OFFSETS[spot][1] + formation.homeY;
    walker.actionState = AnimalAction.movingAlt;
  } else {
    walker.waitTicks = 100;
  }
}

/**
 * Flies a bird one step toward its spot; a bird that arrives rests (native Fly).
 * @param {Object} state city state
 * @param {Object} walker bird walker record
 * @returns {void}
 */
function fly(state, walker) {
  moveWalker(state, walker, 1);
  if (walker.direction === WalkerDirection.reroute) {
    removeHeldRoute(walker);
  } else if (walker.direction === WalkerDirection.lost) {
    setDead(walker);
  } else if (walker.direction === WalkerDirection.arrived) {
    const value = state.rng.advance().random1_15Bit;
    walker.direction = walker.previousDirection;
    walker.actionState = AnimalAction.resting;
    walker.waitTicks = (value % REST_SPAN_TICKS) + REST_BASE_TICKS;
  }
}

/**
 * Flees a bird at double speed and turns it to alert when it stops (native Flee).
 * @param {Object} state city state
 * @param {Object} walker bird walker record
 * @returns {void}
 */
function flee(state, walker) {
  moveWalker(state, walker, 2, true);
  if (walker.direction === WalkerDirection.reroute) {
    removeHeldRoute(walker);
  } else if (walker.direction === WalkerDirection.lost || walker.direction === WalkerDirection.arrived) {
    walker.direction = walker.previousDirection;
    walker.actionState = AnimalAction.alert;
  }
}

/**
 * Updates one bird for one tick (native WalkerBirdActionLive).
 * @param {Object} state city state with rng, orientation and optional walkerHooks
 * @param {Object} walker bird walker record
 * @returns {void}
 */
export function updateBird(state, walker) {
  walker.frameTick ??= 0;
  walker.framesPerImage ??= 8;
  walker.waitTicks ??= 0;
  walker.frameTick += 1;
  countAnimal(state);
  const lodge = buildingOf(state, walker.hunterBuildingId);
  if (!lodge || lodge.buildingType !== BuildingType.HuntingLodge || (lodge.assignedWalkerCount ?? 0) === 0
    || lodge.state !== BuildingState.InUse || (lodge.numWorkers ?? 0) === 0) walker.hunterBuildingId = 0;
  if (walker.frameTick >= walker.framesPerImage) {
    walker.frameTick = 0;
    walker.animationFrame += 1;
  }
  walker.terrainUsage = TERRAIN_USAGE_ANIMAL;
  walker.useCrossCountry = 0;
  walker.isGhost = 0;
  walker.animationFrame += 1;
  if (walker.animationFrame >= FLY_FRAMES) walker.animationFrame = 0;
  switch (walker.actionState) {
    case DYING:
      (state.walkerHooks?.corpseTick ?? corpseWaitTick)(state, walker);
      break;
    case FIGHTING:
      (state.walkerHooks?.melee ?? meleeTick)(state, walker);
      break;
    case AnimalAction.idle:
    case AnimalAction.resting:
      graze(state, walker);
      break;
    case AnimalAction.moving:
    case AnimalAction.movingAlt:
      fly(state, walker);
      break;
    case AnimalAction.killed:
      if (walker.waitTicks === 0) (state.walkerHooks?.die ?? walkerKindSound)(state, walker);
      walker.waitTicks += 1;
      if (walker.waitTicks > KILLED_LIMIT) walker.actionState = DYING;
      break;
    case AnimalAction.alert:
    case AnimalAction.alertAlt:
      (state.walkerHooks?.react ?? reactHerdAnimal)(state, walker);
      break;
    case AnimalAction.fleeing:
    case AnimalAction.fleeingAlt:
      flee(state, walker);
      break;
    case AnimalAction.hidden:
      walker.waitTicks -= 1;
      if (walker.waitTicks <= 0) {
        walker.frameTick = 0;
        walker.framesPerImage = 8;
        walker.actionState = AnimalAction.idle;
      }
      walker.imageGroup = 0;
      walker.imageOffset = 0;
      return;
    default:
      walker.actionState = AnimalAction.idle;
      break;
  }
  setBirdImage(walker);
}

/**
 * Sets the image of a bird: the death frames while it dies, else the flight frame of its animation.
 * @param {Object} walker bird walker record
 * @returns {void}
 */
function setBirdImage(walker) {
  if (walker.actionState === DYING || walker.actionState === AnimalAction.killed) {
    if (walker.waitTicks >= DEATH_FRAMES) walker.imageGroup = 0;
    else setImage(walker, DEATH_GROUP, walker.waitTicks);
    return;
  }
  setImage(walker, FLY_GROUP, Math.floor(walker.animationFrame / FLY_STEP));
}

/**
 * Update function per bird type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [BIRD_TYPE]: updateBird,
});
