/**
 * Service roamers that walk the roads around their home and serve the houses they pass: the teacher, the librarian,
 * the dentist, the physician, the herbalist, the embalmer and the missionary. Each update runs one tick of one walker;
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/ServiceRoamersLive.c (RoamerWithHomeWalker, ServiceRoamer and the Walker*ActionLive
 * entries of these types), game/walker/RecordQueries.c (WalkerUpdateServiceRoaming, the roam callback NobleRoam of the
 * serviceRoamer binding), game/walker/WalkerActionIds.h (ServiceRoamerActionRoaming, ServiceRoamerActionReturning).
 *
 * The walk image is chosen by the walker tick from the image groups of the type (walkers.js selectWalkerImage); the
 * house visits are serviceProvision.js, which the walker tick runs after the update.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { WalkerDirection, roamTick, removeHeldRoute } from "../walkers.js";
import { moveWalker, findRoadWithin } from "./common.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";
import { TerrainUsage } from "../routeSearch.js";

/** Walker type ids of the service roamers (game/walker/WalkerTypeIds.h). */
export const ServiceRoamerType = Object.freeze({
  teacher: 29,
  librarian: 30,
  dentist: 31,
  physician: 32,
  herbalist: 33,
  embalmer: 34,
  missionary: 64,
});

/** Action states of a service roamer (WalkerActionIds.h). */
export const ServiceRoamerAction = Object.freeze({ roaming: 1, returning: 2 });

/** Native action states of a fighting and a dying walker (WalkerActionFighting, WalkerActionDying). */
const FIGHTING = 5;
const DYING = 4;
/** Roam lengths of the service roamers (ServiceRoamersLive.c LongRoam and ShortRoam). */
const LONG_ROAM = 384;
const SHORT_ROAM = 192;
/** Animation frames of a service roamer (ServiceRoamersLive.c AnimationFrames). */
const ANIMATION_FRAMES = 12;
/** Road search distance around the home for the walk back (MapRoadExistsWithinDistance 2). */
const HOME_ROAD_DISTANCE = 2;

/**
 * One roaming tick of a service roamer (native WalkerUpdateServiceRoaming): a fighting walker runs the melee tick, a
 * dying walker its wait tick; a roaming walker counts its roam and, at its roam length, heads for the road next to its
 * home (or dies when there is none), then takes one roam step; a returning walker moves at its type speed and is
 * removed when its route ends. Any other action starts roaming at the end of its roam length.
 * @param {Object} state city state with buildings, grids and figureSpeeds
 * @param {Object} walker service roamer walker record
 * @returns {void}
 */
export function updateServiceRoaming(state, walker) {
  const action = walker.actionState;
  if (action === FIGHTING) {
    meleeTick(state, walker);
    return;
  }
  if (action === DYING) {
    corpseWaitTick(state, walker);
    return;
  }
  if (action === ServiceRoamerAction.roaming) {
    walker.isGhost = 0;
    walker.roamLength = ((walker.roamLength + 1) << 16) >> 16;
    if (walker.roamLength >= walker.maxRoamLength) {
      const home = state.buildings[walker.buildingId];
      const road = home ? findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_DISTANCE) : null;
      if (!road) {
        walker.state = WalkerState.Dead;
        if (state.grids?.terrain) roamTick(walker, state.grids, false);
        return;
      }
      walker.actionState = ServiceRoamerAction.returning;
      walker.destinationX = road.x;
      walker.destinationY = road.y;
      removeHeldRoute(walker);
      walker.roamLength = 0;
    }
    if (state.grids?.terrain) roamTick(walker, state.grids, false);
    return;
  }
  if (action === ServiceRoamerAction.returning) {
    moveWalker(state, walker, 1, true);
    if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.reroute
      || walker.direction === WalkerDirection.lost) {
      walker.state = WalkerState.Dead;
    }
    return;
  }
  walker.actionState = ServiceRoamerAction.roaming;
  walker.roamLength = walker.maxRoamLength;
}

/**
 * Creates the update of a service roamer with a home walker (native RoamerWithHomeWalker): the walker uses the roads,
 * gets its roam length, dies when its home is gone or no longer lists it, advances its animation and roams.
 * @param {number} roamLength the roam length of the type
 * @returns {(state: Object, walker: Object) => void} the update
 */
function roamerWithHome(roamLength) {
  return (state, walker) => {
    walker.terrainUsage = TerrainUsage.roads;
    walker.useCrossCountry = 0;
    walker.maxRoamLength = roamLength;
    const home = state.buildings[walker.buildingId];
    if (!home || home.state !== BuildingState.InUse || home.walkerId !== walker.id) walker.state = WalkerState.Dead;
    walker.animationFrame = (walker.animationFrame + 1) & 255;
    if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
    updateServiceRoaming(state, walker);
  };
}

/**
 * Update function per service roamer type id; the walker tick uses it instead of the generic roam step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [ServiceRoamerType.teacher]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.librarian]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.dentist]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.physician]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.herbalist]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.embalmer]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.missionary]: roamerWithHome(SHORT_ROAM),
});
