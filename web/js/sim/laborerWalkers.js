/**
 * Monument laborers: a laborer leaves its work camp, finds a monument site that still needs stone, hauls one load to
 * it, rests, and returns to the camp when it roams too long. WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/LaborerLive.c (WalkerLaborerActionLive and its helpers LeaveCamp, Roam, GoToFarm,
 * GoToStorage, HaulToSite-style steps, ReturnToWork, WorkSite, Resting), game/walker/LaborerWorkLive.c
 * (LaborerFindWorkLive: candidate scan, distance, assignment), game/walker/WalkerActionIds.h (LaborerAction).
 *
 * Ported here: the idle and camp-leaving steps, the roam and return home, the walk to a monument site, the stone
 * delivery to a monument site (deliverStone in monuments.js), the rest, the ferry wait, the dying walker and the image
 * group per action (LaborerImageGroup in walkerImages.js).
 *
 * The levelling phase of a pyramid runs on the native states: the laborer walks to the pyramid, retargets to the next free
 * corner, crosses to it over open ground and waits on it until the corner is levelled (pyramidLevelling.js). Route slots
 * (walkerRouteSlots.js) give the team wait and the route-gap check their route lengths.
 *
 * Hook-driven (state.laborerHooks, every hook optional) or not in this module:
 * - Storage: a pyramid laborer walks to a yard, takes one load and spawns its sled team (takePyramidLoad). A laborer of
 *   another monument still walks straight to the site (no GoingToStorage / AtStorage load).
 * - Pyramid ramp (findWork and pyramidStep, supplied by pyramidLaborerHooks), mason waits, team waits, counted
 *   blocks (library, caesareum, lighthouse), tomb deliveries and
 *   work-site steps run through hooks: pyramidStep, workSite, deliverToTomb, releaseSite, detachSlot, melee,
 *   corpseTick, arriveAtFarm, queuedForFerry, crossCountryAdvance, crossCountrySetup, roadWithin, leaveTile, roamTarget,
 *   findWork. Without a hook the native step of this module runs.
 * - Farm laborers are assigned by the farm part of the work search (farmLabor.js).
 * - The laborer image uses the walk, haul, work and corpse groups of LaborerImageGroup; the corpse shows its frame by the wait ticks.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { roamTick, WalkerDirection, DIRECTION_COUNT } from "./walkers.js";
import { setCrossCountry } from "./military/projectiles.js";
import { detachRouteSlot, routeToDestination, moveOnSlot } from "./walkerRouteSlots.js";
import {
  advanceCrossCountry, hasFreeLevelTile, levelWait, processingBlocked, retargetLaborer,
} from "./pyramidLevelling.js";
import { WalkerMotion } from "./cargoWalkers.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { SledWalkerType } from "./sledWalkers.js";
import { findStoneSource, spawnLaborerTeam, spawnSled } from "./pyramidStoneSleds.js";
import { LaborerImageGroup, MIGRANT_CORPSE_OFFSETS } from "./walkerImages.js";
import { corpseWaitTick, meleeTick } from "./military/combat.js";
import { findRoadWithin } from "./walkerTypes/common.js";
import { deliverStone, monumentIsReady } from "./monuments.js";
import { mausoleumAccessTile, mausoleumCheckWork, mausoleumFindWork, mausoleumWork, mausoleumWorkerActive } from "./mausoleumWorkers.js";
import { sunTempleCheckWork, sunTempleFindWork, sunTempleWork, sunTempleWorkerActive } from "./sunTempleWorkers.js";
import { royalTombSizeIndex, royalTombWorkerActive } from "./royalTombWorkers.js";
import { royalTombUpdatePartImages } from "./royalTombImages.js";
import {
  caesareumCheckWork, caesareumWorkerActive, libraryCheckWork, libraryFindWork, libraryWorkerActive, lighthouseCheckWork,
  lighthouseWorkerActive,
} from "./monumentMaterialChecks.js";
import { handCountedBlock, libraryWork } from "./monumentStageWork.js";
import {
  deliverTombGoods, findTombGoodsSource, isRoyalTombType, tombWantsGoods, TOMB_LOAD_AMOUNT,
} from "./royalTombProgress.js";
import { ResourceId } from "./buildMenu.js";
import { storageDeliver, storageWithdraw } from "./storage.js";
import { PyramidStyle, pyramidPartCount } from "./pyramidPlacement.js";
import { PYRAMID_ENTRY_ENTRIES, MASTABA_ENTRY_ENTRIES } from "./pyramidEntranceTables.js";
import { partHasPendingWork } from "./pyramidProgress.js";
import { beginMonumentTravel, advanceMonumentTravel } from "./monumentTravel.js";
import { resetMonumentTravel } from "./monumentBuilders.js";
import { findFarmWork, clearFarmMarks, laborerArriveAtFarm } from "./farmLabor.js";
import {
  BricklayerAction, StonemasonAction, WorkerType, findWaitingMason, laborerDeliverBlock, laborerPairWithMason,
  pyramidWorkerClaimActive, walkOnPyramidRamp,
} from "./pyramidWorkerSelection.js";

/** Walker type id of the laborer (walker/WalkerTypeIds.h: Laborer). */
export const LABORER_TYPE = SledWalkerType.laborer;

/** Laborer action states (walker/WalkerActionIds.h LaborerAction). */
export const LaborerAction = Object.freeze({
  idle: 8,
  leavingCamp: 9,
  goingToFarm: 10,
  backToIdle: 11,
  roaming: 12,
  returningHome: 13,
  backToIdleAlt: 14,
  goingToStorage: 15,
  atStorage: 16,
  haulingToPyramid: 17,
  waitingForMason: 18,
  onPyramidRamp: 19,
  travellingOnPyramid: 20,
  crossingToLevel: 21,
  waitingOnLevel: 22,
  haulingToSunTemple: 23,
  returningToSunTemple: 24,
  workingSunTemple: 25,
  haulingToMausoleum: 26,
  returningToMausoleum: 27,
  workingMausoleum: 28,
  resting: 29,
  waitingForTeam: 30,
  haulingToLibrary: 31,
  returningToLibrary: 32,
  workingLibrary: 33,
  haulingToCaesareum: 34,
  haulingToLighthouse: 35,
  haulingToTomb: 36,
});

