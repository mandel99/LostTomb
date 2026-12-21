/**
 * The four stalking predators of the scenario herds: the hyena (type 83), the asp (102), the lion (103) and the scorpion
 * (104). They idle, rest or sit, walk to a far spot of their herd, hunt people and prey in a radius, follow the walker they
 * hunt, fight it in melee and die in a short animation. One action routine with a profile per animal is shared, as in C.
 *
 * Original owner: game/walker/PredatorLive.c (StalkerAction, the four profiles and their image rules; the hunt is
 * walkerTypes/predators.js hunt, native PredatorHunt).
 *
 * The fight and die sounds go through state.walkerHooks.sound / dieSound and
 * state.walkerSoundRequests (sim/walkerSoundRequests.js).
 */
import { WalkerDirection } from "../walkers.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";
import { ANIMAL_SPOT_OFFSETS, AnimalAction, countAnimal } from "./herdAnimals.js";
import {
  PredatorAction, FINISHED, REACHED, FIGHTING, DYING, ANIMATION_FRAMES, KILLED_TICKS, REST_UNIT_TICKS,
  detach, move, leaveForSpot, hunt, startWandering, followLeader, sheetDirection, advanceFrames, playHook, roll,
} from "./predators.js";

/** Walker types of the stalkers (WalkerTypeIds.h). */
export const HYENA_TYPE = 83;
export const ASP_TYPE = 102;
export const LION_TYPE = 103;
export const SCORPION_TYPE = 104;
/** Terrain usage of the stalkers: the animal rule (TerrainUsageIds.h). */
const TERRAIN_USAGE_ANIMAL = 5;
/** Image groups of the stalkers (ImageGroups.h). */
const HyenaGroup = Object.freeze({ walk: 200, attack: 201, death: 202, rest: 203, howl: 204 });
const LionGroup = Object.freeze({ walk: 664, attack: 665, death: 666, rest: 667, sit: 668 });
const ASP_WALK_GROUP = 659;
const SCORPION_WALK_GROUP = 669;
/** Frames of the death animations before the last frame is held. */
const DEATH_LAST_FRAME = 5;
const DEATH_FRAMES = 6;
/** Rest wait of the lion's resting and sitting cycles (native lionCycles). */
const LION_REST_CYCLE = 10;
const LION_SIT_CYCLE = 4;

/**
 * Per-animal constants of the shared action (native StalkerProfile): the melee sound, the frames per image of each action,
 * whether a new trip restarts the frame counter, how a failed trip waits and the rest-time draws.
 */
const PROFILES = Object.freeze({
  [HYENA_TYPE]: Object.freeze({
    meleeSound: 0, meleeCycle: 6, chooseCycle: 1, sitCycle: 6, restCycle: 6, wanderCycle: 1, howlCycle: 1, moveCycle: 12,
    chaseCycle: 12, defaultCycle: 1, frameReset: false, retryRandom: false, failWait: 100,
    chooseMod: 100, chooseAdd: 150, arriveMod: 100, arriveAdd: 150, lionCycles: false,
  }),
  [ASP_TYPE]: Object.freeze({
    meleeSound: 3, meleeCycle: 6, chooseCycle: 0, sitCycle: 6, restCycle: 6, wanderCycle: 1, howlCycle: 1, moveCycle: 12,
    chaseCycle: 12, defaultCycle: 0, frameReset: true, retryRandom: true, failWait: 0,
    chooseMod: 100, chooseAdd: 50, arriveMod: 100, arriveAdd: 0, lionCycles: false,
  }),
  [LION_TYPE]: Object.freeze({
    meleeSound: 1, meleeCycle: 11, chooseCycle: 0, sitCycle: 8, restCycle: 10, wanderCycle: 11, howlCycle: 8, moveCycle: 0,
    chaseCycle: 11, defaultCycle: 1, frameReset: false, retryRandom: false, failWait: 200,
    chooseMod: 200, chooseAdd: 150, arriveMod: 200, arriveAdd: 150, lionCycles: true,
  }),
  [SCORPION_TYPE]: Object.freeze({
    meleeSound: 2, meleeCycle: 6, chooseCycle: 0, sitCycle: 6, restCycle: 6, wanderCycle: 1, howlCycle: 1, moveCycle: 12,
    chaseCycle: 12, defaultCycle: 0, frameReset: true, retryRandom: true, failWait: 0,
    chooseMod: 100, chooseAdd: 0, arriveMod: 100, arriveAdd: 0, lionCycles: false,
  }),
});

/**
 * Chooses rest or sit, then draws the rest time (native StalkerRest).
 * @param {Object} state city state with rng
 * @param {Object} walker walker record
 * @param {number} mod modulus of the rest time draw
 * @param {number} add base of the rest time
 * @param {boolean} lionCycles true to set the lion's frames per image of the new action
 * @returns {void}
 */
