/**
 * Temple complex placement: the construction rotation of the complex preview (native TempleComplexPreviewLive, the R key),
 * the 13 by 7 site check (native TempleComplexCanPlace of game/building/ConstructionSiteChecks.c), the creation of the
 * three linked 3x3 parts (native CityUndoTempleComplexCreate of game/ui/CityUndoLive.c with initialize set, reached through
 * BuildingConstructionAddToMap), and the oracle and altar upgrades (native ConstructionCommit checks and the
 * ConstructionLoad TempleComplexAltar/TempleComplexOracle case).
 */
import { BuildingType } from "./buildMenu.js";
import { gridTileOfMap, MAP_SIDE } from "../render/cityGeometry.js";
import { groupRuntimeId } from "./buildingImages.js";
import { placeSurfaceSquare } from "./surfaceImages.js";
import { floodListsOf } from "./floodBuild.js";
import { areaHasEntryPoint } from "./entryPoints.js";
import { allocateBuildingRecord } from "./buildingAllocator.js";
import { captureUndoBuilding } from "./undoArming.js";
import { templeComplexUpdateDecoration, templeComplexUpdateMap } from "./templeComplexImages.js";
import { followLink } from "./fire.js";
import { loadSpriteLibrarySlot } from "./spriteSlots.js";

/** Sprite library slot of the temple complex pictures (native ConstructionTempleScriptSlot). */
const TEMPLE_LIBRARY_SLOT = 10;
/** Temple complex library of each god, Osiris to Bast (native templeComplexLibraryNames); all share one group layout. */
const TEMPLE_LIBRARIES = Object.freeze(["TEMPLE_NILE", "TEMPLE_RA", "TEMPLE_PTAH", "TEMPLE_SETH", "TEMPLE_BAST"]);

/** Site results of TempleComplexCanPlace: fits, blocked land, a protected breeding ground. */
export const TempleSite = Object.freeze({ Fits: 1, Blocked: -1, Protected: -2 });
/** Rows and columns of the complex site and of its decoration block. */
export const TEMPLE_SITE_ROWS = 7;
export const TEMPLE_SITE_COLUMNS = 13;
/** Site origins by view quarter and construction rotation (native table of TempleComplexCanPlace, ghostTempleAnchors). */
const SITE_ORIGINS = Object.freeze([
  [[0, -2], [4, 2], [2, 4], [-2, 0]],
  [[-2, 0], [0, -2], [4, 2], [2, 4]],
  [[2, 4], [-2, 0], [0, -2], [4, 2]],
  [[4, 2], [2, 4], [-2, 0], [0, -2]],
]);
/** Terrain bits a complex site tile may hold (native TerrainMaskNotClearOrFloodplain clears groundwater, meadow, well
 * access, irrigation and monument site; the floodplain bit blocks). */
const TERRAIN_GROUNDWATER = 128;
const TERRAIN_MEADOW = 2048;
const TERRAIN_WELL_ACCESS = 8192;
const TERRAIN_IRRIGATED = 16777216;
const TERRAIN_MONUMENT_SITE = 268435456;
const TERRAIN_NOT_CLEAR_OR_FLOODPLAIN = (~(TERRAIN_GROUNDWATER | TERRAIN_MEADOW | TERRAIN_WELL_ACCESS | TERRAIN_IRRIGATED
  | TERRAIN_MONUMENT_SITE)) >>> 0;
/** Part offsets per complex direction, multiplied by the part index (native templePartOffsets). */
export const TEMPLE_PART_OFFSETS = Object.freeze([[3, 0], [3, 0], [0, -3], [3, 0], [-3, 0], [3, 0], [0, 3], [3, 0]]);
/** Part groups by (direction quarter * 4 + view quarter) * 3 + part (native templeGroups); the middle part uses 570. */
const TEMPLE_GROUPS = Object.freeze([569, 570, 571, 571, 570, 569, 571, 570, 569, 569, 570, 571, 571, 570, 569, 571, 570, 569,
  569, 570, 571, 569, 570, 571, 571, 570, 569, 569, 570, 571, 569, 570, 571, 571, 570, 569, 569, 570, 571, 569, 570, 571,
  571, 570, 569, 571, 570, 569]);
