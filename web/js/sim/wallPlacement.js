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
 * upgraded to stone (native upgrade credits). Each laid tile draws the walls of the block of three tiles a side around
 * it and the ground around each of them, in the preview as in the commit; the commit then refreshes the citizen and
 * noncitizen routing of the strip and builds the wall routing again.
 */
import { processConstruction } from "./finance.js";
import { gridIndex, mapTileOfGrid } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { buildWallRouting, updateCitizenRect, updateNoncitizenRect } from "./routingGrids.js";
import { floodListsOf } from "./floodBuild.js";
import { commitMayStart } from "./commitOpening.js";
import { inSurfaceDiamond, surfaceBoundsOf } from "./surfaceBounds.js";
import { walkerTileSet } from "./freeTileSearch.js";
import { areaHasEntryPoint } from "./entryPoints.js";
import { finishConstruction } from "./undoArming.js";
import { refreshWallRegion } from "./imageRefresh.js";

export { areaHasEntryPoint };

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
/** Side of the block whose walls a laid tile draws again (native MapSetConstructionWallTile). */
const WALL_BLOCK_SIDE = 3;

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
 * Clamps a tile coordinate to the map (native WallClamp).
 * @param {number} value column or row
 * @param {number} first first map column or row
 * @param {number} last last map column or row
 * @returns {number} the value within the first and the last tile
 */
function clampTile(value, first, last) {
  return Math.max(first, Math.min(value, last));
}

/**
 * Reduces the drag rectangle to the wall strip (native ConstructionPlaceWallStrip): the corners are clamped to the map,
 * the axis with the shorter span is cut to one step beyond the start, and the corners are ordered.
 * @param {number} x1 start column
 * @param {number} y1 start row
 * @param {number} x2 end column
 * @param {number} y2 end row
 * @param {{left: number, top: number, right: number, bottom: number}} [map] map rectangle in grid tiles, the whole grid without it
 * @returns {{x1: number, y1: number, x2: number, y2: number}} the strip corners, ordered from low to high
 */