function stalkerRest(state, walker, mod, add, lionCycles) {
  if ((roll(state).random1_15Bit & 1) !== 0) {
    walker.actionState = AnimalAction.resting;
    if (lionCycles) walker.framesPerImage = LION_REST_CYCLE;
  } else {
    walker.actionState = PredatorAction.movingAlt2;
    if (lionCycles) walker.framesPerImage = LION_SIT_CYCLE;
  }
  walker.waitTicks = roll(state).random1_15Bit % mod + add;
}

/**
 * Sets the rest wait after a failed trip (native StalkerFailedTrip).
 * @param {Object} state city state with rng
 * @param {Object} walker walker record
 * @param {Object} profile profile of the animal
 * @returns {void}
 */
function failedTrip(state, walker, profile) {
  walker.waitTicks = profile.retryRandom ? roll(state).random1_15Bit % 100 : profile.failWait;
}

/**
 * Sets the image of the hyena (native HyenaImage).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function hyenaImage(state, walker) {
  if (walker.frameTick >= walker.framesPerImage || walker.frameTick < 0) walker.frameTick = 0;
  const dir = sheetDirection(state, walker);
  const frame = walker.frameTick;
  const set = (group, offset) => { walker.imageGroup = group; walker.imageOffset = offset; };
  switch (walker.actionState) {
    case DYING: case AnimalAction.killed:
      set(HyenaGroup.death, walker.waitTicks >= DEATH_FRAMES ? DEATH_LAST_FRAME : walker.waitTicks);
      break;
    case AnimalAction.idle: set(HyenaGroup.walk, dir); break;
    case AnimalAction.moving: case AnimalAction.movingAlt: case PredatorAction.huntMoving: case PredatorAction.following:
      set(HyenaGroup.walk, frame * 8 + dir);
      break;
    case AnimalAction.resting: set(HyenaGroup.rest, frame * 8 + dir); break;
    case FIGHTING: set(HyenaGroup.attack, frame * 8 + dir); break;
    case PredatorAction.hunting: set(HyenaGroup.howl, dir); break;
    case PredatorAction.movingAlt2: set(HyenaGroup.howl, frame * 8 + dir); break;
    default: break;
  }
}

/**
 * Sets the image of the asp and the scorpion, which share one sheet layout (native SmallStalkerImage): the asp's idle keeps
 * its image, the scorpion's idle walks.
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number} walk first image group of the animal
 * @param {boolean} chooseWalks true when the idle action shows the walking frames
 * @returns {void}
 */
function smallStalkerImage(state, walker, walk, chooseWalks) {
  if (walker.frameTick >= walker.framesPerImage || walker.frameTick < 0) walker.frameTick = 0;
  const dir = sheetDirection(state, walker);
  const frame = walker.frameTick;
  const set = (group, offset) => { walker.imageGroup = group; walker.imageOffset = offset; };
  switch (walker.actionState) {
    case DYING: case AnimalAction.killed:
      set(walk + 3, walker.waitTicks >= DEATH_FRAMES ? DEATH_LAST_FRAME : walker.waitTicks);
      break;
    case AnimalAction.idle:
      if (chooseWalks) set(walk, frame * 8 + dir);
      break;
    case AnimalAction.moving: case AnimalAction.movingAlt: case PredatorAction.huntMoving: case PredatorAction.following:
      set(walk, frame * 8 + dir);
      break;
    case FIGHTING: set(walk + 1, frame * 8 + dir); break;
    case PredatorAction.hunting: set(walk + 4, dir); break;
    case AnimalAction.resting: case PredatorAction.movingAlt2: set(walk + 4, frame * 8 + dir); break;
    default: break;
  }
}

/**
 * Sets the image of the lion (native LionImage).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function lionImage(state, walker) {
  if (walker.frameTick >= walker.framesPerImage || walker.frameTick < 0) walker.frameTick = 0;
  const dir = sheetDirection(state, walker);
  const frame = walker.frameTick;
  const set = (group, offset) => { walker.imageGroup = group; walker.imageOffset = offset; };
  switch (walker.actionState) {
    case DYING: case AnimalAction.killed:
      set(LionGroup.death, (walker.waitTicks >= DEATH_FRAMES ? DEATH_LAST_FRAME : walker.waitTicks) * 8 + dir);
      break;
    case AnimalAction.idle: set(LionGroup.walk, dir); break;
    case AnimalAction.moving: case AnimalAction.movingAlt: case PredatorAction.huntMoving: case PredatorAction.following:
    case PredatorAction.wandering:
      set(LionGroup.walk, frame * 8 + dir);
      break;
    case AnimalAction.resting: set(LionGroup.rest, frame * 8 + dir); break;
    case FIGHTING: set(LionGroup.attack, frame * 8 + dir); break;
    case PredatorAction.movingAlt2: case PredatorAction.hunting:
      set(LionGroup.sit, Math.floor(frame / 2) * 8 + dir);
      break;
    default: break;
  }
}

/** Image rules by walker type. */
const IMAGES = Object.freeze({
  [HYENA_TYPE]: hyenaImage,
  [ASP_TYPE]: (state, walker) => smallStalkerImage(state, walker, ASP_WALK_GROUP, false),
  [LION_TYPE]: lionImage,
  [SCORPION_TYPE]: (state, walker) => smallStalkerImage(state, walker, SCORPION_WALK_GROUP, true),
});

