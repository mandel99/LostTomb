/**
 * Resource gatherers that walk out of a camp to a mature tree or reed bed, work it, and carry the load home: the
 * lumberjack (wood cutter) and the reed gatherer. Each update runs one tick of one walker; WALKER_UPDATES maps the
 * walker type id to its update.
 *
 * Original owners: game/walker/LumberjackLive.c (WalkerLumberjackActionLive, LumberjackArriveAtTree),
 * game/walker/ReedGathererLive.c (WalkerReedGathererActionLive), game/platform/WindowsSimulation.c (image groups
 * ImageGroupLumberjack* and ImageGroupReedGatherer*).
 *
 * The search for a grown tree or reed bed is MapFindTerrainTarget (findTerrainTarget below): the map rows are scanned for
 * tiles of the kind whose growth byte (state.grids.variation) is full and that no walker of the same type stands on,
 * and the land fallback walk picks the first one reached. A finished search with no target clears the found flag of
 * the kind (state.treesFound, state.reedsFound).
 *
 * The removal of a dead reed gatherer from its tile chain (WalkerDetachTile) is done by the walker tick for every dead
 * walker.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { WalkerDirection } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { setDead, setImage, rawImageFacing, moveWalker, advanceAnimation } from "./common.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";
import { isQueuedForFerry } from "../military/playerSoldierCombat.js";
import { createLandRouting, routeFindLandFallbackIndex } from "../vegetationGrowth.js";
import { mapGridGeometry } from "../mapGeometry.js";
import { setVegetationImage } from "../surfaceImages.js";
import { sweepOfState } from "../mapSweep.js";
import { MIGRANT_CORPSE_OFFSETS } from "../walkerImages.js";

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
const PREFER_ROADS = 3;
/** Terrain flags of a tree, a marsh tile and a tile outside the map (TerrainFlags.h). */
const TERRAIN_TREE = 1;
const TERRAIN_MARSHLAND = 262144;
const TERRAIN_OUTSIDE_MAP = 524288;
/** Candidate count at which the search runs the walk before it collects more (native 3999). */
const SEARCH_BATCH = 3999;
/** Map width in cells used for the grid index of a tile (native MapWidth). */
const MAP_WIDTH = 228;
/** Offsets of the eight neighbours of a grid tile. */
const NEIGHBOURS = Object.freeze([-MAP_WIDTH - 1, -MAP_WIDTH, -MAP_WIDTH + 1, -1, 1, MAP_WIDTH - 1, MAP_WIDTH, MAP_WIDTH + 1]);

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
 * Growth byte of a grid tile (native variationTag grid, shared by the trees and the reeds), 0 without the grid.
 * @param {Object} state city state
 * @param {number} tile grid index
 * @returns {number} growth 0 to 255
 */
function growthAt(state, tile) {
  return state.grids?.variation?.[tile] ?? 0;
}

/**
 * Whether the terrain flag of the tile is set on all eight neighbours (native MapTerrainCountNeighboursWith == 8).
 * @param {ArrayLike<number>} terrain terrain flags
 * @param {number} tile grid index
 * @param {number} mask terrain flag
 * @returns {boolean} true when every neighbour carries the flag
 */
function surroundedBy(terrain, tile, mask) {
  return NEIGHBOURS.every((step) => (terrain[tile + step] & mask) !== 0);
}

/**
 * Finds a grown tree or reed bed for a gatherer (native MapFindTerrainTarget over the whole map): the tiles of the kind
 * whose growth byte is full, a reed tile only inside the marsh, and no tile whose first walker is a gatherer of the
 * same type; the land fallback walk from the gatherer picks the first candidate it reaches, every 3999 candidates and
 * at the end. Nothing is searched while the found flag of the kind is clear, and a search without a target clears it.
 * @param {Object} state city state with grids (terrain, variation, walkerIds, citizenRouting), walkers and map size
 * @param {number} x gatherer column
 * @param {number} y gatherer row
 * @param {number} mask TERRAIN_TREE or TERRAIN_MARSHLAND
 * @returns {{x: number, y: number} | null} the target tile, or null
 */
export function findTerrainTarget(state, x, y, mask) {
  const reeds = mask === TERRAIN_MARSHLAND;
  if (!(reeds ? state.reedsFound : state.treesFound)) return null;
  const grids = state.grids;
  if (!grids?.terrain || !grids.citizenRouting) return null;
  const rejected = reeds ? REED_GATHERER_TYPE : LUMBERJACK_TYPE;
  const origin = state.mapOrigin ?? 0;
  const width = state.mapWidth ?? MAP_WIDTH;
  const height = state.mapHeight ?? MAP_WIDTH;
  const g = mapGridGeometry(width, height);
  const routing = createLandRouting(state);
  const candidates = new Int32Array(SEARCH_BATCH + 1);
  const walkers = state.walkers ?? [];
  let count = 0;
  let selection = 0;
  let topHalfLeftX = g.yCenter - g.yMin + g.xMin;
  search: for (let row = g.yMin; row <= g.yMax; row += 1, topHalfLeftX -= 1) {
    const leftX = row > g.yCenter ? g.xMin - g.yCenter + row - 1 : topHalfLeftX;
    const right = Math.min((g.xCenter - leftX) * 2 + 2 + leftX, g.xMin + width);
    for (let col = leftX, tile = row * MAP_WIDTH + leftX; col < right; col += 1, tile += 1) {
      const flags = grids.terrain[tile];
      if ((flags & TERRAIN_OUTSIDE_MAP) !== 0) continue;
      if ((mask & flags) !== 0
        && !(reeds && !surroundedBy(grids.terrain, tile, mask))
        && (walkers[grids.walkerIds?.[tile] ?? 0]?.type ?? 0) !== rejected
        && growthAt(state, tile) === FULL_GROWTH) {
        candidates[count++] = tile;
      }
      if (count === SEARCH_BATCH) {
        selection = routeFindLandFallbackIndex(routing, x, y, candidates, 0, count, origin);
        if (selection) break search;
        count = 0;
      }
    }
  }
  if (!selection && count) selection = routeFindLandFallbackIndex(routing, x, y, candidates, 0, count, origin);
  if (!selection) {
    if (reeds) state.reedsFound = false;
    else state.treesFound = false;
    return null;
  }
  const delta = candidates[selection - 1] - origin;
  return { x: delta % MAP_WIDTH, y: Math.trunc(delta / MAP_WIDTH) };
}

