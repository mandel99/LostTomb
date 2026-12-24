/**
 * The crocodile (type 82) and the hippo (type 84): wild animals of the scenario's predator herd. They rest, wander to
 * the water, hunt people and prey in a radius, follow or chase the walker they hunt, fight it in melee and die in a short
 * animation.
 *
 * Original owners: game/walker/PredatorLive.c (WalkerCrocodileActionLive, WalkerHippoActionLive and their image rules),
 * game/walker/HunterTargetLive.c (PredatorHunt), game/walker/TargetSearchLive.c (AnimalSearchTarget),
 * game/walker/TargetExtensions.c (WalkerChooseRandomAction), game/walker/RandomDestinationLive.c,
 * game/walker/WaterDestinationLive.c, game/walker/AnimalChoices.c (AnimalChooseAction).
 *
 * The hyena, asp, lion and scorpion of the same C file are walkerTypes/stalkers.js. The fight and die sounds are requests of
 * sim/walkerSoundRequests.js, which the city screen plays (ui/walkerSound.js); the hooks state.walkerHooks.sound and
 * state.walkerHooks.dieSound replace them when supplied.
 */
import { WalkerState } from "../cityState.js";
import { WalkerDirection, removeHeldRoute } from "../walkers.js";
import { createCrtRandom, crtRandomSeed } from "../random.js";
import { meleeTick, corpseWaitTick, isDangerousAnimal } from "../military/combat.js";
import { predatorRule } from "../animalTerrain.js";
import { ringTerrainSearch, spiralCallbackSearch, tileTarget, TERRAIN_WATER } from "../animalSearch.js";
import { moveWalker } from "./common.js";
import { AnimalAction, countAnimal, findAnimalSpot } from "./herdAnimals.js";
import { requestWalkerSound, walkerKindSound, MELEE_VARIANT } from "../walkerSoundRequests.js";
import { cheatSession } from "../cheatSession.js";

/** Walker types of the two predators ported here (WalkerTypeIds.h). */
export const CROCODILE_TYPE = 82;
export const HIPPO_TYPE = 84;
/** Predator-only actions (WalkerActionIds.h PredatorAction). */
export const PredatorAction = Object.freeze({
  huntMoving: 13, movingAlt2: 19, hunting: 20, following: 21, wandering: 23, chasing: 25, yawning: 26,
});
/** Motion actions shared with every walker (WalkerMotionIds.h): fighting and dying. */
export const FIGHTING = 5;
export const DYING = 4;
/** Grazing action of the herd animals, the same number as the predators' second moving action. */
const GRAZING_ALT = 19;
/** Terrain usage of the predators: open terrain, which lets them swim (TerrainUsageIds.h). */
const TERRAIN_USAGE_OPEN = 6;
/** Route results the actions read (the native RouteFinished and RouteReached): the terrain check refused the next tile, and the walker stands on its destination. */
export const FINISHED = WalkerDirection.reroute;
export const REACHED = WalkerDirection.arrived;
/** Frames the animation counter wraps at. */
export const ANIMATION_FRAMES = 12;
/** Turns of a hunt, killed corpse delay and the number of rest ticks per resting unit. */
export const KILLED_TICKS = 500;
export const REST_UNIT_TICKS = 5;
/** Rest wait of a failed trip. */
const FAILED_TRIP_WAIT = 100;
/** Cells per grid row. */
const ROW = 228;
/** The eight neighbour offsets and steps of the grid, from the top, clockwise. */
const NEIGHBOR_OFFSETS = Object.freeze([-ROW, -ROW + 1, 1, ROW + 1, ROW, ROW - 1, -1, -ROW - 1]);
const NEIGHBOR_DX = Object.freeze([0, 1, 1, 1, 0, -1, -1, -1]);
const NEIGHBOR_DY = Object.freeze([-1, -1, 0, 1, 1, 1, 0, -1]);
/** Terrain flag of the outside of the map. */
const OUTSIDE_MAP = 524288;
/** Image groups of the crocodile and the hippo (ImageGroups.h). */
const CrocGroup = Object.freeze({ walk: 62, death: 63, attack: 64, swim: 65, swimIdle: 66, deathWater: 588 });
const HippoGroup = Object.freeze({ walk: 599, death: 600, run: 601, swim: 602, dive: 603, swimIdle: 604, idle: 605, sideShow: 606 });
/** The sixteen offsets around a herd point that the predators use for their spots (native herdShortOffsets). */
const SHORT_SPOT_OFFSETS = Object.freeze([
  [0, 0], [0, -1], [1, 0], [0, 1], [-1, 0], [1, -1], [1, 1], [-1, 1],
  [-1, -1], [1, -1], [1, 1], [-1, 1], [-1, -1], [1, 0], [-1, 0], [0, 0],
]);

