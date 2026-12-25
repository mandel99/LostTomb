/**
 * Entertainer walkers: jugglers, musicians, dancers, senet players and zookeepers leave their school or house, walk
 * to a show venue, perform and go home; the showman walker retires. Each update runs one tick of one walker;
 * WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/EntertainerLive.c (WalkerEntertainerActionLive, ImageGroups, LeaveHome, GoToVenue),
 * game/walker/EntertainerDestination.c (EntertainerDetermineDestination, IsEligible, ShowDays),
 * game/walker/ShowmanLive.c (WalkerShowmanRetireLive).
 *
 * The venue choice is the native one: the first pass takes the closest venue without show days by the road search
 * (routeToClosest), the second pass the venue with the smallest route distance of the routing map plus show days
 * (entertainerDistances). The native hooks (WindowsSimulation entertainer binding) are the melee and corpse ticks of
 * combat.js, the cross-country setup and advance (MiscCrossCountry, SpearAdvance), the walker speed schedule of
 * GathererMove (moveWalker), the service roam (roamTick), the ferry queue test (CartFerry) and the show days of the
 * venue (EntertainerUpdateShowDays).
 */
import { BuildingType } from "../buildMenu.js";
import { WalkerDirection, roamTick, removeHeldRoute } from "../walkers.js";
import { BuildingState } from "../cityState.js";
import { buildingOf } from "../storage.js";
import { WalkerMotion } from "../cargoWalkers.js";
import { entertainerDistances } from "../bazaar.js";
import { routeToClosest } from "../routeClosest.js";
import { setDead, advanceAnimation, setImage, imageFacing, findRoadWithin, moveWalker } from "./common.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";
import { setCrossCountry } from "../military/projectiles.js";
import { advanceCrossCountry } from "../pyramidLevelling.js";
import { isQueuedForFerry } from "../military/playerSoldierCombat.js";
import { CART_IMAGE_PENDING } from "../walkerImages.js";

/** Pixels per tile of the cross-country position (native destination * 15 of LeaveHome). */
const CROSS_COUNTRY_TILE = 15;
/** Show days a venue gets when an entertainer arrives (EntertainerUpdateShowDays 32). */
const SHOW_DAYS = 32;
/** Cart image group of the entertainers (EntertainerLive.c CartGroup). */
const CART_GROUP = 116;
/** Native terrain usage of the entertainers (TerrainUsageRoads). */
const TERRAIN_USAGE_ROADS = 1;

/** Walker type ids of the entertainers and the showman (game/walker/WalkerTypeIds.h). */
export const EntertainerType = Object.freeze({
  juggler: 15,
  musician: 16,
  dancer: 17,
  senetPlayer: 18,
  showman: 97,
  zookeeper: 105,
});

/** Entertainer action states (game/walker/WalkerActionIds.h EntertainerAction). */
export const EntertainerAction = Object.freeze({
  waitingForFerry: 6,
  standing: 7,
  atHome: 8,
  crossing: 9,
  goingToVenue: 10,
  roaming: 12,
  returning: 13,
});

/** Roam length of an entertainer on the roads, in tiles (EntertainerLive.c maxRoamLength). */
const ROAM_LENGTH = 512;
/** Frames of the walk animation of an entertainer (EntertainerLive.c). */
const WALK_FRAMES = 12;
/** Frames of the fight animation of an entertainer (EntertainerLive.c). */
const FIGHT_FRAMES = 32;
/** Walk length after which a walker to the venue is removed (EntertainerLive.c, 3200 tiles). */
const VENUE_ROAM_LIMIT = 3200;
/** Ticks an entertainer waits in the ferry queue before it checks again (EntertainerLive.c). */
const FERRY_WAIT_TICKS = 100;
/** Road radius searched around a home or a venue (EntertainerLive.c roadWithin radius). */
const ROAD_RADIUS = 2;
/** Cells per grid row (native 228). */
const GRID_ROW = 228;
/** Distance above which a venue counts as unreachable in the second pass (EntertainerDestination.c 1000). */
const UNREACHABLE_DISTANCE = 1000;

/**
 * Venue building types an entertainer type performs at, in the native order (EntertainerDestination.c switch).
 * @type {Readonly<Record<number, readonly number[]>>}
 */