const MIDDLE_PART_GROUP = 570;
/** Side of each complex part. */
const PART_SIDE = 3;
/** Terrain flag of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Walker directions of the complex facing (native WalkerDirectionTop, Right, Bottom, Left). */
const DIRECTION_TOP = 0;
const DIRECTION_RIGHT = 2;
const DIRECTION_BOTTOM = 4;
const DIRECTION_LEFT = 6;
/** Temple god bonus of a Bast complex (native templeGodBonus 10 for Bast). */
const BAST_COMPLEX_BONUS = 10;
/** Upgrade count a new complex starts with (native playerExtras templeComplexUpgrades = 2). */
const NEW_COMPLEX_UPGRADES = 2;
/** Upgrade bits of the altar and the oracle (native templeUpgrade += 1 or 2). */
export const TEMPLE_ALTAR_UPGRADE = 1;
export const TEMPLE_ORACLE_UPGRADE = 2;

/**
 * Whether a building type is a temple complex the player can build (native TempleComplexOsiris to TempleComplexBast).
 * @param {number} type building type
 * @returns {boolean} true for a temple complex
 */
export function isTempleComplexType(type) {
  return type >= BuildingType.TempleComplexOsiris && type <= BuildingType.TempleComplexBast;
}

/**
 * Whether a building type is a temple complex upgrade (native TempleComplexAltar, TempleComplexOracle).
 * @param {number} type building type
 * @returns {boolean} true for the altar or the oracle
 */
export function isTempleUpgradeType(type) {
  return type === BuildingType.TempleComplexAltar || type === BuildingType.TempleComplexOracle;
}

/**
 * Loads the temple library of a complex's god into the temple slot (native ConstructionLoad complex case:
 * SpriteLibraryLoadFile(templeScripts[god], 10)). The five libraries have the same groups, so only the name changes.
 * @param {Object} context game context with runtimeImages and imageTags
 * @param {number} kind complex building type
 * @returns {void}
 */
export function loadTempleComplexLibrary(context, kind) {
  const name = TEMPLE_LIBRARIES[kind - BuildingType.TempleComplexOsiris];
  if (name) loadSpriteLibrarySlot(context, TEMPLE_LIBRARY_SLOT, name);
}

/**
 * Turns and clamps the construction rotation of the complex preview (native TempleComplexPreviewLive before a complex
 * is placed): a press of R toggles between the view quarter and the quarter three on, and each view allows only its two
 * rotations (view 0: 0 or 3, view 2: 0 or 1, view 4: 2 or 1, view 6: 2 or 3).
 * @param {number} view city orientation (0, 2, 4 or 6)
 * @param {number} rotation current construction rotation
 * @param {boolean} pressed whether R was pressed since the last frame
 * @returns {number} the new construction rotation
 */
export function templeComplexRotation(view, rotation, pressed) {
  let value = rotation;
  if (pressed) {
    const half = Math.trunc(view / 2);
    value = value === half ? half + 3 : half;
    if (value >= 4) value -= 4;
  }
  if (view === 0) { if (value !== 0 && value !== 3) value = 0; }
  else if (view === 2) { if (value !== 0 && value !== 1) value = 1; }
  else if (view === 4) { if (value !== 2 && value !== 1) value = 2; }
  else if (value !== 2 && value !== 3) value = 3;
  return value;
}

/**
 * Map tiles of the complex site in scan order (native TempleComplexCanPlace rows then columns): the origin follows the view
 * and the rotation, and the turn between them orients the 13 by 7 block.
 * @param {number} view city orientation (0, 2, 4 or 6)
 * @param {number} rotation construction rotation 0 to 3
 * @param {number} x map column of the cursor
 * @param {number} y map row of the cursor
 * @returns {Array<{x: number, y: number}>} the 91 site tiles
 */
export function templeComplexSiteTiles(view, rotation, x, y) {
  const quarter = Math.trunc(view / 2);
  const origin = SITE_ORIGINS[quarter][rotation];
  const baseX = x + origin[0];
  const baseY = y + origin[1];
  const turn = (rotation - quarter + 4) % 4;
  const tiles = [];
  for (let row = 0; row < TEMPLE_SITE_ROWS; row++) {
    for (let column = 0; column < TEMPLE_SITE_COLUMNS; column++) {
      if (turn === 0) tiles.push({ x: baseX + column, y: baseY + row });
      else if (turn === 1) tiles.push({ x: baseX - row, y: baseY - column });
      else if (turn === 2) tiles.push({ x: baseX - column, y: baseY - row });
      else tiles.push({ x: baseX + row, y: baseY + column });
    }
  }
  return tiles;
}