/**
 * Advances the random generator.
 * @param {Object} state city state with rng
 * @returns {{random1_15Bit: number, seed1: number}} generator values after the advance
 */
export function roll(state) {
  return state.rng.advance();
}

/**
 * Releases the held route of the walker (native WalkerDetachSlot) so the next move builds a new one.
 * @param {Object} walker walker record
 * @returns {void}
 */
export function detach(walker) {
  removeHeldRoute(walker);
  walker.destinationGridOffset = 0;
}

/**
 * Tells whether the walker and all eight neighbour tiles are water (native SurroundedByWater).
 * @param {Object} state city state with grids
 * @param {Object} walker walker record
 * @returns {boolean} true when the animal swims
 */
function surroundedByWater(state, walker) {
  const terrain = state.grids.terrain;
  if ((terrain[walker.gridOffset] & TERRAIN_WATER) === 0) return false;
  for (const offset of NEIGHBOR_OFFSETS) {
    if ((terrain[walker.gridOffset + offset] & TERRAIN_WATER) === 0) return false;
  }
  return true;
}

/**
 * Moves the predator with a given speed (native GathererMove): the speed is a share of the walker type's speed.
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number} factor share of the speed of the walker type (1 normal, 0.5 swimming, 2 chasing)
 * @returns {void}
 */
export function move(state, walker, factor) {
  moveWalker(state, walker, factor);
}

/**
 * Picks a free spot next to the herd point and heads there (native LeaveForSpot).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {boolean} home true for the herd's home point, false for its destination
 * @param {number[][]} [offsets] the sixteen spot offsets (the short ring of the crocodile and hippo, the far spots of the stalkers)
 * @returns {boolean} true when the walker found a spot
 */
export function leaveForSpot(state, walker, home, offsets = SHORT_SPOT_OFFSETS) {
  const herd = state.formations[walker.formationIndex];
  const x = home ? herd.homeX : herd.destinationX;
  const y = home ? herd.homeY : herd.destinationY;
  const spot = findAnimalSpot(state, x, y, roll(state).random1_15Bit & 15, walker.x, walker.y, 0);
  if (spot < 0 || spot >= 16) return false;
  detach(walker);
  walker.destinationX = offsets[spot][0] + x;
  walker.destinationY = offsets[spot][1] + y;
  walker.actionState = AnimalAction.moving;
  return true;
}

/**
 * Sends the walker to the neighbour water tile found from a random start, or else to the nearest water within five rings,
 * or else keeps it where it is (the water branch shared by the native random-destination and water-destination).
 * @param {Object} state city state with grids and rng
 * @param {Object} walker walker record
 * @param {number} start first neighbour facing to try
 * @returns {void}
 */
function headForWater(state, walker, start) {
  const terrain = state.grids.terrain;
  let dir = start & 7;
  for (let i = 0; i < 8; i += 1, dir = (dir + 1) & 7) {
    const flags = terrain[walker.gridOffset + NEIGHBOR_OFFSETS[dir]];
    if ((flags & TERRAIN_WATER) !== 0 && (flags & OUTSIDE_MAP) === 0) {
      walker.destinationX = walker.x + NEIGHBOR_DX[dir];
      walker.destinationY = walker.y + NEIGHBOR_DY[dir];
      return;
    }
  }
  const found = ringTerrainSearch(state, walker.x, walker.y, TERRAIN_WATER, 5);
  walker.destinationX = found ? found.x : walker.x;
  walker.destinationY = found ? found.y : walker.y;
}