const VENUE_TYPES = Object.freeze({
  [EntertainerType.juggler]: Object.freeze([BuildingType.Booth, BuildingType.Bandstand, BuildingType.Pavilion]),
  [EntertainerType.musician]: Object.freeze([BuildingType.Bandstand, BuildingType.Pavilion]),
  [EntertainerType.dancer]: Object.freeze([BuildingType.Pavilion]),
  [EntertainerType.senetPlayer]: Object.freeze([BuildingType.SenetHouse]),
  [EntertainerType.zookeeper]: Object.freeze([BuildingType.Zoo]),
});

/** Show-day counter field per entertainer type (EntertainerDestination.c ShowDays). */
const SHOW_DAY_FIELDS = Object.freeze({
  [EntertainerType.juggler]: "jugglerShowDays",
  [EntertainerType.musician]: "musicianShowDays",
  [EntertainerType.dancer]: "dancerShowDays",
});

/** The senet player and the zookeeper read the juggler counter in the first pass (native ShowDays). */
const FIRST_PASS_FIELD = Object.freeze({
  [EntertainerType.senetPlayer]: "jugglerShowDays",
  [EntertainerType.zookeeper]: "jugglerShowDays",
});

/**
 * Image groups of an entertainer by type: walk group and death group (native jump table ImageGroups).
 * @type {Readonly<Record<number, {walk: number, death: number}>>}
 */
const ENTERTAINER_IMAGES = Object.freeze({
  [EntertainerType.juggler]: { walk: 169, death: 170 },
  [EntertainerType.musician]: { walk: 230, death: 231 },
  [EntertainerType.dancer]: { walk: 167, death: 168 },
  [EntertainerType.zookeeper]: { walk: 679, death: 680 },
});
/** Image groups of the other entertainer types (senet player and the default). */
const DEFAULT_IMAGES = Object.freeze({ walk: 171, death: 172 });

/**
 * Whether a building can host the venue of an entertainer type: in use, staffed, a head part, of a venue type.
 * @param {Object} building building record
 * @param {readonly number[]} venueTypes venue types of the walker type
 * @returns {boolean} true when the building is an eligible venue
 */
function isEligibleVenue(building, venueTypes) {
  return building.state === BuildingState.InUse && (building.numWorkers ?? 0) > 0 && !building.prevPartBuildingId
    && venueTypes.includes(building.buildingType);
}

/**
 * Show-day counter of a building for a walker type (0 when the record does not hold the counter). The senet player and
 * the zookeeper read the juggler counter in the first pass only (native ShowDays).
 * @param {Object} building building record
 * @param {number} type walker type id
 * @param {boolean} firstPass whether the first pass (venues without show days) asks
 * @returns {number} show days of the building for this type
 */
function showDaysOf(building, type, firstPass) {
  const field = SHOW_DAY_FIELDS[type] ?? (firstPass && FIRST_PASS_FIELD[type]);
  return field ? (building[field] ?? 0) : 0;
}

/**
 * Chooses the venue of an entertainer (native EntertainerDetermineDestination): the nearest eligible venue without
 * show days in the first pass, then the venue with the smallest distance plus show days in the second pass.
 * Sets the walker's venue building and its destination tile.
 * @param {Object} state city state
 * @param {Object} walker walker record of the entertainer
 * @returns {number} the chosen venue building id, or 0 when none is eligible
 */
export function determineVenue(state, walker) {
  const venueTypes = VENUE_TYPES[walker.type];
  if (!venueTypes || !state.buildings) return 0;
  const buildings = state.buildings;
  const ids = [];
  for (let id = 1; id < buildings.length; id += 1) {
    const building = buildings[id];
    if (building && isEligibleVenue(building, venueTypes) && showDaysOf(building, walker.type, true) === 0) ids.push(id);
  }
  if (ids.length > 0) return nearestVenue(state, walker, ids);
  const distances = entertainerDistances(state, walker.x, walker.y);
  let best = UNREACHABLE_DISTANCE;
  let bestId = 0;
  for (let id = 1; id < buildings.length; id += 1) {
    const building = buildings[id];
    if (!building || !isEligibleVenue(building, venueTypes)) continue;
    const distance = (distances ? distances[venueTile(state, building)] : 0) + showDaysOf(building, walker.type, false);
    if (distance < best) {
      best = distance;
      bestId = id;
    }
  }
  if (bestId === 0) return 0;
  return chooseVenue(state, walker, bestId);
}