export function wallStripBounds(x1, y1, x2, y2, map = surfaceBoundsOf(null)) {
  let sx1 = clampTile(x1, map.left, map.right);
  let sy1 = clampTile(y1, map.top, map.bottom);
  let sx2 = clampTile(x2, map.left, map.right);
  let sy2 = clampTile(y2, map.top, map.bottom);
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
 * Writes the wall bits of one free tile and clears its footprint bit, then draws every wall of the block of three tiles
 * a side around it, each with the ground around it (native MapSetConstructionWallTile).
 * @param {Object} grids grid object with terrain, footprints, images and edges
 * @param {Object} state city state with gridStart, the map size and the image context
 * @param {{x: number, y: number, index: number}} tile the tile in grid tiles with its grid index
 * @param {number} mask the wall bits to set
 * @returns {void}
 */
function setWallTile(grids, state, tile, mask) {
  const flags = grids.terrain[tile.index];
  grids.terrain[tile.index] = ((flags & ~MASK_ANY_WALL) | mask) >>> 0;
  if (grids.footprints) grids.footprints[tile.index] &= ~FOOTPRINT_BIT_CLEARED;
  const at = mapTileOfGrid(tile.x, tile.y, state.gridStart ?? 0);
  refreshWallRegion(state, at.x, at.y, WALL_BLOCK_SIDE, grids);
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
 * @returns {{mask: number, unit: number, strip: {x1: number, y1: number, x2: number, y2: number}, tiles: Array<{x: number, y: number, index: number,
 *   free: boolean, valid: boolean, changed: number, credit: number}>} | null} the plan, or null for a non-wall type
 */
function planWallStrip(grids, state, type, x1, y1, x2, y2, models) {
  let mask;
  if (type === BuildingType.MudWall) mask = MASK_MUD_WALL;
  else if (type === BuildingType.BrickWall) mask = MASK_BRICK_WALL;
  else if (type === BuildingType.Wall) mask = MASK_STONE_WALL;
  else return null;
  const gridStart = state?.gridStart ?? 0;
  const strip = wallStripBounds(x1, y1, x2, y2, surfaceBoundsOf(grids));
  const basePrice = models?.[BuildingType.MudWall]?.cost ?? 0;
  const firstUpgradePrice = models?.[BuildingType.BrickWall]?.cost ?? 0;
  const floods = floodTilesByIndex(state ? floodListsOf(state) : undefined);
  const walkers = state ? walkerTileSet(state, state.gridStart ?? 0) : new Set();
  const entries = state?.scenarioEntries;
  const tiles = [];
  for (let y = strip.y1; y <= strip.y2; y++) {
    for (let x = strip.x1; x <= strip.x2; x++) {
      const index = gridIndex(x, y);
      const mapTile = mapTileOfGrid(x, y, gridStart);
      const free = inSurfaceDiamond(grids, x, y) && wallTileFree(grids.terrain[index], index, floods) &&
        !areaHasEntryPoint(entries, mapTile.x, mapTile.y, mapTile.x, mapTile.y) && !walkers.has(index);
      const change = free ? wallTileChange(grids.terrain[index], mask, basePrice, firstUpgradePrice) : { changed: 0, credit: 0 };
      tiles.push({ x, y, index, free, valid: change.changed > 0, changed: change.changed, credit: change.credit });
    }
  }
  return { mask, unit: models?.[type]?.cost ?? 0, strip, tiles };
}

/**
 * Lists the wall strip of a drag for the preview (native ConstructionPlaceWallStrip, mode 1): every tile of the strip
 * the commit would walk, valid when the commit would lay a wall on it. Cost is the commit charge, the changed tiles
 * times the tool cost less the upgrade credits. Only the commit refuses a drag over a scenario entry point as a whole; the
 * preview drops the tile of the point alone. The grids are not changed.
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
 * Paints the wall strip of a drag on the grids without charging it (native ConstructionPlaceWallStrip, mode 1): every
 * free tile takes the wall bits and draws the walls of its block.
 * @param {Object} grids grid object { images, terrain, footprints, edges, ... }
 * @param {Object} state city state for the flood, entry point and walker checks and the map size
 * @param {number} type BuildingType of the wall tool
 * @param {{x: number, y: number}} from pressed cell in grid tiles
 * @param {{x: number, y: number}} to cell under the pointer in grid tiles
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {void}
 */
export function paintWallStrip(grids, state, type, from, to, models) {
  const plan = planWallStrip(grids, state, type, from.x, from.y, to.x, to.y, models);
  if (plan === null) return;
  for (const tile of plan.tiles) if (tile.free) setWallTile(grids, state, tile, plan.mask);
}

/**
 * Lays a wall strip from (x1, y1) to (x2, y2) for a wall tool, the native ConstructionCommit wall branch. The strip is
 * planned by planWallStrip (the same cells the preview draws), each free tile takes the wall bits of the tool and draws
 * the walls of its block, the citizen routing (with its links) and the noncitizen routing of the strip are refreshed, the
 * wall routing is built again, and the cost of the changed tiles less the upgrade credits is charged to the treasury.
 * The commit opening refuses a drag without credit, near an enemy or over a scenario entry point with its warning; any
 * other drag is finished, even when it changed no tile.
 * @param {Object} grids grid object { terrain, footprints, ... }
 * @param {Object} state city state with city.treasury, walkers, onEvent, flood.lists, scenarioEntries and the building records
 * @param {number} type BuildingType of the wall tool: MudWall, BrickWall or Wall
 * @param {number} x1 start column of the drag
 * @param {number} y1 start row of the drag
 * @param {number} x2 end column of the drag
 * @param {number} y2 end row of the drag
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{finished: boolean, laid: number, cost: number, credit: number, charged: number}} whether the commit reached its
 *   finish label, tiles changed, the cost before credit, the
 *   upgrade credit and the amount charged
 */
export function placeWallStrip(grids, state, type, x1, y1, x2, y2, models) {
  const result = { finished: false, laid: 0, cost: 0, credit: 0, charged: 0 };
  if (!state?.city || !isWallType(type) || !commitMayStart(state, { x: x1, y: y1 }, { x: x2, y: y2 }, true)) return result;
  const plan = planWallStrip(grids, state, type, x1, y1, x2, y2, models);
  let changedTotal = 0;
  let creditTotal = 0;
  for (const tile of plan.tiles) {
    if (tile.free) setWallTile(grids, state, tile, plan.mask);
    if (!tile.valid) continue;
    changedTotal += tile.changed;
    creditTotal += tile.credit;
  }
  const cost = changedTotal * plan.unit;
  const charged = cost - creditTotal;
  // Native tail of the strip (mode 0): the routing of the strip as map tiles, then the whole wall grid.
  const first = mapTileOfGrid(plan.strip.x1, plan.strip.y1, state.gridStart ?? 0);
  const last = mapTileOfGrid(plan.strip.x2, plan.strip.y2, state.gridStart ?? 0);
  if (state.grids?.citizenRouting) updateCitizenRect(state, first.x, first.y, last.x, last.y, 1);
  if (state.grids?.noncitizenRouting) updateNoncitizenRect(state, first.x, first.y, last.x, last.y);
  if (state.grids?.wallRouting) buildWallRouting(state);
  state.mapChanged = 1;
  processConstruction(state, charged);
  // Native GameUndoFinishBuild after the commit: the wall can be undone for 500 ticks (cursor = charge after credit).
  finishConstruction(state, charged);
  return { finished: true, laid: changedTotal, cost, credit: creditTotal, charged };
}