/** Animation frames of the walking laborer (native LaborerFrames). */
const FRAME_COUNT = 12;
/** Animation frames of the fighting laborer (native FightFrames). */
const FIGHT_FRAME_COUNT = 32;
/** Ticks in one animation cycle counter of the laborer (native CycleLength). */
const CYCLE_LENGTH = 120;
/** Roam length of a laborer before it goes home, in ticks (native MaxRoam). */
const MAX_ROAM_LENGTH = 512;
/** Walk length of a laborer to a farm before it gives up (native MaxCountryRoam). */
const MAX_COUNTRY_ROAM = 3200;
/** Ticks a laborer waits for the ferry before it is checked again (native FerryWaitTicks). */
const FERRY_WAIT_TICKS = 100;
/** Stonemason walker type and its waiting and working actions (walker/WalkerTypeIds.h, WalkerActionIds.h). */
const MASON_TYPE = 81;
const MASON_WAITING = 10;
const MASON_WORKING = 11;
/** Ticks a laborer rests after a load (native RestTicks). */
const REST_TICKS = 42;
/** Road radius around the camp a laborer needs to leave it (native HomeRoadRadius). */
const HOME_ROAD_RADIUS = 2;
/** Stone one laborer delivers to a monument site per load (native LoadAmount). */
const LOAD_AMOUNT = 400;
/** Initial nearest-distance bound of the work search (native LaborerFindWorkLive bestDistance). */
const NO_DISTANCE = 10000;
/** Monument kinds a laborer hauls to, mapped to the haul action of their site (see haulActionFor). */
const HAUL_ACTION_BY_KIND = Object.freeze({
  pyramid: LaborerAction.haulingToPyramid,
  mastaba: LaborerAction.haulingToPyramid,
});
/** Ticks a laborer pauses at a storage yard before it takes the load (native StoragePauseTicks). */
const STORAGE_PAUSE_TICKS = 4;
/** Ticks between the checks of a laborer waiting for its team (native TeamWaitStep). */
const TEAM_WAIT_STEP = 30;
/** Pixels of one tile in the cross-country position (native cross-country tile size). */
const CROSS_COUNTRY_TILE = 15;
/** Ticks between the checks of a hauling laborer that a corner is left to level (native HaulRetargetTicks). */
const HAUL_RETARGET_TICKS = 30;
/** Tries of a laborer on a corner before it gives up (native WorkSearchTries). */
const WORK_SEARCH_TRIES = 4;
/** Ticks a laborer waits for its team before it gives up (native TeamWaitLimit). */
const TEAM_WAIT_LIMIT = 120;
/** Terrain use of a laborer on a site (native SiteTerrainUsage). */
const SITE_TERRAIN_USAGE = 7;
/** Ramp walk mode of a laborer (native RampMode). */
const RAMP_MODE = 2;
/** Route length difference below which two laborers of a pyramid are too close (native MonumentWorkerRouteHasGap). */
const ROUTE_GAP_STEPS = 7;
/** Terrain use of a laborer that walks the roads to a yard (native WalkTerrainUsage). */
const WALK_TERRAIN_USAGE = 3;
/** Terrain usage of a laborer before its action chooses another (native RoamTerrainUsage). */
const ROAM_TERRAIN_USAGE = 1;
/** Pyramid styles that choose the load stone (native PyramidStyle values: stepped, mastaba). */
/** Walk-image groups of the actions that carry a block (native haulImage). */
const HAUL_IMAGE_ACTIONS = Object.freeze(new Set([
  LaborerAction.onPyramidRamp, LaborerAction.travellingOnPyramid, LaborerAction.haulingToSunTemple,
  LaborerAction.haulingToMausoleum, LaborerAction.haulingToLibrary, LaborerAction.haulingToCaesareum,
  LaborerAction.haulingToLighthouse, LaborerAction.haulingToTomb,
]));
/** Work-image group actions (native workImage, frame halved). */
const WORK_IMAGE_ACTIONS = Object.freeze(new Set([
  LaborerAction.waitingOnLevel, LaborerAction.workingSunTemple, LaborerAction.workingMausoleum, LaborerAction.workingLibrary,
]));
/** Actions that run pyramid steps through the pyramidStep hook. */
const PYRAMID_STEP_ACTIONS = Object.freeze(new Set([
  LaborerAction.waitingForMason, LaborerAction.onPyramidRamp, LaborerAction.travellingOnPyramid,
  LaborerAction.crossingToLevel, LaborerAction.waitingOnLevel,
]));
/** Actions that walk back to a work site and then start working (native ReturnToWork targets). */
const RETURN_TO_WORK = Object.freeze(new Map([
  [LaborerAction.returningToSunTemple, LaborerAction.workingSunTemple],
  [LaborerAction.returningToMausoleum, LaborerAction.workingMausoleum],
  [LaborerAction.returningToLibrary, LaborerAction.workingLibrary],
]));
/** Work checks of the monuments with counted hauls, by building type (native WorkCheck table of the laborer). */
const COMPLEX_CHECKS = new Map([
  [BuildingType.Caesareum, caesareumCheckWork], [BuildingType.Lighthouse, lighthouseCheckWork],
  [BuildingType.AlexandriaLibrary, libraryCheckWork],
]);
/** Haul action of each monument with counted hauls, by building type (native LaborerAtStorage switch). */
const COMPLEX_HAUL_ACTIONS = new Map([
  [BuildingType.Caesareum, LaborerAction.haulingToCaesareum], [BuildingType.Lighthouse, LaborerAction.haulingToLighthouse],
  [BuildingType.AlexandriaLibrary, LaborerAction.haulingToLibrary],
]);
/** Haul actions that deliver one load on arrival (native HandBlockToMason and the counted variants). */
const HAUL_ACTIONS = Object.freeze(new Set([
  LaborerAction.haulingToPyramid, LaborerAction.haulingToSunTemple, LaborerAction.haulingToMausoleum,
  LaborerAction.haulingToLibrary, LaborerAction.haulingToCaesareum, LaborerAction.haulingToLighthouse,
  LaborerAction.haulingToTomb,
]));

/**
 * Road tile a laborer walks to from its camp or site: the road access of a building, or its own tile.
 * The grid offset is computed from the access tile and the grid start, so a route to a part or camp always names the
 * tile the walker steps onto.
 * @param {Object} building building record
 * @param {{gridStart?: number}} state city state with the grid start
 * @returns {{x: number, y: number, gridOffset: number}} the tile
 */
function roadTileOf(building, state) {
  const x = building.roadAccessX ?? building.x;
  const y = building.roadAccessY ?? building.y;
  return { x, y, gridOffset: mapTileGridIndex(x, y, state.gridStart ?? 0) };
}

/**
 * Moves a laborer one tick along its route. A lost route is reported as the lost direction and the walker stays
 * alive, so the action decides what happens (native MoveTicks plus the direction checks).
 * @param {Object} state city state with grids (terrain) when the route can be walked
 * @param {Object} walker laborer walker record
 * @returns {number} the walker direction after the tick
 */
function moveAlongRoute(state, walker) {
  if (!state.grids?.terrain) return walker.direction;
  return moveOnSlot(state, walker);
}

/**
 * The road tile next to the work camp (native roadWithin with the camp's size and radius 2). A city without grids gives the
 * road access tile of the camp.
 * @param {Object} state city state with grids
 * @param {Object} home the work camp building
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {{x: number, y: number, gridOffset: number} | null} the road tile, or null without a road
 */
function campRoad(state, home, hooks) {
  if (hooks.roadWithin && !hooks.roadWithin(state, home, HOME_ROAD_RADIUS)) return null;
  if (hooks.roadWithin || !state.grids?.terrain) return roadTileOf(home, state);
  const tile = findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS);
  return tile ? { x: tile.x, y: tile.y, gridOffset: mapTileGridIndex(tile.x, tile.y, state.gridStart ?? 0) } : null;
}

/**
 * Moves a laborer over a monument site (native MoveOnSite): it is visible and its routes may cross the site.
 * @param {Object} state city state with grids
 * @param {Object} walker laborer walker record
 * @returns {number} the walker direction after the tick
 */
function moveOnSite(state, walker) {
  walker.isGhost = 0;
  walker.terrainUsage = SITE_TERRAIN_USAGE;
  return moveAlongRoute(state, walker);
}

/**
 * Sets the walker's route destination to a road tile of its home or site.
 * @param {Object} walker laborer walker record (destinationX, destinationY, destinationGridOffset are updated)
 * @param {{x: number, y: number, gridOffset: number}} tile destination tile
 * @returns {void}
 */
function setRoute(walker, tile) {
  walker.destinationX = tile.x;
  walker.destinationY = tile.y;
  walker.destinationGridOffset = tile.gridOffset;
}

/**
 * Chooses the haul action for a monument site kind.
 * @param {string} kind a MonumentKind value
 * @returns {number|null} the LaborerAction, or null when laborers do not haul to this kind
 */
export function haulActionFor(kind) {
  return HAUL_ACTION_BY_KIND[kind] ?? null;
}

/**
 * Walks the laborer to its target with the haul action of its site and walks it back to the camp when the camp is
 * not on the road any more. Failed haul legs keep the native rules: a blocked laborer drops its slot (detachSlot),
 * a lost laborer goes idle.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function haulToSite(state, walker, hooks) {
  const direction = moveOnSite(state, walker);
  const tomb = walker.actionState === LaborerAction.haulingToTomb;
  if (direction === WalkerDirection.arrived) {
    handBlockToSite(state, walker, hooks);
    /* Native DeliverToTomb is followed by the death of the laborer. */
    if (tomb) walker.state = WalkerState.Dead;
  } else if (tomb && (direction === WalkerDirection.reroute || direction === WalkerDirection.lost)) {
    if (direction === WalkerDirection.reroute) hooks.detachSlot?.(state, walker);
    walker.state = WalkerState.Dead;
    hooks.releaseSite?.(state, walker);
  } else if (direction === WalkerDirection.reroute) {
    hooks.detachSlot?.(state, walker);
    if (walker.actionState === LaborerAction.haulingToMausoleum) walker.roamLength = 0;
  } else if (direction === WalkerDirection.lost) {
    walker.actionState = LaborerAction.idle;
  }
}

/**
 * Delivers one load to the monument site the laborer hauls to and starts the rest (native HandBlockToMason).
 * The counted haul actions and the tomb haul deliver through their hooks instead.
 * @param {Object} state city state with monumentSites
 * @param {Object} walker laborer walker record (entertainmentBuildingId names the site)
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function handBlockToSite(state, walker, hooks) {
  if (walker.actionState === LaborerAction.haulingToMausoleum || walker.actionState === LaborerAction.haulingToSunTemple) {
    /* Native HandBlockToMason: a waiting stonemason starts to work. */
    const mason = state.walkers[walker.leadingWalkerId];
    if (mason && mason.type === MASON_TYPE && mason.actionState === MASON_WAITING) {
      mason.actionState = MASON_WORKING;
      mason.waitTicks = 0;
    }
  } else if (walker.actionState === LaborerAction.haulingToLibrary || walker.actionState === LaborerAction.haulingToCaesareum
    || walker.actionState === LaborerAction.haulingToLighthouse) {
    /* Native HandCountedBlock: every mode-th load restarts a waiting mason. */
    const kind = walker.actionState === LaborerAction.haulingToLibrary ? "library"
      : walker.actionState === LaborerAction.haulingToCaesareum ? "caesareum" : "lighthouse";
    handCountedBlock(state, walker, kind);
    return;
  } else if (walker.actionState === LaborerAction.haulingToTomb) {
    /* Native HaulToTomb: the delivery ends the laborer, nothing else is set. */
    hooks.deliverToTomb?.(state, walker);
    return;
  } else {
    const site = (state.monumentSites ?? []).find((item) => item.buildingId === walker.entertainmentBuildingId);
    if (site) deliverStone(site, LOAD_AMOUNT);
  }
  walker.actionState = LaborerAction.resting;
  walker.waitTicks = 0;
}

