/**
 * Goods storage search of the gift event (native CityUndoStoreAnywhere in game/ui/CityUndoLive.c and the capacity probe
 * CityUndoProbeStoreCapacity in game/commerce/UndoStoreProbe.c; the hooks of EventsGiftCapacity and EventsGiftStore in
 * game/platform/WindowsSimulation.c). The gift goes into every staffed yard with road access that takes the resource, and
 * every staffed granary for the foods, in record order, each up to its policy limit.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { buildingOf, storageDeliver, storageRecordOf, STORAGE_POLICY_ACCEPT, STORAGE_POLICY_GET, BAY_CAPACITY } from "./storage.js";
import { granaryAddResource } from "./warehousemanDeliveries.js";

/** First id past the foods (native ResourceFoodEnd) and the id before the first resource (native ResourceNone). */
const RESOURCE_FOOD_END = 9;
const RESOURCE_NONE = 0;
/** Amount the capacity probe asks for (native 1000000, with the count-only flag). */
const PROBE_AMOUNT = 1000000;

/**
 * Adds two numbers with the 32-bit wrap of the native signed arithmetic.
 * @param {number} a first value
 * @param {number} b second value
 * @returns {number} the wrapped sum
 */
function add32(a, b) {
  return (a + b) | 0;
}

/**
 * Stores goods in the yards and granaries of the city (native CityUndoStoreAnywhere): in record order each staffed
 * building with road access and a distance from the entry that accepts or keeps the resource takes what its limit and its
 * free room allow, until the requested amount is placed.
 * @param {Object} state city state with buildings, storages and highestBuildingId
 * @param {number} resource resource id
 * @param {number} requested goods to store
 * @param {boolean | number} countOnly true to count the room without storing anything
 * @returns {number} the goods stored (or that would be stored)
 */
export function storeAnywhere(state, resource, requested, countOnly) {
  let stored = 0;
  let remaining = requested;
  let wanted = requested;
  const bound = state.highestBuildingId ?? (state.buildings?.length ?? 1) - 1;
  for (let id = 1; id <= bound; id += 1) {
    const building = buildingOf(state, id);
    if (!building || building.state !== BuildingState.InUse || !building.hasRoadAccess ||
        building.distanceFromEntry <= 0 || building.numWorkers <= 0) continue;
    const yard = building.buildingType === BuildingType.StorageYard;
    const granary = (building.buildingType === BuildingType.Granary || building.buildingType === BuildingType.GranaryUp) &&
      resource > RESOURCE_NONE && resource < RESOURCE_FOOD_END;
    if (!yard && !granary) continue;
    const record = storageRecordOf(state, building);
    const policy = record?.resourceState?.[resource] ?? 0;
    if (policy !== STORAGE_POLICY_ACCEPT && policy !== STORAGE_POLICY_GET) continue;
    const limit = policy === STORAGE_POLICY_ACCEPT ? (record?.acceptAmount?.[resource] ?? 0) : (record?.getAmount?.[resource] ?? 0);
    let available;
    if (yard) {
      available = 0;
      let room = building.nextPartBuildingId ?? 0;
      while (room !== 0) {
        const part = buildingOf(state, room);
        if (!part) break;
        if (part.subtype === 0) available = add32(available, BAY_CAPACITY);
        else if (part.subtype === resource) {
          available = add32(available, (BAY_CAPACITY - (part.storedAmount ?? 0)) | 0);
          remaining = wanted;
        }
        room = part.nextPartBuildingId ?? 0;
      }
      if (limit <= available) available = limit;
      if (remaining <= available) available = remaining;
      if (!countOnly) storageDeliver(state, id, resource, available);
    } else {
      const held = building.granaryResourceStored;
      available = ((limit - (held?.[resource] ?? 0)) | 0);
      if ((held?.[0] ?? 0) <= available) available = held?.[0] ?? 0;
      if (available <= 0) continue;
      if (remaining <= available) available = remaining;
      if (!countOnly) granaryAddResource(state, id, resource, available);
    }
    remaining = (remaining - available) | 0;
    stored = add32(stored, available);
    wanted = remaining;
    if (remaining < 1) return stored;
  }
  return stored;
}

/**
 * The gift storage hooks of the gift event (native EventsGiftCapacity and EventsGiftStore).
 */
export const giftStorage = Object.freeze({
  /**
   * Room for a resource in goods (native CityUndoProbeStoreCapacity: the count-only search for a million goods).
   * @param {Object} state city state
   * @param {number} resource resource id
   * @returns {number} goods of room
   */
  capacity: (state, resource) => storeAnywhere(state, resource, PROBE_AMOUNT, true),
  /**
   * Stores a gift (native EventsGiftStore with the flag 0).
   * @param {Object} state city state
   * @param {number} resource resource id
   * @param {number} amount goods to store
   * @returns {number} goods stored
   */
  store: (state, resource, amount) => storeAnywhere(state, resource, amount, false),
});