/**
 * Checks the complex site (native TempleComplexCanPlace): a tile with a walker or with any terrain but clear land blocks,
 * an entry point protects its tile; the first failing tile in scan order decides.
 * @param {Object} state city state with gridStart, cityOrientation, buildRotation and scenarioEntries
 * @param {Object} grids city grids with terrain and walkerIds
 * @param {number} x map column of the cursor
 * @param {number} y map row of the cursor
 * @returns {number} a TempleSite value
 */
export function templeComplexCanPlace(state, grids, x, y) {
  const walkers = grids.walkerIds ?? grids.loadWalkerIds ?? null;
  for (const tile of templeComplexSiteTiles(state.cityOrientation ?? 0, state.buildRotation ?? 0, x, y)) {
    const index = (state.gridStart ?? 0) + tile.y * MAP_SIDE + tile.x;
    if (walkers && walkers[index]) return TempleSite.Blocked;
    if (areaHasEntryPoint(state.scenarioEntries, tile.x, tile.y, tile.x, tile.y)) return TempleSite.Protected;
    if ((grids.terrain[index] & TERRAIN_NOT_CLEAR_OR_FLOODPLAIN) !== 0) return TempleSite.Blocked;
  }
  return TempleSite.Fits;
}

/**
 * Writes the facing of a complex part to the record's orientation byte; the record object carries that byte under each
 * of its field names (native industryOrientation of the orientation union).
 * @param {Object} record building record
 * @param {number} direction facing 0, 2, 4 or 6
 * @returns {void}
 */
function setTempleDirection(record, direction) {
  record.industryOrientation = direction;
  record.orientation = direction;
  record.templeComplexOrientation = direction;
}

/**
 * Tiles of the complex preview (native TempleComplexPreviewLive): the site of the current rotation, each tile valid unless
 * it holds terrain other than clear land; once a complex stands every tile is shown invalid.
 * @param {Object} state city state with city, cityOrientation and buildRotation
 * @param {Object} grids city grids with terrain
 * @param {number} x grid column of the cursor
 * @param {number} y grid row of the cursor
 * @returns {{fits: boolean, cells: Array<{x: number, y: number, valid: boolean}>}} whether the pictures may be drawn,
 *   and the tile masks
 */
export function templeComplexPreview(state, grids, x, y) {
  const locked = (state.city?.templeComplexPlaced ?? 0) !== 0;
  const cells = templeComplexSiteTiles(state.cityOrientation ?? 0, state.buildRotation ?? 0, x, y).map((tile) => {
    const index = tile.y * MAP_SIDE + tile.x;
    return { x: tile.x, y: tile.y, valid: !locked && (grids.terrain[index] & TERRAIN_NOT_CLEAR_OR_FLOODPLAIN) === 0 };
  });
  return { fits: !locked && cells.every((cell) => cell.valid), cells };
}

/**
 * Creates a placed temple complex (native CityUndoTempleComplexCreate with initialize set): the complex takes the city's
 * complex slot and two upgrade steps, faces the construction rotation turned by the view, gets two more linked 3x3 parts
 * along its facing, and each part is drawn with its group; then the decoration block is drawn and the god bonus is set.
 * @param {Object} state city state with buildings, cities, currentCity, cityOrientation and buildRotation
 * @param {Object} grids city grids
 * @param {object | null} context game context with imageTags and runtimeImages
 * @param {number} id root record id (allocated at the cursor)
 * @param {number} x map column of the root
 * @param {number} y map row of the root
 * @param {number} kind complex building type
 * @returns {void}
 */
