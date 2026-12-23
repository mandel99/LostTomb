/**
 * Herd animal walkers: the ostrich and the antelope graze near their herd, flee from danger, and die when hunted.
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/HerdActionsLive.c (WalkerOstrichAction, WalkerAntelopeAction, Begin, ChooseGrazing,
 * Arrived, LeaveForHerd, CommonAction, Flee, Update), game/walker/AnimalChoices.c (AnimalFindCandidate, the spot
 * search), game/platform/WindowsSimulation.c (herdShortOffsets, walkerCorpseOffsets).
 *
 * The herd formation (spawn and roaming of the herd) is in sim/herdUpdate.js, the reaction to danger in
 * sim/animalReact.js. The melee is state.walkerHooks.melee or meleeTick (combat.js);
 * the die sound is state.walkerHooks.dieSound or the request of sim/walkerSoundRequests.js. The predators and the amphibious
 * animals use their own spot rule in findAnimalSpot (kind 0).
 */
import { BuildingState } from "../cityState.js";
import { reactHerdAnimal } from "../animalReact.js";
import { BuildingType } from "../buildMenu.js";
import { WalkerDirection, removeHeldRoute } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { gridOffsetOf } from "../migration.js";
import { animalCanTravel, landReachable, ReachRule } from "../routeSearch.js";
import { ensureTileChain } from "../tileChain.js";
import { animalTerrainAllowed, predatorRule } from "../animalTerrain.js";
import { setDead, setImage, rawImageFacing, moveWalker } from "./common.js";
import { corpseWaitTick, meleeTick } from "../military/combat.js";
import { walkerKindSound } from "../walkerSoundRequests.js";

/** Walker type ids of the herd animals (game/walker/WalkerTypeIds.h). */
export const HerdType = Object.freeze({ ostrich: 69, antelope: 70 });

/** Animal action states (game/walker/WalkerActionIds.h AnimalAction and HerdAnimalAction). */
export const AnimalAction = Object.freeze({
  idle: 8,
  moving: 9,
  movingAlt: 10,
  killed: 12,
  alert: 14,
  alertAlt: 15,
  fleeing: 16,
  fleeingAlt: 17,
  resting: 18,
  hidden: 24,
  grazingAlt: 19,
});

/** Motion states shared by the animals (WalkerMotionIds.h dying 4 and fighting 5). */
const DYING = 4;
const FIGHTING = 5;

/** Image groups of each herd animal: walk, death, attack, graze A, graze B and run (native HerdImages). */
export const HERD_IMAGES = Object.freeze({
  [HerdType.ostrich]: Object.freeze({ walk: 195, death: 196, attack: 197, grazeA: 198, grazeB: 199, run: 195 }),
  [HerdType.antelope]: Object.freeze({ walk: 607, death: 608, attack: 609, grazeA: 610, grazeB: 611, run: 612 }),
});

/** Spot offsets around a herd point, sixteen per search (native animalSpots, the herd layout rows). */
export const ANIMAL_SPOT_OFFSETS = Object.freeze([
  [0, 0], [2, 1], [-1, -1], [1, 1], [1, 0], [-1, 1], [3, 1], [-2, -1],
  [0, 2], [-4, 0], [-1, 3], [0, 3], [1, 4], [4, 0], [2, 3], [-3, 2],
]);

/** Death frames of a corpse indexed by the wait ticks halved (native walkerCorpseOffsets, first entries). */
export const CORPSE_FRAMES = Object.freeze([0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6]);

/** Waits of an animal after a stop, in ticks: 150 plus a random 0 to 149 (native WaitFromRandom). */
const REST_BASE_TICKS = 150;
/** Random span of the rest wait. */
const REST_SPAN_TICKS = 150;
/** Ticks of the killed animal before it starts dying (native waitTicks above 500). */
const KILLED_LIMIT = 500;
/** Building type of the hunting lodge that an animal keeps a link to (native HuntingLodge check). */
const LODGE_LINK = BuildingType.HuntingLodge;

/** Terrain usage of the animals (native TerrainUsageAnimal). */
export const TERRAIN_USAGE_ANIMAL = 5;

/**
 * Moves an animal for one tick at its type speed times a factor (native Move). A lost animal stays alive; its action
 * decides what follows.
 * @param {Object} state city state with grids and figureSpeeds
 * @param {Object} walker animal walker record, updated in place
 * @param {number} factor speed factor (1, or 2 while fleeing)
 * @returns {number} the walker direction after the move
 */
