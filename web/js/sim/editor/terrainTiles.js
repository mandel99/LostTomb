/**
 * Single tile changes of the editor brushes (native EditorTileClear and the EditorTerrainSet functions of
 * editor/TerrainKinds.c, and editor/Elevation.c).
 * Every function takes the paint target: the grids, the tool cells and the grid index of the tile.
 */
import { EditorTool } from "../buildMenu.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { gridIsInside, mapGridGeometry } from "../mapGeometry.js";
import { diamondRows } from "../surfaceBounds.js";
import {
  ANY_ROCK, ELEVATED, KEPT, MONUMENT_ROCK, ORE_ROCK, SECOND_ORE_ROCK, SURFACE_KINDS, THIRD_ORE_ROCK, Terrain,
} from "./terrainFlags.js";
import { CANAL_BRUSH } from "./editorIds.js";

/** Footprint bits kept by a cleared tile and by a tile whose elevation changes. */
const FOOTPRINT_KEPT_ON_CLEAR = 224;
const FOOTPRINT_KEPT_ON_ELEVATION = 240;
/** Edge bits kept by a cleared tile and the draw flag. */
const EDGE_KEPT = 192;
const DRAW_TILE = 64;
/** Highest elevation that a tile is raised from, exclusive. */
const HIGHEST_ELEVATION = 5;
/** Smoothing passes after an elevation stroke. */
const SMOOTH_PASSES = 4;

/** Bits each plain ground brush keeps besides those outside the surface kinds, and the bit it sets. */
const GROUND_BRUSHES = Object.freeze({
  [EditorTool.Trees]: { kept: Terrain.Tree, set: Terrain.Tree },
  [EditorTool.Dune]: { kept: Terrain.Floodplain | Terrain.Dune, set: Terrain.Dune },
  [EditorTool.Meadow]: { kept: Terrain.Meadow, set: Terrain.Meadow },
  [EditorTool.Marsh]: { kept: Terrain.Marshland, set: Terrain.Marshland },
  [EditorTool.Road]: { kept: Terrain.Road | Terrain.Canal | Terrain.Floodplain | Terrain.MonumentFloor, set: Terrain.Road },
  [CANAL_BRUSH]: { kept: Terrain.Road | Terrain.Canal | Terrain.Floodplain | Terrain.MonumentFloor, set: Terrain.Canal },
});

/** Rock bits of each rock brush. */
const ROCK_BRUSHES = Object.freeze({
  [EditorTool.Rock]: Terrain.Rock, [EditorTool.OreRock]: ORE_ROCK, [EditorTool.SecondOreRock]: SECOND_ORE_ROCK,
  [EditorTool.ThirdOreRock]: THIRD_ORE_ROCK, [EditorTool.MonumentRock]: MONUMENT_ROCK,
});

/**
 * Clears a tile to bare ground (native EditorTileClear); an untouched tile only sets the blocked mark.
 * @param {Object} grids city grids
 * @param {Object} cells editor tool cells
 * @param {number} tile grid index
 * @returns {void}
 */
export function clearTile(grids, cells, tile) {
  const flags = grids.terrain[tile];
  if (flags === 0) {
    cells.paintBlocked = 1;
    return;
  }
  if (grids.canalWater) grids.canalWater[tile] = 0;
  grids.terrain[tile] = (flags & ~SURFACE_KINDS) >>> 0;
  grids.buildingIds[tile] = 0;
  grids.footprints[tile] &= FOOTPRINT_KEPT_ON_CLEAR;
  if (grids.heat) grids.heat[tile] = 0;
  if (grids.tileDirection) grids.tileDirection[tile] = 0;
  grids.edges[tile] = (grids.edges[tile] & EDGE_KEPT) | DRAW_TILE;
  cells.paintChanged = 1;
}

/**
 * Gives a tile one ground kind (native EditorTerrainSetTree, Dune, Meadow, Marshland, Road and Canal).
 * @param {Object} grids city grids
 * @param {Object} cells editor tool cells
 * @param {number} tile grid index
 * @param {{kept: number, set: number}} brush bits of the brush
 * @returns {void}
 */
function setGround(grids, cells, tile, brush) {
  const flags = grids.terrain[tile];
  if ((flags & brush.set) !== 0) {
    cells.paintBlocked = 1;
    return;
  }
  grids.terrain[tile] = ((flags & (KEPT | brush.kept)) | brush.set) >>> 0;
  cells.paintChanged = 1;
}

/**
 * Makes a level tile water (native EditorTerrainSetWater).
 * @param {Object} grids city grids
 * @param {Object} cells editor tool cells
 * @param {number} tile grid index
 * @returns {void}
 */
function setWater(grids, cells, tile) {
  if (grids.elevation[tile] !== 0) return;
  setGround(grids, cells, tile, { kept: Terrain.Water | Terrain.Canal | Terrain.DeepWater, set: Terrain.Water });
}

