/**
 * Landing of the legion from a transport ship: the farthest land on the line from the landing order to the ship
 * (native UnitLandFarthestOnLine, game/ui/UnitCommandUi.c, with the x87 line helpers of game/military/NativeOrders.c)
 * and the nearest free land tile for the landing (native MapFindNearestFreeLandTile, game/map/TerrainQueries.c).
 *
 * Both functions read the city grids in the map frame: the tile of map column x and row y is y * MAP_SIDE + x, the
 * same index as shipRouting.js uses. The land-line slopes are computed in double precision; the native keeps 80-bit
 * extended values, so a rounding edge may differ in rare cases. The native "maximum" slope sentinel is kept as the
 * float maximum so that the vertical and horizontal lines take the same branches as the native code.
 *
 * Provides the landing hooks of state.shipHooks: landFarthestOnLine(state, fromX, fromY, toX, toY) and
 * nearestFreeLand(state, x, y). Both return {x, y}. Not ported: legionMoveTo (FormationLegionMoveToNative needs the
 * citizen route search of the legion, which is not in the web port yet).
 */
import { MAP_SIDE } from "../render/cityGeometry.js";
import { mapGridGeometry } from "./mapGeometry.js";

/** Terrain flags read by the landing line (TerrainFlags.h, decimal values). */
const FLAG_WATER = 4;
const FLAG_ROAD = 64;

/** Index steps of the eight neighbours in the flat grid (the native deltas, wrapping across rows as the native does). */
const LINE_NEIGHBOURS = Object.freeze([-228, 228, 1, -1, -227, -229, 229, 227]);

/** Float maximum: the native sentinel for a vertical or horizontal line slope (losMaxBits as a value). */
const LINE_MAX = 3.4028234663852886e38;

/** Routing values from this limit up are not land classes; a free tile also needs bit 1 clear (native FreeLandTile). */
const ROUTING_KIND_LIMIT = 5;

/**
 * Reads a terrain flag byte of the flat grid; a tile outside the array reads as no flags.
 * @param {ArrayLike<number>} terrain terrain flags of the city grid
 * @param {number} index flat grid index
 * @returns {number} the flags, 0 outside the array
 */
function flagsAt(terrain, index) {
  return index >= 0 && index < terrain.length ? terrain[index] : 0;
}

/**
 * Tells whether a tile can carry a landing line point: a road is land, water is not, and a tile next to water is not
 * (native LandClear).
 * @param {ArrayLike<number>} terrain terrain flags of the city grid
 * @param {number} index flat grid index of the tile
 * @returns {boolean} true when the tile is a clear landing point
 */
function landClear(terrain, index) {
  const flags = flagsAt(terrain, index);
  if ((flags & FLAG_ROAD) !== 0) return true;
  if ((flags & FLAG_WATER) !== 0) return false;
  for (const delta of LINE_NEIGHBOURS) {
    if ((flagsAt(terrain, index + delta) & FLAG_WATER) !== 0) return false;
  }
  return true;
}

/**
 * Slope and inverse slope of a line in the native form: a vertical line has a slope of the maximum, a horizontal line
 * an inverse of the maximum, and otherwise the slope is dy / dx with its inverse dx / dy (native OrderLineSlopes80).
 * @param {number} deltaX horizontal extent of the line
 * @param {number} deltaY vertical extent of the line
 * @returns {{slope: number, inverse: number}} the slope and its inverse
 */
function lineSlopes(deltaX, deltaY) {
  if (deltaX === 0) return { slope: LINE_MAX, inverse: 0 };
  if (deltaY === 0) return { slope: 0, inverse: LINE_MAX };
  const slope = deltaY / deltaX;
  return { slope, inverse: 1 / slope };
}

/**
 * Sign of a number as the native Sign: -1, 0 or 1.
 * @param {number} value the number
 * @returns {number} the sign
 */
function sign(value) {
  if (value < 0) return -1;
  return value > 0 ? 1 : 0;
}

/**
 * Chooses the water-adjacent step of a landing point that sits on the origin tile (the tail of native
 * UnitLandFarthestOnLine): the first neighbour, in the native order, that is not water moves the point there.
 * @param {ArrayLike<number>} terrain terrain flags of the city grid
 * @param {number} row flat index of the origin tile
 * @param {number} x landing column of the origin
 * @param {number} y landing row of the origin
 * @returns {{x: number, y: number}} the adjusted point
 */
function adjustOrigin(terrain, row, x, y) {
  const landOff = (delta) => (flagsAt(terrain, row + delta) & FLAG_WATER) === 0;
  if (landOff(-MAP_SIDE)) return { x, y: y - 1 };
  if (landOff(-227)) return { x: x + 1, y: y - 1 };
  if (landOff(MAP_SIDE)) return { x, y: y + 1 };
  if (landOff(-229)) return { x: x - 1, y: y - 1 };
  if (landOff(1)) return { x: x + 1, y };
  if (landOff(229)) return { x: x + 1, y: y + 1 };
  if (landOff(-1)) return { x: x - 1, y };
  if (landOff(227)) return { x: x - 1, y: y + 1 };
  return { x, y };
}

