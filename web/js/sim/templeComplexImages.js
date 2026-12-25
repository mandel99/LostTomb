/**
 * Map images of a temple complex (native TempleComplexSetTile, TempleComplexUpdateDecoration and TempleComplexUpdateMap
 * of game/building/TempleImages.c, tables of game/building/TempleImageTables.c). The complex is a chain of three 3x3 parts
 * whose groups depend on the complex facing and the view; a 13x7 block of decoration tiles surrounds it.
 */
import { gridTileOfMap, gridIndex } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";
import { placeSurfaceSquare, refreshSurroundingEmpty, surroundOf } from "./surfaceImages.js";
import { inSurfaceDiamond } from "./surfaceBounds.js";
import { floodListsOf } from "./floodBuild.js";

/** Terrain flag of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Edge byte flag of the tile a building is drawn from. */
const DRAW_TILE_FLAG = 64;
/** Property byte bits a decoration tile keeps (the high nibble). */
const PROPERTY_KEPT = 240;
/** Part groups by (facing quarter * 4 + view quarter) * 3 + part index (native templeGroups). */
const TEMPLE_GROUPS = [569, 570, 571, 571, 570, 569, 571, 570, 569, 569, 570, 571, 571, 570, 569, 571, 570, 569, 569, 570, 571, 569, 570, 571, 571, 570, 569, 569, 570, 571, 569, 570, 571, 571, 570, 569, 569, 570, 571, 569, 570, 571, 571, 570, 569, 571, 570, 569];
/** Upgrade picture group (oracle and altar parts, native 575) and the parts it replaces. */
const UPGRADE_GROUP = 575;
const ALTAR_PART_GROUP = 571;
const ORACLE_PART_GROUP = 570;
const ALTAR_UPGRADE = 1;
const ORACLE_UPGRADE = 2;
const BOTH_UPGRADES = 3;
/** Decoration tiles, 7 rows of 13: [group, image offset for view 0, 2, 4, 6]; group 0 is no tile (native decoration). */
const DECORATION = [
  [573, 0, 3, 2, 1], [573, 0, 3, 2, 1], [572, 1, 1, 1, 1], [573, 0, 3, 2, 1], [573, 0, 3, 2, 1], [572, 1, 1, 1, 1], [573, 0, 3, 2, 1], [573, 0, 3, 2, 1], [572, 0, 0, 0, 0], [572, 2, 2, 2, 2], [572, 3, 3, 3, 3], [572, 2, 2, 2, 2], [572, 3, 3, 3, 3],
  [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [572, 1, 1, 1, 1], [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [572, 1, 1, 1, 1], [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [574, 5, 2, 0, 7], [574, 5, 2, 0, 7], [574, 5, 2, 0, 7],
  [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [572, 0, 0, 0, 0], [574, 4, 3, 1, 6], [574, 4, 3, 1, 6], [574, 4, 3, 1, 6],
  [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [572, 1, 1, 1, 1], [572, 1, 1, 1, 1], [572, 1, 1, 1, 1], [572, 1, 1, 1, 1],
  [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [572, 0, 0, 0, 0], [574, 1, 6, 4, 3], [574, 1, 6, 4, 3], [574, 1, 6, 4, 3],
  [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [572, 1, 1, 1, 1], [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [572, 1, 1, 1, 1], [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [572, 0, 0, 0, 0], [574, 0, 7, 5, 2], [574, 0, 7, 5, 2], [574, 0, 7, 5, 2],
  [573, 2, 1, 0, 3], [573, 2, 1, 0, 3], [572, 1, 1, 1, 1], [573, 2, 1, 0, 3], [573, 2, 1, 0, 3], [572, 1, 1, 1, 1], [573, 2, 1, 0, 3], [573, 2, 1, 0, 3], [572, 0, 0, 0, 0], [572, 2, 2, 2, 2], [572, 3, 3, 3, 3], [572, 2, 2, 2, 2], [572, 3, 3, 3, 3],
];
/**
 * Whether a cell of the 13 by 7 decoration block holds a tile (native decoration group, read as the used word of the
 * monument area mask by MonumentAreaClear).
 * @param {number} cell row * 13 + column
 * @returns {boolean} true when the cell is part of the complex area
 */
export function templeDecorationUsed(cell) {
  return DECORATION[cell][0] !== 0;
}

/**
 * One cell of the 13 by 7 decoration table (native decoration, read as the part table of the complex preview).
 * @param {number} cell row * 13 + column
 * @returns {{group: number, offsets: number[]}} the group (0 for no tile) and the image offset by variant
 */
export function templeDecorationCell(cell) {
  const [group, ...offsets] = DECORATION[cell];
  return { group, offsets };
}

const DECORATION_ROWS = 7;
const DECORATION_COLUMNS = 13;
/** Decoration block origin by facing quarter (native origins). */
const ORIGINS = [[0, -2], [4, 2], [2, 4], [-2, 0]];
/** Relative view by view quarter and facing quarter (native views). */
const VIEWS = [[0, 6, 4, 2], [2, 0, 6, 4], [4, 2, 0, 6], [6, 4, 2, 0]];
/** Walker directions of the facing (native WalkerDirectionTop, Right, Bottom). */
const DIRECTION_TOP = 0;
const DIRECTION_RIGHT = 2;
const DIRECTION_BOTTOM = 4;
const DIRECTION_LEFT = 6;

/**
 * First runtime image of a native group.
 * @param {object | null} context game context
 * @param {number} group native image group
 * @returns {number} runtime image id, 0 when unknown
 */
function groupBase(context, group) {
  return groupRuntimeId(context, group) ?? 0;
}

/**
 * Whether the temple complex carries an upgrade (native TempleUpgradePresent).
 * @param {Array} buildings building records
 * @param {number} id temple complex id
 * @param {number} upgrade 1 altar, 2 oracle
 * @returns {boolean} true when present
 */
function upgradePresent(buildings, id, upgrade) {
  const current = buildings[id]?.templeUpgrade ?? 0;
  return current === BOTH_UPGRADES || current === upgrade;
}

/**
 * Writes one decoration tile of the complex (native TempleComplexSetTile).
 * @param {Object} state city state with gridStart, city and buildings
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} group native image group
 * @param {number} offset image offset in the group
 * @returns {void}
 */
export function templeComplexSetTile(state, grids, context, x, y, group, offset) {
  const tile = gridTileOfMap(x, y, state.gridStart ?? 0);
  if (!inSurfaceDiamond(grids, tile.x, tile.y)) return;
  const index = gridIndex(tile.x, tile.y);
  grids.images[index] = groupBase(context, group) + offset;
  grids.edges[index] |= DRAW_TILE_FLAG;
  if (grids.canalWater) grids.canalWater[index] = 0;
  grids.footprints[index] &= PROPERTY_KEPT;
  grids.buildingIds[index] = state.city?.templeComplexBuildingId ?? 0;
  grids.terrain[index] = (grids.terrain[index] | TERRAIN_BUILDING) >>> 0;
}

/**
 * Writes the decoration block around the complex (native TempleComplexUpdateDecoration).
 * @param {Object} state city state
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id main part id
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @returns {void}
 */
export function templeComplexUpdateDecoration(state, grids, context, id, orientation) {
  const turn = Math.trunc((state.buildings[id].orientation ?? 0) / 2);
  const view = VIEWS[Math.trunc(orientation / 2)][turn];
  for (const { x, y, group, offsets } of decorationTiles(state, id)) {
    templeComplexSetTile(state, grids, context, x, y, group, offsets[Math.trunc(view / 2)]);
    const tile = gridTileOfMap(x, y, state.gridStart ?? 0);
    refreshSurroundingEmpty(grids, tile.x, tile.y, 1, context, orientation, floodListsOf(state), state);
  }
}

/**
 * Lists the tiles of the decoration block that carry a picture, in the order of the native table walk
 * (TempleComplexUpdateDecoration): the block is laid from the main part by its facing.
 * @param {Object} state city state with buildings
 * @param {number} id main part id
 * @returns {Array<{x: number, y: number, group: number, offsets: number[]}>} map tiles with their group and offsets
 */
function decorationTiles(state, id) {
  const building = state.buildings[id];
  const direction = building.orientation ?? 0;
  const turn = Math.trunc(direction / 2);
  const x = building.x + ORIGINS[turn][0];
  const y = building.y + ORIGINS[turn][1];
  const tiles = [];
  for (let row = 0; row < DECORATION_ROWS; row++) {
    for (let column = 0; column < DECORATION_COLUMNS; column++) {
      const [group, ...offsets] = DECORATION[row * DECORATION_COLUMNS + column];
      if (group === 0) continue;
      if (direction === DIRECTION_TOP) tiles.push({ x: x + column, y: y + row, group, offsets });
      else if (direction === DIRECTION_RIGHT) tiles.push({ x: x - row, y: y - column, group, offsets });
      else if (direction === DIRECTION_BOTTOM) tiles.push({ x: x - column, y: y - row, group, offsets });
      else tiles.push({ x: x + row, y: y + column, group, offsets });
    }
  }
  return tiles;
}

/**
 * Gives the decoration tiles of a complex the building id the city holds for its complex at this moment: the part of the
 * decoration pass (native TempleComplexSetTile) that outlasts an undo. The undo of a demolished complex runs the whole
 * pass and then takes every other grid the pass wrote back from its backup, so only the ids stay.
 * @param {Object} state city state with buildings, city and gridStart
 * @param {Object} grids city grids
 * @param {number} id main part id
 * @returns {void}
 */
export function templeComplexStampDecoration(state, grids, id) {
  for (const { x, y } of decorationTiles(state, id)) {
    const tile = gridTileOfMap(x, y, state.gridStart ?? 0);
    if (inSurfaceDiamond(grids, tile.x, tile.y)) grids.buildingIds[gridIndex(tile.x, tile.y)] = state.city?.templeComplexBuildingId ?? 0;
  }
}

/**
 * Redraws the three parts and the decoration of a temple complex (native TempleComplexUpdateMap).
 * @param {Object} state city state with buildings, city and gridStart
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} id main part id (other parts are skipped)
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @param {number} [imageOffset] offset added to the part pictures
 * @returns {void}
 */
export function templeComplexUpdateMap(state, grids, context, id, orientation, imageOffset = 0) {
  const main = state.buildings[id];
  if (!main || (main.prevPartBuildingId ?? 0) !== 0) return;
  const direction = main.orientation ?? 0;
  const complexId = state.city?.templeComplexBuildingId ?? 0;
  let current = id;
  let index = 0;
  while (current !== 0) {
    const lateral = direction === DIRECTION_RIGHT || direction === DIRECTION_LEFT;
    const bias = ((orientation === 0 || orientation === 4) ? lateral : !lateral) ? 3 : 0;
    const group = TEMPLE_GROUPS[(Math.trunc(direction / 2) * 4 + Math.trunc(orientation / 2)) * 3 + index];
    let sprite;
    if (group === ALTAR_PART_GROUP && upgradePresent(state.buildings, complexId, ALTAR_UPGRADE)) sprite = groupBase(context, UPGRADE_GROUP) + (bias ? 3 : 2);
    else if (group === ORACLE_PART_GROUP && upgradePresent(state.buildings, complexId, ORACLE_UPGRADE)) sprite = groupBase(context, UPGRADE_GROUP) + (bias ? 1 : 0);
    else sprite = groupBase(context, group) + bias + imageOffset;
    const part = state.buildings[current];
    const tile = gridTileOfMap(part.x, part.y, state.gridStart ?? 0);
    placeSurfaceSquare(grids, tile.x, tile.y, 3, 3, sprite, TERRAIN_BUILDING, orientation, current, surroundOf(state, context));
    current = part.nextPartBuildingId ?? 0;
    index++;
  }
  templeComplexUpdateDecoration(state, grids, context, id, orientation);
}
