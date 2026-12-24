/**
 * Walkers on the water that are not ships: the river boat that sails from the river entry to the river exit and waits
 * there (sail boat, rowing boat, barge or raft by its cargo), and the drifting wreck that settles on a free water tile
 * and plays its frames once. Each update runs one tick of one walker; WALKER_UPDATES maps the walker type id to it.
 *
 * Original owners: game/walker/MarkerWalkersLive.c (WalkerRiverBoatActionLive, NextWait, WalkerWaterDriftActionLive),
 * game/map/WaterTargets.c (WaterSearch, WaterFindUnoccupiedCross) and the riverBoat and waterDrift bindings of
 * game/platform/WindowsSimulation.c (the frame tables, RiverBoatRandom and DriftFreeWater).
 */
import { WalkerState } from "../cityState.js";
import { WalkerDirection } from "../walkers.js";
import { moveWalker, setImage } from "./common.js";
import { attachToTile, detachFromTile, ensureTileChain } from "../tileChain.js";
import { crtRandom } from "../gods.js";
import { mapField } from "../editor/editorState.js";

/** Walker type ids of the river boat and the drifting wreck (WalkerTypeIds.h Flotsam, Shipwreck). */
export const WaterWalkerType = Object.freeze({ riverBoat: 37, drift: 67 });

/** Action states of the river boat (MarkerWalkersLive.c BoatWaiting, BoatSailing, BoatArrived). */
export const RiverBoatAction = Object.freeze({ waiting: 8, sailing: 9, arrived: 10 });

/** Resource ids of the river boat cargo (ResourceIds.h): none, grain, meat, lettuce. */
const Cargo = Object.freeze({ none: 0, grain: 1, meat: 2, lettuce: 3 });
/** Image groups of the river boats: sail, flagship sail, rowing boat, barge, raft. */
const BoatGroup = Object.freeze({ sail: 422, flagshipSail: 432, row: 423, barge: 424, raft: 425 });
/** Frame offsets of the sail boat, the rowing boat and barge, and the raft (-1 draws nothing). */
const SAIL_FRAMES = Object.freeze([0, 1, 2, 3, 4, 4, 4, 3, 2, 1, 0, 0]);
const ROW_FRAMES = Object.freeze([0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 3, 2, 1, 0, 0, 1, 1, 2, 2, 1, 1, 0, 0, 0]);
const RAFT_FRAMES = Object.freeze([0, 0, 1, 1, 2, 2, 3, 3, 4, 4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1]);
/** Isboat value of a river boat. */
const RIVER_BOAT = 2;
/** Terrain usage of the river boat route (TerrainUsageAny). */
const ANY_TERRAIN = 0;
/** Image group, frame count and settled wait of the drifting wreck (ImageGroupWaterDrift, 36 frames, wait 1000). */
const DRIFT_GROUP = 577;
const DRIFT_FRAMES = 36;
const DRIFT_SETTLED = 1000;
/** Grid row stride, tile pixels of the cross-country position, the terrain water bit and the water search radius. */
const GRID_STRIDE = 228;
const CROSS_COUNTRY_TILE = 15;
/** Centre of a tile in cross-country units. */
const TILE_CENTRE = 7;
const TERRAIN_WATER = 4;
const SEARCH_RADIUS = 5;

/**
 * Low terrain byte of a grid cell.
 * @param {Object} grids city grids
 * @param {number} tile grid index
 * @returns {number} the low byte of the terrain flags
 */
function terrainLow(grids, tile) {
  return (grids.terrain[tile] ?? 0) & 255;
}

/**
 * Finds an unoccupied water tile with water on its four neighbours two tiles away (native WaterSearch with cross,
 * WaterFindUnoccupiedCross): a walker already heading its own water tile stays; else the rings up to five tiles are
 * scanned row by row.
 * @param {Object} state city state with grids, mapOrigin, mapWidth and mapHeight
 * @param {Object} walker walker record
 * @param {{x: number, y: number}} result the tile found (map coordinates), written on 1
 * @returns {number} 1 when a tile was found, else 0
 */
