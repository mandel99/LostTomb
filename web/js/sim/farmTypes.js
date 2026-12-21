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

/**
 * Whether a building type is a farm (the types of the crop table).
 * @param {number} type building type
 * @returns {boolean} true for farm types
 */
export function isFarmType(type) {
  return Object.prototype.hasOwnProperty.call(CROP_ROW, type);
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

/**
 * Whether a building stands on floodplain. Uses the floodplain hook, or the terrain flag of its grid tile.
 * @param {Object} state city state
 * @param {number} id building id
 * @returns {boolean} true on floodplain
 */
export function onFloodplain(state, id) {
  const hooks = state.farmHooks || {};
  if (hooks.isOnFloodplain) return !!hooks.isOnFloodplain(state, id);
  const b = state.buildings[id];
  const terrain = state.grids && state.grids.terrain;
  return !!terrain && (terrain[b.gridOffset] & TERRAIN_FLOODPLAIN) !== 0;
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