/**
 * Grid tile of a venue's road access (native VenueTile).
 * @param {{mapOrigin?: number}} state city state
 * @param {{roadAccessX: number, roadAccessY: number}} building venue record
 * @returns {number} grid index of the road access tile
 */
function venueTile(state, building) {
  return (state.mapOrigin ?? 0) + building.roadAccessX + building.roadAccessY * GRID_ROW;
}

/**
 * Picks the closest of the candidate venues by the road search from the walker (native addRouteToClosest, the
 * WalkerRouteToClosest of the road terrain usage over the road access tiles).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number[]} ids candidate building ids
 * @returns {number} the chosen venue id, or 0 when no candidate is reached
 */
function nearestVenue(state, walker, ids) {
  const chosen = routeToClosest(state, walker, ids.map((id) => venueTile(state, state.buildings[id])));
  return chosen > 0 ? chooseVenue(state, walker, ids[chosen - 1]) : 0;
}

/**
 * Records a venue on the walker and sets the destination to its road tile.
 * @param {Object} state city state
 * @param {Object} walker walker record (entertainmentBuildingId and destination are set)
 * @param {number} id venue building id
 * @returns {number} the venue id, or 0 when the venue has no road tile within reach
 */
function chooseVenue(state, walker, id) {
  const venue = state.buildings[id];
  const road = findRoadWithin(state, venue.x, venue.y, venue.size, ROAD_RADIUS);
  if (!road) return 0;
  walker.entertainmentBuildingId = id;
  walker.destinationX = road.x;
  walker.destinationY = road.y;
  return id;
}

/**
 * Sends an entertainer to its venue, or removes it when no venue is reachable (native GoToVenue).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function goToVenue(state, walker) {
  const venue = determineVenue(state, walker);
  if (venue === 0) {
    setDead(walker);
    return;
  }
  walker.actionState = EntertainerAction.goingToVenue;
  walker.roamLength = 0;
}

/**
 * Leaves the home for a road tile near it: the cross-country walk to that tile starts (native LeaveHome).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {{x: number, y: number}} road the road tile near the home
 * @returns {void}
 */
function leaveHome(state, walker, road) {
  walker.actionState = EntertainerAction.crossing;
  walker.destinationX = road.x;
  walker.destinationY = road.y;
  setCrossCountry(walker, walker.crossCountryX ?? walker.x * CROSS_COUNTRY_TILE,
    walker.crossCountryY ?? walker.y * CROSS_COUNTRY_TILE, road.x * CROSS_COUNTRY_TILE, road.y * CROSS_COUNTRY_TILE, false);
  walker.roamLength = 0;
}

/**
 * Counts the show days of the venue an entertainer reached (native EntertainerUpdateShowDays): 32 days for the act of
 * a juggler, a musician or a dancer.
 * @param {Object} state city state with buildings
 * @param {Object} walker walker record (entertainmentBuildingId is its venue)
 * @returns {void}
 */
function updateShowDays(state, walker) {
  const venue = state.buildings[walker.entertainmentBuildingId];
  if (!venue) return;
  if (walker.type === EntertainerType.juggler) venue.jugglerShowDays = SHOW_DAYS;
  else if (walker.type === EntertainerType.musician) venue.musicianShowDays = SHOW_DAYS;
  else if (walker.type === EntertainerType.dancer) venue.dancerShowDays = SHOW_DAYS;
}

/**
 * Crossing step: one step of the cross-country walk; at its end the walker heads to its venue (native crossing state).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function crossCountry(state, walker) {
  walker.useCrossCountry = 1;
  walker.isGhost = 1;
  if (advanceCrossCountry(state, walker) === 1) goToVenue(state, walker);
}

/**
 * Walk to the venue: removes the walker at arrival, after the show days are counted (native GoingToVenue).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function walkToVenue(state, walker) {
  walker.isGhost = 0;
  walker.roamLength += 1;
  if (walker.roamLength >= VENUE_ROAM_LIMIT) setDead(walker);
  moveWalker(state, walker, 1);
  if (walker.direction === WalkerDirection.arrived) {
    updateShowDays(state, walker);
    setDead(walker);
  } else if (walker.direction === WalkerDirection.reroute) {
    removeHeldRoute(walker);
  } else if (walker.direction === WalkerDirection.lost) {
    setDead(walker);
  }
}

/**
 * Sets the walk image of an entertainer: the walk group of its type, or the death group while it dies.
 * @param {Object} state city state with the orientation
 * @param {Object} walker walker record
 * @returns {void}
 */