export function findUnoccupiedCrossWater(state, walker, result) {
  const grids = state.grids;
  const heads = ensureTileChain(state)?.gridHeads ?? grids.walkerIds ?? [];
  if ((terrainLow(grids, walker.gridOffset) & TERRAIN_WATER) !== 0 && heads[walker.gridOffset] === walker.id) return 0;
  const origin = state.mapOrigin ?? 0;
  const width = state.mapWidth ?? GRID_STRIDE;
  const height = state.mapHeight ?? GRID_STRIDE;
  const water = (tile) => (terrainLow(grids, tile) & TERRAIN_WATER) !== 0;
  for (let radius = 1; radius <= SEARCH_RADIUS; radius += 1) {
    const left = Math.max(0, walker.x - radius);
    const top = Math.max(0, walker.y - radius);
    const right = Math.min(width - 1, walker.x + radius);
    const bottom = Math.min(height - 1, walker.y + radius);
    for (let row = top; row <= bottom; row += 1) {
      for (let column = left; column <= right; column += 1) {
        const tile = origin + row * GRID_STRIDE + column;
        const head = heads[tile] ?? 0;
        if (water(tile) && (head === 0 || head === walker.id) && water(tile - 2 * GRID_STRIDE) && water(tile + 2)
          && water(tile + 2 * GRID_STRIDE) && water(tile - 2)) {
          result.x = column;
          result.y = row;
          return 1;
        }
      }
    }
  }
  return 0;
}

/**
 * Places a walker on its tile (native PlaceOnTile): the grid offset of its map position.
 * @param {Object} state city state with mapOrigin
 * @param {Object} walker walker record
 * @returns {void}
 */
function placeOnTile(state, walker) {
  walker.gridOffset = (state.mapOrigin ?? 0) + walker.x + walker.y * GRID_STRIDE;
}

/**
 * One tick of a drifting wreck (native WalkerWaterDriftActionLive): on its first tick it moves to a free open water
 * tile; it plays its 36 frames and is then removed.
 * @param {Object} state city state
 * @param {Object} walker wreck walker record
 * @returns {void}
 */
function updateDrift(state, walker) {
  walker.isGhost = 0;
  walker.heightAdjustedTicks = 0;
  walker.isBoat = 1;
  walker.animationFrame = (walker.animationFrame + 1) & 255;
  if (walker.animationFrame >= DRIFT_FRAMES) walker.state = WalkerState.Dead;
  if (walker.waitTicks < DRIFT_SETTLED) {
    const chain = ensureTileChain(state);
    if (chain) detachFromTile(chain, walker);
    const result = { x: 0, y: 0 };
    if (findUnoccupiedCrossWater(state, walker, result)) {
      walker.x = result.x;
      walker.y = result.y;
      walker.crossCountryX = walker.x * CROSS_COUNTRY_TILE + TILE_CENTRE;
      walker.crossCountryY = walker.y * CROSS_COUNTRY_TILE + TILE_CENTRE;
      placeOnTile(state, walker);
    }
    if (chain) attachToTile(chain, walker);
    walker.waitTicks = DRIFT_SETTLED;
  }
  setImage(walker, DRIFT_GROUP, walker.animationFrame);
}

/**
 * Wait of a river boat at the exit before its next trip (native NextWait): the longer the trip took, the shorter the
 * wait.
 * @param {Object} state city state with the crt random
 * @param {number} trip ticks of the trip
 * @returns {number} the wait in ticks
 */
function nextWait(state, trip) {
  if (trip >= 400) return crtRandom(state) & 7;
  if (trip >= 200) return (crtRandom(state) & 15) + 50;
  if (trip >= 100) return (crtRandom(state) & 31) + 100;
  if (trip >= 50) return (crtRandom(state) & 63) + 200;
  return crtRandom(state) + 300;
}

/**
 * One tick of a river boat (native WalkerRiverBoatActionLive): without a river exit it does nothing; a waiting boat
 * counts its wait down and sails to the river exit (with the flagship sail when the city has a pending cargo), moving
 * every second tick; at the exit it goes back to the river entry and waits. The image follows its cargo.
 * @param {Object} state city state with city (riverEntryX/Y, riverExitX/Y, riverBoatPendingCargo)
 * @param {Object} walker river boat walker record
 * @returns {void}
 */
