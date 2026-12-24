/**
 * Preview of the editor's point tools and of the native settlement under the pointer (native CityBuildingGhost.c in the map
 * editor). The ground brushes and the road show none. The access ramp has no button in the editor, so its preview
 * (EditorToolGhost.c) cannot appear.
 */
import { MAP_SIDE, gridIndex, mapTileOfGrid } from "../../render/cityGeometry.js";
import { drawMaskDiamond } from "../../render/constructionGhost.js";
import { PIXEL_OFFSETS, sphinxGhostTile } from "../../render/sphinxGhost.js";
import { BuildingType, EditorTool } from "../../sim/buildMenu.js";
import { animalTerrainAllowed } from "../../sim/animalTerrain.js";
import { areaExists } from "../../sim/constructionRequirements.js";
import { BUILDING_ON_FLOODPLAIN, CREDIT_LIMIT } from "../../sim/construction.js";
import { areaHasEntryPoint } from "../../sim/entryPoints.js";
import { inactiveFloodTiles } from "../../sim/farmTypes.js";
import { ensureTileChain } from "../../sim/tileChain.js";
import { LAST_LAND_INVASION, deepWaterEdge, nearMapEdge, waterOnAllSides } from "../../sim/editor/paintApply.js";
import { NOT_CLEAR, Terrain } from "../../sim/editor/terrainFlags.js";

/** Tint of a picture on a valid site (RGB565 mask of the native ghost) and the picture corner from the tile centre. */
const VALID_TINT = 8163;
const CORNER_X = 30;
const CORNER_Y = 15;
/** Pictures of the native settlement: image group and offset, and the footprint size. */
const NATIVE_PICTURES = Object.freeze({
  [BuildingType.NativeHut]: { group: 452, offset: 0, size: 1 }, [BuildingType.NativeMeeting]: { group: 452, offset: 2, size: 2 },
  [BuildingType.NativeCrops]: { group: 325, offset: 0, size: 1 },
});
/** Tools that place a map point. */
const POINT_TOOLS = new Set([
  EditorTool.InvasionPoint, EditorTool.FishingPoint, EditorTool.HerdPoint, EditorTool.EntryPoint, EditorTool.ExitPoint,
  EditorTool.EarthquakePoint, EditorTool.RiverEntry, EditorTool.RiverExit, EditorTool.PredatorPoint, EditorTool.LandingPoint,
]);
/** Point tools that a road does not block, tools near the map edge, and tools that test no blocked ground. */
const ON_ROAD = new Set([EditorTool.EntryPoint, EditorTool.ExitPoint, EditorTool.EarthquakePoint, EditorTool.InvasionPoint]);
const AT_EDGE = new Set([EditorTool.InvasionPoint, EditorTool.EntryPoint, EditorTool.ExitPoint, EditorTool.RiverEntry, EditorTool.RiverExit]);
const RIVER_TOOLS = new Set([EditorTool.RiverEntry, EditorTool.RiverExit]);
const ANY_GROUND = new Set([EditorTool.FishingPoint, EditorTool.PredatorPoint, EditorTool.HerdPoint, EditorTool.LandingPoint, ...RIVER_TOOLS]);

/**
 * Whether a tool shows a preview.
 * @param {number|null} tool construction tool
 * @returns {boolean} true for the point tools and the native settlement
 */
export function hasEditorGhost(tool) {
  return POINT_TOOLS.has(tool) || NATIVE_PICTURES[tool] !== undefined;
}

/**
 * Footprint corner from the pointer tile: the pointer holds the corner that faces the view.
 * @param {{x: number, y: number}} tile pointer tile (grid coordinates)
 * @param {number} size footprint size
 * @param {number} view view orientation in quarter turns
 * @returns {{x: number, y: number}} the top-left tile
 */
function cornerOf(tile, size, view) {
  const back = size - 1;
  return { x: tile.x - (view === 1 || view === 2 ? back : 0), y: tile.y - (view === 2 || view === 3 ? back : 0) };
}

/**
 * Whether the rules of a point tool refuse the pointer tile.
 * @param {Object} state city state of the editor
 * @param {Object} cells editor tool cells
 * @param {number} tool construction tool
 * @param {{x: number, y: number}} map map tile
 * @param {number} index grid index of the tile
 * @returns {boolean} true when refused
 */