function setEntertainerImage(state, walker) {
  const images = ENTERTAINER_IMAGES[walker.type] ?? DEFAULT_IMAGES;
  const facing = imageFacing(walker, state);
  if (walker.actionState === WalkerMotion.dying) {
    setImage(walker, images.death, Math.min(walker.waitTicks ?? 0, 7));
    return;
  }
  setImage(walker, images.walk, walker.animationFrame * 8 + facing);
}

/**
 * Updates one entertainer walker for one tick (native WalkerEntertainerActionLive).
 * @param {Object} state city state with buildings, grids and orientation
 * @param {Object} walker walker record of an entertainer type
 * @returns {void}
 */
export function updateEntertainer(state, walker) {
  // Native: the first image of the cart group (resolved by the image tail of the walker tick).
  walker.cartImage = { group: CART_GROUP, offset: 0 };
  walker.cartImageId = CART_IMAGE_PENDING;
  walker.terrainUsage = TERRAIN_USAGE_ROADS;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = ROAM_LENGTH;
  advanceAnimation(walker, WALK_FRAMES);
  const home = buildingOf(state, walker.buildingId);
  switch (walker.actionState) {
    case WalkerMotion.fighting:
      meleeTick(state, walker);
      advanceAnimation(walker, FIGHT_FRAMES);
      break;
    case WalkerMotion.dying:
      corpseWaitTick(state, walker);
      break;
    case EntertainerAction.atHome:
      walker.isGhost = 1;
      walker.animationFrame = 0;
      walker.attackTimer = 0;
      walker.waitTicks -= 1;
      if (walker.waitTicks > 0) break;
      {
        const road = home ? findRoadWithin(state, home.roadAccessX, home.roadAccessY, home.size, ROAD_RADIUS) : null;
        if (!road) setDead(walker);
        else leaveHome(state, walker, road);
      }
      break;
    case EntertainerAction.crossing:
      crossCountry(state, walker);
      walker.isGhost = 1;
      break;
    case EntertainerAction.goingToVenue:
      walkToVenue(state, walker);
      break;
    case EntertainerAction.roaming:
      walker.isGhost = 0;
      walker.roamLength += 1;
      if (walker.roamLength >= walker.maxRoamLength) {
        const road = home ? findRoadWithin(state, home.x, home.y, home.size, ROAD_RADIUS) : null;
        if (!road) setDead(walker);
        else {
          walker.actionState = EntertainerAction.returning;
          walker.destinationX = road.x;
          walker.destinationY = road.y;
        }
      }
      if (state.grids?.terrain) roamTick(walker, state.grids);
      break;
    case EntertainerAction.returning:
      moveWalker(state, walker, 1);
      if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost
        || walker.direction === WalkerDirection.arrived) setDead(walker);
      break;
    case EntertainerAction.waitingForFerry:
      walker.isGhost = 1;
      walker.waitTicks += 1;
      if (walker.waitTicks > FERRY_WAIT_TICKS) {
        walker.waitTicks = 0;
        if (!isQueuedForFerry(state, walker)) walker.actionState = EntertainerAction.atHome;
      }
      break;
    case EntertainerAction.standing:
      walker.animationFrame = 0;
      break;
    default:
      walker.actionState = EntertainerAction.atHome;
      break;
  }
  setEntertainerImage(state, walker);
}

/**
 * Retires a showman: the showman walker is removed on its first tick (native WalkerShowmanRetireLive).
 * @param {Object} state city state (unused)
 * @param {Object} walker walker record of the showman
 * @returns {void}
 */
export function updateShowman(state, walker) {
  void state;
  setDead(walker);
}

/**
 * Update function per entertainer type id; the walker tick uses it instead of the generic route or roam step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [EntertainerType.juggler]: updateEntertainer,
  [EntertainerType.musician]: updateEntertainer,
  [EntertainerType.dancer]: updateEntertainer,
  [EntertainerType.senetPlayer]: updateEntertainer,
  [EntertainerType.zookeeper]: updateEntertainer,
  [EntertainerType.showman]: updateShowman,
});
