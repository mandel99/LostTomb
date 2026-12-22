/**
 * Frogs: a frog hops from its immigrant house to a road tile, jumps across the country to its home and then
 * settles it with a plague countdown. WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/FrogLive.c (WalkerFrogActionLive, FrogHop, FrogJump, the waiting and corpse steps),
 * game/platform/WindowsSimulation.c (walker image groups ImageGroupFrogWalk and ImageGroupFrogCorpse, and the
 * corpse frame table).
 *
 * The native hooks (WindowsSimulation frog binding) are the corpse tick of combat.js, the road search, the walker
 * speed schedule of GathererMove (moveWalker), the cross-country setup and advance (MiscCrossCountry, SpearAdvance),
 * the displaced people of the house (CitySpawnDisplacedPopulation of migration.js) and the frogs countdown of the
 * saved chunk (state.frogsCountdown). The debug output is not kept.
 */
import { BuildingState } from "../cityState.js";
import { WalkerDirection, removeHeldRoute } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { setDead, setImage, imageFacing, moveWalker, findRoadWithin } from "./common.js";
import { corpseWaitTick } from "../military/combat.js";
import { setCrossCountry } from "../military/projectiles.js";
import { advanceCrossCountry } from "../pyramidLevelling.js";
import { spawnDisplacedWalker } from "../migration.js";

/** Pixels per tile of the cross-country position (native destination * 15). */
const CROSS_COUNTRY_TILE = 15;
import { CORPSE_FRAMES } from "./herdAnimals.js";

/** Walker type id of the frog (game/walker/WalkerTypeIds.h Frog). */
export const FROG_TYPE = 106;

/** Frog action states (game/walker/WalkerActionIds.h and FrogLive.c). */
export const FrogAction = Object.freeze({ corpse: 4, waiting: 8, hopping: 9, jumping: 10 });

/** Image group of the walking frog (ImageGroupFrogWalk). */
const WALK_GROUP = 681;
/** Image group of the dying frog (ImageGroupFrogCorpse). */
const CORPSE_GROUP = 684;
/** Frames of the frog walk animation (FrogLive.c FrogFrames). */
const FROG_FRAMES = 9;
/** Road radius searched around the home for a hop target (FrogLive.c HomeRoadRadius). */
const HOME_ROAD_RADIUS = 2;
/** Chance in percent that a hop step succeeds (FrogLive.c HopChance). */
const HOP_CHANCE = 50;
/** Ticks a blocked frog waits before it tries again (FrogLive.c BlockedWaitTicks). */
const BLOCKED_WAIT_TICKS = 1;
/** Divisors of the plague countdown when the frog settles a home (FrogLive.c PlagueDivisor and PlagueTickUnit). */
const PLAGUE_DIVISOR = 51;
const PLAGUE_TICK_UNIT = 16;
/** Disease state of a house that a frog settled (FrogLive.c FrogStateReached). */
const FROG_STATE_REACHED = 2;

/**
 * Finds a road tile within the radius around a home building (native roadWithin and resultX/resultY).
 * @param {Object} state city state
 * @param {Object} home home building record
 * @returns {{x: number, y: number} | null} the road tile, or null when none is near
 */
function homeRoad(state, home) {
  return findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS);
}

/**
 * Hops a frog one step toward its road tile; a blocked frog waits, a lost frog dies, a frog that arrives jumps
 * (native FrogHop).
 * @param {Object} state city state with rng
 * @param {Object} walker frog walker record
 * @param {Object} home the immigrant house
 * @returns {void}
 */