/**
 * Walks a laborer back to its work site and starts the work when it arrives (native ReturnToWork).
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {number} work the working action to start on arrival
 * @returns {void}
 */
function returnToWork(state, walker, work) {
  const direction = moveOnSite(state, walker);
  if (direction === WalkerDirection.arrived) {
    walker.actionState = work;
    walker.waitTicks = 0;
  } else if (work === LaborerAction.workingLibrary && direction === WalkerDirection.reroute) {
    /* Native LaborerActionReturningToLibrary fails like a haul: a blocked laborer only drops its slot. */
    detachRouteSlot(state, walker);
  } else if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) {
    walker.actionState = LaborerAction.idle;
  }
}

/**
 * Leaves the work camp when the way is clear (native LeaveCamp): waits a few ticks, checks the road around the camp
 * and the speedup countdown, then starts the cross-country walk to a road tile.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} home the work camp building
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function leaveCamp(state, walker, home, hooks) {
  walker.isGhost = 1;
  walker.retryCount = 0;
  walker.animationFrame = 0;
  walker.laborerCycle = 0;
  walker.leadingWalkerId = 0;
  walker.waitTicks -= 1;
  if (walker.waitTicks > 0) return;
  const road = campRoad(state, home, hooks);
  if (!road) {
    walker.actionState = WalkerMotion.dying;
    return;
  }
  if ((state.pyramidSpeedupCountdown ?? 0) >= 1) return;
  const tile = hooks.leaveTile ? hooks.leaveTile(state, walker, home) : road;
  if (!tile) return;
  walker.actionState = LaborerAction.leavingCamp;
  setRoute(walker, tile);
  walker.roamLength = 0;
  if (hooks.crossCountrySetup) {
    hooks.crossCountrySetup(state, walker, tile);
  } else {
    setCrossCountry(walker, walker.crossCountryX ?? walker.x * CROSS_COUNTRY_TILE, walker.crossCountryY ?? walker.y * CROSS_COUNTRY_TILE, tile.x * CROSS_COUNTRY_TILE, tile.y * CROSS_COUNTRY_TILE, false);
  }
}

/**
 * Looks for work once the laborer has left the camp (native LaborerFindWorkLive via the findWork hook).
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function findWork(state, walker, hooks) {
  if (hooks.findWork) {
    hooks.findWork(state, walker);
    return;
  }
  findLaborerWork(state, walker);
}

/**
 * Walks a laborer that is roaming and sends it home when the roam is over (native Roam). A laborer whose camp is no
 * longer on the road dies where it stands.
 * @param {Object} state city state with grids for the roam steps
 * @param {Object} walker laborer walker record
 * @param {Object} home the work camp building
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function roam(state, walker, home, hooks) {
  walker.isGhost = 0;
  walker.roamLength += 1;
  if (walker.roamLength >= walker.maxRoamLength) {
    const road = campRoad(state, home, hooks);
    if (!road) {
      walker.state = WalkerState.Dead;
      if (state.grids) roamTick(walker, state.grids);
      return;
    }
    walker.actionState = LaborerAction.returningHome;
    setRoute(walker, hooks.roamTarget ? hooks.roamTarget(state, walker, home) : road);
  }
  if (state.grids) roamTick(walker, state.grids);
}

/**
 * Walks a laborer to a farm it works on (native GoToFarm). A farm that is no longer in use sends it to look for work.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function goToFarm(state, walker, hooks) {
  const site = state.buildings?.[walker.entertainmentBuildingId];
  if (!site || site.state !== BuildingState.InUse) {
    findWork(state, walker, hooks);
    return;
  }
  walker.terrainUsage = SITE_TERRAIN_USAGE;
  walker.isGhost = 0;
  walker.roamLength += 1;
  if (walker.roamLength >= MAX_COUNTRY_ROAM) walker.state = WalkerState.Dead;
  const direction = moveAlongRoute(state, walker);
  if (direction === WalkerDirection.arrived) {
    if (hooks.arriveAtFarm) hooks.arriveAtFarm(state, walker);
    else laborerArriveAtFarm(state, walker);
  } else if (direction === WalkerDirection.reroute) {
    hooks.detachSlot?.(state, walker);
  } else if (direction === WalkerDirection.lost) {
    walker.state = WalkerState.Dead;
  }
}

/**
 * Walks a laborer home after a roam (native ReturningHome): it is removed on arrival, a blocked or lost laborer too.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function returnHome(state, walker) {
  const direction = moveAlongRoute(state, walker);
  if (direction === WalkerDirection.arrived || direction === WalkerDirection.reroute || direction === WalkerDirection.lost) {
    walker.state = WalkerState.Dead;
  }
}

/**
 * Walks a laborer to the storage tile of its load and starts the haul when it arrives (native GoToStorage). No storage
 * yard is modelled, so a laborer that reaches this action goes straight to hauling.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function goToStorage(state, walker, hooks) {
  walker.isGhost = 0;
  walker.useCrossCountry = 0;
  walker.terrainUsage = WALK_TERRAIN_USAGE;
  if (leaderTile(state, walker) === 0) {
    hooks.detachSlot?.(state, walker);
    walker.state = WalkerState.Dead;
    return;
  }
  const direction = moveAlongRoute(state, walker);
  if (direction === WalkerDirection.arrived) {
    walker.actionState = LaborerAction.atStorage;
  } else if (direction === WalkerDirection.reroute) {
    hooks.detachSlot?.(state, walker);
    walker.state = WalkerState.Dead;
    hooks.releaseSite?.(state, walker);
  } else if (direction === WalkerDirection.lost) {
    walker.state = WalkerState.Dead;
    hooks.releaseSite?.(state, walker);
  }
}

/**
 * Finds the monument site a laborer should haul to (native LaborerFindWorkLive). A candidate is a monument site that
 * still needs stone, whose building is in use and whose kind laborers haul to. The nearest candidate by the larger of
 * the x and y distance wins; the first one wins a tie. A laborer with no candidate dies.
 * @param {Object} state city state with monumentSites and buildings
 * @param {Object} walker laborer walker record (its position is the search origin)
 * @returns {boolean} true when the laborer was assigned to a site or a tomb fetch
 */
export function findLaborerWork(state, walker) {
  const farmFound = findFarmWork(state, walker);
  const assigned = farmFound ? walker.state !== WalkerState.Dead : findMonumentWork(state, walker);
  clearFarmMarks(state);
  return assigned;
}

/**
 * The monument part of the laborer's work search (CollectMonuments and the nearest candidate); see findLaborerWork.
 * @param {Object} state city state with monumentSites and buildings
 * @param {Object} walker laborer walker record
 * @returns {boolean} true when the laborer was assigned
 */