/**
 * The farthest clear land point on the line from a landing order to a point (native UnitLandFarthestOnLine). The line
 * is walked one row and one column at a time; the candidate with the largest squared distance from the start wins,
 * and a point on the origin tile moves to a neighbouring land tile.
 * @param {Object} state city state with grids.terrain
 * @param {number} x landing column (line start)
 * @param {number} y landing row (line start)
 * @param {number} targetX column of the line end (the ship)
 * @param {number} targetY row of the line end (the ship)
 * @returns {{x: number, y: number}} the landing point; the start itself when the line has no land
 */
export function landFarthestOnLine(state, x, y, targetX, targetY) {
  const terrain = state.grids?.terrain;
  if (!terrain) return { x, y };
  if (x === targetX && y === targetY) return { x, y };
  const deltaX = targetX - x;
  const deltaY = targetY - y;
  const stepX = sign(deltaX);
  const stepY = sign(deltaY);
  const nx = Math.abs(deltaX);
  const ny = Math.abs(deltaY);
  const { slope, inverse } = lineSlopes(deltaX, deltaY);
  let best = 0;
  let bestX = x;
  let bestY = y;
  const origin = state.grids.mapOrigin ?? 0;
  let row = origin + y * MAP_SIDE;
  let working = y;
  for (let remaining = 0; remaining < ny; remaining += 1) {
    if (inverse !== LINE_MAX) {
      working += stepY;
      row += stepY * MAP_SIDE;
      const candidate = Math.trunc(x + (working - y) * inverse);
      if (landClear(terrain, row + candidate)) {
        const metric = (candidate - x) ** 2 + (working - y) ** 2;
        if (metric >= best) {
          best = metric;
          bestX = candidate;
          bestY = working;
        }
      }
    }
  }
  working = x;
  for (let remaining = 0; remaining < nx; remaining += 1) {
    if (slope !== LINE_MAX) {
      working += stepX;
      const candidate = Math.trunc(y + (working - x) * slope);
      if (landClear(terrain, origin + candidate * MAP_SIDE + working)) {
        const metric = (working - x) ** 2 + (candidate - y) ** 2;
        if (metric >= best) {
          best = metric;
          bestX = working;
          bestY = candidate;
        }
      }
    }
  }
  if (bestX !== x || bestY !== y) return { x: bestX, y: bestY };
  return adjustOrigin(terrain, origin + y * MAP_SIDE + x, x, y);
}

/**
 * Tells whether a tile of the land routing grid is a free landing tile (native FreeLandTile): a passable routing class
 * without a building.
 * @param {ArrayLike<number>} routing citizen routing grid (signed bytes)
 * @param {ArrayLike<number>|undefined} buildingIds building id per tile
 * @param {number} index flat grid index
 * @returns {boolean} true when the tile is free land
 */
function freeLandTile(routing, buildingIds, index) {
  const kind = index >= 0 && index < routing.length ? routing[index] : -1;
  return kind >= 0 && kind < ROUTING_KIND_LIMIT && (kind & 1) === 0 && (buildingIds?.[index] ?? 0) === 0;
}

/**
 * The nearest free land tile to a point (native MapFindNearestFreeLandTile). The point itself is tried first; then the
 * diamond of the map is searched ring by ring, each ring in the native edge order (top, bottom, left, right). The
 * landing grids are the citizen routing grid and the building ids of the city.
 * @param {Object} state city state with grids.citizenRouting, grids.buildingIds and the map size
 * @param {number} x column of the point
 * @param {number} y row of the point
 * @returns {{x: number, y: number}} the free tile, or the point itself when no tile is free or no grid exists
 */
export function nearestFreeLand(state, x, y) {
  const routing = state.grids?.citizenRouting;
  if (!routing) return { x, y };
  const buildingIds = state.grids.buildingIds;
  if (freeLandTile(routing, buildingIds, (state.grids.mapOrigin ?? 0) + y * MAP_SIDE + x)) return { x, y };
  const geometry = mapGridGeometry(state.mapWidth ?? MAP_SIDE, state.mapHeight ?? MAP_SIDE);
  const { xMin, yMin, xMax, yMax } = geometry;
  for (let radius = 1; radius <= MAP_SIDE - 1; radius += 1) {
    const rawLeft = x - radius + xMin;
    const rawRight = x + radius + xMin;
    const rawTop = y - radius + yMin;
    const rawBottom = y + radius + yMin;
    const left = Math.max(rawLeft, xMin);
    const right = Math.min(rawRight, xMax);
    const top = Math.max(rawTop, yMin);
    const bottom = Math.min(rawBottom, yMax);
    if (rawTop >= yMin && left <= right) {
      for (let cx = left; cx <= right; cx += 1) {
        if (freeLandTile(routing, buildingIds, cx + top * MAP_SIDE)) return { x: cx - xMin, y: top - yMin };
      }
    }
    if (rawBottom <= yMax && left <= right) {
      for (let cx = left; cx <= right; cx += 1) {
        if (freeLandTile(routing, buildingIds, cx + bottom * MAP_SIDE)) return { x: cx - xMin, y: bottom - yMin };
      }
    }
    if (rawLeft >= xMin && top <= bottom) {
      for (let cy = top; cy <= bottom; cy += 1) {
        if (freeLandTile(routing, buildingIds, left + cy * MAP_SIDE)) return { x: left - xMin, y: cy - yMin };
      }
    }
    if (rawRight <= xMax && top <= bottom) {
      for (let cy = top; cy <= bottom; cy += 1) {
        if (freeLandTile(routing, buildingIds, right + cy * MAP_SIDE)) return { x: right - xMin, y: cy - yMin };
      }
    }
  }
  return { x, y };
}
