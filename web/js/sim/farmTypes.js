/**
 * Farm building types and the floodplain farm test, shared by the farm growth (farms.js) and the walker spawns
 * (walkerSpawn.js) without an import cycle. Original owners: game/building/FarmHarvest.c (the crop switch) and
 * BuildingIsFloodplainFarm.
 */
import { BuildingType } from "./buildMenu.js";

/** Terrain flag of a floodplain tile (TerrainFlagFloodplain), used when no hook decides the floodplain. */
const TERRAIN_FLOODPLAIN = 65536;
/**
 * Crop row of each farm building type (FarmHarvest.c switch). Farm types are the keys.
 * The crop row indexes the harvest-enabled table; row 6 is not used by any farm.
 */
export const CROP_ROW = Object.freeze({
  [BuildingType.BarleyFarm]: 0,
  [BuildingType.FlaxFarm]: 1,
  [BuildingType.GrainFarm]: 2,
  [BuildingType.LettuceFarm]: 3,
  [BuildingType.PomegranatesFarm]: 4,
  [BuildingType.ChickpeasFarm]: 5,
  [BuildingType.FigFarm]: 7,
  [BuildingType.ReedGatherer]: 8,
  [BuildingType.HennaFarm]: 9,
});

/** Farm types (BuildingTypeIsFarm): the eight crop farms; the reed gatherer has a crop row but is no farm. */
const FARM_TYPES = new Set([
  BuildingType.BarleyFarm, BuildingType.FlaxFarm, BuildingType.GrainFarm, BuildingType.LettuceFarm,
  BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm, BuildingType.FigFarm, BuildingType.HennaFarm,
]);

/**
 * Whether a building type is a farm (BuildingTypeIsFarm).
 * @param {number} type building type
 * @returns {boolean} true for farm types
 */
export function isFarmType(type) {
  return FARM_TYPES.has(type);
}

/**
 * Whether a building is a farm and in use by the city.
 * @param {Object} state city state
 * @param {number} id building id
 * @returns {boolean} true for an in-use farm building
 */
export function isFarmBuilding(state, id) {
  const b = state.buildings[id];
  return !!b && isFarmType(b.buildingType);
}

/** Map row stride of the grids and the farm side (the 3 by 3 region of RegionHasBlockingTile). */
const ROW_STRIDE = 228;
const FARM_SIDE = 3;
/** Flood tiles that are not floodplain, by flood lists array (the objects that block in RegionHasBlockingTile). */
const inactiveTilesByLists = new WeakMap();

/**
 * Grid offsets of the flood-list tiles that are not floodplain tiles. A flood tile record with the floodplain byte
 * zero blocks a region test of the floodplain mask (OccupancyQuery.c RegionHasBlockingTile, mask bit 65536).
 * @param {Object} state city state with flood.lists or floodLists
 * @returns {Set<number>} grid offsets, empty without flood lists
 */
export function inactiveFloodTiles(state) {
  const lists = state.flood?.lists ?? state.floodLists;
  if (!lists) return new Set();
  let tiles = inactiveTilesByLists.get(lists);
  if (!tiles) {
    tiles = new Set();
    for (const list of lists) for (const tile of list?.tiles ?? []) if (!tile.isFloodplain) tiles.add(tile.gridOffset);
    inactiveTilesByLists.set(lists, tiles);
  }
  return tiles;
}

/**
 * Whether a building stands on floodplain (BuildingHasActiveOccupant: the 3 by 3 region test with the floodplain mask).
 * A tile blocks when its terrain has the floodplain flag or when it lies in a flood list as a non-floodplain tile. The
 * floodplain hook of `state.farmHooks` overrides the test.
 * @param {Object} state city state
 * @param {number} id building id
 * @returns {boolean} true on floodplain
 */
export function onFloodplain(state, id) {
  const hooks = state.farmHooks || {};
  if (hooks.isOnFloodplain) return !!hooks.isOnFloodplain(state, id);
  const b = state.buildings[id];
  const terrain = state.grids && state.grids.terrain;
  if (!terrain) return false;
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  const inactive = inactiveFloodTiles(state);
  for (let row = 0; row < FARM_SIDE; row += 1) {
    for (let column = 0; column < FARM_SIDE; column += 1) {
      const index = origin + (b.y + row) * ROW_STRIDE + b.x + column;
      if (inactive.has(index) || (terrain[index] & TERRAIN_FLOODPLAIN) !== 0) return true;
    }
  }
  return false;
}

/**
 * Whether a building is a farm standing on floodplain (BuildingIsFloodplainFarm).
 * @param {Object} state city state
 * @param {number} id building id
 * @returns {boolean} true for a floodplain farm
 */
export function isFloodplainFarm(state, id) {
  return isFarmBuilding(state, id) && onFloodplain(state, id);
}

