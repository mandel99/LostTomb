/**
 * Plan of the canal between two water lifts while the water lift tool is dragged (native ConstructionPlanConnection,
 * game/map/ConstructionConnections.c, called by the WaterLiftTool case of ConstructionPreview): the cost shown beside
 * the pointer and the 3 by 3 marks around the two ends. The commit places one lift only; nothing is laid here.
 */
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { BuildingType } from "./buildMenu.js";
import { nonFloodplainObjects } from "./canalRouting.js";
import { MAP_MARGIN } from "./construction.js";
import { RouteWalkMode, roadDistanceField, walkDistanceField } from "./constructionDrag.js";
import { walkerTileSet } from "./freeTileSearch.js";
import { gridSizeReachesOutside } from "./mapGeometry.js";
import { surfaceBoundsOf } from "./surfaceBounds.js";

/** Status of an end (native startStatus and endStatus): not tested, no room, room for a lift, a lift already there. */
const EndStatus = Object.freeze({ untested: 0, blocked: -1, free: 1, lift: 2 });
/** Tiles beside an end where the connecting canal may start (native endpoint table, four pairs). */
const CANAL_ENDS = Object.freeze([[0, -2], [2, 0], [0, 2], [-2, 0]]);
/** Side of the block around an end, and the size the map edge test uses. */
const BLOCK_SIDE = 3;
/** Shortest distance between two new lifts that still needs a canal (native distance over 2). */
const NEAR_DISTANCE = 2;
/** Terrain bits (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Terrain bits MapEmptyRectangleFits rejects with the call's mask, and those ConstructionMarkFootprint rejects. */
const FIT_BLOCKED = 268490623;
const MARK_BLOCKED = 4009678719;
/** Footprint bit that draws a tile as cleared land (native ConstructionMarkCurrentFootprint). */
const FOOTPRINT_MARK = 16;
/** Footprint bits kept when the preview starts (native mask of ConstructionPreview). */
const FOOTPRINT_WITHOUT_MARKS = 175;

/**
 * Lists the nine tiles around a tile when the block stays clear of the map edge.
 * @param {Object} grids city grids
 * @param {number} x centre column
 * @param {number} y centre row
 * @returns {number[] | null} grid indexes, or null when the block reaches the edge margin
 */
function blockTiles(grids, x, y) {
  const bounds = surfaceBoundsOf(grids);
  if (x - 1 < bounds.left + MAP_MARGIN || y - 1 < bounds.top + MAP_MARGIN) return null;
  if (x + 1 > bounds.right - MAP_MARGIN || y + 1 > bounds.bottom - MAP_MARGIN) return null;
  const tiles = [];
  for (let row = y - 1; row <= y + 1; row++) {
    for (let column = x - 1; column <= x + 1; column++) tiles.push(gridIndex(column, row));
  }
  return tiles;
}

/**
 * Tells whether the tiles are all floodplain or all dry (both native rectangle tests refuse a mix).
 * @param {Object} grids city grids
 * @param {number[]} tiles grid indexes
 * @returns {boolean} true when the block is of one kind
 */
function oneGroundKind(grids, tiles) {
  const flooded = tiles.filter((index) => (grids.terrain[index] & TERRAIN_FLOODPLAIN) !== 0).length;
  return flooded === 0 || flooded === tiles.length;
}

/**
 * Status of one end (native EndpointStatus): a lift whose 2 by 2 footprint starts at the north-west tile, else whether
 * the 3 by 3 block around the end is empty.
 * @param {Object} grids city grids
 * @param {Object} state city state with buildings
 * @param {number} x end column
 * @param {number} y end row
 * @returns {number} EndStatus value
 */