/**
 * Runs one tick of a stalker (native StalkerAction with the profile of the walker's type).
 * @param {Object} state city state with walkers, grids, formations, rng, figureSpeeds and optional walkerHooks
 * @param {Object} walker the stalker record, updated in place
 * @returns {void}
 */
export function stalkerTick(state, walker) {
  const p = PROFILES[walker.type];
  if (!p) return;
  countAnimal(state);
  const completed = advanceFrames(walker);
  walker.terrainUsage = TERRAIN_USAGE_ANIMAL;
  walker.useCrossCountry = 0;
  walker.isGhost = 0;
  walker.animationFrame += 1;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  switch (walker.actionState) {
    case FIGHTING:
      walker.framesPerImage = p.meleeCycle;
      playHook(state, walker, "sound", p.meleeSound);
      (state.walkerHooks?.melee ?? meleeTick)(state, walker);
      break;
    case DYING:
      walker.framesPerImage = 6;
      (state.walkerHooks?.corpseTick ?? corpseWaitTick)(state, walker);
      break;
    case AnimalAction.hidden:
      if (--walker.waitTicks <= 0) {
        walker.frameTick = 0;
        walker.framesPerImage = 8;
        walker.actionState = AnimalAction.idle;
      }
      walker.imageGroup = 0;
      return;
    case AnimalAction.idle:
      walker.framesPerImage = p.chooseCycle;
      walker.direction = walker.previousDirection;
      stalkerRest(state, walker, p.chooseMod, p.chooseAdd, false);
      break;
    case PredatorAction.movingAlt2:
      walker.framesPerImage = p.sitCycle;
      if (--walker.waitTicks <= 0) walker.actionState = AnimalAction.idle;
      break;
    case AnimalAction.resting:
      walker.framesPerImage = p.restCycle;
      if (--walker.waitTicks <= 0) {
        if (leaveForSpot(state, walker, false, ANIMAL_SPOT_OFFSETS)) {
          if (p.frameReset) walker.frameTick = 0;
        } else {
          failedTrip(state, walker, p);
        }
      }
      hunt(state, walker);
      break;
    case PredatorAction.wandering:
      walker.framesPerImage = p.wanderCycle;
      if (!leaveForSpot(state, walker, false, ANIMAL_SPOT_OFFSETS)) {
        walker.actionState = AnimalAction.resting;
        failedTrip(state, walker, p);
      }
      break;
    case PredatorAction.hunting:
      walker.framesPerImage = p.howlCycle;
      hunt(state, walker);
      break;
    case AnimalAction.moving: case AnimalAction.movingAlt:
      if (p.moveCycle !== 0) walker.framesPerImage = p.moveCycle;
      move(state, walker, 1);
      if (walker.direction === FINISHED) {
        detach(walker);
      } else if (walker.direction === WalkerDirection.lost) {
        walker.direction = walker.previousDirection;
        walker.actionState = AnimalAction.idle;
        walker.waitTicks = (walker.animalRestUnits ?? 0) * REST_UNIT_TICKS;
      } else if (walker.direction === REACHED) {
        walker.direction = walker.previousDirection;
        stalkerRest(state, walker, p.arriveMod, p.arriveAdd, p.lionCycles);
        if (p.frameReset) walker.frameTick = 0;
      }
      break;
    case PredatorAction.following: {
      walker.framesPerImage = p.chaseCycle;
      const leader = walker.entertainmentBuildingId;
      if (--walker.waitTicks <= 0 && completed) {
        walker.waitTicks = 0;
        walker.attackTimer = 0;
        walker.actionState = PredatorAction.wandering;
        break;
      }
      if (completed) followLeader(state, walker, leader);
      move(state, walker, 1);
      if (walker.direction === FINISHED) detach(walker);
      else if (walker.direction === REACHED || walker.direction === WalkerDirection.lost) startWandering(walker);
      break;
    }
    case PredatorAction.huntMoving:
      walker.framesPerImage = p.chaseCycle;
      move(state, walker, 2);
      if (walker.direction === FINISHED) detach(walker);
      else if (walker.direction === REACHED || walker.direction === WalkerDirection.lost) startWandering(walker);
      if (completed) hunt(state, walker);
      break;
    case AnimalAction.killed:
      walker.framesPerImage = 6;
      if (walker.waitTicks === 0) playHook(state, walker, "dieSound", 0);
      walker.waitTicks += 1;
      if (walker.waitTicks > KILLED_TICKS) walker.actionState = DYING;
      break;
    default:
      walker.framesPerImage = p.defaultCycle;
      walker.actionState = AnimalAction.idle;
      break;
  }
  IMAGES[walker.type](state, walker);
}

/** Walker updates of the stalkers by walker type id. */
export const WALKER_UPDATES = Object.freeze({
  [HYENA_TYPE]: stalkerTick,
  [ASP_TYPE]: stalkerTick,
  [LION_TYPE]: stalkerTick,
  [SCORPION_TYPE]: stalkerTick,
});