/**
 * Whether the first walker on a tile is working it (the native walkerGrid check of the arrival).
 * @param {Object} state city state with grids.walkerIds and walkers
 * @param {number} tile grid index
 * @param {number} action action state the other walker must hold
 * @returns {boolean} true when the walker on the tile holds the action
 */
function workedByOther(state, tile, action) {
  const other = state.grids?.walkerIds?.[tile] ?? 0;
  return other !== 0 && state.walkers?.[other]?.actionState === action;
}

/**
 * Redraws the vegetation image of a tile after the gatherer took its load (native MapSetVegetationImage).
 * @param {Object} state city state with grids and the image context
 * @param {number} tile grid index
 * @returns {void}
 */
function updateVegetationImage(state, tile) {
  if (!state.grids?.images) return;
  setVegetationImage(state.grids, state.evolveContext?.imageContext ?? state.spriteSlotContext ?? null, tile, sweepOfState(state));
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
  if (growthAt(state, tile) >= FULL_GROWTH && !workedByOther(state, tile, LumberjackAction.cutting)) {
    walker.actionState = LumberjackAction.cutting;
  }
  walker.waitTicks = 0;
  walker.direction = walker.previousDirection;
}

/**
 * Updates one lumberjack for one tick (native WalkerLumberjackActionLive).
 * @param {Object} state city state with buildings, grids, walkers and orientation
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
      corpseWaitTick(state, walker);
      break;
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case LumberjackAction.hidden:
      walker.isGhost = 1;
      break;
    case LumberjackAction.resting:
      walker.animationFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > REST_TICKS) {
        walker.waitTicks = 0;
        const keep = isQueuedForFerry(state, walker);
        if (!keep) walker.actionState = LumberjackAction.lookingForTree;
      }
      break;
    case LumberjackAction.lookingForTree: {
      walker.waitTicks -= 1;
      if (walker.waitTicks <= 0) {
        const tree = findTerrainTarget(state, walker.x, walker.y, TERRAIN_TREE);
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
      moveWalker(state, walker, 1);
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
        if (state.grids?.variation) state.grids.variation[tile] = 0;
        updateVegetationImage(state, tile);
        walker.actionState = LumberjackAction.returningHome;
        sendTo(walker, { x: home.roadAccessX ?? home.x, y: home.roadAccessY ?? home.y });
      }
      break;
    case LumberjackAction.returningHome:
      moveWalker(state, walker, 1);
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
  const facing = rawImageFacing(walker, state);
  switch (walker.actionState) {
    case DYING:
      setImage(walker, LUMBERJACK_IMAGES.corpse, MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2) & 63]);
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
 * @param {Object} state city state with buildings, grids, walkers and orientation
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
      corpseWaitTick(state, walker);
      break;
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case ReedGathererAction.hidden:
      walker.isGhost = 1;
      break;
    case ReedGathererAction.resting:
      walker.animationFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > REST_TICKS) {
        walker.waitTicks = 0;
        const keep = isQueuedForFerry(state, walker);
        if (!keep) walker.actionState = ReedGathererAction.lookingForReeds;
      }
      break;
    case ReedGathererAction.lookingForReeds:
      walker.waitTicks += 1;
      if (walker.waitTicks > SEARCH_DELAY) {
        const bed = state.sweepCountdown ? null : findTerrainTarget(state, walker.x, walker.y, TERRAIN_MARSHLAND);
        if (!bed) {
          setDead(walker);
          return;
        }
        walker.actionState = ReedGathererAction.goingToReeds;
        sendTo(walker, bed);
      }
      walker.animationFrame = 0;
      break;
    case ReedGathererAction.goingToReeds:
      moveWalker(state, walker, 1);
      if (walker.direction === WalkerDirection.arrived) {
        const tile = tileIndex(state, walker);
        if (growthAt(state, tile) >= FULL_GROWTH && !workedByOther(state, tile, ReedGathererAction.gathering)) {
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
        if (state.grids?.variation) state.grids.variation[tile] = 0;
        updateVegetationImage(state, tile);
        walker.actionState = ReedGathererAction.returningHome;
        if (home) sendTo(walker, { x: home.roadAccessX ?? home.x, y: home.roadAccessY ?? home.y });
      }
      break;
    case ReedGathererAction.returningHome:
      moveWalker(state, walker, 1);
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
  const facing = rawImageFacing(walker, state);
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
