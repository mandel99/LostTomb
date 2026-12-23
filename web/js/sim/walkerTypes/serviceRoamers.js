/**
 * Service roamers that walk the roads around their home and serve the houses they pass: the labor seeker, the teacher, the librarian,
 * the dentist, the physician, the herbalist, the embalmer, the missionary, the water carrier, the priest and the noble. Each update runs one tick of one walker;
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/ServiceRoamersLive.c (RoamerWithHomeWalker, ServiceRoamer and the Walker*ActionLive
 * entries of these types), game/walker/RecordQueries.c (WalkerUpdateServiceRoaming, the roam callback NobleRoam of the
 * serviceRoamer binding), game/walker/RecordQueries.c (WalkerUpdateWaterCarrier), game/walker/NobleLive.c
 * (WalkerNobleActionLive), game/walker/PriestLive.c
 * (WalkerPriestActionLive), game/walker/WalkerActionIds.h (ServiceRoamerActionRoaming, ServiceRoamerActionReturning,
 * ServiceRoamerActionStarting).
 *
 * The walk image of the types with one group is chosen by the walker tick from the image groups of the type
 * (walkers.js selectWalkerImage); the priest sets the walk and corpse group of its temple god. The house visits are
 * serviceProvision.js, which the walker tick runs after the update.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { WalkerDirection, roamTick, removeHeldRoute } from "../walkers.js";
import { moveWalker, findRoadWithin, setImage } from "./common.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";
import { TerrainUsage } from "../routeSearch.js";
import { buildingGroupIndex } from "../buildMenu.js";
import { MIGRANT_CORPSE_OFFSETS } from "../walkerImages.js";

/** Walker type ids of the service roamers (game/walker/WalkerTypeIds.h). */
export const ServiceRoamerType = Object.freeze({
  laborSeeker: 5,
  teacher: 29,
  librarian: 30,
  dentist: 31,
  physician: 32,
  herbalist: 33,
  embalmer: 34,
  missionary: 64,
  waterCarrier: 87,
  priest: 27,
  noble: 40,
});

/** Action states of a service roamer (WalkerActionIds.h). */
export const ServiceRoamerAction = Object.freeze({ roaming: 1, returning: 2, starting: 8 });

/** Walk and corpse image groups of the priest per god index: Osiris, Ra, Ptah, Seth, Bast (PriestLive.c priestGroups). */
const PRIEST_GROUPS = Object.freeze([[236, 237], [249, 250], [226, 227], [232, 233], [247, 248]]);
/** Facings of a walker image (Directions). */
const DIRECTIONS = 8;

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
        if (state.grids?.terrain) roamTick(walker, state.grids);
        return;
      }
      walker.actionState = ServiceRoamerAction.returning;
      walker.destinationX = road.x;
      walker.destinationY = road.y;
      removeHeldRoute(walker);
      walker.roamLength = 0;
    }
    if (state.grids?.terrain) roamTick(walker, state.grids);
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
 * Creates the update of a service roamer with a home walker (native RoamerWithHomeWalker, and WalkerServiceAction for the
 * labor seeker, which its home lists in the second walker slot): the walker uses the roads, gets its roam length, dies when
 * its home is gone or no longer lists it, advances its animation and roams.
 * @param {number} roamLength the roam length of the type
 * @param {string} [slot] the walker slot of the home that lists the walker
 * @returns {(state: Object, walker: Object) => void} the update
 */
function roamerWithHome(roamLength, slot = "walkerId") {
  return (state, walker) => {
    walker.terrainUsage = TerrainUsage.roads;
    walker.useCrossCountry = 0;
    walker.maxRoamLength = roamLength;
    const home = state.buildings[walker.buildingId];
    if (!home || home.state !== BuildingState.InUse || home[slot] !== walker.id) walker.state = WalkerState.Dead;
    walker.animationFrame = (walker.animationFrame + 1) & 255;
    if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
    updateServiceRoaming(state, walker);
  };
}

/** Walk and corpse image groups of the water carrier (ImageGroupWaterCarrierWalk, ImageGroupWaterCarrierCorpse). */
const WATER_CARRIER_WALK = 98;
const WATER_CARRIER_CORPSE = 99;

