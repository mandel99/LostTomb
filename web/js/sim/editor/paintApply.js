/**
 * The paint of the map editor (native EditorPaintApplyLive): one application of the current tool at the pointer tile.
 */
import { EditorTool } from "../buildMenu.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { animalTerrainAllowed, scenarioClimate } from "../animalTerrain.js";
import { clearOwnedTiles, clearedSurfaceOf } from "../buildingTiles.js";
import { freeRecord } from "../lifecycle.js";
import { releaseRiverBoats } from "../mapStartWalkers.js";
import { gridSizeReachesOutside, mapGridGeometry } from "../mapGeometry.js";
import {
  extendFloodplain, geometryOf, rebuildFertility, removeBlockedFloodplain, trimFloodplainSpurs,
} from "../waterRevalidation.js";
import { BRUSH_OFFSETS, BRUSH_TILES, EditorAction } from "./editorIds.js";
import { setMapPoint, syncEntryPoints } from "./editorState.js";
import { FLOODPLAIN_OBSTACLE, NOT_CLEAR, Terrain } from "./terrainFlags.js";
import { refreshBrushRegion, refreshPaintedRegion } from "./terrainRefresh.js";
import { paintTile } from "./terrainTiles.js";

/** Distance to the map edge within which entry, exit, river and invasion points must stand. */
export const EDGE_DISTANCE = 4;
/** Last invasion point on land; the later ones are sea landings. */
export const LAST_LAND_INVASION = 8;
/** Water, floodplain or marsh: a change of these asks for new fertility. */
const WET_GROUND = Terrain.Water | Terrain.Floodplain | Terrain.Marshland;
/** Radius of the fertility a water change reaches, by climate (humid, normal, desert). */
const FERTILITY_REACH = Object.freeze([47, 17, 9]);
/** Smallest radius redrawn around a stroke; each larger brush adds a tile. */
const BRUSH_REACH = 2;
/** Neighbours of a tile on its four sides and all around. */
const SIDES = Object.freeze([-MAP_SIDE, 1, MAP_SIDE, -1]);
const AROUND = Object.freeze([-MAP_SIDE, -MAP_SIDE + 1, 1, MAP_SIDE + 1, MAP_SIDE, MAP_SIDE - 1, -1, -MAP_SIDE - 1]);

/**
 * Whether a tile lies within a few tiles of the map edge (native MapGridSizeReachesOutside with size 4).
 * @param {Object} state city state with the map size
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true near the edge
 */
export function nearMapEdge(state, x, y) {
  const geometry = mapGridGeometry(state.mapWidth, state.mapHeight);
  return gridSizeReachesOutside(geometry, geometry.xMin + x, geometry.yMin + y, EDGE_DISTANCE);
}

/**
 * Whether water lies on all four sides of a tile (native MapWaterCornerAt).
 * @param {Uint32Array} terrain terrain grid
 * @param {number} tile grid index
 * @returns {boolean} true in open water
 */
export function waterOnAllSides(terrain, tile) {
  return SIDES.every((step) => (terrain[tile + step] & Terrain.Water) !== 0);
}

/**
 * Whether a tile is deep water beside water that is not deep (native EditorTileDeepWaterEdge).
 * @param {Uint32Array} terrain terrain grid
 * @param {number} tile grid index
 * @returns {boolean} true at the edge of deep water
 */
export function deepWaterEdge(terrain, tile) {
  if ((terrain[tile] & Terrain.Water) === 0 || (terrain[tile] & Terrain.DeepWater) === 0) return false;
  return AROUND.some((step) => (terrain[tile + step] & Terrain.DeepWater) === 0);
}

/**
 * Point list and slot that a point tool sets, or null for a brush.
 * @param {Object} cells editor tool cells
 * @param {number} tool construction tool
 * @returns {{list: string, index: number}|null} the slot
 */
function pointSlot(cells, tool) {
  switch (tool) {
    case EditorTool.EarthquakePoint: return { list: "earthquake", index: 0 };
    case EditorTool.EntryPoint: return { list: "landEntry", index: 0 };
    case EditorTool.ExitPoint: return { list: "landExit", index: 0 };
    case EditorTool.InvasionPoint: return { list: "invasion", index: cells.invasionPoint - 1 };
    case EditorTool.FishingPoint: return { list: "fishing", index: cells.fishingPoint - 1 };
    case EditorTool.HerdPoint: return { list: "predators", index: cells.animalPoint - 1 };
    case EditorTool.PredatorPoint: return { list: "prey", index: cells.animalPoint - 1 };
    case EditorTool.LandingPoint: return { list: "landing", index: cells.landingPoint - 1 };
    case EditorTool.RiverEntry: return { list: "riverEntry", index: 0 };
    case EditorTool.RiverExit: return { list: "riverExit", index: 0 };
    default: return null;
  }
}

/**
 * Whether a point tool may set its point on a tile.
 * @param {Object} state city state of the editor
 * @param {Object} cells editor tool cells
 * @param {number} tool construction tool
 * @param {number} x map column
 * @param {number} y map row
 * @returns {boolean} true when the point is set there
 */