function hop(state, walker, home) {
  walker.isGhost = 0;
  if (state.rng.advance().random1_15Bit % 100 < HOP_CHANCE) moveWalker(state, walker, 1, true);
  if (walker.direction === WalkerDirection.reroute) {
    walker.actionState = FrogAction.waiting;
    walker.waitTicks = BLOCKED_WAIT_TICKS;
    removeHeldRoute(walker);
  } else if (walker.direction === WalkerDirection.lost) {
    home.immigrantWalkerId = 0;
    home.distanceFromEntry = 0;
    setDead(walker);
  } else if (walker.direction === WalkerDirection.arrived) {
    walker.actionState = FrogAction.jumping;
    walker.destinationX = home.x;
    walker.destinationY = home.y;
    setCrossCountry(walker, walker.crossCountryX ?? walker.x * CROSS_COUNTRY_TILE,
      walker.crossCountryY ?? walker.y * CROSS_COUNTRY_TILE, walker.destinationX * CROSS_COUNTRY_TILE,
      walker.destinationY * CROSS_COUNTRY_TILE, false);
    walker.roamLength = 0;
  }
}

/**
 * Jumps a frog across the country to its home; on arrival it settles the house with the plague countdown
 * (native FrogJump).
 * @param {Object} state city state
 * @param {Object} walker frog walker record
 * @param {Object} home the immigrant house
 * @returns {void}
 */
function jump(state, walker, home) {
  walker.useCrossCountry = 1;
  walker.isGhost = 1;
  if (advanceCrossCountry(state, walker) === 1) {
    setDead(walker);
    spawnDisplacedWalker(state, state.currentCity ?? 0, home.x, home.y, home.housePopulation ?? 0);
    const countdown = Math.trunc(Math.trunc((state.frogsCountdown ?? 0) / PLAGUE_DIVISOR) / PLAGUE_TICK_UNIT);
    home.housePopulation = 0;
    home.houseDiseaseState = FROG_STATE_REACHED;
    home.houseDiseaseCountdown = countdown < 1 ? 1 : countdown;
    home.immigrantWalkerId = 0;
  }
  walker.isGhost = walker.crossCountryTerrainTimer ? 1 : 0;
}

/**
 * Updates one frog for one tick (native WalkerFrogActionLive): the home check, the action and the image.
 * @param {Object} state city state with buildings, rng, orientation and frogsCountdown
 * @param {Object} walker frog walker record (targetBuildingId is the immigrant house)
 * @returns {void}
 */
export function updateFrog(state, walker) {
  const id = walker.id;
  walker.terrainUsage = 6;
  walker.cartImageId = 0;
  walker.waitTicks ??= 0;
  const home = buildingOf(state, walker.targetBuildingId);
  if (!home || home.state !== BuildingState.InUse || home.immigrantWalkerId !== id || home.houseSize === 0) {
    setDead(walker);
    return;
  }
  walker.animationFrame += 1;
  if (walker.animationFrame >= FROG_FRAMES) walker.animationFrame = 0;
  switch (walker.actionState) {
    case FrogAction.corpse:
      corpseWaitTick(state, walker);
      break;
    case FrogAction.waiting:
      walker.isGhost = 1;
      walker.animationFrame = 0;
      walker.waitTicks -= 1;
      if (walker.waitTicks > 0) break;
      {
        const road = homeRoad(state, home);
        if (!road) {
          setDead(walker);
          break;
        }
        walker.actionState = FrogAction.hopping;
        walker.destinationX = road.x;
        walker.destinationY = road.y;
        walker.roamLength = 0;
      }
      break;
    case FrogAction.hopping:
      hop(state, walker, home);
      break;
    case FrogAction.jumping:
      jump(state, walker, home);
      break;
    default:
      walker.actionState = FrogAction.waiting;
      break;
  }
  const facing = imageFacing(walker, state);
  if (walker.actionState === FrogAction.corpse) {
    setImage(walker, CORPSE_GROUP, CORPSE_FRAMES[Math.min(Math.floor(walker.waitTicks / 2), CORPSE_FRAMES.length - 1)]);
  } else {
    setImage(walker, WALK_GROUP, walker.animationFrame * 8 + facing);
  }
}

/**
 * Update function per frog type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [FROG_TYPE]: updateFrog,
});
