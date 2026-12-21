/**
 * Storage queries for the goods-moving walkers (cart pushers, warehousemen, market buyers). A storage yard is a
 * chain of building parts (nextPartBuildingId / prevPartBuildingId), each holding one resource and its stored
 * amount. The storage record of the root building (state.storages, indexed by building.storageId) holds the
 * per-resource policy: policy 0 accepts goods up to the accept limit, policy 2 keeps goods for pick-up up to the
 * get limit, and every other policy refuses the resource.
 *
 * Original owner: game/commerce/StorageDeliveryDestination.c (Accepts, StorageDeliveryDestination) and
 * game/commerce/MarketStorageSearch.c (StorageyardResourceAmount use). The storage record amounts are not
 * decoded by hostConfig.js yet, so the limits fall back to STORAGE_LIMIT_DEFAULT (not verified against the native).
 *
 * Read from the city state: buildings (state, buildingType, storageId, resourceId, storedAmount,
 * nextPartBuildingId, prevPartBuildingId, hasRoadAccess, distanceFromEntry, x, y, gridOffset) and storages.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";

/** Resource id of gold, which no storage accepts (StorageDeliveryDestination). */
export const GOLD_RESOURCE = 21;
/** Storage policy that accepts goods into the yard (the native state value compared with 0). */
export const STORAGE_POLICY_ACCEPT = 0;
/** Storage policy that keeps goods for pick-up (the native state value compared with 2). */
export const STORAGE_POLICY_GET = 2;
/** Accept and get limit used when the storage record carries no amount (assumed, not verified). */
export const STORAGE_LIMIT_DEFAULT = 400;
/** Longest part chain walked; a storage yard has at most four parts in the native layout. */
const MAX_PARTS = 16;

/**
 * Returns the building record with the given id, or null when the id is 0 or out of range.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} id building id
 * @returns {Object|null} the building record or null
 */
export function buildingOf(state, id) {
  if (!id || !state.buildings) return null;
  return state.buildings[id] ?? null;
}

/**
 * Finds the root part of a storage yard (native followLink): walks the previous-part links to the first part.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} id any part id of the storage
 * @returns {number} the root building id (the input id when the chain has no earlier part)
 */
export function storageRootOf(state, id) {
  let current = id;
  for (let step = 0; step < MAX_PARTS; step += 1) {
    const previous = buildingOf(state, current)?.prevPartBuildingId ?? 0;
    if (!previous) break;
    current = previous;
  }
  return current;
}

/**
 * Lists the part ids of a storage yard from its root, following the next-part links.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} rootId root building id of the storage
 * @returns {number[]} the part ids in chain order
 */
export function storageParts(state, rootId) {
  const parts = [];
  let current = rootId;
  while (current && parts.length < MAX_PARTS) {
    const building = buildingOf(state, current);
    if (!building) break;
    parts.push(current);
    current = building.nextPartBuildingId ?? 0;
  }
  return parts;
}

/**
 * Returns the storage record of a building (state.storages indexed by storageId), or null when none exists.
 * @param {{storages?: Array<Object>}} state city state
 * @param {{storageId?: number}} building building record
 * @returns {Object|null} the storage record or null
 */
export function storageRecordOf(state, building) {
  if (!building || !state.storages) return null;
  return state.storages[building.storageId ?? 0] ?? null;
}

/**
 * Returns the stored amount of one resource in a storage yard, summed over its parts.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} rootId root building id of the storage
 * @param {number} resource resource id
 * @returns {number} stored amount of the resource
 */
export function storageAmount(state, rootId, resource) {
  let total = 0;
  for (const id of storageParts(state, rootId)) {
    const part = buildingOf(state, id);
    if (part && part.resourceId === resource) total += part.storedAmount ?? 0;
  }
  return total;
}

/**
 * Tells whether a storage yard accepts goods of a resource (native Accepts). The walker that is already a
 * source of the storage is refused unless the policy keeps goods for pick-up.
 * @param {Object} state city state with buildings and storages
 * @param {number} buildingId any part of the storage
 * @param {number} resource resource id (1 to ResourceStorableEnd)
 * @param {number} [sourceRootId=0] root id of the walker's source storage, 0 when none
 * @returns {boolean} true when the storage takes another load of the resource
 */
export function storageAccepts(state, buildingId, resource, sourceRootId = 0) {
  if (resource === GOLD_RESOURCE || resource <= 0) return false;
  const root = storageRootOf(state, buildingId);
  const record = storageRecordOf(state, buildingOf(state, root));
  if (!record || !record.resourceState) return false;
  const policy = record.resourceState[resource] ?? 0;
  if (root === sourceRootId && policy !== STORAGE_POLICY_GET) return false;
  if (policy !== STORAGE_POLICY_ACCEPT && policy !== STORAGE_POLICY_GET) return false;
  const limit = policy === STORAGE_POLICY_ACCEPT
    ? record.acceptAmount?.[resource] ?? STORAGE_LIMIT_DEFAULT
    : record.getAmount?.[resource] ?? STORAGE_LIMIT_DEFAULT;
  return storageAmount(state, root, resource) < limit;
}

