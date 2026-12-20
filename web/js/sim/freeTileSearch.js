/**
 * Nearest free tile search of the ships and the floods (native MapWaterFindFreeTile, game/map/TerrainQueries.c, with
 * SelectFreeWaterTile and WaterTileIsFree). The start tile is tried first; then the diamond of the map is searched ring
 * by ring, each ring in the native edge order (top, bottom, left, right). A tile is free when the caller's test accepts
 * it and no walker stands on it (the native walkerIds grid). Coordinates are map coordinates; the grid index of a tile
 * is y * MAP_SIDE + x (gridIndex in render/cityGeometry.js).
 */
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { mapGridGeometry } from "./mapGeometry.js";

/**
 * Lists the grid indices where a walker stands (the native walkerIds grid of the search).
 * @param {Object} state city state with walkers (records with x and y)
 * @returns {Set<number>} the occupied grid indices
 */
export function walkerTileSet(state) {
  const occupied = new Set();
  const walkers = state.walkers ?? [];
  for (let id = 1; id < walkers.length; id += 1) {
    const walker = walkers[id];
    if (walker) occupied.add(gridIndex(walker.x, walker.y));
  }
  return occupied;
}

/**
 * Finds the nearest free tile to a point (native MapWaterFindFreeTile). The point is returned when it is free; otherwise
 * the first free tile of the rings around it, or the point itself when no tile is free.
 * @param {Object} state city state with walkers and the map size (mapWidth, mapHeight)
 * @param {number} x column of the point
 * @param {number} y row of the point
 * @param {(tx: number, ty: number) => boolean} isFree the terrain test of a tile (the caller's free rule)
 * @returns {{x: number, y: number}} the free tile
 */
export function findFreeTile(state, x, y, isFree) {
  const occupied = walkerTileSet(state);
  const free = (tx, ty) => isFree(tx, ty) && !occupied.has(gridIndex(tx, ty));
  if (free(x, y)) return { x, y };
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
        if (free(cx, top)) return { x: cx, y: top };
      }
    }
    if (rawBottom <= yMax && left <= right) {
      for (let cx = left; cx <= right; cx += 1) {
        if (free(cx, bottom)) return { x: cx, y: bottom };
      }
    }
    if (rawLeft >= xMin && top <= bottom) {
      for (let cy = top; cy <= bottom; cy += 1) {
        if (free(left, cy)) return { x: left, y: cy };
      }
    }
    if (rawRight <= xMax && top <= bottom) {
      for (let cy = top; cy <= bottom; cy += 1) {
        if (free(right, cy)) return { x: right, y: cy };
      }
    }
  }
  return { x, y };
}