function pointRefused(state, cells, tool, map, index) {
  const { terrain } = state.grids;
  if (AT_EDGE.has(tool) && !nearMapEdge(state, map.x, map.y)) return true;
  const water = (terrain[index] & Terrain.Water) !== 0;
  if (tool === EditorTool.InvasionPoint) return cells.invasionPoint > LAST_LAND_INVASION && !water;
  if (RIVER_TOOLS.has(tool)) return !waterOnAllSides(terrain, index);
  if (tool === EditorTool.FishingPoint) return !water;
  if (tool === EditorTool.HerdPoint) return !animalTerrainAllowed(state, terrain[index], 0);
  if (tool === EditorTool.PredatorPoint) return !animalTerrainAllowed(state, terrain[index], 1);
  return tool === EditorTool.LandingPoint && !deepWaterEdge(terrain, index);
}

/**
 * Judges the site of a tool.
 * @param {Object} state city state of the editor
 * @param {Object} cells editor tool cells
 * @param {number} tool construction tool
 * @param {{x: number, y: number}} tile pointer tile (grid coordinates)
 * @param {number} view view orientation in quarter turns
 * @returns {{fits: boolean, tiles: boolean[]}} whether the site fits, and per footprint tile whether its mask is green
 */
export function editorGhostSite(state, cells, tool, tile, view) {
  const { terrain } = state.grids;
  const size = NATIVE_PICTURES[tool]?.size ?? 1;
  const gridStart = state.gridStart ?? 0;
  const corner = cornerOf(tile, size, view);
  const map = mapTileOfGrid(tile.x, tile.y, gridStart);
  const first = mapTileOfGrid(corner.x, corner.y, gridStart);
  let refused = areaExists(state.grids, corner.x, corner.y, size, 1, Terrain.OutsideMap)
    || pointRefused(state, cells, tool, map, gridIndex(tile.x, tile.y)) || (state.city?.treasury ?? 0) <= CREDIT_LIMIT;
  if (tool !== EditorTool.InvasionPoint && tool !== EditorTool.FishingPoint
    && areaHasEntryPoint(state.scenarioEntries, first.x, first.y, first.x + size - 1, first.y + size - 1)) refused = true;
  const flooded = inactiveFloodTiles(state);
  const walkers = ensureTileChain(state)?.gridHeads ?? null;
  const onFloodplain = BUILDING_ON_FLOODPLAIN.has(tool);
  const seaInvasion = tool === EditorTool.InvasionPoint && cells.invasionPoint > LAST_LAND_INVASION;
  const footprint = Array.from({ length: size * size }, (_, i) => {
    const offset = sphinxGhostTile(view, i);
    return gridIndex(tile.x + offset.dx, tile.y + offset.dy);
  });
  if (footprint.some((index) => flooded.has(index))) refused = true;
  let blocked = refused;
  let seenFlood = false;
  let seenDry = false;
  const tiles = footprint.map((index) => {
    const flags = terrain[index] ?? 0;
    const wet = (flags & Terrain.Floodplain) !== 0;
    if (wet ? seenDry || !onFloodplain : seenFlood) blocked = true;
    if (wet) seenFlood = true;
    else seenDry = true;
    const taken = flags & NOT_CLEAR & (ON_ROAD.has(tool) ? ~Terrain.Road : -1);
    const walker = (walkers?.[index] ?? 0) !== 0;
    if ((taken !== 0 && !ANY_GROUND.has(tool) && !seaInvasion) || walker) blocked = true;
    return !refused && taken === 0 && !walker && (!wet || onFloodplain);
  });
  return { fits: !blocked, tiles };
}

/**
 * Draws the preview of the tool in hand.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {Object} renderer city renderer
 * @param {Object} state city state of the editor
 * @param {Object} cells editor tool cells
 * @param {number|null} tool construction tool
 * @param {{x: number, y: number}|null} tile pointer tile (grid coordinates)
 * @returns {void}
 */
export function drawEditorGhost(ctx, renderer, state, cells, tool, tile) {
  if (!tile || !hasEditorGhost(tool) || tile.x < 0 || tile.x >= MAP_SIDE) return;
  const { sx, sy } = renderer.tileCentre(tile.x, tile.y);
  const site = editorGhostSite(state, cells, tool, tile, renderer.viewTurn);
  const picture = NATIVE_PICTURES[tool];
  if (!site.fits || !picture) {
    const shown = site.fits ? [true] : site.tiles;
    shown.forEach((valid, i) => drawMaskDiamond(ctx, sx + PIXEL_OFFSETS[i][0], sy + PIXEL_OFFSETS[i][1], valid));
    return;
  }
  const first = renderer.groupRuntimeId(picture.group);
  if (first === null) return;
  renderer.tint = VALID_TINT;
  renderer.drawFootprintImage(first + picture.offset, sx - CORNER_X, sy - CORNER_Y);
  renderer.tint = 0;
}