/**
 * Sets an action of a resting predator and its wait (native WalkerRandomDestinationLive): the second moving action heads for
 * water, every other action rests for 250 to 349 ticks.
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number} action action to set
 * @returns {void}
 */
function applyRandomAction(state, walker, action) {
  walker.actionState = action;
  if (action === GRAZING_ALT) walker.framesPerImage = 11;
  const values = roll(state);
  if (action !== GRAZING_ALT) {
    walker.waitTicks = values.random1_15Bit % 100 + 250;
    walker.framesPerImage = 12;
  } else {
    headForWater(state, walker, values.seed1 & 7);
  }
  walker.frameTick = 0;
}

/**
 * Chooses between water and rest after an idle spell (native PredatorChoose: WalkerChooseRandomAction with the actions 19
 * and 18).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function chooseAction(state, walker) {
  const threshold = walker.actionState === AnimalAction.idle ? 50 : walker.actionState === GRAZING_ALT ? 90 : 25;
  const pick = roll(state).random1_15Bit % 100 < threshold ? GRAZING_ALT : AnimalAction.resting;
  applyRandomAction(state, walker, pick);
}

/** Actions the fallback chooses among (native. */
const FALLBACK_ACTIONS = Object.freeze([GRAZING_ALT, AnimalAction.resting, PredatorAction.yawning, PredatorAction.chasing]);

/**
 * Sets an action of a hunting predator (native WalkerWaterDestinationLive): rest, head for water, yawn, or search a target.
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number} action action to set
 * @returns {void}
 */
function setFallbackAction(state, walker, action) {
  walker.actionState = action;
  if (action === AnimalAction.resting) {
    walker.waitTicks = roll(state).random1_15Bit % 100 + 250;
    walker.framesPerImage = 12;
  } else if (action === GRAZING_ALT) {
    walker.framesPerImage = 12;
    headForWater(state, walker, roll(state).random1_15Bit & 7);
  } else if (action === PredatorAction.yawning) {
    walker.framesPerImage = 12;
    walker.waitTicks = 20;
  } else {
    searchTarget(state, walker);
    walker.framesPerImage = 7;
    walker.waitTicks = 200;
  }
  walker.frameTick = 0;
}

