/**
 * Water bridges of the web port, ported from the native short water span probe (MapFindShortWaterSpan,
 * game/map/TerrainUpdatesLive.c), the bridge placement (MapPlaceBridge, game/map/BridgePlacement.c) and the
 * SmallBridge and LargeBridge branch of the construction commit (game/building/ConstructionCommit.c).
 * A bridge spans a channel of water of up to four tiles, starting at the tile under the pointer. Each bridged tile
 * takes the road flag, and its piece byte is written to grids.tileDirection. The bridge costs its length times the
 * model cost, and a span shorter than two tiles, or a large bridge shorter than five, is refused.
 * The bridge pieces are drawn by the city renderer from grids.tileDirection (cityRenderer.js drawBridgePiece, native
 * DrawDetail). A placed bridge builds the water, citizen and noncitizen routing again (native MapPlaceBridge).
 */
import { processConstruction } from "./finance.js";
import { BuildingType } from "./buildMenu.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { buildCitizenRouting, buildNoncitizenRouting } from "./routingGrids.js";
import { buildFloodDepth } from "./floodDepth.js";
import { WalkerDirection } from "./walkers.js";
import { finishConstruction } from "./undoArming.js";
import { postCityWarning } from "./cityWarnings.js";

/** Terrain flag bit of a tree tile (native TerrainFlagTree). */
const TERRAIN_TREE = 1;
/** Terrain flag bit of a water tile (native TerrainFlagWater). */
const TERRAIN_WATER = 4;
/** Terrain flag bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain flag bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Terrain flag bit of a floodplain tile (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Terrain flag bit of a deep water tile (native TerrainFlagDeepWater). */
const TERRAIN_DEEP_WATER = 67108864;
/** Citizen routing classes that stop a span next to them (native marks values 1 and 3, open ground costs). */
const SPAN_BLOCKING_MARKS = [1, 3];
/** Longest water channel a span crosses (native loop of four steps after the start tile). */
const MAX_SPAN_STEPS = 4;
/** Shortest span a small bridge needs. */
const MIN_BRIDGE_LENGTH = 2;
/** Warning of a span the river does not take (native WarningScoutAlongRiverFindSuitableSite). */
const WARNING_SCOUT_ALONG_RIVER = 25;
/** Shortest span a large (ship) bridge needs (native mode 1 guard). */
const MIN_LARGE_BRIDGE_LENGTH = 5;

/** Piece bytes of a low bridge by facing: first, last and inside tiles (native lowFirst, lowLast, lowInside). */
const LOW_FIRST = [4, 1, 6, 3];
const LOW_LAST = [6, 3, 4, 1];
const LOW_INSIDE = [5, 2, 5, 2];
/** Piece bytes of a ship bridge by facing (native shipFirst, shipLast, shipMiddle, shipInside). */
const SHIP_FIRST = [7, 8, 9, 10];
const SHIP_LAST = [9, 10, 7, 8];
const SHIP_MIDDLE = [14, 15, 14, 15];
const SHIP_INSIDE = [11, 12, 11, 12];
/** Piece byte of the ship bridge's second and next-to-last tiles, independent of facing (native 13). */
const SHIP_SEGMENT = 13;

/**
 * Lists the eight neighbour offsets of a grid index in native order (north-west, north, north-east, east, south-east,
 * south, south-west, west), as used by the span probe.
 * @returns {number[]} the eight offsets in grid units
 */
function neighbourOffsets() {
  return [-MAP_SIDE - 1, -MAP_SIDE, -MAP_SIDE + 1, 1, MAP_SIDE + 1, MAP_SIDE, MAP_SIDE - 1, -1];
}

/**
 * Counts the four cardinal neighbours of a tile that carry a terrain mask (native MapCardinalNeighborCount).
 * @param {Uint32Array} terrain terrain flags grid
 * @param {number} index grid index of the tile
 * @param {number} mask terrain flag bit
 * @returns {number} the number of cardinal neighbours with the bit
 */
function cardinalCount(terrain, index, mask) {
  return [index - MAP_SIDE, index + 1, index + MAP_SIDE, index - 1].filter((n) => (terrain[n] & mask) !== 0).length;
}

/**
 * Counts the four diagonal neighbours of a tile that carry a terrain mask (native MapDiagonalNeighborCount).
 * @param {Uint32Array} terrain terrain flags grid
 * @param {number} index grid index of the tile
 * @param {number} mask terrain flag bit
 * @returns {number} the number of diagonal neighbours with the bit
 */
function diagonalCount(terrain, index, mask) {
  return [index - MAP_SIDE + 1, index + MAP_SIDE + 1, index + MAP_SIDE - 1, index - MAP_SIDE - 1]
    .filter((n) => (terrain[n] & mask) !== 0).length;
}