export function moveAnimal(state, walker, factor) {
  return moveWalker(state, walker, factor);
}

/**
 * Gives up the route of an animal (native RemoveRoute).
 * @param {Object} walker animal walker record
 * @returns {void}
 */
function removeRoute(walker) {
  removeHeldRoute(walker);
  walker.destinationGridOffset = 0;
}

/**
 * Finds a spot near a point that an animal can reach and that no other walker holds (native AnimalFindCandidate for the
 * herd animals, kind 1: not amphibious, so the land reachability fill decides). The spot also has to pass the prey
 * terrain rule of the scenario.
 * @param {Object} state city state with grids
 * @param {number} x centre column
 * @param {number} y centre row
 * @param {number} index first offset index to try (0 to 15)
 * @param {number} fromX walker column
 * @param {number} fromY walker row
 * @param {number} [kind] 1 for the herd animals (prey rules), 0 for the predators (predator rules; the swimming ones may also
 *   reach by open terrain)
 * @returns {number} the offset index of the spot, or -1 when none of the sixteen is free
 */
export function findAnimalSpot(state, x, y, index, fromX, fromY, kind = 1) {
  const grids = state.grids;
  if (!grids?.terrain) return -1;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  const heads = ensureTileChain(state)?.gridHeads;
  const from = gridOffsetOf(fromX, fromY, origin);
  const amphibious = kind === 0 && predatorRule(state)?.amphibious === 1;
  let next = index & 15;
  for (let n = 0; n < ANIMAL_SPOT_OFFSETS.length; n += 1) {
    const dx = x + ANIMAL_SPOT_OFFSETS[next][0];
    const dy = y + ANIMAL_SPOT_OFFSETS[next][1];
    const tile = gridOffsetOf(dx, dy, origin);
    const reachable = amphibious
      ? landReachable(grids, from, tile, ReachRule.openTerrain, state) || landReachable(grids, from, tile, ReachRule.extended, state)
      : animalCanTravel(grids, from, tile, state);
    if (reachable && (!heads || heads[tile] === 0) && animalTerrainAllowed(state, grids.terrain[tile], kind)) return next;
    next = (next + 1) & 15;
  }
  return -1;
}

/**
 * Advances the random generator and returns its values (native RandomGeneratorAdvance).
 * @param {Object} state city state with rng
 * @returns {{random1_15Bit: number}} the generator values after the advance
 */
function advanceRandom(state) {
  return state.rng.advance();
}

/**
 * Sets a random rest wait on the animal (native WaitFromRandom).
 * @param {Object} state city state
 * @param {Object} walker animal walker record
 * @returns {void}
 */
function waitFromRandom(state, walker) {
  walker.waitTicks = (advanceRandom(state).random1_15Bit % REST_SPAN_TICKS) + REST_BASE_TICKS;
}

/**
 * Counts one animal tick in the player's animal count (native animalCount of the city record, a 16-bit counter that the
 * walker cycle clears).
 * @param {Object} state city state with the city record
 * @returns {void}
 */
export function countAnimal(state) {
  if (state.city) state.city.animalCount = ((((state.city.animalCount ?? 0) + 1) & 65535) << 16) >> 16;
}

/**
 * Counts one animal tick and keeps the hunter lodge link only while the lodge works (native Begin, first part).
 * @param {Object} state city state
 * @param {Object} walker animal walker record
 * @returns {boolean} true when the image frame changes this tick
 */
function begin(state, walker) {
  countAnimal(state);
  walker.terrainUsage = TERRAIN_USAGE_ANIMAL;
  walker.useCrossCountry = 0;
  walker.isGhost = 0;
  walker.frameTick += 1;
  const lodge = buildingOf(state, walker.hunterBuildingId);
  if (!lodge || lodge.buildingType !== LODGE_LINK || (lodge.assignedWalkerCount ?? 0) === 0
    || lodge.state !== BuildingState.InUse || (lodge.numWorkers ?? 0) === 0) walker.hunterBuildingId = 0;
  if (walker.frameTick < walker.framesPerImage) return false;
  walker.frameTick = 0;
  // The native frame is a byte (WalkerRecord animationFrame), so it wraps after 255.
  walker.animationFrame = (walker.animationFrame + 1) & 255;
  return true;
}

/**
 * Chooses a grazing action and its length (native ChooseGrazing, action 8).
 * @param {Object} state city state
 * @param {Object} walker animal walker record
 * @returns {void}
 */