function findMonumentWork(state, walker) {
  let best = null;
  let bestDistance = NO_DISTANCE;
  let bestId = Infinity;
  /* Native LaborerFindWorkLive: one nearest candidate over all building types, ties to the lowest building id. */
  const consider = (id, distance, apply) => {
    if (distance > bestDistance || (distance === bestDistance && id >= bestId)) return;
    bestDistance = distance;
    bestId = id;
    best = apply;
  };
  /* Native CollectMonuments, pyramid: with blocks to lay a candidate only while a mason waits for a laborer, in the
   * levelling phase while a corner is left to level. */
  const buildings = state.buildings ?? [];
  for (let id = 1; id < buildings.length; id += 1) {
    const root = buildings[id];
    if (!root || root.state !== BuildingState.InUse || root.buildingType !== BuildingType.Pyramid || root.subtype !== 0) continue;
    const distance = Math.max(Math.abs(walker.x - root.x), Math.abs(walker.y - root.y));
    if ((root.pyramidWorkPhase ?? 0) > 1) {
      if (hasFreeLevelTile(state, id)) consider(id, distance, () => assignLevelling(state, walker, id));
      continue;
    }
    const mason = findWaitingMason(state, id, false);
    if (mason === 0) continue;
    consider(id, distance, () => assignPyramidLoad(state, walker, id, mason));
  }
  for (const site of state.monumentSites ?? []) {
    if (site.complete || monumentIsReady(site)) continue;
    const building = state.buildings?.[site.buildingId];
    if (!building || building.state !== BuildingState.InUse) continue;
    const action = haulActionFor(site.kind);
    if (action === null) continue;
    if (building.buildingType === BuildingType.Pyramid) continue;
    const distance = Math.max(Math.abs(walker.x - building.x), Math.abs(walker.y - building.y));
    consider(site.buildingId, distance, () => assignLaborer(state, walker, { site, building, action }));
  }
  /* Native CollectMonuments, mausoleum: every in-use part the laborer can work is a candidate (WorkCheck without assign). */
  for (let id = 1; id < buildings.length; id += 1) {
    const part = buildings[id];
    if (!part || part.state !== BuildingState.InUse || part.buildingType !== BuildingType.Mausoleum) continue;
    if (!mausoleumCheckWork(state, id, walker, false)) continue;
    const distance = Math.max(Math.abs(walker.x - part.x), Math.abs(walker.y - part.y));
    consider(id, distance, () => {
      if (!mausoleumCheckWork(state, id, walker, true)) walker.state = WalkerState.Dead;
    });
  }
  /* Native CollectMonuments, sun temple: every in-use part the laborer can work is a candidate (WorkCheck without assign). */
  for (let id = 1; id < buildings.length; id += 1) {
    const part = buildings[id];
    if (!part || part.state !== BuildingState.InUse || part.buildingType !== BuildingType.SunTemple) continue;
    if (!sunTempleCheckWork(state, id, walker, false)) continue;
    const distance = Math.max(Math.abs(walker.x - part.x), Math.abs(walker.y - part.y));
    consider(id, distance, () => {
      if (!sunTempleCheckWork(state, id, walker, true)) walker.state = WalkerState.Dead;
    });
  }
  /* Native CollectMonuments, Caesareum, lighthouse and library: every in-use part the laborer can work is a candidate. */
  for (let id = 1; id < buildings.length; id += 1) {
    const part = buildings[id];
    const check = part && part.state === BuildingState.InUse ? COMPLEX_CHECKS.get(part.buildingType) : undefined;
    if (!check || !check(state, id, walker, false)) continue;
    const distance = Math.max(Math.abs(walker.x - part.x), Math.abs(walker.y - part.y));
    consider(id, distance, () => {
      if (!check(state, id, walker, true)) walker.state = WalkerState.Dead;
    });
  }
  for (const { id, source, building } of tombFetchCandidates(state)) {
    const distance = Math.max(Math.abs(walker.x - building.x), Math.abs(walker.y - building.y));
    consider(id, distance, () => assignTombFetch(state, walker, id, source));
  }
  if (!best) {
    walker.state = WalkerState.Dead;
    return false;
  }
  best();
  return true;
}

/**
 * Royal tombs that want goods and have a storage yard holding Lamps, in building order (native RoyalTombCheckWorkForWalker,
 * fetch branch, as one candidate of the laborer's nearest-job search).
 * @param {Object} state city state with buildings and storages
 * @returns {Array<{id: number, source: number, building: Object}>} the candidate tombs with their yard
 */
function tombFetchCandidates(state) {
  const buildings = state.buildings ?? [];
  const candidates = [];
  for (let id = 1; id < buildings.length; id++) {
    const tomb = buildings[id];
    if (!tomb || tomb.state !== BuildingState.InUse || !isRoyalTombType(tomb.buildingType)) continue;
    if (state.tombFetchBusy?.[royalTombSizeIndex(tomb.buildingType)] || royalTombWorkerActive(state, id)) continue;
    if (!tombWantsGoods(buildings, id)) continue;
    const source = findTombGoodsSource(state, id, ResourceId.Lamps);
    if (source === 0) continue;
    candidates.push({ id, source, building: tomb });
  }
  return candidates;
}

/**
 * Finds a goods fetch for a laborer among the royal tombs (native RoyalTombCheckWorkForWalker, fetch branch): the first
 * in-use tomb main part, in building order, that wants goods and has a storage yard holding Lamps.
 * @param {Object} state city state with buildings and storages
 * @param {Object} walker laborer walker record
 * @returns {boolean} true when the laborer was sent to a yard for a tomb load
 */
export function findTombFetchWork(state, walker) {
  const first = tombFetchCandidates(state)[0];
  if (!first) return false;
  assignTombFetch(state, walker, first.id, first.source);
  return true;
}

/**
 * Sends a laborer to a storage yard to fetch one tomb load (native RoyalTombCheckWorkForWalker, fetch branch): the
 * walker carries Lamps back to the tomb, the yard is its destination, and the tomb's main part is marked busy until the
 * load is delivered.
 * @param {Object} state city state with buildings and the grid start
 * @param {Object} walker laborer walker record
 * @param {number} tomb id of the tomb's main part
 * @param {number} source root id of the yard from findTombGoodsSource
 * @returns {void}
 */
function assignTombFetch(state, walker, tomb, source) {
  walker.carrierStockIndex = ResourceId.Lamps;
  walker.carriedAmount = 0;
  walker.entertainmentBuildingId = source;
  /* The laborer leads itself, so the partner check on the way to the yard passes. */
  walker.leadingWalkerId = walker.id;
  walker.targetBuildingId = tomb;
  walker.waitTicks = 0;
  walker.actionState = LaborerAction.goingToStorage;
  setRoute(walker, roadTileOf(state.buildings[source], state));
  walker.destinationGridOffset = state.buildings[source].gridOffset;
  walker.roamLength = 0;
  (state.tombFetchBusy ??= [0, 0, 0, 0])[royalTombSizeIndex(state.buildings[tomb].buildingType)] = 1;
}

/**
 * Assigns a laborer to a monument site: the haul action of the site and the road tile of the site as destination.
 * @param {Object} state city state with the grid start
 * @param {Object} walker laborer walker record
 * @param {{site: Object, building: Object, action: number}} target the chosen site, its building and haul action
 * @returns {void}
 */
function assignLaborer(state, walker, target) {
  walker.entertainmentBuildingId = target.site.buildingId;
  walker.leadingWalkerId = 0;
  walker.waitTicks = 0;
  walker.actionState = target.action;
  setRoute(walker, roadTileOf(target.building, state));
  walker.roamLength = 0;
}

