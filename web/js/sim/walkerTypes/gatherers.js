/**
 * Resource gatherers that walk out of a camp to a mature tree or reed bed, work it, and carry the load home: the
 * lumberjack (wood cutter) and the reed gatherer. Each update runs one tick of one walker; WALKER_UPDATES maps the
 * walker type id to its update.
 *
 * Original owners: game/walker/LumberjackLive.c (WalkerLumberjackActionLive, LumberjackArriveAtTree),
 * game/walker/ReedGathererLive.c (WalkerReedGathererActionLive), game/platform/WindowsSimulation.c (image groups
 * ImageGroupLumberjack* and ImageGroupReedGatherer*).
 *
 * Not ported yet: the tree and reed search of the map (state.walkerHooks.findTree and findReeds, which return a
 * {x, y} tile or null; without them the walker leaves), the growth grids (state.grids.treeGrowth and
 * state.grids.reedGrowth, read as 0 when absent), the tile-to-walker grid (state.walkerHooks.walkerOnTile), the
 * resting hook (state.walkerHooks.keepResting), the corpse and fight hooks, the image refresh of a cut tile
 * (state.walkerHooks.updateTreeImage and updateReedImage), and the speed schedule (one route step per tick).
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { WalkerDirection } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { setDead, setImage, imageFacing, routeStep, advanceAnimation } from "./common.js";

/** Walker type ids (game/walker/WalkerTypeIds.h): the lumberjack and the reed gatherer walker. */
export const LUMBERJACK_TYPE = 75;
export const REED_GATHERER_TYPE = 90;

/** Lumberjack action states (game/walker/WalkerActionIds.h LumberjackAction). */
export const LumberjackAction = Object.freeze({
  hidden: 6,
  resting: 7,
  lookingForTree: 8,
  goingToTree: 9,
  cutting: 10,
  returningHome: 11,
});

/** Reed gatherer action states (game/walker/WalkerActionIds.h ReedGathererAction; the same numbers as the lumberjack). */
export const ReedGathererAction = Object.freeze({
  hidden: 6,
  resting: 7,
  lookingForReeds: 8,
  goingToReeds: 9,
  gathering: 10,
  returningHome: 11,
});

/** Motion states of the walkers (WalkerMotionIds.h dying 4 and fighting 5). */
const DYING = 4;
const FIGHTING = 5;

/** Frames of the lumberjack walk (LumberjackFrames), ticks of cutting (CutTicks) and resting (RestTicks). */
const LUMBERJACK_FRAMES = 12;
const CUT_TICKS = 300;
const REST_TICKS = 100;
/** Growth at which a tree or a reed bed is ready (TreeFull and ReedsFull, 255). */
const FULL_GROWTH = 255;
/** Wood and reeds carried home by one load (storedAmount increments: lumberjack 25, reed gatherer 50). */
const WOOD_LOAD = 25;
const REED_LOAD = 50;
/** Frames of the reed gatherer walk (default) and of the gathering work (15 frames when gathering). */
const REED_FRAMES = 12;
const REED_WORK_FRAMES = 15;
/** Ticks of the reed search delay (SearchDelay) and of the gathering (GatherTicks). */
const SEARCH_DELAY = 10;
const GATHER_TICKS = 300;
/** Terrain usage of the gatherers (TerrainUsagePreferRoads). */
const PREFER_ROADS = 4;
/** Map width in cells used for the grid index of a tile (native MapWidth). */
const MAP_WIDTH = 228;

/**
 * Image groups of the lumberjack (WindowsSimulation.c walkImage, deathImage, workImage and carryImage).
 * @type {Readonly<{walk: number, corpse: number, work: number, carry: number}>}
 */
export const LUMBERJACK_IMAGES = Object.freeze({ walk: 112, corpse: 113, work: 114, carry: 115 });
/**
 * Image groups of the reed gatherer (WindowsSimulation.c walkImage, deathImage, workImage and carryImage).
 * @type {Readonly<{walk: number, corpse: number, work: number, carry: number}>}
 */
export const REED_IMAGES = Object.freeze({ walk: 76, corpse: 77, work: 78, carry: 79 });

/**
 * Growth value of a grid tile for a resource (treeGrowth or reedGrowth), 0 when the grid does not hold it.
 * @param {Object} state city state
 * @param {string} field grid field name
 * @param {number} tile grid index
 * @returns {number} growth 0 to 255
 */
function growthAt(state, field, tile) {
  return state.grids?.[field]?.[tile] ?? 0;
}

/**
 * Grid index of a map tile relative to the map origin (native gridBase + x + y * MapWidth).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {number} grid index
 */
function tileIndex(state, walker) {
  return (state.mapOrigin ?? 0) + walker.x + walker.y * MAP_WIDTH;
}

/**
 * Whether a tile is taken by a walker that is already working it (the native walkerGrid check).
 * @param {Object} state city state
 * @param {number} tile grid index
 * @param {number} action action state the other walker must hold
 * @returns {boolean} true when another walker on the tile holds the action
 */
function workedByOther(state, tile, action) {
  const other = state.walkerHooks?.walkerOnTile ? state.walkerHooks.walkerOnTile(state, tile) : null;
  return other !== null && other !== undefined && other.actionState === action;
}