/**
 * Probes the short water span under the pointer tile (native MapFindShortWaterSpan). The start tile must be water
 * with three water cardinal neighbours and no floodplain neighbour; the span runs across the open side, up to four
 * water tiles, and ends on a water tile whose far side is land.
 * @param {Object} grids grid object with terrain and citizenRouting (the routing marks; may be absent)
 * @param {number} x pointer tile column
 * @param {number} y pointer tile row
 * @returns {{direction: number, length: number, end: number, tileStep: number, start: number}} the probe result;
 *   end is the grid index of the last water tile when the span is complete, else 0 (the span is refused)
 */
export function probeWaterSpan(grids, x, y) {
  const span = { direction: WalkerDirection.top, length: 0, end: 0, tileStep: 0, start: 0 };
  const terrain = grids.terrain;
  const marks = grids.citizenRouting ?? null;
  const start = gridIndex(x, y);
  span.start = start;
  if (!(terrain[start] & TERRAIN_WATER) || (terrain[start] & (TERRAIN_BUILDING | TERRAIN_ROAD)) !== 0) return span;
  if (cardinalCount(terrain, start, TERRAIN_WATER) !== 3 || cardinalCount(terrain, start, TERRAIN_FLOODPLAIN) !== 0) return span;
  let step;
  let direction;
  if (!(terrain[start - MAP_SIDE] & TERRAIN_WATER)) { direction = WalkerDirection.bottom; step = MAP_SIDE; }
  else if (!(terrain[start + 1] & TERRAIN_WATER)) { direction = WalkerDirection.left; step = -1; }
  else if (!(terrain[start + MAP_SIDE] & TERRAIN_WATER)) { direction = WalkerDirection.top; step = -MAP_SIDE; }
  else if (!(terrain[start - 1] & TERRAIN_WATER)) { direction = WalkerDirection.right; step = 1; }
  else return span;
  span.direction = direction;
  span.tileStep = step;
  span.length = 1;
  const offsets = neighbourOffsets();
  let tile = start;
  for (let i = 0; i < MAX_SPAN_STEPS; i++) {
    tile += step;
    span.length++;
    const next = terrain[tile + step] ?? 0;
    if (next & TERRAIN_TREE) return span;
    if ((terrain[tile] & (TERRAIN_ROAD | TERRAIN_DEEP_WATER)) === (TERRAIN_ROAD | TERRAIN_DEEP_WATER)) return span;
    if (marks && offsets.some((offset) => SPAN_BLOCKING_MARKS.includes(marks[tile + offset]))) return span;
    if (!(next & TERRAIN_WATER)) {
      span.end = cardinalCount(terrain, tile, TERRAIN_WATER) === 3 && cardinalCount(terrain, tile, TERRAIN_FLOODPLAIN) === 0
        ? tile : 0;
      return span;
    }
    if ((next & (TERRAIN_BUILDING | TERRAIN_ROAD)) !== 0 || diagonalCount(terrain, tile, TERRAIN_WATER) !== 4) return span;
  }
  return span;
}

/**
 * Picks the piece byte of one bridged tile (native BridgePiece). Only the cardinal facings 0, 2, 4 and 6 write a
 * byte; a ship bridge writes the segment piece on its second and next-to-last tiles whatever the facing.
 * @param {number} direction facing of the span, 0 to 7
 * @param {number} mode 0 for a low bridge, 1 for a ship bridge
 * @param {number} index position of the tile along the span
 * @param {number} count number of tiles in the span
 * @param {number} middle index of the middle tile of a ship bridge
 * @returns {number | null} the piece byte, or null when the tile keeps its old byte
 */
function bridgePiece(direction, mode, index, count, middle) {
  let pieces;
  if (mode === 0) {
    pieces = index === count - 1 ? LOW_LAST : index === 0 ? LOW_FIRST : LOW_INSIDE;
  } else {
    if (index === count - 2 || index === 1) return SHIP_SEGMENT;
    if (index === count - 1) pieces = SHIP_LAST;
    else if (index === 0) pieces = SHIP_FIRST;
    else if (index === middle) pieces = SHIP_MIDDLE;
    else pieces = SHIP_INSIDE;
  }
  if (direction > 6 || (direction & 1) !== 0) return null;
  return pieces[direction >> 1];
}

/**
 * Places a bridge over a probed span (native MapPlaceBridge): each tile takes the road flag and its piece byte, and
 * the span is refused (its length set to 0) when it is unavailable, too short, or a ship bridge is under five tiles.
 * @param {Object} grids grid object with terrain; the piece bytes go to grids.tileDirection
 * @param {{direction: number, length: number, end: number, tileStep: number}} span probe result of probeWaterSpan
 * @param {number} x pointer tile column
 * @param {number} y pointer tile row
 * @param {number} mode 0 for a small bridge, 1 for a large bridge
 * @param {number} orientation map orientation (native mapOrientation), subtracted from the facing
 * @returns {number} the number of bridged tiles; 0 when the bridge is refused
 */