/**
 * Chooses the next action by weights that depend on the current action (native AnimalChooseAction).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function fallbackAction(state, walker) {
  let weights;
  switch (walker.actionState) {
    case AnimalAction.idle: case PredatorAction.chasing: weights = [50, 50, 0, 0]; break;
    case GRAZING_ALT: weights = [75, 5, 20, 0]; break;
    case PredatorAction.yawning: weights = [90, 1, 9, 0]; break;
    default: weights = [29, 70, 0, 1]; break;
  }
  const value = roll(state).random1_15Bit % 100;
  let sum = 0;
  let i = 0;
  for (; i < 4; i += 1) {
    sum += weights[i];
    if (value < sum) break;
  }
  setFallbackAction(state, walker, FALLBACK_ACTIONS[Math.min(i, 3)]);
}

/**
 * Looks for a target within twice the target distance and goes for it, else falls back to a random action (native
 * AnimalSearchTarget).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
export function searchTarget(state, walker) {
  if (!isDangerousAnimal(walker.type) || walker.state === WalkerState.Unused || walker.actionState === AnimalAction.killed
    || walker.actionState === DYING) return;
  const rule = predatorRule(state);
  if (!rule) return;
  const target = spiralCallbackSearch(state, walker.x, walker.y, rule.huntRadius << 1, (tile) => tileTarget(state, tile, walker.id));
  if (target !== 0) {
    walker.destinationX = state.walkers[target].x;
    walker.destinationY = state.walkers[target].y;
    walker.entertainmentBuildingId = target;
  } else {
    fallbackAction(state, walker);
  }
}

/**
 * Hunts: after the rule's delay the predator looks for a target within the rule's radius and starts to follow it (native
 * PredatorHunt, WalkerHunterTargetLive).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
export function hunt(state, walker) {
  if (!isDangerousAnimal(walker.type) || walker.state === WalkerState.Unused) return;
  const action = walker.actionState;
  if (action === AnimalAction.killed || action === DYING || action === FIGHTING || action === PredatorAction.following) return;
  walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & 255;
  const rule = predatorRule(state);
  if (!rule || walker.attackTimer < rule.huntDelay) return;
  walker.attackTimer = 0;
  if (state.hostClock) crtRandomSeed(state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0), state.hostClock.milliseconds());
  const target = spiralCallbackSearch(state, walker.x, walker.y, rule.huntRadius, (tile) => tileTarget(state, tile, walker.id));
  if (target === 0) return;
  walker.destinationX = state.walkers[target].x;
  walker.destinationY = state.walkers[target].y;
  walker.actionState = PredatorAction.following;
  walker.waitTicks = rule.huntRadius * 18;
  walker.entertainmentBuildingId = target;
}

/**
 * Starts to wander again after a hunt ends (native StartWandering).
 * @param {Object} walker walker record
 * @returns {void}
 */
export function startWandering(walker) {
  walker.direction = walker.previousDirection;
  walker.actionState = PredatorAction.wandering;
  walker.waitTicks = (walker.animalRestUnits ?? 0) * REST_UNIT_TICKS;
}

/**
 * Whether the followed walker is still alive and not dying (native LeaderActive).
 * @param {Object} state city state
 * @param {number} leader walker id of the followed walker
 * @returns {boolean} true when the leader can still be followed
 */
function leaderActive(state, leader) {
  const l = state.walkers[leader];
  return leader !== 0 && !!l && l.actionState !== DYING && l.state === WalkerState.Alive;
}

/**
 * Whether the followed walker left the tile the predator is heading for (native LeaderMoved).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number} leader walker id of the followed walker
 * @returns {boolean} true when the destination differs from the leader's tile
 */
function leaderMoved(state, walker, leader) {
  const l = state.walkers[leader];
  return l.x !== walker.destinationX || l.y !== walker.destinationY;
}

/**
 * Heads for the tile of the followed walker (native CopyLeader).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number} leader walker id of the followed walker
 * @returns {void}
 */
function copyLeader(state, walker, leader) {
  const l = state.walkers[leader];
  detach(walker);
  walker.destinationX = l.x;
  walker.destinationY = l.y;
}

/**
 * Follows the walker of the crocodile hunt (native FollowLeader): copies its tile when it moved.
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number} leader walker id of the followed walker
 * @returns {boolean} true when the tile was copied
 */
export function followLeader(state, walker, leader) {
  if (leader === 0) return false;
  const l = state.walkers[leader];
  if (l.x === walker.destinationX && l.y === walker.destinationY) return false;
  copyLeader(state, walker, leader);
  return true;
}

/**
 * Tells how the animal faces on the sheet: the facing minus the city orientation, wrapped by eight (native imageDirection).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {number} the facing offset of the image
 */
export function sheetDirection(state, walker) {
  const dir = walker.direction - (state.orientation ?? 0);
  return dir < 0 ? dir + 8 : dir;
}

/**
 * Sets the image of the crocodile (native CrocodileImage).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {boolean} swims true when the crocodile is in the water
 * @returns {void}
 */