/**
 * Adds goods to a storage yard (native StorageDeliver): fills a part holding the resource, then an empty part,
 * up to the accept limit. Returns the amount that did not fit.
 * @param {Object} state city state with buildings and storages
 * @param {number} buildingId any part of the storage
 * @param {number} resource resource id
 * @param {number} amount goods to add
 * @returns {number} the amount actually stored
 */
export function addStorageLoad(state, buildingId, resource, amount) {
  const root = storageRootOf(state, buildingId);
  if (amount <= 0 || !storageAccepts(state, root, resource)) return 0;
  const parts = storageParts(state, root);
  const room = (STORAGE_LIMIT_DEFAULT - storageAmount(state, root, resource));
  let left = Math.min(amount, Math.max(0, room));
  const stored = left;
  for (const pass of [true, false]) {
    for (const id of parts) {
      const part = buildingOf(state, id);
      if (!part || left <= 0) continue;
      const matches = part.resourceId === resource;
      if (pass ? !matches : part.resourceId !== 0) continue;
      part.resourceId = resource;
      const take = Math.min(left, STORAGE_LIMIT_DEFAULT - (part.storedAmount ?? 0));
      part.storedAmount = (part.storedAmount ?? 0) + take;
      left -= take;
    }
  }
  return stored - left;
}

/**
 * Removes goods from a storage yard (native StorageRemove): takes from the parts holding the resource, last part
 * first so the root keeps its load.
 * @param {Object} state city state with buildings
 * @param {number} rootId root building id of the storage
 * @param {number} resource resource id
 * @param {number} amount goods to remove
 * @returns {number} the amount actually removed
 */
export function removeStorageLoad(state, rootId, resource, amount) {
  let left = Math.max(0, amount);
  const parts = storageParts(state, rootId).reverse();
  for (const id of parts) {
    const part = buildingOf(state, id);
    if (!part || part.resourceId !== resource || left <= 0) continue;
    const take = Math.min(left, part.storedAmount ?? 0);
    part.storedAmount = (part.storedAmount ?? 0) - take;
    left -= take;
    if (part.storedAmount <= 0) part.resourceId = 0;
  }
  return Math.max(0, amount) - left;
}

/**
 * Finds the nearest storage room that accepts a resource (native StorageDeliveryDestination). Candidates are in
 * use, have road access and lie on the walker's road network; distance is the Manhattan distance to the walker.
 * @param {Object} state city state with buildings and storages
 * @param {{x: number, y: number}} walker walker record fields (position)
 * @param {number} resource resource id
 * @param {number} [sourceRootId=0] root id of the walker's source storage, 0 when none
 * @returns {number} building id of the chosen storage part, or 0 when none accepts the resource
 */
export function findStorageDestination(state, walker, resource, sourceRootId = 0) {
  let best = 0;
  let bestDistance = Infinity;
  for (let id = 1; state.buildings && id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building || building.state !== BuildingState.InUse) continue;
    if (building.buildingType !== BuildingType.StorageRoom || !building.hasRoadAccess) continue;
    if ((building.distanceFromEntry ?? 0) <= 0) continue;
    if (!storageAccepts(state, id, resource, sourceRootId)) continue;
    const distance = Math.abs(building.x - walker.x) + Math.abs(building.y - walker.y);
    if (distance < bestDistance) {
      best = id;
      bestDistance = distance;
    }
  }
  return best;
}

/**
 * Stock of one resource summed over every storage yard of the city (native StorageyardResourceAmount use). Each
 * in-use yard contributes the stored amounts of all its parts (storageAmount), not only the root part.
 * @param {{buildings: Array<Object>}} state city state with buildings
 * @param {number} resource resource id
 * @returns {number} the stored amount over all yards
 */
export function yardStockOf(state, resource) {
  let total = 0;
  for (const yard of yardRoots(state)) total += storageAmount(state, yard, resource);
  return total;
}

/**
 * Withdraws a resource from the storage yards of the city (native StorageWithdrawCity): yards are visited in id order
 * and each gives up goods through removeStorageLoad until the amount is met. The web keeps no city-wide stock total,
 * so this is the only source of stone that monuments take.
 * @param {Object} state city state with buildings
 * @param {number} resource resource id
 * @param {number} amount amount to withdraw
 * @returns {number} the amount actually withdrawn
 */
export function withdrawFromYards(state, resource, amount) {
  const wanted = Math.max(0, amount);
  let left = wanted;
  for (const yard of yardRoots(state)) {
    if (left <= 0) break;
    left -= removeStorageLoad(state, yard, resource, left);
  }
  return wanted - left;
}

/**
 * Lists the root ids of the in-use storage yards, in building id order.
 * @param {{buildings: Array<Object>}} state city state with buildings
 * @returns {number[]} root building ids of the yards
 */
function yardRoots(state) {
  const roots = [];
  for (let id = 1; state.buildings && id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !isStorageYard(b) || (b.prevPartBuildingId ?? 0) !== 0) continue;
    roots.push(id);
  }
  return roots;
}

/**
 * Tells whether a building is a storage yard (native StorageYard and StorageYardUp types).
 * @param {{buildingType: number}} b building record
 * @returns {boolean} true for the two yard types
 */
function isStorageYard(b) {
  return b.buildingType === BuildingType.StorageYard || b.buildingType === BuildingType.StorageYardUp;
}
