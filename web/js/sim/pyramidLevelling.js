/**
 * Laborers in the levelling phase of a pyramid: the corner search that skips claimed parts, the retarget to the next corner,
 * the cross-country walk to it and the wait on it. Original owners: game/walker/TargetExtensions.c (PyramidRetargetWorker),
 * game/monuments/PyramidLevelWaitLive.c (PyramidLevelWaitLive), game/monuments/PyramidConstruction.c (PyramidFindLevelTile,
 * PyramidLevelTile), game/walker/Motion.c (WalkerCrossCountryAdvance), game/ui/WalkerPhraseLive.c
 * (WalkerPhraseProcessingBlocked) and game/walker/LaborerWorkLive.c (the pyramid candidate of CollectMonuments).
 *
 * Unresolved against the native code: WalkerPhraseProcessingBlocked reads a per-tile object table (the occupancy state's
 * objects, native address of the table in game/building/OccupancyQuery.c) that no web module holds; only its terrain flag test
 * is made here.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { findLevelTile, levelTile } from "./pyramidPrep.js";
import { pyramidLevelHooks } from "./pyramidImages.js";
import { pyramidWorkerClaimActive } from "./pyramidWorkerSelection.js";
import { levelWaitTicks } from "./pyramidTileStage.js";
import { setCrossCountry, crossCountryAdvance } from "./military/projectiles.js";
import { attachToTile, detachFromTile } from "./tileChain.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { isFarmType } from "./farms.js";
import { FloodState } from "./flood.js";

/** Pixels of one tile in the cross-country position (native cross-country tile size). */
const PIXELS_PER_TILE = 15;
/** Row length of the city grid. */
const GRID_ROW = 228;
/** Terrain flag of a tile that holds a building (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain flag of a floodplain tile (native TerrainFlagFloodplain). */
const TERRAIN_FLOODPLAIN = 65536;
/** Ticks a cross-country walker stays raised after it crossed a building tile (native crossCountryTerrainTimer). */
const TERRAIN_TIMER_TICKS = 8;
/** Width and height of the farm area that is checked for occupants (native region of WalkerPhraseProcessingBlocked). */
const FARM_REGION_SIZE = 3;
/** Corner offsets in x and y of a part's four corners (native cornerDx and cornerDy). */
const CORNER_DX = Object.freeze([0, 1, 0, 1]);
const CORNER_DY = Object.freeze([0, 0, 1, 1]);

/**
 * Finds the next corner of a pyramid a laborer may level (native PyramidFindLevelTile with the worker check set): parts
 * whose claim is still active are skipped.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {number} rootId building id of the pyramid root
 * @returns {{partId: number, bit: number, x: number, y: number} | null} the corner, or null when none is free
 */
export function findFreeLevelTile(state, rootId) {
  return findLevelTile(state.buildings, rootId, state.pyramidStyle ?? 0, (partId) => pyramidWorkerClaimActive(state, partId));
}

/**
 * Levels the corner on a tile (native PyramidLevelTile): the part that holds the tile records the corner.
 * @param {Object} state city state with buildings, grids and pyramidStyle
 * @param {number} x map column of the corner tile
 * @param {number} y map row of the corner tile
 * @returns {void}
 */
function levelCornerAt(state, x, y) {
  const partId = state.grids?.buildingIds?.[mapTileGridIndex(x, y, state.gridStart ?? 0)] ?? 0;
  const part = state.buildings[partId];
  if (!part) return;
  let bit = 0;
  for (let k = 0; k < CORNER_DX.length; k += 1) {
    if (part.x + CORNER_DX[k] === x && part.y + CORNER_DY[k] === y) {
      bit = 1 << k;
      break;
    }
  }
  levelTile(state.buildings, partId, bit, state.pyramidStyle ?? 0, pyramidLevelHooks(state, { x, y }));
}

/**
 * Sends a laborer to the next corner to level (native PyramidRetargetWorker): the laborer takes the corner as its
 * destination, starts its cross-country walk to it and claims the part that holds it.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker laborer walker record (entertainmentBuildingId names the pyramid root)
 * @returns {boolean} true when a corner was found
 */
export function retargetLaborer(state, walker) {
  const rootId = walker.entertainmentBuildingId;
  const root = state.buildings[rootId];
  if (!root || root.buildingType !== BuildingType.Pyramid || root.pyramidWorkPhase <= 1) return false;
  const corner = findFreeLevelTile(state, rootId - root.subtype);
  if (!corner) return false;
  walker.destinationX = corner.x;
  walker.destinationY = corner.y;
  setCrossCountry(walker, walker.crossCountryX, walker.crossCountryY, corner.x * PIXELS_PER_TILE, corner.y * PIXELS_PER_TILE, false);
  walker.roamLength = 0;
  const partId = state.grids?.buildingIds?.[mapTileGridIndex(corner.x, corner.y, state.gridStart ?? 0)] ?? 0;
  walker.entertainmentBuildingId = partId;
  if (state.buildings[partId]) state.buildings[partId].pyramidWorkerId = walker.id;
  return true;
}

