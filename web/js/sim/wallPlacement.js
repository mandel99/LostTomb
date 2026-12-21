/**
 * Wall placement of the web port: the native ConstructionPlaceWallStrip and MapSetConstructionWallTile
 * (game/map/WallConstruction.c) with the commit of ConstructionCommit for the mud, brick and stone wall tools.
 *
 * A drag from one corner to the other is first reduced to a strip (native clamp): the axis with the shorter span
 * is cut to one step beyond the start. The preview and the commit share one plan of that strip (native calls the same
 * function with mode 1 and mode 0): each tile of the strip takes the wall bits of the tool when it holds no obstacle,
 * building, road, canal, access ramp or floodplain, no flood object other than a floodplain one, no scenario entry
 * point and no walker. A tile whose wall bits already match the tool is left as it is and costs nothing. A drag whose
 * rectangle holds a scenario entry point is refused as a whole (native protectedRegion). The tool cost is charged per
 * changed tile, less half the base price of each mud wall replaced and half the first upgrade price of each brick wall
 * upgraded to stone (native upgrade credits). Images are refreshed by the surface pass, not here.
 */
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { refreshCitizenRouting } from "./routingGrids.js";
import { CREDIT_LIMIT, MAP_MARGIN } from "./construction.js";
import { walkerTileSet } from "./freeTileSearch.js";
import { finishConstruction } from "./undoArming.js";

/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Terrain bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;
/** Terrain bit of an access ramp (native TerrainFlagAccessRamp). */
const TERRAIN_ACCESS_RAMP = 1024;
/** Terrain bit of a wall (native TerrainFlagWall). */
const TERRAIN_WALL = 16384;
/** Terrain bit of a floodplain tile (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Terrain bit of a brick wall (native TerrainFlagBrickWall). */
const TERRAIN_BRICK_WALL = 4194304;
/** Terrain bit of a stone wall (native TerrainFlagStoneWall). */
const TERRAIN_STONE_WALL = 8388608;

/** Terrain mask of the mud, brick and stone wall tools (native TerrainMaskBrickWall, TerrainMaskStoneWall). */
const MASK_MUD_WALL = TERRAIN_WALL;
const MASK_BRICK_WALL = TERRAIN_WALL + TERRAIN_BRICK_WALL;
const MASK_STONE_WALL = TERRAIN_WALL + TERRAIN_STONE_WALL;
/** Mask of every wall bit (native TerrainMaskAnyWall). */
const MASK_ANY_WALL = TERRAIN_WALL + TERRAIN_BRICK_WALL + TERRAIN_STONE_WALL;

/**
 * Terrain bits that keep a tile from a wall (native TerrainMaskObstacle, the sum of its bits: trees, rocks, water,
 * shrubs, gardens, elevation, rubble, marshland, dunes and deep water).
 */
const TERRAIN_OBSTACLE = 1 + 2 + 4 + 16 + 32 + 512 + 4096 + 262144 + 33554432 + 67108864 +
  1048576 + 2097152 + 536870912;

/** Terrain bits that block a wall tile (native mask of obstacle, building, road, canal, ramp and floodplain). */
const WALL_BLOCKING_TERRAIN = TERRAIN_OBSTACLE + TERRAIN_BUILDING + TERRAIN_ROAD + TERRAIN_CANAL +
  TERRAIN_ACCESS_RAMP + TERRAIN_FLOODPLAIN;

/** Footprint bit cleared on a wall tile (native propertyFlags with the bit of value 16 removed). */
const FOOTPRINT_BIT_CLEARED = 16;

/** Building types of the wall tools: mud, brick and stone walls. */
export const WALL_TYPES = new Set([BuildingType.MudWall, BuildingType.BrickWall, BuildingType.Wall]);

/**
 * Tells whether a building type is one of the wall tools that lay a strip.
 * @param {number} type BuildingType value
 * @returns {boolean} true for the mud, brick and stone wall tools
 */
export function isWallType(type) {
  return WALL_TYPES.has(type);
}

/**
 * Clamps a tile coordinate to the grid and returns it as a tile of the wall strip.
 * @param {number} value column or row
 * @returns {number} the value within 0 and the last grid tile
 */