/**
 * Runs the work step of a laborer at a work site (native WorkSite): the work and find hooks of the site, which the
 * monument work owners supply; without a hook the laborer keeps working.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function workSite(state, walker, hooks) {
  if (hooks.workSite) hooks.workSite(state, walker);
  else walker.waitTicks += 1;
}

/**
 * Runs the work step of a laborer at a mausoleum part (native WorkSite with the mausoleum hooks): a part tile that is not
 * built goes idle; after the step a finished laborer looks again for mausoleum work, at most WORK_SEARCH_TRIES times.
 * @param {Object} state city state with grids and buildings
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function workMausoleum(state, walker) {
  walker.isGhost = 0;
  const tile = buildingAtCell(state, walker.destinationGridOffset);
  if (tile === 0) {
    walker.actionState = LaborerAction.idle;
    return;
  }
  mausoleumWork(state, tile, walker, LaborerAction.idle);
  if (walker.actionState !== LaborerAction.idle) return;
  walker.retryCount = (walker.retryCount ?? 0) + 1;
  if (walker.retryCount >= WORK_SEARCH_TRIES) {
    walker.retryCount = 0;
    return;
  }
  mausoleumFindWork(state, walker);
}

/**
 * Runs the work step of a laborer at a sun temple part (native WorkSite with the sun temple hooks): a part tile that is not
 * built goes idle; after the step a finished laborer looks again for sun temple work, at most WORK_SEARCH_TRIES times.
 * @param {Object} state city state with grids and buildings
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function workSunTemple(state, walker) {
  walker.isGhost = 0;
  const tile = buildingAtCell(state, walker.destinationGridOffset);
  if (tile === 0) {
    walker.actionState = LaborerAction.idle;
    return;
  }
  sunTempleWork(state, tile, walker, LaborerAction.idle);
  if (walker.actionState !== LaborerAction.idle) return;
  walker.retryCount = (walker.retryCount ?? 0) + 1;
  if (walker.retryCount >= WORK_SEARCH_TRIES) {
    walker.retryCount = 0;
    return;
  }
  sunTempleFindWork(state, walker);
}

/**
 * Runs the work step of a laborer at a library part (native WorkSite with the library hooks): a part tile that is not built
 * goes idle; after the step a finished laborer looks again for library work, at most WORK_SEARCH_TRIES times.
 * @param {Object} state city state with grids and buildings
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function workLibrary(state, walker) {
  walker.isGhost = 0;
  const tile = buildingAtCell(state, walker.destinationGridOffset);
  if (tile === 0) {
    walker.actionState = LaborerAction.idle;
    return;
  }
  libraryWork(state, tile, walker, LaborerAction.idle);
  if (walker.actionState !== LaborerAction.idle) return;
  walker.retryCount = (walker.retryCount ?? 0) + 1;
  if (walker.retryCount >= WORK_SEARCH_TRIES) {
    walker.retryCount = 0;
    return;
  }
  libraryFindWork(state, walker);
}

/**
 * Rests a laborer after a load (native Resting): after REST_TICKS it goes idle and is out of the way again.
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function rest(walker) {
  walker.waitTicks += 1;
  if (walker.waitTicks <= REST_TICKS) return;
  walker.actionState = LaborerAction.idle;
  walker.monumentWalkMode = 0;
  walker.waitTicks = 0;
  walker.isGhost = 1;
}

/**
 * Waits for the ferry a laborer is queued for (native WalkerWaitForFerry): every FERRY_WAIT_TICKS the queue is
 * checked, and a laborer that is no longer queued goes idle.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function waitForFerry(state, walker, hooks) {
  walker.animationFrame = 0;
  walker.waitTicks += 1;
  if (walker.waitTicks <= FERRY_WAIT_TICKS) return;
  walker.waitTicks = 0;
  const queued = hooks.queuedForFerry ? hooks.queuedForFerry(state, walker) : false;
  if (!queued) walker.actionState = LaborerAction.idle;
}

/**
 * Runs the action of a laborer for one tick (native switch of WalkerLaborerActionLive).
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} home the work camp building of the laborer
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function runAction(state, walker, home, hooks) {
  switch (walker.actionState) {
    case WalkerMotion.dying:
      hooks.releaseSite?.(state, walker);
      if (hooks.corpseTick) hooks.corpseTick(state, walker);
      else corpseWaitTick(state, walker);
      break;
    case WalkerMotion.fighting:
      (hooks.melee ?? meleeTick)(state, walker);
      walker.animationFrame = (walker.animationFrame + 1) % FIGHT_FRAME_COUNT;
      break;
    case WalkerMotion.onFerry:
      break;
    case WalkerMotion.waitingForFerry:
      waitForFerry(state, walker, hooks);
      break;
    case LaborerAction.idle:
      leaveCamp(state, walker, home, hooks);
      break;
    case LaborerAction.leavingCamp: {
      walker.useCrossCountry = 1;
      walker.isGhost = 1;
      const advanced = hooks.crossCountryAdvance ? hooks.crossCountryAdvance(state, walker) : advanceCrossCountry(state, walker);
      if (advanced === 1) findWork(state, walker, hooks);
      walker.isGhost = 1;
      break;
    }
    case LaborerAction.goingToFarm:
      goToFarm(state, walker, hooks);
      break;
    case LaborerAction.backToIdle:
    case LaborerAction.backToIdleAlt:
      walker.actionState = LaborerAction.idle;
      break;
    case LaborerAction.roaming:
      roam(state, walker, home, hooks);
      break;
    case LaborerAction.returningHome:
      returnHome(state, walker);
      break;
    case LaborerAction.goingToStorage:
      goToStorage(state, walker, hooks);
      break;
    case LaborerAction.atStorage:
      if (hooks.atStorage) hooks.atStorage(state, walker);
      else walker.actionState = LaborerAction.idle;
      break;
    case LaborerAction.resting:
      rest(walker);
      break;
    case LaborerAction.waitingForTeam:
      if (hooks.teamStep) hooks.teamStep(state, walker, hooks);
      else walker.actionState = LaborerAction.idle;
      break;
    case LaborerAction.workingMausoleum:
      workMausoleum(state, walker);
      break;
    case LaborerAction.workingSunTemple:
      workSunTemple(state, walker);
      break;
    case LaborerAction.workingLibrary:
      workLibrary(state, walker);
      break;
    default:
      runSiteAction(state, walker, hooks);
      break;
  }
}

/**
 * Runs the actions that carry a load or walk back to work, and the pyramid steps (the rest of the native switch).
 * Unknown actions and the pyramid steps without a hook go idle.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function runSiteAction(state, walker, hooks) {
  const action = walker.actionState;
  if (action === LaborerAction.haulingToPyramid) {
    haulToPyramid(state, walker, hooks);
  } else if (HAUL_ACTIONS.has(action)) {
    haulToSite(state, walker, hooks);
  } else if (RETURN_TO_WORK.has(action)) {
    returnToWork(state, walker, RETURN_TO_WORK.get(action));
  } else if (PYRAMID_STEP_ACTIONS.has(action)) {
    if (hooks.pyramidStep) hooks.pyramidStep(state, walker);
    else walker.actionState = LaborerAction.idle;
  } else {
    walker.actionState = LaborerAction.idle;
  }
}

/**
 * Sets the laborer's image group and frame for its action and direction (native image selection of
 * WalkerLaborerActionLive). The image offset is frame * DIRECTION_COUNT plus the facing relative to the city
 * orientation; the host adds the group's first image (walkerImage in walkerImages.js).
 * @param {Object} state city state with orientation
 * @param {Object} walker laborer walker record (imageGroup, imageOffset and imageDirection are updated)
 * @returns {void}
 */
function refreshImage(state, walker) {
  const action = walker.actionState;
  if (walker.state === WalkerState.Dead) return;
  let direction = walker.direction - (state.orientation ?? 0);
  if (direction < 0) direction += DIRECTION_COUNT;
  walker.imageDirection = direction;
  if (action === WalkerMotion.dying) {
    walker.imageGroup = LaborerImageGroup.corpse;
    walker.imageOffset = MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2) & (MIGRANT_CORPSE_OFFSETS.length - 1)];
    return;
  }
  let group = LaborerImageGroup.walk;
  let frame = walker.animationFrame;
  if (action === WalkerMotion.waitingForFerry) {
    if (walker.actionStateBeforeWait === LaborerAction.haulingToPyramid) group = LaborerImageGroup.haul;
  } else if (action === LaborerAction.haulingToPyramid || action === LaborerAction.waitingForTeam) {
    group = walker.leadingWalkerId !== 0 ? LaborerImageGroup.haul : LaborerImageGroup.walk;
  } else if (HAUL_IMAGE_ACTIONS.has(action)) {
    group = LaborerImageGroup.haul;
  } else if (WORK_IMAGE_ACTIONS.has(action)) {
    group = LaborerImageGroup.work;
    frame = Math.floor(walker.animationFrame / 2);
  }
  walker.imageGroup = group;
  walker.imageOffset = frame * DIRECTION_COUNT + direction;
}

/**
 * Walker tick of one laborer (native WalkerLaborerActionLive): advances the animation and the cycle counter, removes
 * the laborer when its camp is gone, runs its action and sets its image. A laborer that dies frees one slot of its camp.
 * @param {Object} state city state with walkers, buildings and grids
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
export function updateLaborer(state, walker) {
  walker.terrainUsage = ROAM_TERRAIN_USAGE;
  walker.maxRoamLength = MAX_ROAM_LENGTH;
  walker.useCrossCountry = 0;
  walker.animationFrame = (walker.animationFrame + 1) % FRAME_COUNT;
  walker.laborerCycle = (walker.laborerCycle + 1) % CYCLE_LENGTH;
  const home = state.buildings?.[walker.buildingId];
  if (!home || home.state !== BuildingState.InUse) {
    walker.state = WalkerState.Dead;
    return;
  }
  const hooks = { ...pyramidLaborerHooks, ...tombLaborerHooks, ...(state.laborerHooks ?? {}) };
  runAction(state, walker, home, hooks);
  if (walker.state === WalkerState.Dead) {
    home.assignedWalkerCount = ((home.assignedWalkerCount ?? 0) - 1) & 255;
  }
  refreshImage(state, walker);
}

/**
 * Building id on a grid cell.
 * @param {{grids?: {buildingIds?: ArrayLike<number>}}} state city state
 * @param {number} cell grid index
 * @returns {number} building id, 0 for none or without grids
 */
function buildingAtCell(state, cell) {
  return state.grids?.buildingIds?.[cell] ?? 0;
}

/**
 * Part of the partner chain a laborer follows (native LeaderTile): valid while the leader still points back at this laborer;
 * the result is the building on the leader's destination tile.
 * @param {Object} state city state with walkers and grids
 * @param {Object} walker laborer walker record
 * @returns {number} the building id, 0 when the chain is broken
 */
function leaderTile(state, walker) {
  if (!walker.leadingWalkerId) return 0;
  const leader = state.walkers[walker.leadingWalkerId];
  if (!leader || leader.leadingWalkerId !== walker.id) return 0;
  return buildingAtCell(state, leader.destinationGridOffset);
}

/**
 * Sets the destination of a laborer to the entry part of the pyramid (native LaborerPyramidSetLayoutTarget): the road access
 * of the entry part and the tile of the part.
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {Object} walker laborer walker record
 * @param {number} partId any part of the pyramid
 * @returns {number} the entry part id
 */
function setLayoutTarget(state, walker, partId) {
  const root = partId - state.buildings[partId].subtype;
  const variant = state.buildings[root].pyramidSizeVariant;
  const entries = (state.pyramidStyle ?? 0) === PyramidStyle.mastaba ? MASTABA_ENTRY_ENTRIES : PYRAMID_ENTRY_ENTRIES;
  const targetId = root + entries[variant];
  const target = state.buildings[targetId];
  walker.destinationX = target.roadAccessX;
  walker.destinationY = target.roadAccessY;
  walker.destinationGridOffset = target.gridOffset;
  walker.roamLength = 0;
  return targetId;
}