function chooseGrazing(state, walker) {
  const value = advanceRandom(state).random1_15Bit;
  walker.actionState = (~value & 1) | AnimalAction.resting;
  walker.frameTick = 0;
  walker.framesPerImage = 8;
  waitFromRandom(state, walker);
}

/**
 * Stops an animal that arrived and chooses to rest or to graze (native Arrived).
 * @param {Object} state city state
 * @param {Object} walker animal walker record
 * @returns {void}
 */
function arrived(state, walker) {
  walker.direction = walker.previousDirection;
  const value = advanceRandom(state).random1_15Bit;
  walker.actionState = (value & 1) !== 0 ? AnimalAction.resting : AnimalAction.grazingAlt;
  waitFromRandom(state, walker);
}

/**
 * Walks an animal to a spot near its herd (native LeaveForHerd).
 * @param {Object} state city state with formations (optional)
 * @param {Object} walker animal walker record
 * @returns {boolean} true when the animal set out
 */
function leaveForHerd(state, walker) {
  const formation = state.formations?.[walker.formationIndex];
  if (!formation) return false;
  const x = formation.destinationX;
  const y = formation.destinationY;
  const spot = findAnimalSpot(state, x, y, advanceRandom(state).random1_15Bit & 15, walker.x, walker.y);
  if (spot < 0) {
    walker.waitTicks = 100;
    return false;
  }
  walker.destinationX = x + ANIMAL_SPOT_OFFSETS[spot][0];
  walker.destinationY = y + ANIMAL_SPOT_OFFSETS[spot][1];
  walker.actionState = AnimalAction.movingAlt;
  return true;
}

/**
 * Stops an animal that lost its route and rests (native StopLost).
 * @param {Object} walker animal walker record
 * @returns {void}
 */
function stopLost(walker) {
  walker.direction = walker.previousDirection;
  walker.actionState = AnimalAction.idle;
  walker.waitTicks = (walker.animalRestUnits ?? 0) * 5;
  walker.frameTick = 0;
}

/**
 * Runs the actions the two herd animals share (native CommonAction). Returns true when the action ends this tick
 * without an image step of its own.
 * @param {Object} state city state
 * @param {Object} walker animal walker record
 * @param {boolean} due whether the animation cycle has just ended
 * @param {boolean} ostrich whether the walker is an ostrich
 * @returns {boolean} true when the image step is skipped
 */
function commonAction(state, walker, due, ostrich) {
  switch (walker.actionState) {
    case FIGHTING:
      walker.framesPerImage = 7;
      (state.walkerHooks?.melee ?? meleeTick)(state, walker);
      break;
    case DYING:
      walker.framesPerImage = 8;
      corpseWaitTick(state, walker);
      break;
    case AnimalAction.idle:
      chooseGrazing(state, walker);
      return true;
    case AnimalAction.moving:
    case AnimalAction.movingAlt:
      walker.framesPerImage = 12;
      moveAnimal(state, walker, 1);
      if (walker.direction === WalkerDirection.reroute) {
        removeRoute(walker);
        if (ostrich) walker.direction = walker.previousDirection;
      } else if (walker.direction === WalkerDirection.lost) {
        stopLost(walker);
        return true;
      } else if (walker.direction === WalkerDirection.arrived) {
        arrived(state, walker);
        if (!ostrich) break;
      }
      if (due) (state.walkerHooks?.react ?? reactHerdAnimal)(state, walker);
      break;
    case AnimalAction.killed:
      if (walker.waitTicks === 0) (state.walkerHooks?.dieSound ?? walkerKindSound)(state, walker);
      walker.waitTicks += 1;
      if (walker.waitTicks > KILLED_LIMIT) walker.actionState = DYING;
      break;
    case AnimalAction.alert:
    case AnimalAction.alertAlt:
      walker.framesPerImage = 1;
      (state.walkerHooks?.react ?? reactHerdAnimal)(state, walker);
      break;
    case AnimalAction.resting:
      walker.framesPerImage = 8;
      walker.waitTicks = Math.max(0, walker.waitTicks - 1);
      if (walker.waitTicks <= 0 && due && leaveForHerd(state, walker)) return true;
      if (due) (state.walkerHooks?.react ?? reactHerdAnimal)(state, walker);
      break;
    case AnimalAction.grazingAlt:
      walker.framesPerImage = 8;
      walker.waitTicks -= 1;
      if (walker.waitTicks <= 0) {
        if (due) {
          walker.actionState = AnimalAction.resting;
          return true;
        }
      } else if (due) {
        (state.walkerHooks?.react ?? reactHerdAnimal)(state, walker);
      }
      break;
    case AnimalAction.hidden:
      walker.waitTicks -= 1;
      if (walker.waitTicks <= 0) {
        walker.frameTick = 0;
        walker.framesPerImage = 8;
        walker.actionState = AnimalAction.idle;
      }
      walker.imageGroup = 0;
      if (!ostrich) walker.isGhost = 1;
      return true;
    default:
      walker.actionState = AnimalAction.idle;
      break;
  }
  return false;
}