function clampTile(value) {
  return Math.max(0, Math.min(value, MAP_SIDE - 1));
}

/**
 * Reduces the drag rectangle to the wall strip (native ConstructionPlaceWallStrip): the corners are clamped to the grid,
 * the axis with the shorter span is cut to one step beyond the start, and the corners are ordered.
 * @param {number} x1 start column
 * @param {number} y1 start row
 * @param {number} x2 end column
 * @param {number} y2 end row
 * @returns {{x1: number, y1: number, x2: number, y2: number}} the strip corners, ordered from low to high
 */
export function wallStripBounds(x1, y1, x2, y2) {
  let sx1 = clampTile(x1);
  let sy1 = clampTile(y1);
  let sx2 = clampTile(x2);
  let sy2 = clampTile(y2);
  if (Math.abs(sy2 - sy1) < Math.abs(sx2 - sx1)) {
    if (sy1 < sy2) {
      const next = sy1 + 1;
      if (next <= sy2) sy2 = next;
    } else if (sy2 < sy1) {
      const next = sy1 - 1;
      if (sy2 <= next) sy2 = next;
    }
  } else if (sx1 < sx2) {
    const next = sx1 + 1;
    if (next <= sx2) sx2 = next;
  } else if (sx2 < sx1) {
    const next = sx1 - 1;
    if (sx2 <= next) sx2 = next;
  }
  if (sx2 < sx1) [sx1, sx2] = [sx2, sx1];
  if (sy2 < sy1) [sy1, sy2] = [sy2, sy1];
  return { x1: sx1, y1: sy1, x2: sx2, y2: sy2 };
}

/**
 * Tells whether a rectangle of tiles holds one of the scenario entry points (native ConstructionAreaHasEntryPoint):
 * the four primary and the four secondary points are tested against the corners ordered low to high.
 * @param {{primaryX?: number[], primaryY?: number[], secondaryX?: number[], secondaryY?: number[]} | null | undefined} entries
 *   the scenario entry points (native shortEntry and wideEntry), or none
 * @param {number} x1 first column
 * @param {number} y1 first row
 * @param {number} x2 second column
 * @param {number} y2 second row
 * @returns {boolean} true when an entry point lies inside the rectangle
 */
export function areaHasEntryPoint(entries, x1, y1, x2, y2) {
  if (!entries) return false;
  const left = Math.min(x1, x2);
  const right = Math.max(x1, x2);
  const top = Math.min(y1, y2);
  const bottom = Math.max(y1, y2);
  return pointsInside(entries.primaryX, entries.primaryY, left, top, right, bottom) ||
    pointsInside(entries.secondaryX, entries.secondaryY, left, top, right, bottom);
}

/**
 * Tells whether any of the entry point pairs lies inside the rectangle.
 * @param {number[] | undefined} xs entry columns
 * @param {number[] | undefined} ys entry rows
 * @param {number} left smallest column
 * @param {number} top smallest row
 * @param {number} right largest column
 * @param {number} bottom largest row
 * @returns {boolean} true when a pair lies inside
 */
function pointsInside(xs, ys, left, top, right, bottom) {
  for (let i = 0; i < 4; i++) {
    const x = xs?.[i];
    const y = ys?.[i];
    if (x !== undefined && y !== undefined && x >= left && x <= right && y >= top && y <= bottom) return true;
  }
  return false;
}

/**
 * Maps the grid offsets of the flood tiles to their tile records, the native floodTiles lookup.
 * @param {Array<{tiles?: Array<{gridOffset: number, isFloodplain: boolean}>}> | undefined} lists the flood lists (state.flood.lists)
 * @returns {Map<number, {isFloodplain: boolean}>} the flood tile record by grid index
 */
function floodTilesByIndex(lists) {
  const byIndex = new Map();
  for (const list of lists ?? []) {
    for (const tile of list?.tiles ?? []) byIndex.set(tile.gridOffset, tile);
  }
  return byIndex;
}

/**
 * Tells whether a wall tile may take the wall: no blocking terrain, and no flood object other than a floodplain one.
 * @param {number} terrain terrain flags of the tile
 * @param {number} index grid index of the tile
 * @param {Map<number, {isFloodplain: boolean}>} floods flood tile records by grid index
 * @returns {boolean} true when the tile is free for a wall
 */