function crocodileImage(state, walker, swims) {
  const frame = walker.frameTick;
  const dir = sheetDirection(state, walker);
  const set = (group, offset) => { walker.imageGroup = group; walker.imageOffset = offset; };
  switch (walker.actionState) {
    case DYING:
      if (swims) set(CrocGroup.deathWater, walker.waitTicks >= 23 ? 22 : walker.waitTicks);
      else set(CrocGroup.death, walker.waitTicks >= 8 ? 7 : walker.waitTicks);
      break;
    case FIGHTING: set(CrocGroup.attack, frame * 8 + dir); break;
    case AnimalAction.moving: case AnimalAction.movingAlt: case PredatorAction.movingAlt2: case PredatorAction.following:
      set(swims ? CrocGroup.swim : CrocGroup.walk, frame * 8 + dir);
      break;
    case PredatorAction.wandering: set(CrocGroup.walk, frame * 8 + dir); break;
    case AnimalAction.idle: set(CrocGroup.walk, dir); break;
    default:
      if (swims) set(CrocGroup.swimIdle, frame * 8 + dir);
      else set(CrocGroup.walk, dir);
      break;
  }
}

/**
 * Sets the image of the hippo (native HippoImage). The side-show cheat replaces every view by the sheet of the dancing hippo.
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {boolean} swims true when the hippo is in the water
 * @returns {void}
 */
function hippoImage(state, walker, swims) {
  const frame = walker.frameTick;
  const set = (group, offset) => { walker.imageGroup = group; walker.imageOffset = offset; };
  if (cheatSession.sideShow) {
    if (walker.actionState !== DYING && walker.actionState !== AnimalAction.killed) {
      walker.framesPerImage = 14;
      set(HippoGroup.sideShow, frame + 5);
    } else {
      walker.framesPerImage = 18;
      set(HippoGroup.sideShow, walker.waitTicks >= 18 ? 36 : walker.waitTicks + 19);
    }
    return;
  }
  const dir = sheetDirection(state, walker);
  switch (walker.actionState) {
    case DYING: case AnimalAction.killed:
      if (swims) set(CrocGroup.deathWater, walker.waitTicks >= 23 ? 22 : walker.waitTicks);
      else set(HippoGroup.death, walker.waitTicks >= 8 ? 7 : walker.waitTicks);
      break;
    case AnimalAction.moving: case AnimalAction.movingAlt: case PredatorAction.movingAlt2: case PredatorAction.following:
      set(swims ? HippoGroup.swim : HippoGroup.walk, frame * 8 + dir);
      break;
    case PredatorAction.chasing: set(swims ? HippoGroup.swim : HippoGroup.run, frame * 8 + dir); break;
    case AnimalAction.idle: case PredatorAction.wandering: set(swims ? HippoGroup.swimIdle : HippoGroup.walk, dir); break;
    case PredatorAction.yawning:
      if (swims) set(HippoGroup.dive, frame * 8 + dir);
      else set(HippoGroup.walk, dir);
      break;
    default: set(swims ? HippoGroup.swimIdle : HippoGroup.idle, frame * 8 + dir); break;
  }
}

/**
 * Advances the frame counters shared by the predators and sets their terrain usage and cross-country flags.
 * @param {Object} walker walker record
 * @returns {boolean} true when a frame of the animation was completed this tick
 */
export function advanceFrames(walker) {
  walker.frameTick += 1;
  if (walker.frameTick < walker.framesPerImage) return false;
  walker.frameTick = 0;
  walker.animationFrame += 1;
  return true;
}

/**
 * Plays a sound of a predator: the hook of the host when supplied, otherwise the request for the host's sound player
 * (the fight sound of the animal, or the death sound of its type).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {string} name hook name
 * @param {number} sound sound number
 * @returns {void}
 */
export function playHook(state, walker, name, sound) {
  const hook = state.walkerHooks?.[name];
  if (hook) hook(state, walker, sound, 2);
  else if (name === "dieSound") walkerKindSound(state, walker);
  else requestWalkerSound(state, walker, sound, MELEE_VARIANT);
}