export function templeComplexCreate(state, grids, context, id, x, y, kind) {
  const buildings = state.buildings;
  let b = buildings[id];
  if ((b.prevPartBuildingId ?? 0) !== 0) return;
  const player = state.currentCity ?? 0;
  const city = state.city;
  const view = state.cityOrientation ?? 0;
  b.templeUpgrade = 0;
  city.templeComplexPlaced = 1;
  city.templeComplexUpgrades = NEW_COMPLEX_UPGRADES;
  city.templeComplexBuildingId = id;
  let direction = ((state.buildRotation ?? 0) * 2 - view) | 0;
  if (direction < 0) direction += 8;
  setTempleDirection(b, direction);
  let current = id;
  for (let part = 0; part < 3; part++) {
    let group;
    const px = x + TEMPLE_PART_OFFSETS[direction][0] * part;
    const py = y + TEMPLE_PART_OFFSETS[direction][1] * part;
    if (part === 0) {
      group = TEMPLE_GROUPS[(Math.trunc(direction / 2) * 4 + Math.trunc(view / 2)) * 3];
      b.prevPartBuildingId = 0;
    } else {
      const previous = part === 1 ? id : buildings[id].nextPartBuildingId;
      current = allocateBuildingRecord(state, player, kind, px, py, 0, 0, null, grids);
      b = buildings[current];
      setTempleDirection(b, direction);
      captureUndoBuilding(state, current);
      b.prevPartBuildingId = previous;
      buildings[previous].nextPartBuildingId = current;
      b.nextPartBuildingId = 0;
      group = part === 1 ? MIDDLE_PART_GROUP : TEMPLE_GROUPS[(Math.trunc(direction / 2) * 4 + Math.trunc(view / 2)) * 3 + part];
    }
    if (direction === DIRECTION_TOP || direction === DIRECTION_BOTTOM) b.subtype = part;
    else if (direction === DIRECTION_RIGHT || direction === DIRECTION_LEFT) b.subtype = part + 3;
    const lateral = direction === DIRECTION_RIGHT || direction === DIRECTION_LEFT;
    const bias = ((view === 0 || view === 4) ? lateral : !lateral) ? 3 : 0;
    const image = (groupRuntimeId(context, group) ?? 0) + bias;
    const tile = gridTileOfMap(px, py, state.gridStart ?? 0);
    placeSurfaceSquare(grids, tile.x, tile.y, PART_SIDE, PART_SIDE, image, TERRAIN_BUILDING, view, current,
      { context, lists: floodListsOf(state) });
  }
  templeComplexUpdateDecoration(state, grids, context, followLink(buildings, current), view);
  city.templeGodBonus = kind === BuildingType.TempleComplexBast ? BAST_COMPLEX_BONUS : 0;
}

/**
 * Checks an oracle or altar placed on a tile (native ConstructionCommit upgrade branch), in the native order: a complex
 * must stand, the tile must belong to it, its upgrades must be complete, and the same upgrade may not be present yet.
 * @param {Object} state city state with buildings, cities and currentCity
 * @param {Object} grids city grids with buildingIds
 * @param {number} type TempleComplexAltar or TempleComplexOracle
 * @param {number} index grid index of the selected tile
 * @returns {number} 0 when the upgrade may be placed, else the warning id to post
 */
export function templeUpgradeWarning(state, grids, type, index) {
  const query = followLink(state.buildings, grids.buildingIds[index] ?? 0);
  const city = state.city;
  if (!city.templeComplexPlaced) return 73;
  const kind = state.buildings[query]?.buildingType ?? 0;
  if (!isTempleComplexType(kind)) return 75;
  if ((city.templeComplexUpgrades ?? 0) < NEW_COMPLEX_UPGRADES) return 78;
  const upgrade = type === BuildingType.TempleComplexAltar ? TEMPLE_ALTAR_UPGRADE : TEMPLE_ORACLE_UPGRADE;
  if (((state.buildings[city.templeComplexBuildingId]?.templeUpgrade ?? 0) & upgrade) !== 0) return 74;
  return 0;
}

/**
 * Adds an oracle or altar to the complex (native ConstructionLoad TempleComplexAltar/TempleComplexOracle with creating set):
 * the complex's upgrade bits grow by 1 for the altar or 2 for the oracle, and the complex is redrawn.
 * @param {Object} state city state with buildings, cities, currentCity and cityOrientation
 * @param {Object} grids city grids
 * @param {object | null} context game context
 * @param {number} type TempleComplexAltar or TempleComplexOracle
 * @returns {void}
 */
export function templeUpgradeAdd(state, grids, context, type) {
  const city = state.city;
  const complex = state.buildings[city.templeComplexBuildingId];
  if (complex) {
    complex.templeUpgrade = ((complex.templeUpgrade ?? 0) + (type === BuildingType.TempleComplexAltar ? 1 : 2)) & 255;
  }
  templeComplexUpdateMap(state, grids, context, city.templeComplexBuildingId, state.cityOrientation ?? 0);
}