function updateRiverBoat(state, walker) {
  const city = state.city ?? {};
  walker.isBoat = RIVER_BOAT;
  if ((city.riverExitX ?? -1) === -1 || (city.riverExitY ?? -1) === -1) return;
  walker.isGhost = 0;
  walker.cartImageId = 0;
  walker.terrainUsage = ANY_TERRAIN;
  if (walker.actionState === RiverBoatAction.waiting) {
    walker.isGhost = 1;
    walker.waitTicks -= 1;
    if (walker.waitTicks <= 0) {
      walker.actionState = RiverBoatAction.sailing;
      walker.waitTicks = 0;
      if ((city.riverBoatPendingCargo ?? 0) !== 0 && walker.resourceId === Cargo.none) {
        walker.hasSail = 1;
        city.riverBoatPendingCargo = 0;
      }
      walker.destinationX = city.riverExitX & 255;
      walker.destinationY = city.riverExitY & 255;
    }
  } else if (walker.actionState === RiverBoatAction.sailing) {
    if (!walker.skipNextMove) {
      walker.skipNextMove = 1;
      walker.waitTicks += 1;
      moveWalker(state, walker, 1);
      walker.isGhost = 0;
      walker.heightAdjustedTicks = 0;
      if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.reroute
        || walker.direction === WalkerDirection.lost) walker.actionState = RiverBoatAction.arrived;
    } else {
      walker.skipNextMove = 0;
    }
  } else if (walker.actionState === RiverBoatAction.arrived) {
    walker.isGhost = 1;
    walker.hasSail = 0;
    walker.actionState = RiverBoatAction.waiting;
    walker.waitTicks = (nextWait(state, walker.waitTicks) << 16) >> 16;
    const chain = ensureTileChain(state);
    if (chain) detachFromTile(chain, walker);
    walker.x = (city.riverEntryX ?? 0) & 255;
    walker.y = (city.riverEntryY ?? 0) & 255;
    placeOnTile(state, walker);
    walker.crossCountryX = walker.x * CROSS_COUNTRY_TILE;
    walker.crossCountryY = walker.y * CROSS_COUNTRY_TILE;
  } else {
    walker.actionState = RiverBoatAction.waiting;
  }
  setRiverBoatImage(walker);
  // In the map editor the boats of a river without traffic have no picture.
  if (state.editorActive === 1 && mapField(state.scenarioMetadata, "riverTraffic") === 0) setImage(walker, 0, 0);
}

/**
 * Sets the river boat image of its cargo: the sail boat (flagship sail when it carries the pending cargo), the rowing
 * boat for grain, the barge for meat and the raft for lettuce (the raft's empty frames draw nothing).
 * @param {Object} walker river boat walker record
 * @returns {void}
 */
function setRiverBoatImage(walker) {
  switch (walker.resourceId) {
    case Cargo.none:
      walker.animationFrame += 1;
      if (walker.animationFrame >= SAIL_FRAMES.length) walker.animationFrame = 0;
      setImage(walker, walker.hasSail ? BoatGroup.flagshipSail : BoatGroup.sail, SAIL_FRAMES[walker.animationFrame]);
      break;
    case Cargo.grain:
    case Cargo.meat:
      walker.animationFrame += 1;
      if (walker.animationFrame >= ROW_FRAMES.length) walker.animationFrame = 0;
      setImage(walker, walker.resourceId === Cargo.grain ? BoatGroup.row : BoatGroup.barge, ROW_FRAMES[walker.animationFrame]);
      break;
    case Cargo.lettuce: {
      walker.animationFrame += 1;
      if (walker.animationFrame >= RAFT_FRAMES.length) walker.animationFrame = 0;
      const frame = RAFT_FRAMES[walker.animationFrame];
      if (frame === -1) setImage(walker, 0, 0);
      else setImage(walker, BoatGroup.raft, frame);
      break;
    }
    default:
      break;
  }
}

/**
 * Update function per water walker type id.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [WaterWalkerType.riverBoat]: updateRiverBoat,
  [WaterWalkerType.drift]: updateDrift,
});