/**
 * Stone a pyramid laborer fetches (native Assign of LaborerWorkLive): the stone of a piece with pending work is bricks for
 * the mudbrick and mastaba styles and plain stone otherwise; any other piece takes plain stone for the stepped style, bricks
 * for the mastaba and limestone for the rest.
 * @param {number} style pyramid style (state.pyramidStyle)
 * @param {boolean} pending whether the mason's piece has pending work
 * @returns {number} resource id of the load
 */
function pyramidLoadResource(style, pending) {
  if (pending) return style === PyramidStyle.mudbrick || style === PyramidStyle.mastaba ? ResourceId.Bricks : ResourceId.PlainStone;
  if (style === PyramidStyle.stepped) return ResourceId.PlainStone;
  return style === PyramidStyle.mastaba ? ResourceId.Bricks : ResourceId.Limestone;
}

/**
 * Pyramid branch of the laborer assignment (native Assign of LaborerWorkLive for a pyramid that lays blocks): the laborer
 * is paired with the waiting mason (both point at each other), picks the stone for the mason's piece and goes to the
 * storage that holds it. A laborer with no source dies.
 * @param {Object} state city state with buildings, walkers, grids, storages and pyramidStyle
 * @param {Object} walker laborer walker record
 * @param {number} rootId building id of the pyramid candidate
 * @param {number} masonId the waiting mason found by the candidate scan
 * @returns {void}
 */
function assignPyramidLoad(state, walker, rootId, masonId) {
  const mason = state.walkers[masonId];
  const style = state.pyramidStyle ?? 0;
  const pending = partHasPendingWork(state.buildings, buildingAtCell(state, mason.gridOffset), style);
  const resource = pyramidLoadResource(style, pending);
  const source = findStoneSource(state, rootId, resource);
  if (!source) {
    walker.state = WalkerState.Dead;
    return;
  }
  walker.carrierStockIndex = resource;
  walker.carriedAmount = 0;
  walker.entertainmentBuildingId = source.id;
  walker.leadingWalkerId = masonId;
  walker.actionState = LaborerAction.goingToStorage;
  walker.waitTicks = 0;
  setRoute(walker, { x: source.x, y: source.y, gridOffset: mapTileGridIndex(source.x, source.y, state.gridStart ?? 0) });
  walker.roamLength = 0;
  detachRouteSlot(state, walker);
  mason.leadingWalkerId = walker.id;
}

/**
 * Levelling branch of the laborer assignment (native Assign of LaborerWorkLive for a pyramid in its levelling phase): the
 * laborer walks to the pyramid entry to be retargeted to a corner there.
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker laborer walker record
 * @param {number} rootId building id of the pyramid root
 * @returns {void}
 */
function assignLevelling(state, walker, rootId) {
  walker.entertainmentBuildingId = rootId;
  walker.leadingWalkerId = 0;
  walker.actionState = LaborerAction.haulingToPyramid;
  walker.waitTicks = 0;
  setLayoutTarget(state, walker, rootId);
}

/**
 * Ends a failed load trip (native GiveUpLoad): the laborer goes idle without its load and gives up its route slot.
 * @param {Object} state city state
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function giveUpLoad(state, walker) {
  walker.resourceId = 0;
  walker.actionState = LaborerAction.idle;
  detachRouteSlot(state, walker);
  walker.animationFrame = 0;
}

/**
 * Takes the pyramid load at the storage a laborer reached (native LaborerAtStorage, WithdrawLoad and LoadPyramidSled): the
 * partner chain and the pyramid claim must still hold, after a short pause the laborer takes one load (a short load goes back
 * to the storage and the laborer gives up), then it heads for the pyramid entry with its team of pullers and the sled. At the
 * entry it waits for its mason at once. A laborer on a tomb fetch is handled by withdrawTombLoad.
 * @param {Object} state city state with buildings, walkers, grids and storages
 * @param {Object} walker laborer walker record (entertainmentBuildingId names the storage)
 * @returns {void}
 */
function takePyramidLoad(state, walker) {
  walker.isGhost = 0;
  walker.terrainUsage = WALK_TERRAIN_USAGE;
  const tile = leaderTile(state, walker);
  const siteType = tile !== 0 ? state.buildings[tile].buildingType : 0;
  /* Native SiteStillActive: the mausoleum and the sun temple ask their worker claim, the pyramid its claim. */
  const siteActive = siteType === BuildingType.Mausoleum ? mausoleumWorkerActive(state, tile)
    : siteType === BuildingType.SunTemple ? sunTempleWorkerActive(state, tile)
    : siteType === BuildingType.AlexandriaLibrary ? libraryWorkerActive(state, tile)
    : siteType === BuildingType.Caesareum ? caesareumWorkerActive(state, tile)
    : siteType === BuildingType.Lighthouse ? lighthouseWorkerActive(state, tile)
    : siteType !== BuildingType.Pyramid || pyramidWorkerClaimActive(state, tile);
  if (tile === 0 || !siteActive) {
    detachRouteSlot(state, walker);
    walker.state = WalkerState.Dead;
    return;
  }
  walker.waitTicks += 1;
  if (walker.waitTicks <= STORAGE_PAUSE_TICKS) {
    walker.animationFrame = 0;
    return;
  }
  const yard = walker.entertainmentBuildingId;
  walker.carriedAmount = 0;
  const missing = storageWithdraw(state, yard, walker.carrierStockIndex, LOAD_AMOUNT);
  if (missing === 0) {
    walker.carriedAmount = LOAD_AMOUNT;
  } else if (missing !== LOAD_AMOUNT) {
    storageDeliver(state, yard, walker.carrierStockIndex, LOAD_AMOUNT - missing);
  }
  if (walker.carriedAmount === 0) {
    giveUpLoad(state, walker);
    return;
  }
  detachRouteSlot(state, walker);
  const target = buildingAtCell(state, state.walkers[walker.leadingWalkerId].destinationGridOffset);
  if (state.buildings[target].buildingType === BuildingType.Mausoleum) {
    haulToMausoleum(state, walker, target);
    return;
  }
  if (state.buildings[target].buildingType === BuildingType.SunTemple) {
    haulToSunTemple(state, walker, target);
    return;
  }
  if (COMPLEX_HAUL_ACTIONS.has(state.buildings[target].buildingType)) {
    haulToComplex(state, walker, target, COMPLEX_HAUL_ACTIONS.get(state.buildings[target].buildingType));
    return;
  }
  if (state.buildings[target].buildingType === BuildingType.Pyramid) {
    loadPyramidSled(state, walker, target, yard);
    return;
  }
  walker.actionState = LaborerAction.idle;
  walker.waitTicks = 0;
  walker.animationFrame = 0;
}

/**
 * Starts the haul of a sandstone load to a mausoleum part (native LaborerAtStorage, MausoleumType case): the laborer heads
 * for the part's access tile with its team of pullers and the sled behind it.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} walker laborer walker record carrying the load
 * @param {number} tile the mausoleum part the carrier stonemason waits at
 * @returns {void}
 */
function haulToMausoleum(state, walker, tile) {
  const part = state.buildings[tile];
  const access = mausoleumAccessTile(state, tile);
  walker.destinationX = access.x;
  walker.actionState = LaborerAction.haulingToMausoleum;
  walker.destinationY = access.y;
  walker.destinationGridOffset = access.gridOffset;
  walker.roamLength = 0;
  const player = part.player ?? 0;
  spawnSled(state, walker, player, spawnLaborerTeam(state, walker, player), false);
  walker.waitTicks = 0;
  walker.animationFrame = 0;
}

/**
 * Starts the haul of a sandstone load to a sun temple part (native LaborerAtStorage, SunTempleType case, HeadForSite): the
 * laborer heads for the part's road access with its team of pullers and the sled behind it.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} walker laborer walker record carrying the load
 * @param {number} tile the sun temple part the carrier stonemason waits at
 * @returns {void}
 */
function haulToSunTemple(state, walker, tile) {
  const part = state.buildings[tile];
  walker.destinationX = part.roadAccessX;
  walker.actionState = LaborerAction.haulingToSunTemple;
  walker.destinationY = part.roadAccessY;
  walker.destinationGridOffset = part.gridOffset;
  walker.roamLength = 0;
  const player = part.player ?? 0;
  spawnSled(state, walker, player, spawnLaborerTeam(state, walker, player), false);
  walker.waitTicks = 0;
  walker.animationFrame = 0;
}

/**
 * Starts the haul of a load to a Caesareum, lighthouse or library (native LaborerAtStorage, HeadForSite): the laborer heads
 * for the site's road access with its team of pullers and the sled behind it.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} walker laborer walker record carrying the load
 * @param {number} tile the monument part the carrier stonemason waits at
 * @param {number} action the haul action of the monument
 * @returns {void}
 */
