/**
 * Record repairs that end the loading of a saved game or of a mission (the steps of SavedGameInitialize that are not image
 * or routing work): the invasion points outside the map are unset, the day tutorial announcements count as shown, the
 * granaries get round order amounts and their free space, stale route slots are freed, the delivery counters are counted
 * again, the goods on offer are marked known, lost ferry passengers die and the storage, ferry and repair slots are linked
 * to their buildings again.
 * Original owners: game/scenario/SavedGameInitialize.c, game/commerce/GranaryRepair.c (RepairGranaryRecords),
 * game/scenario/SceneIndustry.c (GameFileUpgradeFarmProgress) and game/scenario/SceneRecordRebuild.c (WalkerRouteClean,
 * BuildingDestinationCountersRebuild, FerryCheckPassengers).
 */
import { noteSlotOwner } from "./routeSlotTable.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { countActiveWarshipWharves } from "./constructionRequirements.js";
import { rebuildDestinationCounters } from "./destinationCounters.js";
import { updateExportKeep } from "./exportKeep.js";
import { isFarmType } from "./farmTypes.js";
import { FERRY_BOAT_TYPE } from "./ferry.js";
import { determineAvailable, supplyFromState } from "./resourceSupply.js";
import { resetSlotLinks } from "./undoRestore.js";
import { gridIsInside, mapGridGeometry } from "./mapGeometry.js";
import { storeInvasionPoint } from "./hostConfig.js";
import { DRAW_TILE_FLAG } from "./buildingTiles.js";
import { clearBuildingRect } from "./destruction.js";
import { MAP_SIDE, mapTileGridIndex } from "../render/cityGeometry.js";

/** Bits of the edge byte with the place of a tile inside its building, and the step of the place per row. */
const EDGE_PLACE_BITS = 63;
const EDGE_ROW_STEP = 8;
/** Native city orientations of the views whose draw corner is not at the first row and column. */
const ORIENTATION_TOP = 0;
const ORIENTATION_BOTTOM = 4;
const ORIENTATION_LEFT = 6;

/** First resource id after the storable ones. */
const STORABLE_END = 36;
/** Goods a granary holds, and the order amounts a storage may have. */
const GRANARY_CAPACITY = 3200;
const ORDER_AMOUNTS = Object.freeze([800, 1600, 2400, 3200]);
/** Saves older than this version keep the farm progress in units of ten. */
const FARM_PROGRESS_VERSION = 142;
const FARM_PROGRESS_SCALE = 10;
/** Saves older than this version get their floodplain, fertility and deep water computed again. */
const WATER_REVALIDATION_VERSION = 141;
/** Action of a walker on board of a ferry. */
const ON_FERRY = 6;
/** Coordinate of a scenario point that is not set. */
const NO_POINT = -1;

/**
 * Rounds an order amount up to the next amount of the storage window; larger amounts stay (RoundStorageAmount).
 * @param {number} amount stored amount
 * @returns {number} the rounded amount
 */
function roundOrderAmount(amount) {
  return ORDER_AMOUNTS.find((step) => amount <= step) ?? amount;
}

/**
 * Repairs the granaries (RepairGranaryRecords): the free space of each granary in use is its capacity less its goods, and
 * the accept and get amounts of its orders are rounded.
 * @param {{buildings: Array<Object>, storages?: Array<Object>}} state city state
 * @returns {void}
 */
export function repairGranaries(state) {
  for (const building of state.buildings) {
    if (!building || building.state !== BuildingState.InUse || building.buildingType !== BuildingType.Granary) continue;
    const stored = building.granaryResourceStored;
    if (stored) {
      let sum = 0;
      for (let resource = 1; resource < STORABLE_END; resource += 1) sum += stored[resource] ?? 0;
      stored[0] = Math.max(0, GRANARY_CAPACITY - sum);
    }
    const storage = state.storages?.[building.storageId];
    if (!storage) continue;
    for (let resource = 1; resource < STORABLE_END; resource += 1) {
      storage.acceptAmount[resource] = roundOrderAmount(storage.acceptAmount[resource]);
      storage.getAmount[resource] = roundOrderAmount(storage.getAmount[resource]);
    }
  }
}