/**
 * Sets the walk or corpse image of a service roamer from its facing relative to the city orientation (the image tail
 * of WalkerUpdateWaterCarrier and of the cross-country roamers).
 * @param {Object} state city state with orientation
 * @param {Object} walker walker record
 * @param {number} walk walk image group
 * @param {number} corpse corpse image group
 * @returns {void}
 */
export function setRoamerImage(state, walker, walk, corpse) {
  let direction = ((walker.direction << 24) >> 24) - (state.orientation ?? 0);
  if (direction < 0) direction += DIRECTIONS;
  if (walker.actionState === DYING) setImage(walker, corpse, MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2) & 63]);
  else setImage(walker, walk, walker.animationFrame * DIRECTIONS + direction);
}

/**
 * One tick of a water carrier (native WalkerUpdateWaterCarrier): the long service roam with the home check, then the
 * walk or corpse image of the water carrier groups.
 * @param {Object} state city state
 * @param {Object} walker water carrier walker record
 * @returns {void}
 */
function updateWaterCarrier(state, walker) {
  LONG_ROAMER(state, walker);
  setRoamerImage(state, walker, WATER_CARRIER_WALK, WATER_CARRIER_CORPSE);
}

/** The long service roam with the home check, shared by the water carrier. */
const LONG_ROAMER = roamerWithHome(LONG_ROAM);

/** Roam length and walk and corpse image groups of the noble (NobleLive.c RoamLength, ImageGroupNobleWalk/Corpse). */
const NOBLE_ROAM = 128;
const NOBLE_WALK = 238;
const NOBLE_CORPSE = 239;

/**
 * One tick of a noble (native WalkerNobleActionLive): it roams the roads while its manor stands; it does not check
 * that the manor lists it.
 * @param {Object} state city state
 * @param {Object} walker noble walker record
 * @returns {void}
 */
function updateNoble(state, walker) {
  walker.terrainUsage = TerrainUsage.roads;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = NOBLE_ROAM;
  if (state.buildings[walker.buildingId]?.state !== BuildingState.InUse) walker.state = WalkerState.Dead;
  walker.animationFrame = (walker.animationFrame + 1) & 255;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  updateServiceRoaming(state, walker);
  setRoamerImage(state, walker, NOBLE_WALK, NOBLE_CORPSE);
}

/**
 * One tick of a priest (native WalkerPriestActionLive): the priest dies when its temple is gone, is blocked (the
 * ruin timer word of the record, TempleBlockedOffset) or lists another walker; its first tick only starts the roam.
 * The walk and corpse images come from the god of the temple (Osiris for any other building).
 * @param {Object} state city state with buildings, grids, orientation and figureSpeeds
 * @param {Object} walker priest walker record
 * @returns {void}
 */
function updatePriest(state, walker) {
  walker.terrainUsage = TerrainUsage.roads;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = LONG_ROAM;
  const temple = state.buildings[walker.buildingId];
  if (!temple || temple.state !== BuildingState.InUse || (temple.ruinTimer ?? 0) !== 0 || temple.walkerId !== walker.id) {
    walker.state = WalkerState.Dead;
    return;
  }
  walker.animationFrame = (walker.animationFrame + 1) & 255;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  if (walker.actionState === ServiceRoamerAction.starting) walker.actionState = ServiceRoamerAction.roaming;
  else updateServiceRoaming(state, walker);
  let direction = ((walker.direction << 24) >> 24) - (state.orientation ?? 0);
  if (direction < 0) direction += DIRECTIONS;
  let god = buildingGroupIndex(temple);
  if (god < 0 || god > PRIEST_GROUPS.length - 1) god = 0;
  const [walk, corpse] = PRIEST_GROUPS[god];
  if (walker.actionState === DYING) setImage(walker, corpse, MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2) & 63]);
  else setImage(walker, walk, walker.animationFrame * DIRECTIONS + direction);
}

/**
 * Update function per service roamer type id; the walker tick uses it instead of the generic roam step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [ServiceRoamerType.laborSeeker]: roamerWithHome(LONG_ROAM, "walkerId2"),
  [ServiceRoamerType.teacher]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.librarian]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.dentist]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.physician]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.herbalist]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.embalmer]: roamerWithHome(LONG_ROAM),
  [ServiceRoamerType.missionary]: roamerWithHome(SHORT_ROAM),
  [ServiceRoamerType.waterCarrier]: updateWaterCarrier,
  [ServiceRoamerType.priest]: updatePriest,
  [ServiceRoamerType.noble]: updateNoble,
});