function wallTileFree(terrain, index, floods) {
  if ((terrain & WALL_BLOCKING_TERRAIN) !== 0) return false;
  const flood = floods.get(index);
  return flood === undefined || flood.isFloodplain === true;
}

/**
 * Computes the wall change of one tile without writing it (native MapSetConstructionWallTile with place 1). A tile whose
 * wall bits already equal the mask is not counted; a mud wall replaced by any wall returns half its base price and a
 * brick wall upgraded to stone returns half the first upgrade price.
 * @param {number} flags terrain flags of the tile
 * @param {number} mask the wall bits to set
 * @param {number} basePrice mud wall cost (native basePrice)
 * @param {number} firstUpgradePrice brick wall cost (native firstUpgradePrice)
 * @returns {{changed: number, credit: number}} 1 when the tile changes and the upgrade credit of the tile
 */
function wallTileChange(flags, mask, basePrice, firstUpgradePrice) {
  const old = (flags & MASK_ANY_WALL) >>> 0;
  if (old === mask) return { changed: 0, credit: 0 };
  let credit = 0;
  if (old === TERRAIN_WALL) credit = Math.trunc(basePrice / 2);
  else if (old === MASK_BRICK_WALL && mask === MASK_STONE_WALL) credit = Math.trunc(firstUpgradePrice / 2);
  return { changed: 1, credit };
}

/**
 * Writes the wall bits of one free tile and clears its footprint bit (native MapSetConstructionWallTile).
 * @param {Object} grids grid object with terrain and footprints
 * @param {number} index grid index of the tile
 * @param {number} mask the wall bits to set
 * @returns {void}
 */
function setWallTile(grids, index, mask) {
  const flags = grids.terrain[index];
  grids.terrain[index] = ((flags & ~MASK_ANY_WALL) | mask) >>> 0;
  if (grids.footprints) grids.footprints[index] &= ~FOOTPRINT_BIT_CLEARED;
}

/**
 * Plans a wall strip without changing the grids: the strip of the drag, and per tile whether it is free, the wall
 * change it would make and whether it is laid. Shared by the preview and the commit.
 * @param {Object} grids grid object with terrain
 * @param {Object | null} state city state with flood.lists, scenarioEntries and walkers, or null
 * @param {number} type BuildingType of the wall tool: MudWall, BrickWall or Wall
 * @param {number} x1 start column of the drag
 * @param {number} y1 start row of the drag
 * @param {number} x2 end column of the drag
 * @param {number} y2 end row of the drag
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{mask: number, protectedArea: boolean, unit: number, tiles: Array<{x: number, y: number, index: number,
 *   free: boolean, valid: boolean, changed: number, credit: number}>} | null} the plan, or null for a non-wall type
 */
function planWallStrip(grids, state, type, x1, y1, x2, y2, models) {
  let mask;
  if (type === BuildingType.MudWall) mask = MASK_MUD_WALL;
  else if (type === BuildingType.BrickWall) mask = MASK_BRICK_WALL;
  else if (type === BuildingType.Wall) mask = MASK_STONE_WALL;
  else return null;
  const protectedArea = areaHasEntryPoint(state?.scenarioEntries, x1, y1, x2, y2);
  const strip = wallStripBounds(x1, y1, x2, y2);
  const basePrice = models?.[BuildingType.MudWall]?.cost ?? 0;
  const firstUpgradePrice = models?.[BuildingType.BrickWall]?.cost ?? 0;
  const floods = floodTilesByIndex(state?.flood?.lists);
  const walkers = state ? walkerTileSet(state) : new Set();
  const entries = state?.scenarioEntries;
  const last = MAP_SIDE - MAP_MARGIN;
  const tiles = [];
  for (let y = strip.y1; y <= strip.y2; y++) {
    for (let x = strip.x1; x <= strip.x2; x++) {
      const index = gridIndex(x, y);
      const inside = x >= MAP_MARGIN && y >= MAP_MARGIN && x < last && y < last;
      const free = inside && wallTileFree(grids.terrain[index], index, floods) &&
        !areaHasEntryPoint(entries, x, y, x, y) && !walkers.has(index);
      const change = free ? wallTileChange(grids.terrain[index], mask, basePrice, firstUpgradePrice) : { changed: 0, credit: 0 };
      tiles.push({ x, y, index, free, valid: !protectedArea && change.changed > 0, changed: change.changed, credit: change.credit });
    }
  }
  return { mask, protectedArea, unit: models?.[type]?.cost ?? 0, tiles };
}