/**
 * Frees the route slots whose owner is not alive or holds another slot (WalkerRouteClean); the others stay with their walkers.
 * @param {{walkers: Array<Object>, routeOwners?: Int16Array}} state city state
 * @returns {void}
 */
export function cleanRouteSlots(state) {
  const owners = state.routeOwners;
  if (!owners) return;
  for (let slot = 1; slot < owners.length; slot += 1) {
    const walker = owners[slot] > 0 ? state.walkers[owners[slot]] : null;
    if (!walker) continue;
    if (walker.state !== WalkerState.Alive || walker.slotLinkId !== slot) owners[slot] = 0;
    else noteSlotOwner(walker, owners);
  }
}

/**
 * Kills the walkers on a ferry that no active ferry path carries, or whose path has no boat (FerryCheckPassengers).
 * @param {{walkers: Array<Object>, ferryPaths?: Array<Object|null>}} state city state
 * @returns {void}
 */
export function checkFerryPassengers(state) {
  const paths = state.ferryPaths ?? [];
  for (let id = 1; id < state.walkers.length; id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.state === WalkerState.Unused || walker.actionState !== ON_FERRY) continue;
    const pathId = paths.findIndex((path) => path?.active && path.children.includes(id));
    const carried = pathId >= 0
      && state.walkers.some((owner, at) => at > 0 && owner && owner.state !== WalkerState.Unused && owner.type === FERRY_BOAT_TYPE && owner.formationId === pathId);
    if (!carried) walker.state = WalkerState.Dead;
  }
}

/**
 * Unsets the invasion points that lie outside the map diamond (SavedGameInitialize, and the map loader for a new map). The
 * points are cells of the scenario metadata, so the saved game and the map file of the editor get the unset points too.
 * @param {{invasionPoints?: Array<{x: number, y: number}>, mapWidth?: number, mapHeight?: number, scenarioMetadata?: {data: Uint8Array}}} state
 *   city state; invasionPoints holds the point slots of the metadata in order
 * @returns {void}
 */
export function dropOutsideInvasionPoints(state) {
  if (!state.invasionPoints || !state.mapWidth || !state.mapHeight) return;
  const geometry = mapGridGeometry(state.mapWidth, state.mapHeight);
  state.invasionPoints.forEach((point, index) => {
    if (gridIsInside(geometry, geometry.xMin + point.x, geometry.yMin + point.y)) return;
    Object.assign(point, { x: NO_POINT, y: NO_POINT });
    storeInvasionPoint(state.scenarioMetadata, index, NO_POINT, NO_POINT);
  });
}

/**
 * Writes the tile places of the merged houses that an earlier version of this port saved without them (not in the original,
 * whose files always hold them): such a house has the first place on all its tiles, so a turned view found no tile to draw
 * it on. The corner tile of the view gets the draw flag.
 * @param {{buildings: Array<Object>, gridStart?: number}} state city state
 * @param {{edges: Uint8Array, buildingIds: ArrayLike<number>}} grids city grids
 * @param {number} orientation native city orientation (0, 2, 4 or 6)
 * @returns {number} number of houses repaired
 */
export function repairHouseTilePlaces(state, grids, orientation) {
  let repaired = 0;
  for (const house of state.buildings) {
    if (!house || house.state !== BuildingState.InUse || !(house.houseSize >= 2)) continue;
    const size = house.houseSize;
    const origin = mapTileGridIndex(house.x, house.y, state.gridStart);
    const tiles = [];
    for (let row = 0; row < size; row += 1) for (let column = 0; column < size; column += 1) tiles.push([row, column, origin + row * MAP_SIDE + column]);
    if (!tiles.every(([, , tile]) => grids.buildingIds[tile] === house.id && (grids.edges[tile] & EDGE_PLACE_BITS) === 0)) continue;
    const last = size - 1;
    const cornerRow = orientation === ORIENTATION_TOP || orientation === ORIENTATION_LEFT ? last : 0;
    const cornerColumn = orientation === ORIENTATION_BOTTOM || orientation === ORIENTATION_LEFT ? last : 0;
    for (const [row, column, tile] of tiles) {
      grids.edges[tile] = row * EDGE_ROW_STEP + column + (row === cornerRow && column === cornerColumn ? DRAW_TILE_FLAG : 0);
    }
    repaired += 1;
  }
  return repaired;
}