/**
 * Sends a walker to a destination tile.
 * @param {Object} walker walker record
 * @param {{x: number, y: number}} tile destination
 * @returns {void}
 */
function sendTo(walker, tile) {
  walker.destinationX = tile.x;
  walker.destinationY = tile.y;
}

/**
 * Sets the lumberjack's state on arrival at a tree (native LumberjackArriveAtTree).
 * @param {Object} state city state
 * @param {Object} walker lumberjack walker record
 * @returns {void}
 */
function arriveAtTree(state, walker) {
  walker.actionState = LumberjackAction.lookingForTree;
  const tile = tileIndex(state, walker);
  if (growthAt(state, "treeGrowth", tile) >= FULL_GROWTH && !workedByOther(state, tile, LumberjackAction.cutting)) {
    walker.actionState = LumberjackAction.cutting;
  }
  walker.waitTicks = 0;
  walker.direction = walker.previousDirection;
}

/**
 * Updates one lumberjack for one tick (native WalkerLumberjackActionLive).
 * @param {Object} state city state with buildings, grids, orientation and optional walkerHooks
 * @param {Object} walker lumberjack walker record
 * @returns {void}
 */
export function updateLumberjack(state, walker) {
  walker.terrainUsage = PREFER_ROADS;
  walker.isGhost = 0;
  walker.waitTicks ??= 0;
  const home = buildingOf(state, walker.buildingId);
  if (!home || home.state !== BuildingState.InUse) {
    setDead(walker);
    return;
  }
  advanceAnimation(walker, LUMBERJACK_FRAMES);
  switch (walker.actionState) {
    case DYING:
      state.walkerHooks?.corpseTick?.(state, walker);
      break;
    case FIGHTING:
      state.walkerHooks?.melee?.(state, walker);
      break;
    case LumberjackAction.hidden:
      walker.isGhost = 1;
      break;
    case LumberjackAction.resting:
      walker.animationFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > REST_TICKS) {
        walker.waitTicks = 0;
        const keep = state.walkerHooks?.keepResting ? state.walkerHooks.keepResting(state, walker) : false;
        if (!keep) walker.actionState = LumberjackAction.lookingForTree;
      }
      break;
    case LumberjackAction.lookingForTree: {
      walker.waitTicks -= 1;
      if (walker.waitTicks <= 0) {
        const tree = state.walkerHooks?.findTree ? state.walkerHooks.findTree(state, walker.x, walker.y) : null;
        if (tree) {
          walker.actionState = LumberjackAction.goingToTree;
          sendTo(walker, tree);
        } else {
          setDead(walker);
        }
      }
      walker.animationFrame = 0;
      break;
    }
    case LumberjackAction.goingToTree:
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) arriveAtTree(state, walker);
      else if (walker.direction === WalkerDirection.lost) {
        walker.actionState = DYING;
        walker.waitTicks = 0;
      } else if (walker.direction === WalkerDirection.reroute) walker.destinationGridOffset = 0;
      break;
    case LumberjackAction.cutting:
      walker.waitTicks += 1;
      if (walker.waitTicks > CUT_TICKS) {
        const tile = tileIndex(state, walker);
        if (state.grids?.treeGrowth) state.grids.treeGrowth[tile] = 0;
        state.walkerHooks?.updateTreeImage?.(state, tile);
        walker.actionState = LumberjackAction.returningHome;
        sendTo(walker, { x: home.roadAccessX ?? home.x, y: home.roadAccessY ?? home.y });
      }
      break;
    case LumberjackAction.returningHome:
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        setDead(walker);
        walker.direction = walker.previousDirection;
        home.storedAmount = (home.storedAmount ?? 0) + WOOD_LOAD;
      } else if (walker.direction === WalkerDirection.lost) {
        walker.actionState = DYING;
      } else if (walker.direction === WalkerDirection.reroute) {
        walker.destinationGridOffset = 0;
      }
      break;
    default:
      walker.actionState = LumberjackAction.lookingForTree;
      walker.waitTicks = 10;
      break;
  }
  setLumberjackImage(state, walker);
}

/**
 * Sets the image of a lumberjack by its action (corpse, work, walk or carry).
 * @param {Object} state city state with orientation
 * @param {Object} walker lumberjack walker record
 * @returns {void}
 */
function setLumberjackImage(state, walker) {
  const facing = imageFacing(walker, state);
  switch (walker.actionState) {
    case DYING:
      setImage(walker, LUMBERJACK_IMAGES.corpse, Math.min(Math.floor(walker.waitTicks / 2), 63));
      break;
    case LumberjackAction.cutting:
      setImage(walker, LUMBERJACK_IMAGES.work, walker.animationFrame * 8 + facing);
      break;
    case LumberjackAction.lookingForTree:
      setImage(walker, LUMBERJACK_IMAGES.walk, facing);
      break;
    case LumberjackAction.returningHome:
      setImage(walker, LUMBERJACK_IMAGES.carry, walker.animationFrame * 8 + facing);
      break;
    default:
      setImage(walker, LUMBERJACK_IMAGES.walk, walker.animationFrame * 8 + facing);
  }
}

