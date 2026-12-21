/**
 * Plagued citizen: the walker of a plague house. It is a ghost until it reaches a road near its home, jumps to that road
 * tile, roams for its roam length and then dies. WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/PlagueCitizenLive.c (WalkerPlagueCitizenActionLive, PlagueHomeHasRoad),
 * game/religion/GodEffects.c (HousePlagueSpawn sets the created state and the patrol target), game/platform/
 * WindowsSimulation.c (the image groups ImageGroupPlagueCitizenWalk and ImageGroupPlagueCitizenCorpse, and the corpse
 * frame table).
 *
 * Not ported yet: the cart shadow image (ImageGroupResourceCart) that the native walker draws under itself. The
 * cross-country jump is instant unless state.walkerHooks.moveCrossCountry is supplied (it returns 1 when the walker
 * arrived), as in the frog walker.
 */
import { WalkerState } from "../cityState.js";
import { roamTick } from "../walkers.js";
import { setDead, setImage, imageFacing, advanceAnimation, findRoadWithin } from "./common.js";
import { CORPSE_FRAMES } from "./herdAnimals.js";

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

/**
 * Jumps the plagued citizen to its road tile: a hook moves it step by step, without a hook it arrives at once.
 * @param {Object} state city state with the optional walkerHooks.moveCrossCountry
 * @param {Object} walker plagued citizen record (destinationX and destinationY are the road tile)
 * @returns {boolean} true when the walker arrived
 */
function jumpToRoad(state, walker) {
  walker.useCrossCountry = 1;
  walker.isGhost = 1;
  const hook = state.walkerHooks?.moveCrossCountry;
  if (hook) return hook(state, walker, 1) === 1;
  walker.x = walker.destinationX;
  walker.y = walker.destinationY;
  return true;
}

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
    walker.crossCountryX = road.x * CROSS_UNITS_PER_TILE;
    walker.crossCountryY = road.y * CROSS_UNITS_PER_TILE;
    walker.roamLength = 0;
  } else if (walker.actionState === PlagueCitizenAction.goingToRoad) {
    if (jumpToRoad(state, walker)) {
      const ids = state.grids?.buildingIds;
      if (ids && ids[walker.gridOffset] === walker.buildingId) {
        setDead(walker);
        return;
      }
      walker.actionState = PlagueCitizenAction.roaming;
      walker.roamLength = 0;
    }
  } else if (walker.actionState === PlagueCitizenAction.roaming) {
    walker.isGhost = 0;
    walker.roamLength += 1;
    if (walker.roamLength >= walker.maxRoamLength) {
      setDead(walker);
      return;
    }
    if (state.grids?.terrain) roamTick(walker, state.grids, true);
  }
  if (walker.state !== WalkerState.Alive) return;
  drawCitizen(state, walker);
}

/**
 * Walker updates of the plagued citizen type, keyed by the walker type id.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [PLAGUED_CITIZEN_TYPE]: updatePlagueCitizen,
});