/**
 * Lists the wall strip of a drag for the preview (native ConstructionPlaceWallStrip, mode 1): every tile of the strip
 * the commit would walk, valid when the commit would lay a wall on it. Cost is the commit charge, the changed tiles
 * times the tool cost less the upgrade credits. The grids are not changed.
 * @param {Object} grids grid object with terrain
 * @param {Object | null} state city state for the flood, entry point and walker checks
 * @param {number} type BuildingType of the wall tool
 * @param {number} x1 pressed start column
 * @param {number} y1 pressed start row
 * @param {number} x2 column under the pointer
 * @param {number} y2 row under the pointer
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{anchors: Array<{x: number, y: number, valid: boolean}>, cells: Array<{x: number, y: number, valid: boolean}>, cost: number, routed: boolean}}
 *   the strip cells and the charge
 */
export function wallPreview(grids, state, type, x1, y1, x2, y2, models) {
  const plan = planWallStrip(grids, state, type, x1, y1, x2, y2, models);
  if (plan === null) return { anchors: [], cells: [], cost: 0, routed: false };
  let changed = 0;
  let credit = 0;
  const cells = plan.tiles.map((tile) => {
    if (tile.valid) {
      changed += tile.changed;
      credit += tile.credit;
    }
    return { x: tile.x, y: tile.y, valid: tile.valid };
  });
  return { anchors: cells, cells, cost: changed * plan.unit - credit, routed: true };
}

/**
 * Lays a wall strip from (x1, y1) to (x2, y2) for a wall tool, the native ConstructionCommit wall branch. The strip is
 * planned by planWallStrip (the same cells the preview draws), each free tile takes the wall bits of the tool, and the
 * cost of the changed tiles less the upgrade credits is charged to the treasury. Nothing is laid when the treasury is
 * at or below the credit limit or when the drag holds a scenario entry point.
 * @param {Object} grids grid object { terrain, footprints, ... }
 * @param {Object} state city state with city.treasury, onEvent, flood.lists, scenarioEntries and the building records
 * @param {number} type BuildingType of the wall tool: MudWall, BrickWall or Wall
 * @param {number} x1 start column of the drag
 * @param {number} y1 start row of the drag
 * @param {number} x2 end column of the drag
 * @param {number} y2 end row of the drag
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{laid: number, cost: number, credit: number, charged: number}} tiles changed, the cost before credit, the
 *   upgrade credit and the amount charged
 */
export function placeWallStrip(grids, state, type, x1, y1, x2, y2, models) {
  const result = { laid: 0, cost: 0, credit: 0, charged: 0 };
  if (!state?.city || state.city.treasury <= CREDIT_LIMIT) return result;
  const plan = planWallStrip(grids, state, type, x1, y1, x2, y2, models);
  if (plan === null || plan.protectedArea) return result;
  let changedTotal = 0;
  let creditTotal = 0;
  let left = MAP_SIDE;
  let top = MAP_SIDE;
  let right = -1;
  let bottom = -1;
  for (const tile of plan.tiles) {
    if (tile.free) setWallTile(grids, tile.index, plan.mask);
    if (!tile.valid) continue;
    changedTotal += tile.changed;
    creditTotal += tile.credit;
    left = Math.min(left, tile.x);
    top = Math.min(top, tile.y);
    right = Math.max(right, tile.x);
    bottom = Math.max(bottom, tile.y);
  }
  if (changedTotal === 0) return result;
  const cost = changedTotal * plan.unit;
  const charged = cost - creditTotal;
  state.city.treasury -= charged;
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  refreshCitizenRouting(state, left - 1, top - 1, right + 1, bottom + 1);
  // Native GameUndoFinishBuild after the commit: the wall can be undone for 500 ticks (cursor = charge after credit).
  finishConstruction(state, charged);
  return { laid: changedTotal, cost, credit: creditTotal, charged };
}