/**
 * Updates one reed gatherer for one tick (native WalkerReedGathererActionLive).
 * @param {Object} state city state with buildings, grids, orientation and optional walkerHooks
 * @param {Object} walker reed gatherer walker record
 * @returns {void}
 */
export function updateReedGatherer(state, walker) {
  walker.terrainUsage = PREFER_ROADS;
  walker.isGhost = 0;
  walker.waitTicks ??= 0;
  const home = buildingOf(state, walker.buildingId);
  if (walker.buildingId && (!home || home.state !== BuildingState.InUse)) {
    setDead(walker);
    return;
  }
  switch (walker.actionState) {
    case DYING:
      state.walkerHooks?.corpseTick?.(state, walker);
      break;
    case FIGHTING:
      state.walkerHooks?.melee?.(state, walker);
      break;
    case ReedGathererAction.hidden:
      walker.isGhost = 1;
      break;
    case ReedGathererAction.resting:
      walker.animationFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > REST_TICKS) {
        walker.waitTicks = 0;
        const keep = state.walkerHooks?.keepResting ? state.walkerHooks.keepResting(state, walker) : false;
        if (!keep) walker.actionState = ReedGathererAction.lookingForReeds;
      }
      break;
    case ReedGathererAction.lookingForReeds:
      walker.waitTicks += 1;
      if (walker.waitTicks > SEARCH_DELAY) {
        const bed = state.walkerHooks?.findReeds ? state.walkerHooks.findReeds(state, walker.x, walker.y) : null;
        if (!bed || state.gatheringBlocked) {
          setDead(walker);
          state.walkerHooks?.detachTile?.(state, walker);
          return;
        }
        walker.actionState = ReedGathererAction.goingToReeds;
        sendTo(walker, bed);
      }
      walker.animationFrame = 0;
      break;
    case ReedGathererAction.goingToReeds:
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        const tile = tileIndex(state, walker);
        if (growthAt(state, "reedGrowth", tile) >= FULL_GROWTH && !workedByOther(state, tile, ReedGathererAction.gathering)) {
          walker.actionState = ReedGathererAction.gathering;
          walker.waitTicks = 0;
          walker.direction = walker.previousDirection;
        } else {
          walker.actionState = ReedGathererAction.lookingForReeds;
          walker.waitTicks = 0;
        }
      } else if (walker.direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (walker.direction === WalkerDirection.reroute) {
        walker.destinationGridOffset = 0;
        walker.direction = walker.previousDirection;
      }
      break;
    case ReedGathererAction.gathering:
      walker.waitTicks += 1;
      if (walker.waitTicks > GATHER_TICKS) {
        const tile = tileIndex(state, walker);
        if (state.grids?.reedGrowth) state.grids.reedGrowth[tile] = 0;
        state.walkerHooks?.updateReedImage?.(state, tile);
        walker.actionState = ReedGathererAction.returningHome;
        if (home) sendTo(walker, { x: home.roadAccessX ?? home.x, y: home.roadAccessY ?? home.y });
      }
      break;
    case ReedGathererAction.returningHome:
      routeStep(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        setDead(walker);
        if (home) home.storedAmount = (home.storedAmount ?? 0) + REED_LOAD;
      } else if (walker.direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (walker.direction === WalkerDirection.reroute) {
        walker.destinationGridOffset = 0;
        walker.direction = walker.previousDirection;
      }
      break;
    default:
      walker.actionState = ReedGathererAction.lookingForReeds;
      break;
  }
  if (walker.state === WalkerState.Alive) {
    walker.animationFrame += 1;
    const frames = walker.actionState === ReedGathererAction.gathering ? REED_WORK_FRAMES : REED_FRAMES;
    if (walker.animationFrame >= frames) walker.animationFrame = 0;
    setReedImage(state, walker);
  }
}

/**
 * Sets the image of a reed gatherer by its action (corpse, work, walk or carry).
 * @param {Object} state city state with orientation
 * @param {Object} walker reed gatherer walker record
 * @returns {void}
 */
function setReedImage(state, walker) {
  const facing = imageFacing(walker, state);
  switch (walker.actionState) {
    case ReedGathererAction.gathering:
      setImage(walker, REED_IMAGES.work, walker.animationFrame * 8 + facing);
      break;
    case ReedGathererAction.lookingForReeds:
      setImage(walker, REED_IMAGES.walk, facing);
      break;
    case ReedGathererAction.returningHome:
      setImage(walker, REED_IMAGES.carry, walker.animationFrame * 8 + facing);
      break;
    case DYING:
      setImage(walker, REED_IMAGES.corpse, walker.waitTicks >= 8 ? 7 : walker.waitTicks);
      break;
    case FIGHTING:
      setImage(walker, REED_IMAGES.walk, facing);
      break;
    default:
      setImage(walker, REED_IMAGES.walk, walker.animationFrame * 8 + facing);
  }
}

/**
 * Update function per gatherer type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [LUMBERJACK_TYPE]: updateLumberjack,
  [REED_GATHERER_TYPE]: updateReedGatherer,
});
