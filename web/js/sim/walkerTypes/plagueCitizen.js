/**
 * Plagued citizen: the walker of a plague house. It is a ghost until it reaches a road near its home, jumps to that road
 * tile, roams for its roam length and then dies. WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/PlagueCitizenLive.c (WalkerPlagueCitizenActionLive, PlagueHomeHasRoad),
 * game/religion/GodEffects.c (HousePlagueSpawn sets the created state and the patrol target), game/platform/
 * WindowsSimulation.c (the image groups ImageGroupPlagueCitizenWalk and ImageGroupPlagueCitizenCorpse, and the corpse
 * frame table).
 *
 * The walk to the road is the native cross-country walk (MiscCrossCountry, one pixel step a tick with SpearAdvance);
 * the roam starts at the patrol target of the home (MiscPatrol). The walker draws the cart shadow picture
 * (ImageGroupResourceCart) under itself.
 */
import { roamTick } from "../walkers.js";
import { setCrossCountry, walkerCrossCountryAdvance } from "../military/projectiles.js";
import { patrolSetTarget } from "../walkerSpawn.js";
import { setDead, setImage, imageFacing, advanceAnimation, findRoadWithin } from "./common.js";
import { CORPSE_FRAMES } from "./herdAnimals.js";
import { CART_IMAGE_PENDING } from "../walkerImages.js";

/** Walker type id of the plagued citizen (game/walker/WalkerTypeIds.h PlaguedCitizen). */
export const PLAGUED_CITIZEN_TYPE = 98;

/** Action states of the plagued citizen (game/walker/PlagueCitizenLive.c enum). */
export const PlagueCitizenAction = Object.freeze({ corpse: 4, created: 8, goingToRoad: 9, roaming: 10 });

/** Image group of the walking plagued citizen (ImageGroupPlagueCitizenWalk). */
const WALK_GROUP = 242;
/** Image group of the dying plagued citizen (ImageGroupPlagueCitizenCorpse). */
const CORPSE_GROUP = 244;
/** Frames of the walk animation (PlagueCitizenFrames). */
const PLAGUE_FRAMES = 12;
/** Road radius searched around the home for the road the citizen leaves by (PlagueCitizenRoadRadius). */
const ROAD_RADIUS = 2;
/** Terrain usage of the walk: the roads (TerrainUsageRoads in game/walker/TerrainUsageIds.h). */
const TERRAIN_USAGE_ROADS = 1;
/** Cross-country coordinates per tile (the native 15 units per tile). */
const CROSS_UNITS_PER_TILE = 15;
/** Facings of one walk frame in the image group (the eight directions of the walk images). */
const FACINGS_PER_FRAME = 8;

/** Image group of the cart shadow the plagued citizen draws under itself (native shadowImage, ImageGroupResourceCart). */
const SHADOW_GROUP = 116;

/**
 * Sets the image of the plagued citizen: the corpse frame when it is dead, otherwise the walk frame and facing
 * (native imageId from citizenImage, animationFrame and imageDirection).
 * @param {Object} state city state with orientation
 * @param {Object} walker plagued citizen record
 * @returns {void}
 */
function drawCitizen(state, walker) {
  if (walker.actionState === PlagueCitizenAction.corpse) {
    setImage(walker, CORPSE_GROUP, CORPSE_FRAMES[Math.floor(walker.waitTicks / 2)] ?? 0);
    return;
  }
  setImage(walker, WALK_GROUP, walker.animationFrame * FACINGS_PER_FRAME + imageFacing(walker, state));
}

/**
 * Updates one plagued citizen for one tick (native WalkerPlagueCitizenActionLive).
 * @param {Object} state city state with buildings, grids, orientation and optional walkerHooks
 * @param {Object} walker plagued citizen record (buildingId is its home, waitTicks its life in ticks)
 * @returns {void}
 */
export function updatePlagueCitizen(state, walker) {
  walker.cartImage = { group: SHADOW_GROUP, offset: 0 };
  walker.cartImageId = CART_IMAGE_PENDING;
  walker.terrainUsage = TERRAIN_USAGE_ROADS;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = walker.waitTicks;
  const home = state.buildings?.[walker.buildingId];
  advanceAnimation(walker, PLAGUE_FRAMES);
  walker.isGhost = 0;
  if (walker.actionState === PlagueCitizenAction.created) {
    walker.isGhost = 1;
    walker.animationFrame = 0;
    const road = home ? findRoadWithin(state, home.x, home.y, home.size, ROAD_RADIUS) : null;
    if (!road) {
      setDead(walker);
      return;
    }
    walker.actionState = PlagueCitizenAction.goingToRoad;
    walker.destinationX = road.x;
    walker.destinationY = road.y;
    setCrossCountry(walker, walker.crossCountryX, walker.crossCountryY,
      road.x * CROSS_UNITS_PER_TILE, road.y * CROSS_UNITS_PER_TILE, false);
    walker.roamLength = 0;
  } else if (walker.actionState === PlagueCitizenAction.goingToRoad) {
    walker.useCrossCountry = 1;
    walker.isGhost = 1;
    if (walkerCrossCountryAdvance(state, walker, 1) === 1) {
      const ids = state.grids?.buildingIds;
      if (ids && ids[walker.gridOffset] === walker.buildingId) {
        setDead(walker);
      } else {
        walker.actionState = PlagueCitizenAction.roaming;
        patrolSetTarget(state, walker);
        walker.roamLength = 0;
      }
    }
  } else if (walker.actionState === PlagueCitizenAction.roaming) {
    walker.isGhost = 0;
    walker.roamLength += 1;
    // At the end of its roam the walker dies, and the roam step of the tick still runs (native order).
    if (walker.roamLength >= walker.maxRoamLength) setDead(walker);
    if (state.grids?.terrain) roamTick(walker, state.grids);
  }
  drawCitizen(state, walker);
}

/**
 * Walker updates of the plagued citizen type, keyed by the walker type id.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [PLAGUED_CITIZEN_TYPE]: updatePlagueCitizen,
});