export function placeBridgeSpan(grids, span, x, y, mode, orientation = 0) {
  if (span.end === 0 || span.length <= 1) { span.length = 0; return 0; }
  if (mode === 1 && span.length < MIN_LARGE_BRIDGE_LENGTH) { span.length = 0; return 0; }
  const count = span.length;
  let direction = span.direction - orientation;
  if (direction < 0) direction += 8;
  span.direction = direction;
  let middle = 8;
  if (mode === 1) {
    if (count === 9 || count === 10) middle = 4;
    else if (count === 11 || count === 12) middle = 5;
    else if (count === 13 || count === 14) middle = 6;
    else if (count === 15 || count === 16) middle = 7;
  }
  grids.tileDirection ??= new Uint8Array(grids.terrain.length);
  let tile = gridIndex(x, y);
  for (let index = 0; index < count; index++) {
    grids.terrain[tile] = (grids.terrain[tile] | TERRAIN_ROAD) >>> 0;
    const piece = bridgePiece(direction, mode, index, count, middle);
    if (piece !== null) grids.tileDirection[tile] = piece;
    tile += span.tileStep;
  }
  return count;
}

/**
 * Lists the tiles a bridge would cross from the pointer tile, with their validity, and its cost; used by the drag
 * preview of a bridge (the ghost of the native GhostBridgeProbe).
 * @param {Object} grids grid object with terrain and citizenRouting
 * @param {number} type BuildingType.SmallBridge or BuildingType.LargeBridge
 * @param {number} x pointer tile column
 * @param {number} y pointer tile row
 * @param {Object | null} models building models by BuildingType
 * @returns {{anchors: Array<{x: number, y: number, valid: boolean}>, cells: Array<{x: number, y: number, valid: boolean}>, cost: number, routed: boolean}}
 *   the preview; every tile is valid together when the span is accepted, and the cost is length times the model cost
 */
export function bridgePreview(grids, type, x, y, models) {
  const span = probeWaterSpan(grids, x, y);
  const mode = type === BuildingType.LargeBridge ? 1 : 0;
  const accepted = span.end !== 0 && span.length > 1 && !(mode === 1 && span.length < MIN_LARGE_BRIDGE_LENGTH);
  const cells = [];
  for (let i = 0, tile = span.start; i < span.length && span.tileStep !== 0; i++, tile += span.tileStep) {
    cells.push({ x: tile % MAP_SIDE, y: Math.floor(tile / MAP_SIDE), valid: accepted });
  }
  const unit = models?.[type]?.cost ?? 0;
  const cost = accepted ? span.length * unit : 0;
  return { anchors: cells.filter((cell) => cell.valid), cells, cost, routed: accepted };
}

/**
 * Builds a bridge at the pointer tile (the SmallBridge and LargeBridge branch of the construction commit): probes the
 * span, places it when accepted and charges its length times the model cost to the treasury. A refused span costs
 * nothing and posts the warning to scout along the river.
 * @param {Object} grids grid object with terrain and citizenRouting
 * @param {Object} state city state with city.treasury and optional onEvent and grids
 * @param {number} type BuildingType.SmallBridge or BuildingType.LargeBridge
 * @param {number} x pointer tile column
 * @param {number} y pointer tile row
 * @param {Object | null} models building models by BuildingType
 * @returns {{placed: boolean, length: number, cost: number}} whether the bridge stands, its tile count and the charge
 */
export function placeWaterBridge(grids, state, type, x, y, models) {
  const span = probeWaterSpan(grids, x, y);
  const mode = type === BuildingType.LargeBridge ? 1 : 0;
  const count = placeBridgeSpan(grids, span, x, y, mode, grids.orientation ?? 0);
  if (count < MIN_BRIDGE_LENGTH) {
    postCityWarning(state, WARNING_SCOUT_ALONG_RIVER);
    return { placed: false, length: span.length, cost: 0 };
  }
  const unit = models?.[type]?.cost ?? 0;
  const cost = count * unit;
  if (state.grids?.floodDepth) buildFloodDepth(state);
  if (state.grids?.citizenRouting) buildCitizenRouting(state);
  if (state.grids?.noncitizenRouting) buildNoncitizenRouting(state);
  processConstruction(state, cost);
  // Native GameUndoFinishBuild after the commit: the bridge can be undone for 500 ticks.
  finishConstruction(state, cost);
  return { placed: true, length: count, cost };
}