/**
 * Makes a tile rock of one kind (native EditorTerrainSetRockKind).
 * @param {Object} grids city grids
 * @param {Object} cells editor tool cells
 * @param {number} tile grid index
 * @param {number} kind rock bits
 * @returns {void}
 */
function setRock(grids, cells, tile, kind) {
  const flags = grids.terrain[tile];
  if ((flags & ANY_ROCK) === kind) {
    cells.paintBlocked = 1;
    return;
  }
  grids.terrain[tile] = (((flags & ~ANY_ROCK) | kind) & (KEPT | ANY_ROCK)) >>> 0;
  cells.paintChanged = 1;
}

/**
 * Raises a tile by one level (native EditorElevationRaiseTile): only a tile at the level the stroke started on.
 * @param {Object} grids city grids
 * @param {Object} cells editor tool cells
 * @param {number} tile grid index
 * @returns {void}
 */
export function raiseTile(grids, cells, tile) {
  const level = grids.elevation[tile];
  if (level >= HIGHEST_ELEVATION || level !== cells.selectedElevation || (grids.terrain[tile] & ELEVATED) !== 0) return;
  grids.footprints[tile] &= FOOTPRINT_KEPT_ON_ELEVATION;
  grids.terrain[tile] = (grids.terrain[tile] & ~(Terrain.Water | Terrain.Building | Terrain.Garden | Terrain.Road | Terrain.DeepWater)) >>> 0;
  grids.elevation[tile] = level + 1;
}

/**
 * Lowers a tile by one level (native EditorElevationLowerTile); a ramp becomes plain elevation first.
 * @param {Object} grids city grids
 * @param {Object} cells editor tool cells
 * @param {number} tile grid index
 * @returns {void}
 */
export function lowerTile(grids, cells, tile) {
  if ((grids.terrain[tile] & Terrain.AccessRamp) !== 0) {
    grids.terrain[tile] = ((grids.terrain[tile] & ~Terrain.AccessRamp) | Terrain.Elevation) >>> 0;
    grids.footprints[tile] &= FOOTPRINT_KEPT_ON_ELEVATION;
    grids.edges[tile] |= DRAW_TILE;
  }
  const level = grids.elevation[tile];
  if (level === 0) {
    grids.terrain[tile] = (grids.terrain[tile] & ~Terrain.Elevation) >>> 0;
    return;
  }
  if (level !== cells.selectedElevation) return;
  grids.terrain[tile] = (grids.terrain[tile] & ~ELEVATED) >>> 0;
  grids.elevation[tile] = level - 1;
}

/**
 * Smooths the land after an elevation stroke (four native EditorElevationSmoothPass): a tile more than one level above a
 * neighbour inside the map comes down one level.
 * @param {Object} grids city grids
 * @param {number} width map width in tiles
 * @param {number} height map height in tiles
 * @returns {void}
 */
export function smoothElevation(grids, width, height) {
  const { elevation } = grids;
  const geometry = mapGridGeometry(width, height);
  const rows = diamondRows(width, height);
  for (let pass = 0; pass < SMOOTH_PASSES; pass += 1) {
    for (const row of rows) {
      for (let tile = row.start; tile < row.start + row.count; tile += 1) {
        const level = elevation[tile];
        if (level === 0) continue;
        const tooHigh = [tile - MAP_SIDE, tile + 1, tile + MAP_SIDE, tile - 1]
          .some((near) => elevation[near] < level - 1 && gridIsInside(geometry, near % MAP_SIDE, Math.trunc(near / MAP_SIDE)));
        if (tooHigh) elevation[tile] = level - 1;
      }
    }
  }
}

/**
 * Applies the current tool to one tile (native PaintTile). The shrub and access ramp tools change nothing, as their
 * native functions are empty.
 * @param {Object} grids city grids
 * @param {Object} cells editor tool cells
 * @param {number} tool construction tool
 * @param {number} tile grid index
 * @returns {void}
 */
export function paintTile(grids, cells, tool, tile) {
  if (GROUND_BRUSHES[tool]) setGround(grids, cells, tile, GROUND_BRUSHES[tool]);
  else if (ROCK_BRUSHES[tool]) setRock(grids, cells, tile, ROCK_BRUSHES[tool]);
  else if (tool === EditorTool.Clear) clearTile(grids, cells, tile);
  else if (tool === EditorTool.Water) setWater(grids, cells, tile);
  else if (tool === EditorTool.Floodplain) {
    if (grids.elevation[tile] === 0) setGround(grids, cells, tile, { kept: Terrain.Floodplain, set: Terrain.Floodplain });
  } else if (tool === EditorTool.RaiseLand) raiseTile(grids, cells, tile);
  else if (tool === EditorTool.LowerLand) lowerTile(grids, cells, tile);
}