/**
 * Runs one tick of a crocodile (native WalkerCrocodileActionLive).
 * @param {Object} state city state with walkers, grids, formations, rng and walkerHooks
 * @param {Object} walker the crocodile record, updated in place
 * @returns {void}
 */
export function crocodileTick(state, walker) {
  countAnimal(state);
  const swims = surroundedByWater(state, walker);
  if (swims) walker.framesPerImage = 11;
  const completed = advanceFrames(walker);
  walker.terrainUsage = TERRAIN_USAGE_OPEN;
  walker.useCrossCountry = 0;
  walker.isGhost = 0;
  walker.animationFrame += 1;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  const leader = walker.entertainmentBuildingId;
  switch (walker.actionState) {
    case FIGHTING:
      playHook(state, walker, "sound", 7);
      walker.framesPerImage = 7;
      (state.walkerHooks?.melee ?? meleeTick)(state, walker);
      break;
    case DYING:
      walker.framesPerImage = 8;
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
    case AnimalAction.idle: chooseAction(state, walker); break;
    case AnimalAction.moving: case AnimalAction.movingAlt: case PredatorAction.movingAlt2:
      move(state, walker, swims ? 0.5 : 1);
      if (walker.direction === FINISHED) {
        detach(walker);
      } else if (walker.direction === WalkerDirection.lost || walker.direction === REACHED) {
        walker.direction = walker.previousDirection;
        chooseAction(state, walker);
      }
      break;
    case AnimalAction.resting:
      if (--walker.waitTicks <= 0 && !leaveForSpot(state, walker, false)) walker.waitTicks = FAILED_TRIP_WAIT;
      if (completed) hunt(state, walker);
      break;
    case PredatorAction.hunting: hunt(state, walker); break;
    case PredatorAction.wandering:
      if (leaveForSpot(state, walker, false)) break;
      if (leaveForSpot(state, walker, true)) break;
      walker.state = WalkerState.Dead;
      return;
    case PredatorAction.following:
      if (--walker.waitTicks <= 0) {
        walker.attackTimer = 0;
        walker.actionState = PredatorAction.wandering;
        break;
      }
      followLeader(state, walker, leader);
      move(state, walker, swims ? 0.5 : 1);
      if (walker.direction === FINISHED) detach(walker);
      else if (walker.direction === WalkerDirection.lost) startWandering(walker);
      else if (walker.direction === REACHED && !followLeader(state, walker, leader)) startWandering(walker);
      break;
    case PredatorAction.huntMoving:
      move(state, walker, swims ? 0.5 : 1);
      hunt(state, walker);
      if (walker.direction === FINISHED) detach(walker);
      else if (walker.direction === WalkerDirection.lost || walker.direction === REACHED) startWandering(walker);
      break;
    case AnimalAction.killed:
      if (walker.waitTicks === 0) playHook(state, walker, "dieSound", 0);
      walker.waitTicks += 1;
      if (walker.waitTicks > KILLED_TICKS) walker.actionState = DYING;
      break;
    default:
      walker.actionState = AnimalAction.idle;
      break;
  }
  crocodileImage(state, walker, swims);
}

/**
 * Runs one tick of a hippo (native WalkerHippoActionLive).
 * @param {Object} state city state with walkers, grids, formations, rng and walkerHooks
 * @param {Object} walker the hippo record, updated in place
 * @returns {void}
 */