function haulToComplex(state, walker, tile, action) {
  const part = state.buildings[tile];
  walker.destinationX = part.roadAccessX;
  walker.actionState = action;
  walker.destinationY = part.roadAccessY;
  walker.destinationGridOffset = part.gridOffset;
  walker.roamLength = 0;
  const player = part.player ?? 0;
  spawnSled(state, walker, player, spawnLaborerTeam(state, walker, player), false);
  walker.waitTicks = 0;
  walker.animationFrame = 0;
}

/**
 * Starts the haul of a pyramid load (native LoadPyramidSled): the laborer waits for its team, aims at the pyramid entry and
 * has its team of pullers and the sled spawned behind it. A pyramid whose entry gets no route slot gives the load back to the yard.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {Object} walker laborer walker record
 * @param {number} tile the part the partner mason works on
 * @param {number} yard storage the load came from
 * @returns {void}
 */
function loadPyramidSled(state, walker, tile, yard) {
  walker.actionState = LaborerAction.waitingForTeam;
  walker.waitTicks = 0;
  walker.entertainmentBuildingId = tile;
  setLayoutTarget(state, walker, tile);
  const atTarget = walker.x === walker.destinationX && walker.y === walker.destinationY;
  if (!atTarget && state.grids?.terrain) {
    routeToDestination(state, walker);
    if ((walker.slotLinkId ?? 0) <= 0) {
      storageDeliver(state, yard, walker.carrierStockIndex, LOAD_AMOUNT);
      walker.actionState = LaborerAction.idle;
      return;
    }
  }
  const player = state.buildings[tile].player ?? 0;
  spawnSled(state, walker, player, spawnLaborerTeam(state, walker, player), false);
  if (atTarget) {
    walker.actionState = LaborerAction.waitingForMason;
    laborerPairWithMason(state, walker);
    resetMonumentTravel(state, walker);
  }
  walker.waitTicks = 0;
  walker.animationFrame = 0;
}

/** Worker claim test of a monument part by its building type, for the partner wait. */
const PARTNER_CLAIMS = new Map([
  [BuildingType.Pyramid, pyramidWorkerClaimActive],
  [BuildingType.SunTemple, sunTempleWorkerActive],
  [BuildingType.AlexandriaLibrary, libraryWorkerActive],
  [BuildingType.Caesareum, caesareumWorkerActive],
  [BuildingType.Lighthouse, lighthouseWorkerActive],
  [BuildingType.Mausoleum, mausoleumWorkerActive],
]);

/**
 * Tells whether the mason a laborer is paired with still works on its part (native LaborerPartnerIsWorking). The mason may
 * have moved on to another monument by then; any other building idles the laborer. A part whose claim is not active takes the
 * next waiting mason; with none the laborer goes idle when the part has no blocks left. A mausoleum idles it at once.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {Object} walker laborer walker record
 * @returns {boolean} true while the partner works
 */
function partnerIsWorking(state, walker) {
  const masonId = walker.leadingWalkerId;
  if (!masonId) {
    walker.actionState = LaborerAction.idle;
    return false;
  }
  const partId = buildingAtCell(state, state.walkers[masonId].destinationGridOffset);
  const part = state.buildings[partId];
  const workerActive = PARTNER_CLAIMS.get(part?.buildingType);
  if (!workerActive) {
    walker.actionState = LaborerAction.idle;
    return false;
  }
  if (workerActive(state, partId)) return true;
  if (part.buildingType === BuildingType.Mausoleum) {
    walker.actionState = LaborerAction.idle;
    return false;
  }
  const newMason = findWaitingMason(state, partId, true);
  if (newMason !== 0) {
    walker.leadingWalkerId = newMason;
    state.walkers[newMason].leadingWalkerId = walker.id;
    return true;
  }
  if (part.monumentRemainingBlocks === 0) walker.actionState = LaborerAction.idle;
  return false;
}

/**
 * Tells whether no waiting mason's laborer of the pyramid is about as far from the pyramid as this laborer (native
 * MonumentWorkerRouteHasGap): with no route slot it is true at once; otherwise no laborer of a waiting mason on the pyramid
 * may have a remaining route (routeLength - routeProgress) within the gap steps of this laborer's.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} walker laborer walker record
 * @returns {boolean} true when the laborer may start hauling
 */
function routeHasGap(state, walker) {
  if ((walker.slotLinkId ?? 0) <= 0) return true;
  const buildingId = buildingAtCell(state, walker.destinationGridOffset);
  const buildings = state.buildings;
  if (buildingId === 0 || buildings[buildingId].buildingType !== BuildingType.Pyramid) return true;
  const remaining = walker.routeLength - walker.routeProgress;
  const root = buildingId - buildings[buildingId].subtype;
  const count = pyramidPartCount(state.pyramidStyle ?? 0, buildings[root].pyramidSizeVariant);
  for (let partId = root; partId < root + count; partId += 1) {
    const mason = state.walkers[buildings[partId].pyramidWorkerId];
    const waiting = mason && ((mason.type === WorkerType.stoneMason && mason.actionState === StonemasonAction.waiting)
      || (mason.type === WorkerType.bricklayer && mason.actionState === BricklayerAction.waiting));
    if (!waiting || !mason.leadingWalkerId) continue;
    const other = state.walkers[mason.leadingWalkerId];
    if (other.type !== LABORER_TYPE || other.actionState !== LaborerAction.haulingToPyramid || (other.slotLinkId ?? 0) <= 0) continue;
    if (Math.abs((other.routeLength - other.routeProgress) - remaining) < ROUTE_GAP_STEPS) return false;
  }
  return true;
}

/**
 * Team wait of a pyramid laborer (native WaitForTeam): nothing happens until the partner mason works; a laborer with no route
 * slot counts the wait, asks for a slot every team wait step and gives up after the limit; the haul starts once the route has
 * a gap.
 * @param {Object} state city state with walkers and grids
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function waitForTeam(state, walker, hooks) {
  if (!partnerIsWorking(state, walker)) return;
  if ((walker.slotLinkId ?? 0) <= 0) {
    walker.waitTicks = ((walker.waitTicks + 1) << 16) >> 16;
    if (walker.waitTicks % TEAM_WAIT_STEP === 0) {
      if (walker.waitTicks >= TEAM_WAIT_LIMIT) walker.actionState = LaborerAction.idle;
      else routeToDestination(state, walker);
    }
  }
  if (!routeHasGap(state, walker)) return;
  walker.actionState = LaborerAction.haulingToPyramid;
  haulToPyramid(state, walker, hooks);
}

/**
 * Haul of a pyramid laborer (native HaulToPyramid): every retarget interval a laborer bound for a pyramid in its levelling
 * phase checks that a corner is left and goes idle when none is; on arrival at a pyramid that lays blocks the laborer waits for
 * its mason and pairs, on arrival at a levelling pyramid it is retargeted to a corner and crosses to it; a lost laborer dies,
 * a blocked one drops its route.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function haulToPyramid(state, walker, hooks) {
  walker.isGhost = 0;
  walker.terrainUsage = SITE_TERRAIN_USAGE;
  const direction = moveAlongRoute(state, walker);
  walker.waitTicks += 1;
  if (walker.waitTicks > HAUL_RETARGET_TICKS) {
    walker.waitTicks = 0;
    const checked = state.buildings[buildingAtCell(state, walker.destinationGridOffset)];
    if (checked && checked.buildingType === BuildingType.Pyramid && checked.pyramidWorkPhase > 1
      && !hasFreeLevelTile(state, buildingAtCell(state, walker.destinationGridOffset) - checked.subtype)) {
      walker.actionState = LaborerAction.idle;
    }
  }
  if (direction === WalkerDirection.arrived) {
    const tile = buildingAtCell(state, walker.destinationGridOffset);
    const part = state.buildings[tile];
    if (tile !== 0 && part.buildingType === BuildingType.Pyramid && part.pyramidWorkPhase <= 1) {
      walker.actionState = LaborerAction.waitingForMason;
      laborerPairWithMason(state, walker);
      resetMonumentTravel(state, walker);
    } else if (tile !== 0 && part.buildingType === BuildingType.Pyramid) {
      walker.actionState = retargetLaborer(state, walker) ? LaborerAction.crossingToLevel : LaborerAction.idle;
    } else {
      walker.actionState = LaborerAction.idle;
    }
  } else if (direction === WalkerDirection.lost) {
    walker.state = WalkerState.Dead;
  } else if (direction === WalkerDirection.reroute) {
    hooks.detachSlot?.(state, walker);
  }
}

/**
 * Wait of a laborer at the pyramid for a mason (native WaitForMason): the pairing is kept while the partner's part is
 * claimed, otherwise the next waiting mason is taken; with none the laborer waits as long as blocks remain on the part the
 * travel names (as in the C source) and goes idle when none do. Then it walks the ramp.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function waitForMason(state, walker) {
  walker.isGhost = 0;
  const lead = walker.leadingWalkerId ? state.walkers[walker.leadingWalkerId] : null;
  const tile = lead ? buildingAtCell(state, lead.destinationGridOffset) : 0;
  if (!(tile !== 0 && pyramidWorkerClaimActive(state, tile))) {
    const level = walker.monumentToBuilding;
    const mason = findWaitingMason(state, level, true);
    if (mason !== 0) {
      walker.leadingWalkerId = mason;
      state.walkers[mason].leadingWalkerId = walker.id;
    } else {
      if (state.buildings[level].monumentRemainingBlocks !== 0) return;
      walker.actionState = LaborerAction.idle;
      walker.monumentWalkMode = 0;
    }
  }
  walkOnPyramidRamp(state, walker, RAMP_MODE, LaborerAction.idle, LaborerAction.onPyramidRamp);
  if (walker.actionState === LaborerAction.idle) walker.monumentWalkMode = 0;
}

/**
 * Boards the pyramid (native BoardPyramid): the laborer starts its walk over the part its mason stands on.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function boardPyramid(state, walker) {
  walker.isGhost = 0;
  const tile = buildingAtCell(state, state.walkers[walker.leadingWalkerId].gridOffset);
  if (state.buildings[tile]?.buildingType === BuildingType.Pyramid) {
    beginMonumentTravel(state, walker, tile, walker.monumentToPosition, false);
    walker.actionState = LaborerAction.travellingOnPyramid;
  } else {
    walker.actionState = LaborerAction.idle;
    walker.monumentWalkMode = 0;
  }
}

/**
 * Walks the load to the mason (native TravelOnPyramid): on arrival a waiting mason or bricklayer starts to work on the block
 * and the laborer rests; a blocked laborer drops its route and a lost one goes idle.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {Object} walker laborer walker record
 * @param {Object} hooks state.laborerHooks (or an empty object)
 * @returns {void}
 */
