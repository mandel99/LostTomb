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
 * Simplified or hook-driven (state.laborerHooks, every hook optional):
 * - Storage: no storage yard is modelled, so a laborer walks straight to the site (no GoingToStorage / AtStorage load).
 * - Pyramid ramp (findWork and pyramidStep, supplied by pyramidLaborerHooks), levels, mason waits, team waits, counted
 *   blocks (library, caesareum, lighthouse), tomb deliveries and
 *   work-site steps run through hooks: pyramidStep, workSite, deliverToTomb, releaseSite, detachSlot, melee,
 *   corpseTick, arriveAtFarm, queuedForFerry, crossCountryAdvance, crossCountrySetup, roadWithin, leaveTile, roamTarget,
 *   findWork. Without a hook the walker goes idle, or the corpse is removed.
 * - Farm laborers are not assigned here; the farm finder (farms.js) owns that path.
 * - Native move speeds are not scaled: each tick runs one routeTick, as in cargoWalkers.js.
 * - The laborer image uses the walk, haul, work and corpse groups of LaborerImageGroup; the corpse keeps its last image.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { routeTick, roamTick, WalkerDirection, DIRECTION_COUNT } from "./walkers.js";
import { WalkerMotion } from "./cargoWalkers.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { SledWalkerType } from "./sledWalkers.js";
import { LaborerImageGroup, walkerImageFacing } from "./walkerImages.js";
import { deliverStone, monumentIsReady } from "./monuments.js";
import { updateMausoleumWalker } from "./mausoleumWorkers.js";
import {
  deliverTombGoods, findTombGoodsSource, isRoyalTombType, tombWantsGoods, TOMB_LOAD_AMOUNT,
} from "./royalTombProgress.js";
import { ResourceId } from "./buildMenu.js";
import { removeStorageLoad } from "./storage.js";
import { claimPyramidRampPart, PyramidPartField } from "./pyramidCrew.js";
import { pyramidPartCount } from "./pyramidPlacement.js";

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
  sunTemple: LaborerAction.haulingToSunTemple,
});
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
  routeTick(walker, state.grids);
  if (walker.direction === WalkerDirection.lost) walker.state = WalkerState.Alive;
  return walker.direction;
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
  const direction = moveAlongRoute(state, walker);
  if (direction === WalkerDirection.arrived) {
    handBlockToSite(state, walker, hooks);
  } else if (direction === WalkerDirection.reroute) {
    hooks.detachSlot?.(state, walker);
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
  if (walker.actionState === LaborerAction.haulingToTomb) {
    hooks.deliverToTomb?.(state, walker);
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
  const direction = moveAlongRoute(state, walker);
  if (direction === WalkerDirection.arrived) {
    walker.actionState = work;
    walker.waitTicks = 0;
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
  walker.retryCount = 0;
  walker.animationFrame = 0;
  walker.laborerCycle = 0;
  walker.leadingWalkerId = 0;
  walker.waitTicks -= 1;
  if (walker.waitTicks > 0) return;
  const roadWithin = hooks.roadWithin ? hooks.roadWithin(state, home, HOME_ROAD_RADIUS) : true;
  if (!roadWithin) {
    walker.actionState = WalkerMotion.dying;
    return;
  }
  if ((state.pyramidSpeedupCountdown ?? 0) >= 1) return;
  const tile = hooks.leaveTile ? hooks.leaveTile(state, walker, home) : roadTileOf(home, state);
  if (!tile) return;
  walker.actionState = LaborerAction.leavingCamp;
  setRoute(walker, tile);
  walker.roamLength = 0;
  hooks.crossCountrySetup?.(state, walker, tile);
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
  walker.roamLength += 1;
  if (walker.roamLength >= walker.maxRoamLength) {
    const roadWithin = hooks.roadWithin ? hooks.roadWithin(state, home, HOME_ROAD_RADIUS) : true;
    if (!roadWithin) {
      walker.state = WalkerState.Dead;
      if (state.grids) roamTick(walker, state.grids);
      return;
    }
    walker.actionState = LaborerAction.returningHome;
    setRoute(walker, hooks.roamTarget ? hooks.roamTarget(state, walker, home) : roadTileOf(home, state));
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
  const site = state.buildings?.[walker.laborerSiteId];
  if (!site || site.state !== BuildingState.InUse) {
    findWork(state, walker, hooks);
    return;
  }
  walker.roamLength += 1;
  if (walker.roamLength >= MAX_COUNTRY_ROAM) walker.state = WalkerState.Dead;
  const direction = moveAlongRoute(state, walker);
  if (direction === WalkerDirection.arrived) {
    if (hooks.arriveAtFarm) hooks.arriveAtFarm(state, walker);
    else walker.state = WalkerState.Dead;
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
  for (const site of state.monumentSites ?? []) {
    if (site.complete || monumentIsReady(site)) continue;
    const building = state.buildings?.[site.buildingId];
    if (!building || building.state !== BuildingState.InUse) continue;
    const action = haulActionFor(site.kind);
    if (action === null) continue;
    const distance = Math.max(Math.abs(walker.x - building.x), Math.abs(walker.y - building.y));
    consider(site.buildingId, distance, () => assignLaborer(state, walker, { site, building, action }));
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
  walker.resourceId = ResourceId.Lamps;
  walker.tombFetch = true;
  walker.carriedAmount = 0;
  walker.entertainmentBuildingId = source;
  walker.leadingWalkerId = 0;
  walker.targetBuildingId = tomb;
  walker.waitTicks = 0;
  walker.actionState = LaborerAction.goingToStorage;
  setRoute(walker, roadTileOf(state.buildings[source], state));
  walker.roamLength = 0;
  state.buildings[tomb].royalTombFetchPending = 1;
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
 * Rests a laborer after a load (native Resting): after REST_TICKS it goes idle and is out of the way again.
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function rest(walker) {
  walker.waitTicks += 1;
  if (walker.waitTicks <= REST_TICKS) return;
  walker.actionState = LaborerAction.idle;
  walker.waitTicks = 0;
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
      else walker.state = WalkerState.Dead;
      break;
    case WalkerMotion.fighting:
      hooks.melee?.(state, walker);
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
      const advanced = hooks.crossCountryAdvance ? hooks.crossCountryAdvance(state, walker) : 1;
      if (advanced === 1) findWork(state, walker, hooks);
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
      if (hooks.teamStep) hooks.teamStep(state, walker);
      else walker.actionState = LaborerAction.idle;
      break;
    case LaborerAction.workingSunTemple:
    case LaborerAction.workingMausoleum:
    case LaborerAction.workingLibrary:
      workSite(state, walker, hooks);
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
  if (HAUL_ACTIONS.has(action)) {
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
  if (action === WalkerMotion.onFerry) {
    walker.imageGroup = 0;
    return;
  }
  if (action === WalkerMotion.dying) return;
  const facing = walker.direction < DIRECTION_COUNT ? walker.direction : walker.previousDirection;
  const direction = walkerImageFacing(facing, state.orientation ?? 0);
  walker.imageDirection = direction;
  let group = LaborerImageGroup.walk;
  let frame = walker.animationFrame;
  if (action === WalkerMotion.waitingForFerry) {
    group = LaborerImageGroup.walk;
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
  if (walker.mausoleumRoot) {
    updateMausoleumWalker(state, walker);
    return;
  }
  walker.maxRoamLength = MAX_ROAM_LENGTH;
  walker.useCrossCountry = 0;
  walker.animationFrame = (walker.animationFrame + 1) % FRAME_COUNT;
  walker.laborerCycle = (walker.laborerCycle + 1) % CYCLE_LENGTH;
  const home = state.buildings?.[walker.buildingId];
  if (!home || home.state !== BuildingState.InUse) {
    releasePyramidPart(state, walker);
    walker.state = WalkerState.Dead;
    return;
  }
  const hooks = { ...pyramidLaborerHooks, ...tombLaborerHooks, ...(state.laborerHooks ?? {}) };
  runAction(state, walker, home, hooks);
  if (walker.state === WalkerState.Dead) {
    releasePyramidPart(state, walker);
    home.assignedWalkerCount = (home.assignedWalkerCount ?? 0) - 1;
  }
  refreshImage(state, walker);
}

/**
 * Pyramid claim options of a laborer's ramp search (claimPyramidRampPart): the monument style and part counts.
 * @param {{pyramidStyle?: number}} state city state with the monument style
 * @returns {{style: number, partCountOf: (sizeVariant: number) => number}} claim options
 */
function rampClaimOptions(state) {
  const style = state.pyramidStyle ?? 0;
  return { style, partCountOf: (sizeVariant) => pyramidPartCount(style, sizeVariant) };
}

/**
 * Gives up the pyramid part a laborer claimed. Only a claim held by this walker is cleared.
 * @param {{buildings?: Array<Object>}} state city state with buildings
 * @param {{id: number, targetBuildingId: number}} walker laborer walker record (targetBuildingId names the part)
 * @returns {void}
 */
function releasePyramidPart(state, walker) {
  const part = state.buildings?.[walker.targetBuildingId];
  if (part && part.pyramidWorkerId === walker.id) part.pyramidWorkerId = 0;
  walker.targetBuildingId = 0;
}

/**
 * Pyramid find-work hook (native LaborerFindPyramidRampJob): claims the first free ramp part of a pyramid that still
 * needs blocks and sends the laborer up that ramp carrying one load. When no ramp part is free the laborer takes the
 * monument search (findLaborerWork).
 * @param {Object} state city state with buildings and monumentSites
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function findPyramidRampWork(state, walker) {
  const partId = claimPyramidRampPart(state.buildings ?? [], walker.id, rampClaimOptions(state));
  if (partId === 0) {
    findLaborerWork(state, walker);
    return;
  }
  const part = state.buildings[partId];
  walker.targetBuildingId = partId;
  walker.entertainmentBuildingId = partId - part.subtype;
  walker.leadingWalkerId = 0;
  walker.waitTicks = 0;
  walker.roamLength = 0;
  walker.actionState = LaborerAction.onPyramidRamp;
  setRoute(walker, roadTileOf(part, state));
}

/**
 * Tells whether the monument of a claimed part has no blocks left, so its claim no longer has work to serve (native
 * PyramidAvailableWorkerSlot returns no slot for a finished root).
 * @param {{buildings?: Array<Object>}} state city state with buildings
 * @param {number} partId building id of the claimed part (0 when none)
 * @returns {boolean} true when the root of the part has no blocks remaining or the part record is missing
 */
function pyramidPartIsFinished(state, partId) {
  const part = state.buildings?.[partId];
  if (!part) return true;
  const root = state.buildings[partId - (part.subtype ?? 0)];
  return !root || (root[PyramidPartField.remainingBlocks] ?? 0) < 1;
}

/**
 * Pyramid step hook: a laborer on its ramp walks up to its claimed part; on arrival it delivers its load to the
 * pyramid site and rests. Any other pyramid action, or a failed route, gives the part up and the laborer goes idle.
 * @param {Object} state city state with buildings and monumentSites
 * @param {Object} walker laborer walker record
 * @returns {void}
 */
function pyramidRampStep(state, walker) {
  if (walker.actionState !== LaborerAction.onPyramidRamp) {
    releasePyramidPart(state, walker);
    walker.actionState = LaborerAction.idle;
    return;
  }
  if (pyramidPartIsFinished(state, walker.targetBuildingId)) {
    releasePyramidPart(state, walker);
    walker.actionState = LaborerAction.idle;
    return;
  }
  const direction = moveAlongRoute(state, walker);
  if (direction === WalkerDirection.arrived) {
    releasePyramidPart(state, walker);
    walker.actionState = LaborerAction.resting;
    walker.waitTicks = 0;
  } else if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) {
    releasePyramidPart(state, walker);
    walker.actionState = LaborerAction.idle;
  }
}

/**
 * Pyramid hooks of a laborer (state.laborerHooks overrides them): the ramp find-work and the ramp step. Other hooks
 * keep their defaults in runAction.
 * @type {Readonly<{findWork: Function, pyramidStep: Function, releaseSite: Function}>}
 */
export const pyramidLaborerHooks = Object.freeze({
  findWork: findPyramidRampWork,
  pyramidStep: pyramidRampStep,
  releaseSite: releasePyramidPart,
});

/**
 * Tomb delivery hook of a laborer: a load reaching a royal tomb part adds its goods to the tomb stock (native
 * DeliverToTomb). The part ids to redraw are collected in state.tombRedraw.
 * @param {Object} state city state with buildings
 * @param {Object} walker laborer walker record; laborerSiteId (or targetBuildingId) names the tomb part
 * @returns {void}
 */
function deliverLoadToTomb(state, walker) {
  const site = walker.laborerSiteId ?? walker.targetBuildingId ?? 0;
  walker.tombFetch = false;
  const result = deliverTombGoods(state.buildings ?? [], site);
  if (result) (state.tombRedraw ??= []).push(...result.updated);
}

/**
 * Withdraws one tomb load at the yard a fetching laborer reached (native AtStorage with WithdrawLoad). A full load is
 * carried on to the tomb; a short or missing load goes back to the yard and the laborer gives up and goes idle. A
 * laborer that is not on a tomb fetch keeps the default: idle.
 * @param {Object} state city state with buildings and storages
 * @param {Object} walker laborer walker record; entertainmentBuildingId names the yard, targetBuildingId the tomb
 * @returns {void}
 */
function withdrawTombLoad(state, walker) {
  if (!walker.tombFetch) {
    walker.actionState = LaborerAction.idle;
    return;
  }
  const taken = removeStorageLoad(state, walker.entertainmentBuildingId, ResourceId.Lamps, TOMB_LOAD_AMOUNT);
  if (taken !== TOMB_LOAD_AMOUNT) {
    if (taken > 0) {
      const yard = state.buildings[walker.entertainmentBuildingId];
      yard.resourceId = ResourceId.Lamps;
      yard.storedAmount = (yard.storedAmount ?? 0) + taken;
    }
    walker.carriedAmount = 0;
    walker.resourceId = 0;
    walker.tombFetch = false;
    walker.actionState = LaborerAction.idle;
    return;
  }
  const tomb = state.buildings[walker.targetBuildingId];
  walker.carriedAmount = TOMB_LOAD_AMOUNT;
  walker.laborerSiteId = walker.targetBuildingId;
  walker.actionState = LaborerAction.haulingToTomb;
  setRoute(walker, roadTileOf(tomb, state));
}

/**
 * Tomb hooks of a laborer (state.laborerHooks overrides them): the delivery of tomb goods and the yard withdrawal of
 * a tomb fetch.
 * @type {Readonly<{deliverToTomb: Function, atStorage: Function}>}
 */
export const tombLaborerHooks = Object.freeze({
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
