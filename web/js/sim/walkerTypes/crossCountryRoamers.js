/**
 * Cross-country roamers: the tax collector and the architect wait in their building, cross the country to a road
 * tile next to it, roam the roads, walk back to the road and cross into the building. Each update runs one tick of
 * one walker; WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/CrossCountryRoamersLive.c (CrossCountryRoamer, HeadFor, WalkerTaxCollectorActionLive,
 * WalkerArchitectActionLive), game/walker/WalkerActionIds.h (CrossCountryRoamerAction values). The native hooks of the
 * crossRoamer binding are the melee and corpse ticks (combat.js), the road search (findRoadWithin), the cross-country
 * setup and advance (setCrossCountry, advanceCrossCountry), the patrol target (patrolSetTarget), the service roam
 * (roamTick) and the walker speed schedule (moveWalker). The walk and corpse images come from the image
 * groups of the kind; the house visits are serviceProvision.js.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { WalkerDirection, roamTick } from "../walkers.js";
import { moveWalker, findRoadWithin } from "./common.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";
import { setCrossCountry } from "../military/projectiles.js";
import { advanceCrossCountry } from "../pyramidLevelling.js";
import { patrolSetTarget } from "../walkerSpawn.js";
import { TerrainUsage } from "../routeSearch.js";
import { setRoamerImage } from "./serviceRoamers.js";

/** Walker type ids of the cross-country roamers (game/walker/WalkerTypeIds.h). */
export const CrossCountryRoamerType = Object.freeze({ taxCollector: 7, architect: 8 });

/** Action states of a cross-country roamer (WalkerActionIds.h). */
export const CrossCountryRoamerAction = Object.freeze({ atHome: 8, crossing: 9, roaming: 10, returning: 11 });

/** Native action states of a fighting and a dying walker. */
const FIGHTING = 5;
const DYING = 4;
/** Animation frames of a roamer. */
const ANIMATION_FRAMES = 12;
/** Road search distance around the home (roadWithin 2). */
const HOME_ROAD_DISTANCE = 2;
/** Pixels per tile of the cross-country position (native destination * 15). */
const CROSS_COUNTRY_TILE = 15;

/**
 * Roamer kinds (native RoamerKind): the roam length, the walk image group (the corpse group follows it), whether the walker heads for the stored road access tile of its
 * home, and whether an unknown action also clears the wait.
 */
const TAX_COLLECTOR = Object.freeze({ maxRoam: 512, walkGroup: 80, returnToRoadAccess: false, resetWait: false });
const ARCHITECT = Object.freeze({ maxRoam: 640, walkGroup: 43, returnToRoadAccess: true, resetWait: true });

/**
 * Starts the cross-country walk to a tile from the walker's own cross-country position (native HeadFor).
 * @param {Object} walker roamer walker record
 * @param {number} x destination column
 * @param {number} y destination row
 * @returns {void}
 */
function headFor(walker, x, y) {
  walker.actionState = CrossCountryRoamerAction.crossing;
  walker.destinationX = x;
  walker.destinationY = y;
  setCrossCountry(walker, walker.crossCountryX ?? walker.x * CROSS_COUNTRY_TILE,
    walker.crossCountryY ?? walker.y * CROSS_COUNTRY_TILE, x * CROSS_COUNTRY_TILE, y * CROSS_COUNTRY_TILE, false);
  walker.roamLength = 0;
}

/**
 * One tick of a cross-country roamer (native CrossCountryRoamer).
 * @param {Object} state city state with buildings, grids and figureSpeeds
 * @param {Object} walker roamer walker record
 * @param {{maxRoam: number, walkGroup: number, returnToRoadAccess: boolean, resetWait: boolean}} kind roamer kind
 * @returns {void}
 */
function crossCountryRoamer(state, walker, kind) {
  const home = state.buildings[walker.buildingId];
  walker.terrainUsage = TerrainUsage.roads;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = kind.maxRoam;
  if (!home || home.state !== BuildingState.InUse || home.walkerId !== walker.id) walker.state = WalkerState.Dead;
  walker.animationFrame += 1;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  switch (walker.actionState) {
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case DYING:
      corpseWaitTick(state, walker);
      break;
    case CrossCountryRoamerAction.atHome: {
      walker.isGhost = 1;
      walker.animationFrame = 0;
      walker.waitTicks -= 1;
      if (walker.waitTicks > 0) break;
      const road = home ? findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_DISTANCE) : null;
      if (!road) walker.state = WalkerState.Dead;
      else if (kind.returnToRoadAccess) headFor(walker, home.roadAccessX, home.roadAccessY);
      else headFor(walker, road.x, road.y);
      break;
    }
    case CrossCountryRoamerAction.crossing:
      walker.useCrossCountry = 1;
      walker.isGhost = 1;
      if (advanceCrossCountry(state, walker) !== 1) break;
      if (state.grids?.buildingIds?.[walker.gridOffset] === walker.buildingId) {
        walker.state = WalkerState.Dead;
      } else {
        walker.actionState = CrossCountryRoamerAction.roaming;
        patrolSetTarget(state, walker);
        walker.roamLength = 0;
      }
      break;
    case CrossCountryRoamerAction.roaming:
      walker.isGhost = 0;
      walker.roamLength += 1;
      if (walker.roamLength >= walker.maxRoamLength) {
        const road = home ? findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_DISTANCE) : null;
        if (!road) walker.state = WalkerState.Dead;
        else {
          walker.actionState = CrossCountryRoamerAction.returning;
          walker.destinationX = road.x;
          walker.destinationY = road.y;
        }
      }
      if (state.grids?.terrain) roamTick(walker, state.grids, false);
      break;
    case CrossCountryRoamerAction.returning:
      moveWalker(state, walker, 1, true);
      if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        walker.state = WalkerState.Dead;
      } else if (walker.direction === WalkerDirection.arrived && home) {
        headFor(walker, home.x, home.y);
      }
      break;
    default:
      walker.actionState = CrossCountryRoamerAction.atHome;
      if (kind.resetWait) walker.waitTicks = 0;
      break;
  }
  setRoamerImage(state, walker, kind.walkGroup, kind.walkGroup + 1);
}

/**
 * Update function per cross-country roamer type id; the walker tick uses it instead of the generic roam step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [CrossCountryRoamerType.taxCollector]: (state, walker) => crossCountryRoamer(state, walker, TAX_COLLECTOR),
  [CrossCountryRoamerType.architect]: (state, walker) => crossCountryRoamer(state, walker, ARCHITECT),
});