function travelOnPyramid(state, walker) {
  walker.isGhost = 0;
  if (advanceMonumentTravel(state, walker, 1)) {
    const partner = walker.leadingWalkerId;
    const mason = state.walkers[partner];
    if (mason.type === WorkerType.stoneMason && mason.actionState === StonemasonAction.waiting) {
      mason.actionState = StonemasonAction.working;
      mason.waitTicks = 0;
      laborerDeliverBlock(state, walker);
    } else if (mason.type === WorkerType.bricklayer && mason.actionState === BricklayerAction.waiting) {
      mason.actionState = BricklayerAction.working;
      mason.waitTicks = 0;
      laborerDeliverBlock(state, walker);
    }
    walker.actionState = LaborerAction.resting;
    walker.waitTicks = 0;
    return;
  }
  if (walker.direction === WalkerDirection.reroute) detachRouteSlot(state, walker);
  else if (walker.direction === WalkerDirection.lost) walker.actionState = LaborerAction.idle;
}

/**
 * Crosses open ground to the corner the laborer was retargeted to (native CrossingToLevel): the walk runs over the pixels of
 * the cross-country setup, and on arrival the laborer starts to wait on the corner.
 * @param {Object} state city state with grids and gridStart
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function crossToLevel(state, walker) {
  walker.useCrossCountry = 1;
  walker.isGhost = 0;
  if (advanceCrossCountry(state, walker) === 1) {
    walker.actionState = LaborerAction.waitingOnLevel;
    walker.waitTicks = 0;
  }
}

/**
 * Waits on the corner a laborer crossed to (native WaitOnLevel): after the wait the corner is levelled; the laborer then goes
 * idle when farm processing is blocked or after its tries, otherwise it is retargeted to the next corner.
 * @param {Object} state city state with buildings, grids and pyramidStyle
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function waitOnLevel(state, walker) {
  if (levelWait(state, walker)) return;
  if (processingBlocked(state)) {
    walker.actionState = LaborerAction.idle;
    return;
  }
  walker.retryCount = (walker.retryCount ?? 0) + 1;
  if (walker.retryCount >= WORK_SEARCH_TRIES) {
    walker.actionState = LaborerAction.idle;
    return;
  }
  walker.actionState = retargetLaborer(state, walker) ? LaborerAction.crossingToLevel : LaborerAction.idle;
}

/**
 * Pyramid step hook: the mason wait, the boarding, the walk on the pyramid, the crossing to a corner and the wait on it.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function pyramidStep(state, walker) {
  switch (walker.actionState) {
    case LaborerAction.waitingForMason: waitForMason(state, walker); break;
    case LaborerAction.onPyramidRamp: boardPyramid(state, walker); break;
    case LaborerAction.travellingOnPyramid: travelOnPyramid(state, walker); break;
    case LaborerAction.crossingToLevel: crossToLevel(state, walker); break;
    case LaborerAction.waitingOnLevel: waitOnLevel(state, walker); break;
    default: walker.actionState = LaborerAction.idle; break;
  }
}

/**
 * Pyramid hooks of a laborer (state.laborerHooks overrides them): the ramp step, the team wait and the route slot release. The find-work scan of the
 * pyramid is part of findLaborerWork.
 * @type {Readonly<{pyramidStep: Function, teamStep: Function, detachSlot: Function}>}
 */
export const pyramidLaborerHooks = Object.freeze({
  pyramidStep,
  teamStep: waitForTeam,
  detachSlot: detachRouteSlot,
});

/**
 * Clears the fetch flag of the tomb kind a laborer was working for (native ReleaseTomb): the site is the laborer's site
 * record, which names a tomb only once the load is on its way to it.
 * @param {Object} state city state with buildings and tombFetchBusy
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function releaseTombFetch(state, walker) {
  const site = state.buildings?.[walker.entertainmentBuildingId ?? 0];
  if (site && state.tombFetchBusy && isRoyalTombType(site.buildingType)) state.tombFetchBusy[royalTombSizeIndex(site.buildingType)] = 0;
}

/**
 * Tomb delivery hook of a laborer: a load reaching a royal tomb part adds its goods to the tomb stock (native
 * DeliverToTomb). The chambers of the tomb are redrawn (native LaborerTombParts).
 * @param {Object} state city state with buildings
 * @param {Object} walker laborer walker record; entertainmentBuildingId names the tomb part
 * @returns {void}
 */
function deliverLoadToTomb(state, walker) {
  const site = walker.entertainmentBuildingId ?? 0;
  const result = deliverTombGoods(state.buildings ?? [], site);
  if (result && state.tombFetchBusy) state.tombFetchBusy[royalTombSizeIndex(state.buildings[site].buildingType)] = 0;
  if (result) royalTombUpdatePartImages(state, site);
}

/**
 * Withdraws one tomb load at the yard a fetching laborer reached (native AtStorage with WithdrawLoad). A full load is
 * carried on to the tomb; a short or missing load goes back to the yard and the laborer gives up and goes idle. A
 * laborer that is not on a tomb fetch takes a pyramid load instead (takePyramidLoad).
 * @param {Object} state city state with buildings and storages
 * @param {Object} walker laborer walker record; entertainmentBuildingId names the yard, targetBuildingId the tomb
 * @returns {void}
 */
function withdrawTombLoad(state, walker) {
  if (walker.carrierStockIndex !== ResourceId.Lamps) {
    takePyramidLoad(state, walker);
    return;
  }
  walker.isGhost = 0;
  walker.terrainUsage = WALK_TERRAIN_USAGE;
  const taken = TOMB_LOAD_AMOUNT
    - storageWithdraw(state, walker.entertainmentBuildingId, ResourceId.Lamps, TOMB_LOAD_AMOUNT);
  if (taken !== TOMB_LOAD_AMOUNT) {
    if (taken > 0) storageDeliver(state, walker.entertainmentBuildingId, ResourceId.Lamps, taken);
    walker.carriedAmount = 0;
    giveUpLoad(state, walker);
    return;
  }
  const tomb = state.buildings[walker.targetBuildingId];
  walker.carriedAmount = TOMB_LOAD_AMOUNT;
  detachRouteSlot(state, walker);
  walker.entertainmentBuildingId = walker.targetBuildingId;
  walker.actionState = LaborerAction.haulingToTomb;
  setRoute(walker, roadTileOf(tomb, state));
  walker.destinationGridOffset = tomb.gridOffset;
  walker.leadingWalkerId = 0;
  walker.waitTicks = 0;
  walker.roamLength = 0;
  /* The sled follows the laborer itself (native SpawnSled with the camp's player). */
  spawnSled(state, walker, state.buildings[walker.buildingId]?.player ?? 0, walker.id, true);
  walker.animationFrame = 0;
}

/**
 * Tomb hooks of a laborer (state.laborerHooks overrides them): the delivery of tomb goods and the yard withdrawal of
 * a tomb fetch.
 * @type {Readonly<{deliverToTomb: Function, atStorage: Function}>}
 */
export const tombLaborerHooks = Object.freeze({
  releaseSite: releaseTombFetch,
  deliverToTomb: deliverLoadToTomb,
  atStorage: withdrawTombLoad,
});

/**
 * Laborer update per walker type id, for registerWalkerUpdate in walkers.js.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [LABORER_TYPE]: updateLaborer,
});