/**
 * Clears the tiles that name a building which is no longer there. The original left them when a game was saved just after a
 * collapse and loaded again: they could not be removed, turned black at the next load, and a flood on them removed the
 * building that had taken the freed number. They become rubble, as the collapse had left them.
 * @param {Object} state city state with grids, buildings and map size
 * @returns {number} number of cleared tiles
 */
export function clearGhostTiles(state) {
  const { grids, buildings } = state;
  const origin = state.mapOrigin ?? state.gridStart ?? 0;
  let cleared = 0;
  for (let y = 0; y < (state.mapHeight ?? MAP_SIDE); y += 1) {
    for (let x = 0; x < (state.mapWidth ?? MAP_SIDE); x += 1) {
      const id = grids.buildingIds[origin + y * MAP_SIDE + x];
      if (!(id > 0)) continue;
      const owner = buildings[id];
      if (owner && owner.state !== BuildingState.Unused && owner.state !== BuildingState.Rubble) continue;
      clearBuildingRect(state, id, x, y, 1, 1);
      cleared += 1;
    }
  }
  return cleared;
}

/**
 * Stores the position of the first festival square in use in the city record, or -1 when there is none
 * (CityFindFestivalSquareAnchor); the festival and undo code read it.
 * @param {Object} state city state with buildings and city
 * @returns {void}
 */
export function findFestivalSquareAnchor(state) {
  const square = state.buildings.find((building) => building && building.state === BuildingState.InUse && building.buildingType === BuildingType.FestivalSquare);
  state.city.festivalSquareX = square ? square.x : -1;
  state.city.festivalSquareY = square ? square.y : -1;
}

/**
 * Whether the load computes the floodplain, the fertility and the deep water of a file again (SavedGameInitialize, step
 * InitFloodRevalidation).
 * @param {number|null|undefined} fileVersion version word of the file
 * @returns {boolean} true for a file of an older version
 */
export function needsWaterRevalidation(fileVersion) {
  return fileVersion !== null && fileVersion !== undefined && fileVersion < WATER_REVALIDATION_VERSION;
}

/**
 * Runs the record repairs of a loaded game in the native order. The granary supply waits for the kingdom access (cityScreen.js).
 * @param {Object} state city state after attachHostConfig
 * @param {number|null|undefined} fileVersion version word of the file (parsed.version)
 * @returns {void}
 */
export function repairLoadedState(state, fileVersion) {
  dropOutsideInvasionPoints(state);
  if (fileVersion !== null && fileVersion !== undefined && fileVersion < FARM_PROGRESS_VERSION) {
    for (const building of state.buildings) {
      if (building && isFarmType(building.buildingType)) building.farmProgress = ((building.farmProgress * FARM_PROGRESS_SCALE) << 16) >> 16;
    }
  }
  cleanRouteSlots(state);
  state.city.tutorialActiveA = 1;
  state.city.tutorialActiveB = 1;
  rebuildDestinationCounters(state);
  // Native SavedGameInitialize: the warship wharf count starts from the wharves in use.
  state.warshipWharfCount = countActiveWarshipWharves(state);
  findFestivalSquareAnchor(state);
  repairGranaries(state);
  if (state.scenarioMode) state.tutorialCounter = 0;
  updateExportKeep(state);
  // InitResources: the goods the empire offers now are marked known in the city record.
  state.city.resourceKnown ??= [];
  state.city.foodKnown ??= [];
  determineAvailable(supplyFromState(state), state.city);
  checkFerryPassengers(state);
  // The native load ends with the link resets of the undo (SavedGameLoadFile after SavedGameInitialize).
  resetSlotLinks(state);
}