function endStatus(grids, state, x, y) {
  if (x >= 1 && y >= 1) {
    const corner = gridIndex(x - 1, y - 1);
    const id = grids.buildingIds[corner];
    if (id !== 0 && state.buildings[id]?.buildingType === BuildingType.WaterLift &&
      [0, 1, MAP_SIDE, MAP_SIDE + 1].every((offset) => grids.buildingIds[corner + offset] === id)) return EndStatus.lift;
  }
  const tiles = blockTiles(grids, x, y);
  if (!tiles || !oneGroundKind(grids, tiles)) return EndStatus.blocked;
  const geometry = surfaceBoundsOf(grids).geometry;
  const objects = nonFloodplainObjects(state);
  const walkers = walkerTileSet(state, state.gridStart ?? 0);
  const free = tiles.every((index) => (grids.terrain[index] & FIT_BLOCKED) === 0 && !walkers.has(index) &&
    !objects.has(index) &&
    !(geometry && gridSizeReachesOutside(geometry, index % MAP_SIDE, Math.floor(index / MAP_SIDE), BLOCK_SIDE)));
  return free ? EndStatus.free : EndStatus.blocked;
}

/**
 * Plans the connection of the water lift drag: the cost of the new lifts and of the shortest canal between them, and
 * the tiles to mark around the ends.
 * @param {Object} grids city grids
 * @param {Object} state city state with buildings
 * @param {number} x1 pressed column
 * @param {number} y1 pressed row
 * @param {number} x2 column under the pointer
 * @param {number} y2 row under the pointer
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{cost: number, marks: number[]}} the preview cost (0 without a connection) and the grid indexes to mark
 */
export function planWaterLiftConnection(grids, state, x1, y1, x2, y2, models) {
  const liftCost = models?.[BuildingType.WaterLift]?.cost ?? 0;
  const ditchCost = models?.[BuildingType.IrrigationDitch]?.cost ?? 0;
  const plan = { cost: 0, marks: [] };
  const distance = Math.max(Math.abs(x1 - x2), Math.abs(y1 - y2));
  const start = distance > 0 ? endStatus(grids, state, x1, y1) : EndStatus.untested;
  const end = endStatus(grids, state, x2, y2);
  if (start === EndStatus.blocked || end === EndStatus.blocked) return plan;
  if (start === EndStatus.free && end === EndStatus.free && distance <= NEAR_DISTANCE) return plan;
  if (distance === 0) {
    plan.cost = liftCost;
    return plan;
  }
  if (!grids.citizenRouting) return plan;
  const walkers = walkerTileSet(state, state.gridStart ?? 0);
  const field = roadDistanceField(grids, state, gridIndex(x1, y1), 1, false);
  if (field === null) return plan;
  for (const [x, y] of [[x1, y1], [x2, y2]]) {
    for (let row = Math.max(0, y - 1); row <= Math.min(MAP_SIDE - 1, y + 1); row++) {
      for (let column = Math.max(0, x - 1); column <= Math.min(MAP_SIDE - 1, x + 1); column++) field[gridIndex(column, row)] = 0;
    }
    const tiles = blockTiles(grids, x, y);
    if (tiles && oneGroundKind(grids, tiles) &&
      tiles.every((index) => (grids.terrain[index] & MARK_BLOCKED) === 0 && !walkers.has(index))) plan.marks.push(...tiles);
  }
  let best = 0;
  for (const [ax, ay] of CANAL_ENDS) {
    for (const [bx, by] of CANAL_ENDS) {
      const walk = walkDistanceField(grids, state, field, x1 + ax, y1 + ay, x2 + bx, y2 + by, RouteWalkMode.count);
      if (walk.ok && (best === 0 || walk.count < best)) best = walk.count;
    }
  }
  if (best === 0) return plan;
  plan.cost = best * ditchCost + (start === EndStatus.free ? liftCost : 0) + (end === EndStatus.free ? liftCost : 0);
  return plan;
}

/**
 * Replaces the construction marks of the map (the footprint bits ConstructionPreview clears and sets).
 * @param {Object} grids city grids with footprints
 * @param {number[]} [marks] grid indexes to mark; none clears the marks
 * @returns {void}
 */
export function setConstructionMarks(grids, marks = []) {
  for (let index = 0; index < grids.footprints.length; index++) grids.footprints[index] &= FOOTPRINT_WITHOUT_MARKS;
  for (const index of marks) grids.footprints[index] |= FOOTPRINT_MARK;
}