/**
 * Moves a walker one pixel along its cross-country setup (native WalkerCrossCountryAdvance with one step): the walker leaves
 * its tile list, follows the pixel position to its new tile and joins the list of that tile.
 * @param {Object} state city state with grids (terrain and the tile chain) and gridStart
 * @param {Object} walker walker record with a cross-country setup
 * @returns {number} 1 when the walker has arrived, else 0
 */
export function advanceCrossCountry(state, walker) {
  const chain = state.grids?.tileChain;
  if (chain) detachFromTile(chain, walker);
  walker.missileDamage = walker.missileDamage > 0 ? walker.missileDamage - 1 : 0;
  const arrived = crossCountryAdvance(walker, 1);
  walker.gridOffset = mapTileGridIndex(walker.x, walker.y, state.gridStart ?? 0);
  const terrain = state.grids?.terrain;
  if (terrain && (terrain[walker.gridOffset] & TERRAIN_BUILDING) !== 0) {
    walker.crossCountryTerrainTimer = TERRAIN_TIMER_TICKS;
  } else if ((walker.crossCountryTerrainTimer ?? 0) > 0) {
    walker.crossCountryTerrainTimer -= 1;
  }
  if (chain) attachToTile(chain, walker);
  return arrived;
}

/**
 * Waits on the corner a laborer reached (native PyramidLevelWaitLive): the laborer waits the stage's delay, then levels the
 * corner and gives up its claim.
 * @param {Object} state city state with buildings, grids and pyramidStyle
 * @param {Object} walker laborer walker record (waitTicks counts the wait)
 * @returns {boolean} true while the laborer still waits
 */
export function levelWait(state, walker) {
  const cell = mapTileGridIndex(walker.x, walker.y, state.gridStart ?? 0);
  const buildingId = state.grids?.buildingIds?.[cell] ?? 0;
  if (buildingId === 0) return false;
  const delay = levelWaitTicks(state, cell);
  walker.waitTicks = ((walker.waitTicks + 1) << 16) >> 16;
  if (walker.waitTicks < delay) return true;
  levelCornerAt(state, walker.destinationX, walker.destinationY);
  state.buildings[buildingId].pyramidWorkerId = 0;
  return false;
}

/**
 * Tells whether a farm that has workers has a resource the city does not allow (native WalkerPhraseProcessingBlocked): it
 * never holds during the flood. A farm counts when floodplain lies under its area and no boat serves it.
 * @param {Object} state city state with buildings, grids, flood and city (resourcePermissions)
 * @returns {boolean} true when such a farm exists
 */
export function processingBlocked(state) {
  const floodState = state.flood?.state;
  if (floodState === FloodState.Imminent || floodState === FloodState.Rising || floodState === FloodState.Crest) return false;
  const terrain = state.grids?.terrain;
  const permissions = state.city?.resourcePermissions;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building || building.state !== BuildingState.InUse || !isFarmType(building.buildingType)) continue;
    if (!terrain || !farmAreaHasFloodplain(state, building)) continue;
    if (building.boatWalkerId !== 0 && building.boatWalkerId !== undefined) continue;
    if ((permissions?.[building.resourceId] ?? 0) === 0) return true;
  }
  return false;
}

/**
 * Tells whether the area of a farm holds a floodplain tile (native RegionHasActiveOccupant, terrain flag test).
 * @param {Object} state city state with grids and gridStart
 * @param {{x: number, y: number}} building farm record
 * @returns {boolean} true when a tile of the area is floodplain
 */
function farmAreaHasFloodplain(state, building) {
  const origin = mapTileGridIndex(building.x, building.y, state.gridStart ?? 0);
  for (let row = 0; row < FARM_REGION_SIZE; row += 1) {
    for (let column = 0; column < FARM_REGION_SIZE; column += 1) {
      if ((state.grids.terrain[origin + row * GRID_ROW + column] & TERRAIN_FLOODPLAIN) !== 0) return true;
    }
  }
  return false;
}

/**
 * Tells whether a corner is left for a laborer to level on a pyramid (native CollectMonuments, pyramid with a levelling
 * phase: PyramidFindLevelTile with the worker check).
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {number} rootId building id of the pyramid root
 * @returns {boolean} true when a corner is free
 */
export function hasFreeLevelTile(state, rootId) {
  return findFreeLevelTile(state, rootId) !== null;
}