/**
 * Runs the flight of a frightened animal (native Flee): it runs at double speed and then alerts.
 * @param {Object} state city state
 * @param {Object} walker animal walker record
 * @param {boolean} ostrich whether the walker is an ostrich
 * @returns {boolean} true when the image step is skipped (the walker died or stopped)
 */
function flee(state, walker, ostrich) {
  walker.framesPerImage = ostrich ? 12 : 8;
  walker.frameTick += 1;
  if (walker.frameTick >= 12) walker.frameTick = 0;
  moveAnimal(state, walker, 2);
  if (walker.direction === WalkerDirection.reroute) {
    removeRoute(walker);
    if (ostrich) {
      walker.direction = walker.previousDirection;
      walker.actionState = AnimalAction.alert;
    }
    return false;
  }
  if (walker.direction === WalkerDirection.lost && ostrich) {
    setDead(walker);
    return true;
  }
  if (walker.direction === WalkerDirection.lost || walker.direction === WalkerDirection.arrived) {
    walker.direction = walker.previousDirection;
    walker.actionState = AnimalAction.alert;
    walker.frameTick = 0;
    return true;
  }
  return false;
}

/**
 * Runs one herd animal tick (native Update): the action, then the image group and offset of its state.
 * @param {Object} state city state with rng and orientation
 * @param {Object} walker animal walker record
 * @param {boolean} ostrich whether the walker is an ostrich
 * @returns {void}
 */
function updateHerd(state, walker, ostrich) {
  const images = HERD_IMAGES[walker.type];
  const due = begin(state, walker);
  const fleeing = walker.actionState === AnimalAction.fleeing || walker.actionState === AnimalAction.fleeingAlt;
  if (fleeing ? flee(state, walker, ostrich) : commonAction(state, walker, due, ostrich)) return;
  let direction = rawImageFacing(walker, state);
  if (ostrich) {
    while (direction < 0) direction += 8;
    while (direction >= 8) direction -= 8;
  }
  if (ostrich) {
    if (walker.frameTick > walker.framesPerImage) walker.frameTick -= walker.framesPerImage;
    if (walker.frameTick < 0) walker.frameTick = 0;
  }
  switch (walker.actionState) {
    case DYING:
      setImage(walker, images.death, 7);
      return;
    case AnimalAction.killed:
      setImage(walker, images.death, walker.waitTicks < 8 ? walker.waitTicks : 7);
      return;
    case AnimalAction.alert:
    case AnimalAction.alertAlt:
      setImage(walker, ostrich ? images.grazeB : images.walk, direction);
      return;
    case AnimalAction.idle:
      if (!ostrich) {
        setImage(walker, images.walk, direction);
        return;
      }
      setImage(walker, images.grazeA, walker.frameTick * 8 + direction);
      return;
    case AnimalAction.resting:
      setImage(walker, images.grazeA, walker.frameTick * 8 + direction);
      return;
    case AnimalAction.grazingAlt:
      setImage(walker, images.grazeB, walker.frameTick * 8 + direction);
      return;
    case FIGHTING:
      setImage(walker, images.attack, walker.frameTick * 8 + direction);
      return;
    case AnimalAction.fleeing:
    case AnimalAction.fleeingAlt:
      setImage(walker, images.run, walker.frameTick * 8 + direction);
      return;
    default:
      setImage(walker, images.walk, walker.frameTick * 8 + direction);
  }
}

/**
 * Updates one ostrich for one tick (native WalkerOstrichAction).
 * @param {Object} state city state
 * @param {Object} walker ostrich walker record
 * @returns {void}
 */
export function updateOstrich(state, walker) {
  updateHerd(state, walker, true);
}

/**
 * Updates one antelope for one tick (native WalkerAntelopeAction).
 * @param {Object} state city state
 * @param {Object} walker antelope walker record
 * @returns {void}
 */
export function updateAntelope(state, walker) {
  updateHerd(state, walker, false);
}

/**
 * Update function per herd animal type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [HerdType.ostrich]: updateOstrich,
  [HerdType.antelope]: updateAntelope,
});