export function hippoTick(state, walker) {
  countAnimal(state);
  const completed = advanceFrames(walker);
  walker.terrainUsage = TERRAIN_USAGE_OPEN;
  walker.useCrossCountry = 0;
  walker.isGhost = 0;
  const swims = surroundedByWater(state, walker);
  walker.animationFrame += 1;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  const leader = walker.entertainmentBuildingId;
  switch (walker.actionState) {
    case FIGHTING:
      playHook(state, walker, "sound", 6);
      (state.walkerHooks?.melee ?? meleeTick)(state, walker);
      break;
    case DYING:
      if (walker.waitTicks === 0) playHook(state, walker, "dieSound", 0);
      walker.framesPerImage = 8;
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
    case PredatorAction.yawning:
      if (walker.frameTick === walker.framesPerImage >> 1) {
        if (--walker.waitTicks > 0) walker.frameTick = (walker.framesPerImage >> 1) - 1;
      } else if (completed) {
        fallbackAction(state, walker);
      }
      break;
    case AnimalAction.idle: fallbackAction(state, walker); break;
    case AnimalAction.moving: case AnimalAction.movingAlt: case PredatorAction.movingAlt2:
      move(state, walker, swims ? 0.5 : 1);
      if (walker.direction === FINISHED) {
        detach(walker);
      } else if (walker.direction === WalkerDirection.lost || walker.direction === REACHED) {
        walker.direction = walker.previousDirection;
        fallbackAction(state, walker);
      }
      break;
    case AnimalAction.resting:
      if (--walker.waitTicks <= 0) {
        if (leaveForSpot(state, walker, false)) {
          hunt(state, walker);
          break;
        }
        walker.waitTicks = FAILED_TRIP_WAIT;
      }
      hunt(state, walker);
      break;
    case PredatorAction.hunting: hunt(state, walker); break;
    case PredatorAction.wandering:
      if (leaveForSpot(state, walker, false)) break;
      if (leaveForSpot(state, walker, true)) break;
      walker.state = WalkerState.Dead;
      return;
    case PredatorAction.chasing:
      if (--walker.waitTicks <= 0) {
        walker.attackTimer = 0;
        walker.actionState = PredatorAction.wandering;
        break;
      }
      if (leaderActive(state, leader)) {
        if (completed && leaderMoved(state, walker, leader)) copyLeader(state, walker, leader);
      } else {
        walker.direction = walker.previousDirection;
        searchTarget(state, walker);
      }
      move(state, walker, swims ? 1 : 2);
      if (walker.direction === FINISHED) {
        detach(walker);
      } else if (walker.direction === WalkerDirection.lost) {
        walker.direction = walker.previousDirection;
        walker.attackTimer = 0;
        walker.actionState = PredatorAction.wandering;
      } else if (walker.direction === REACHED) {
        if (leader !== 0 && leaderMoved(state, walker, leader) && leaderActive(state, leader)) {
          copyLeader(state, walker, leader);
        } else {
          walker.direction = walker.previousDirection;
          searchTarget(state, walker);
        }
      }
      break;
    case PredatorAction.following:
      if (--walker.waitTicks <= 0) {
        walker.attackTimer = 0;
        walker.actionState = PredatorAction.wandering;
        break;
      }
      if (completed && leader !== 0 && leaderMoved(state, walker, leader)) copyLeader(state, walker, leader);
      move(state, walker, swims ? 0.5 : 1);
      if (walker.direction === FINISHED) detach(walker);
      else if (walker.direction === WalkerDirection.lost) startWandering(walker);
      else if (walker.direction === REACHED) {
        if (leader !== 0 && leaderMoved(state, walker, leader)) copyLeader(state, walker, leader);
        else startWandering(walker);
      }
      break;
    case PredatorAction.huntMoving:
      move(state, walker, swims ? 0.5 : 1);
      hunt(state, walker);
      if (walker.direction === FINISHED) detach(walker);
      else if (walker.direction === WalkerDirection.lost || walker.direction === REACHED) startWandering(walker);
      break;
    case AnimalAction.killed:
      if (walker.waitTicks === 0) playHook(state, walker, "dieSound", 0);
      walker.waitTicks += 1;
      if (walker.waitTicks > KILLED_TICKS) walker.actionState = DYING;
      break;
    default:
      walker.actionState = AnimalAction.idle;
      break;
  }
  hippoImage(state, walker, swims);
}

/** Walker updates of the ported predators by walker type id. */
export const WALKER_UPDATES = Object.freeze({
  [CROCODILE_TYPE]: crocodileTick,
  [HIPPO_TYPE]: hippoTick,
});