export function pointAllowed(state, cells, tool, x, y) {
  const { terrain } = state.grids;
  const tile = geometryOf(state).origin + y * MAP_SIDE + x;
  const blocked = terrain[tile] & NOT_CLEAR & ~Terrain.Road;
  const onWater = (blocked & Terrain.Water) !== 0;
  switch (tool) {
    case EditorTool.EarthquakePoint: return blocked === 0;
    case EditorTool.EntryPoint: case EditorTool.ExitPoint: return blocked === 0 && nearMapEdge(state, x, y);
    case EditorTool.InvasionPoint:
      return (cells.invasionPoint <= LAST_LAND_INVASION ? blocked === 0 : onWater) && nearMapEdge(state, x, y);
    case EditorTool.FishingPoint: return onWater;
    case EditorTool.HerdPoint: return animalTerrainAllowed(state, terrain[tile], 0);
    case EditorTool.PredatorPoint: return animalTerrainAllowed(state, terrain[tile], 1);
    case EditorTool.LandingPoint: return onWater && deepWaterEdge(terrain, tile);
    case EditorTool.RiverEntry: case EditorTool.RiverExit: return nearMapEdge(state, x, y) && waterOnAllSides(terrain, tile);
    default: return false;
  }
}

/**
 * Applies the current tool at a map tile. A point tool sets its point; a brush paints its tiles, settles the floodplain
 * around them and redraws the region. When water, floodplain or marsh changed the region is redrawn only with Ctrl held:
 * otherwise the change waits for the map refresh, as in the original.
 * @param {Object} state city state of the editor
 * @param {Object} cells editor tool cells
 * @param {number} tool construction tool
 * @param {number} x map column
 * @param {number} y map row
 * @param {boolean} [immediate] whether Ctrl is held
 * @returns {boolean} true when a point was set or tiles were painted
 */
export function applyEditorTool(state, cells, tool, x, y, immediate = false) {
  const slot = pointSlot(cells, tool);
  if (slot) {
    if (!pointAllowed(state, cells, tool, x, y)) return false;
    setMapPoint(state.scenarioMetadata, slot.list, slot.index, x, y);
    syncEntryPoints(state);
    // The boats of the river start at the new entry, without a picture while the map's river carries no traffic.
    if (tool === EditorTool.RiverEntry) releaseRiverBoats(state, x, y);
    return true;
  }
  const { grids } = state;
  const { terrain } = grids;
  const regions = [];
  const map = { ...geometryOf(state), changed: (column, row, radius) => regions.push({ column, row, radius }) };
  const single = cells.category === EditorAction.Road || tool === EditorTool.AccessRamp;
  const count = single ? 1 : BRUSH_TILES[cells.brushSize] ?? BRUSH_TILES.at(-1);
  let changed = false;
  for (const [dx, dy] of BRUSH_OFFSETS.slice(0, count)) {
    const column = x + dx;
    const row = y + dy;
    if (column < 0 || column >= map.width || row < 0 || row >= map.height) continue;
    const tile = map.origin + row * MAP_SIDE + column;
    removeBuildingAt(state, tile, column, row);
    const before = terrain[tile];
    paintTile(grids, cells, tool, tile);
    const after = terrain[tile];
    if ((after & Terrain.Floodplain) !== 0) changed = extendFloodplain(terrain, map, column, row) || changed;
    else if ((after & FLOODPLAIN_OBSTACLE) !== 0) changed = removeBlockedFloodplain(terrain, map, column, row) || changed;
    else if ((after & Terrain.Water) === 0) changed = trimFloodplainSpurs(terrain, map, column, row) || changed;
    if (((before ^ terrain[tile]) & WET_GROUND) !== 0) changed = true;
  }
  redrawSettledFloodplain(state, regions);
  if (changed) {
    if (!immediate) {
      cells.revalidationPending = true;
      return true;
    }
    const reach = FERTILITY_REACH[scenarioClimate(state)] ?? FERTILITY_REACH[1];
    const area = { left: x - reach, top: y - reach, right: x + reach, bottom: y + reach };
    grids.fertility ??= new Uint8Array(terrain.length);
    rebuildFertility(state, area.left, area.top, area.right, area.bottom);
    refreshPaintedRegion(state, area);
    return true;
  }
  const reach = cells.category === EditorAction.Road ? 1 : BRUSH_REACH + Math.min(Math.max(cells.brushSize, 0), 4);
  refreshBrushRegion(state, tool, { left: x - reach, top: y - reach, right: x + reach, bottom: y + reach });
  return true;
}

/**
 * Removes the building on a painted tile (native MapClearBuildingTiles and BuildingDelete).
 * @param {Object} state city state of the editor
 * @param {number} tile grid index
 * @param {number} x map column
 * @param {number} y map row
 * @returns {void}
 */
function removeBuildingAt(state, tile, x, y) {
  const id = state.grids.buildingIds[tile];
  if (id === 0 || !state.buildings?.[id]) return;
  const ground = clearedSurfaceOf(state, state.evolveContext?.imageContext ?? null);
  clearOwnedTiles(state.grids, id, state.buildings[id], ground, state.gridStart, { x, y });
  freeRecord(state, id);
}

/**
 * Redraws the ground where the floodplain grew or shrank. The native functions redraw a small region after each changed
 * tile; the result is the same when the rectangle around all of them is drawn once.
 * @param {Object} state city state of the editor
 * @param {Array<{column: number, row: number, radius: number}>} regions the changed regions in map tiles
 * @returns {void}
 */
function redrawSettledFloodplain(state, regions) {
  if (regions.length === 0) return;
  const area = { left: Infinity, top: Infinity, right: -Infinity, bottom: -Infinity };
  for (const { column, row, radius } of regions) {
    area.left = Math.min(area.left, column - radius);
    area.top = Math.min(area.top, row - radius);
    area.right = Math.max(area.right, column + radius);
    area.bottom = Math.max(area.bottom, row + radius);
  }
  refreshPaintedRegion(state, area);
}
