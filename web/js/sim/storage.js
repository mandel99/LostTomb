/**
 * Native storage yard model. A storage yard is a root building (StorageYard or StorageYardUp) that holds no goods
 * itself and links to up to eight storage bays (StorageRoom buildings) through nextPartBuildingId. Each bay holds one
 * kind of goods in its subtype and the amount in its storedAmount (a bay takes at most 400). The storage record of
 * the root (state.storages, indexed by the root's storageId) holds the per-resource policy and the accept and get
 * limits. A granary keeps its own stock per food kind (granaryResourceStored) and is handled by the granary helpers.
 *
 * Original owners: game/commerce/StorageQueries.c (StorageyardResourceAmount, StorageyardGetSpaceInfo),
 * game/commerce/StorageWithdraw.c (StorageWithdraw, StorageWithdrawCity), game/ui/CityUndoLive.c
 * (CityUndoStorageDeliver, CityUndoStorageLimitExceeded), game/commerce/StorageDeliveryDestination.c (Accepts),
 * game/religion/GodCurses.c (StorageRemoveLoads), game/building/LinkedParts.c (BuildingFollowLink).
 *
 * The pile image of a bay tile (native tileImages) is refreshed after every change (setBayImage). The stock counters of the city (storageSpace and resourcesStored) follow every change as natively,
 * for the current city (state.city).
 *
 * Read from the city state: buildings (state, buildingType, storageId, subtype, storedAmount, numWorkers, ruinTimer,
 * nextPartBuildingId, prevPartBuildingId, hasRoadAccess, distanceFromEntry, x, y), storages (resourceState,
 * acceptAmount, getAmount), city (storageSpace, resourcesStored, storageCityCursor) and laborConfig.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { scaleValueToPercent } from "./percentage.js";
import { groupRuntimeId } from "./buildingImages.js";
import { mapTileGridIndex } from "../render/cityGeometry.js";
import { determineAvailable, supplyFromState } from "./resourceSupply.js";

/** Resource id of gold, which no storage yard takes (StorageDeliveryDestination). */
export const GOLD_RESOURCE = 21;
/** Storage policy that accepts goods into the yard (the native state value compared with 0). */
export const STORAGE_POLICY_ACCEPT = 0;
/** Storage policy that keeps goods for pick-up (the native state value compared with 2). */
export const STORAGE_POLICY_GET = 2;
/** Bay links followed from a yard root (native loops over eight links). */
export const YARD_BAY_LINKS = 8;
/** Most goods one storage bay holds (native bay limit). */
export const BAY_CAPACITY = 400;
/** Image groups of the bay piles (native ImageGroupStorageYardSpace, StorageYardGoods and StorageYardGoodsLate). */
const GROUP_YARD_SPACE = 352;
const GROUP_YARD_GOODS = 353;
const GROUP_YARD_GOODS_LATE = 714;
/** First resource (oil) whose pile images lie in the late group, and the image rows each resource has. */
const LATE_PILE_FIRST_RESOURCE = 31;
const PILE_IMAGES_PER_RESOURCE = 4;
/** Part chain length after which the link walk gives up (native BuildingFollowLink bound). */
const FOLLOW_LINK_LIMIT = 525;
/** First id the city-wide withdraw wraps to and the id bound it stops at (native StorageWithdrawCity). */
const WITHDRAW_CURSOR_FIRST = 1;
const WITHDRAW_CURSOR_END = 4000;
/** Share of the laborers a root needs before its bays accept goods, in percent. */
const FULL_STAFF = 100;

/** Storage slots of the city (BuildingStorageCount). */
const STORAGE_SLOT_COUNT = 200;
/** Storage policy that refuses goods (StorageOrderRefuse). */
const STORAGE_POLICY_REFUSE = 1;
/** Accept and get limit a new granary or yard starts with. */
const STORAGE_DEFAULT_LIMIT = 3200;
/** Resource count of a storage record. */
const STORAGE_RESOURCE_COUNT = 36;
/** First and last food resource ids (Grain to GameMeat). */
const STORAGE_FOOD_FIRST = 1;
const STORAGE_FOOD_LAST = 8;

/**
 * Allocates the storage record of a new bazaar, granary or storage yard (ConstructionStorageAllocate): the first free
 * slot from 1, cleared and marked in use for the building. A bazaar accepts every listed food; a granary refuses all
 * but accepts the listed foods with limits of the default amount; a storage yard accepts every listed goods except the
 * foods. The available resource lists are rebuilt first (CityResourceDetermineAvailable).
 * @param {Object} state city state with storages, buildings, city and the empire supply
 * @param {number} buildingId id of the building that owns the storage
 * @returns {number} the slot, or 0 when every slot is in use or the state holds no storage table
 */
export function allocateStorageRecord(state, buildingId) {
  if (!state.storages) return 0;
  state.city.resourceKnown ??= [];
  state.city.foodKnown ??= [];
  const available = determineAvailable(supplyFromState(state), state.city);
  let slot = 1;
  while (slot < STORAGE_SLOT_COUNT && state.storages[slot]?.inUse) slot += 1;
  if (slot >= STORAGE_SLOT_COUNT) return 0;
  const record = {
    id: slot, buildingId, inUse: 1, emptyAll: 0,
    resourceState: new Array(STORAGE_RESOURCE_COUNT).fill(0),
    acceptAmount: new Array(STORAGE_RESOURCE_COUNT).fill(0),
    getAmount: new Array(STORAGE_RESOURCE_COUNT).fill(0),
  };
  state.storages[slot] = record;
  const kind = state.buildings[buildingId].buildingType;
  if (kind === BuildingType.Bazaar || kind === BuildingType.BazaarUp) {
    for (const resource of available.resources) {
      if (resource >= STORAGE_FOOD_FIRST && resource <= STORAGE_FOOD_LAST) record.resourceState[resource] = STORAGE_POLICY_ACCEPT;
    }
    return slot;
  }
  if (kind !== BuildingType.Granary && kind !== BuildingType.StorageYard) return slot;
  record.resourceState.fill(STORAGE_POLICY_REFUSE);
  record.acceptAmount.fill(STORAGE_DEFAULT_LIMIT);
  record.getAmount.fill(STORAGE_DEFAULT_LIMIT);
  if (kind === BuildingType.Granary) {
    for (const resource of available.foods) record.resourceState[resource] = STORAGE_POLICY_ACCEPT;
  } else {
    for (const resource of available.resources) {
      if (resource < STORAGE_FOOD_FIRST || resource > STORAGE_FOOD_LAST) record.resourceState[resource] = STORAGE_POLICY_ACCEPT;
    }
  }
  return slot;
}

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
 * Finds the root part of a multi-part building (native BuildingFollowLink): walks the previous-part links to the
 * first part.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} id any part id of the building
 * @returns {number} the root building id, or 0 when the chain is too long
 */
export function storageRootOf(state, id) {
  let current = id;
  for (let count = 0; count < FOLLOW_LINK_LIMIT; count += 1) {
    const previous = buildingOf(state, current)?.prevPartBuildingId ?? 0;
    if (previous < 1) return current;
    current = previous;
  }
  return 0;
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
 * Tells whether a building is a storage yard root (native StorageYard and StorageYardUp types).
 * @param {{buildingType: number}|null} b building record
 * @returns {boolean} true for the two yard types
 */
export function isStorageYard(b) {
  return !!b && (b.buildingType === BuildingType.StorageYard || b.buildingType === BuildingType.StorageYardUp);
}

/**
 * Stored amount of one resource in a yard (native StorageyardResourceAmount): sums the bays of the eight links after
 * the given building that hold the resource; a missing link ends the count with 0.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} buildingId yard root building id
 * @param {number} resource resource id
 * @returns {number} the stored amount, or 0 when the chain ends early
 */
export function storageyardResourceAmount(state, buildingId, resource) {
  let total = 0;
  let node = buildingId;
  for (let slot = 0; slot < YARD_BAY_LINKS; slot += 1) {
    node = buildingOf(state, node)?.nextPartBuildingId ?? 0;
    if (node < 1) return 0;
    const bay = buildingOf(state, node);
    if (bay && bay.subtype !== 0 && bay.subtype === resource) total += bay.storedAmount ?? 0;
  }
  return total;
}

/**
 * Space class of a yard (native StorageyardGetSpaceInfo): 0 when a link is missing or a bay is still empty, 2 when the
 * stored goods stay under 3200, else 1.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} buildingId yard root building id
 * @returns {number} 0, 1 or 2
 */
export function storageyardSpaceInfo(state, buildingId) {
  let unfinished = 0;
  let total = 0;
  let node = buildingId;
  for (let step = 0; step < YARD_BAY_LINKS; step += 1) {
    node = buildingOf(state, node)?.nextPartBuildingId ?? 0;
    if (node < 1) return 0;
    const bay = buildingOf(state, node);
    if ((bay?.subtype ?? 0) === 0) unfinished += 1;
    else total += bay.storedAmount ?? 0;
  }
  if (unfinished > 0) return 0;
  return total < BAY_CAPACITY * YARD_BAY_LINKS ? 2 : 1;
}

/**
 * Limit of a resource in the storage record of a building (native StorageResourceLimit): the get amount when the
 * resource's policy is not the accept policy, else the accept amount.
 * @param {Object} state city state with storages
 * @param {number} buildingId yard root building id
 * @param {number} resource resource id
 * @returns {number} the limit in goods (0 without a record)
 */
export function storageResourceLimit(state, buildingId, resource) {
  const record = storageRecordOf(state, buildingOf(state, buildingId));
  if (!record) return 0;
  return (record.resourceState?.[resource] ?? 0) !== 0
    ? record.getAmount?.[resource] ?? 0 : record.acceptAmount?.[resource] ?? 0;
}

/**
 * Tells whether a yard holds more of a resource than its limit once an amount is added (native
 * CityUndoStorageLimitExceeded).
 * @param {Object} state city state with buildings and storages
 * @param {number} buildingId yard root building id
 * @param {number} amount goods to add
 * @param {number} resource resource id
 * @returns {boolean} true when the limit is exceeded
 */
export function storageLimitExceeded(state, buildingId, amount, resource) {
  return storageResourceLimit(state, buildingId, resource)
    < ((storageyardResourceAmount(state, buildingId, resource) + amount) | 0);
}

/**
 * Tells whether a storage bay takes another load of a resource (native StorageDeliveryDestination Accepts): the
 * root's policy must take the resource (the walker's own source yard only when it keeps goods for pick-up), the
 * yard stays under the limit, the root is fully staffed, and the bay is empty or holds the resource under its
 * capacity. The understaffed counter of the native destination search is state.destinationUnderstaffed.
 * @param {Object} state city state with buildings, storages and laborConfig
 * @param {number} bayId storage bay building id
 * @param {number} resource resource id
 * @param {number} [sourceRootId=0] root id of the walker's source yard, 0 when none
 * @param {{rootId: number, amount: number}} [counted] stock of the last yard asked about, kept by a caller that asks for the
 *   bays of a yard one after the other while no stock changes
 * @returns {boolean} true when the bay takes the resource
 */
export function storageAccepts(state, bayId, resource, sourceRootId = 0, counted = { rootId: 0, amount: 0 }) {
  const bay = buildingOf(state, bayId);
  const rootId = storageRootOf(state, bayId);
  const root = buildingOf(state, rootId);
  const record = storageRecordOf(state, root);
  if (!bay || !root || !record) return false;
  const policy = record.resourceState?.[resource] ?? 0;
  if (sourceRootId === rootId && policy !== STORAGE_POLICY_GET) return false;
  if (policy !== STORAGE_POLICY_ACCEPT && policy !== STORAGE_POLICY_GET) return false;
  const limit = policy === STORAGE_POLICY_ACCEPT ? record.acceptAmount?.[resource] ?? 0 : record.getAmount?.[resource] ?? 0;
  if (counted.rootId !== rootId) {
    counted.rootId = rootId;
    counted.amount = storageyardResourceAmount(state, rootId, resource);
  }
  if (counted.amount >= limit) return false;
  const laborers = state.laborConfig?.laborersOf?.(root.buildingType) ?? 0;
  if (scaleValueToPercent(root.numWorkers ?? 0, laborers).value < FULL_STAFF) {
    state.destinationUnderstaffed = (state.destinationUnderstaffed ?? 0) + 1;
    return false;
  }
  return !((bay.subtype ?? 0) !== 0 && (bay.subtype !== resource || (bay.storedAmount ?? 0) >= BAY_CAPACITY));
}

/**
 * Moves the stock counters of the current city by a change of stored goods (native storageSpace and resourcesStored
 * words): stored goods take space away and add to the stored total, and the reverse.
 * @param {{city?: Object}} state city state
 * @param {number} resource resource id
 * @param {number} delivered goods added to a bay (negative when goods leave)
 * @returns {void}
 */
function moveCounters(state, resource, delivered) {
  const city = state.city;
  if (!city?.storageSpace || !city.resourcesStored) return;
  city.storageSpace[resource] = ((city.storageSpace[resource] ?? 0) - delivered) >>> 0;
  city.resourcesStored[resource] = ((city.resourcesStored[resource] ?? 0) + delivered) >>> 0;
}

/**
 * Pile level of a bay stock (native StorageImageLevel): the image step grows at 200, 300 and 400 goods.
 * @param {number} amount goods in the bay
 * @returns {number} 0 to 3
 */
export function storageImageLevel(amount) {
  if (amount === BAY_CAPACITY) return 3;
  if (amount >= 300 && amount < 400) return 2;
  if (amount >= 200 && amount < 300) return 1;
  return 0;
}

/**
 * Image of a storage bay when a map is loaded (native ConstructionPlaceStorageYard, not creating): the pile of the bay's
 * resource at the level of its stock, or the empty space image when the bay has no resource.
 * @param {Object} context game context with imageTags and runtimeImages
 * @param {Object} bay storage bay record (subtype and storedAmount)
 * @returns {number} runtime image id, or 0 when the group is not loaded
 */
export function loadedBayImage(context, bay) {
  const resource = bay.subtype ?? 0;
  if (resource === 0) return groupRuntimeId(context, GROUP_YARD_SPACE) ?? 0;
  const late = resource >= LATE_PILE_FIRST_RESOURCE;
  const base = groupRuntimeId(context, late ? GROUP_YARD_GOODS_LATE : GROUP_YARD_GOODS);
  if (base === null) return 0;
  return base + (resource - (late ? LATE_PILE_FIRST_RESOURCE : 1)) * PILE_IMAGES_PER_RESOURCE + storageImageLevel(bay.storedAmount ?? 0);
}

/**
 * Writes the image of a bay tile into the images grid (native tileImages write of CityUndoStorageDeliver,
 * StorageWithdraw and StorageRemoveLoads): the pile of the resource at the level of the stock, or the empty space image
 * when the bay holds nothing. Nothing is written without the images grid or the image context of the host.
 * @param {Object} state city state with grids.images and evolveContext.imageContext
 * @param {Object} bay storage bay record (subtype, storedAmount, gridOffset or x and y)
 * @param {number} resource resource id of the pile
 * @returns {void}
 */
function setBayImage(state, bay, resource) {
  const images = state.grids?.images;
  const context = state.evolveContext?.imageContext;
  if (!images || !context) return;
  const index = bay.gridOffset ?? mapTileGridIndex(bay.x, bay.y, state.gridStart ?? 0);
  const full = (bay.storedAmount ?? 0) > 0;
  const lateResource = resource >= LATE_PILE_FIRST_RESOURCE;
  const base = groupRuntimeId(context, !full ? GROUP_YARD_SPACE : lateResource ? GROUP_YARD_GOODS_LATE : GROUP_YARD_GOODS);
  if (base === null) return;
  let image = base;
  if (full) {
    image += (lateResource ? resource - LATE_PILE_FIRST_RESOURCE : resource - 1) * PILE_IMAGES_PER_RESOURCE
      + storageImageLevel(bay.storedAmount);
  }
  images[index] = image;
}

/**
 * Delivers goods into a yard one unit at a time (native CityUndoStorageDeliver): a root without workers or in ruin
 * takes nothing; an amount past the limit is cut; each unit goes to the bay among the eight links that is empty or
 * holds the resource, holds under 400 and holds the most.
 * @param {Object} state city state with buildings, storages and city
 * @param {number} buildingId any part of the yard
 * @param {number} resource resource id
 * @param {number} amount goods to deliver
 * @returns {number} the goods delivered (0 when the yard refuses)
 */
export function storageDeliver(state, buildingId, resource, amount) {
  const rootId = storageRootOf(state, buildingId);
  const root = buildingOf(state, rootId);
  if (!root || root.numWorkers <= 0 || (root.ruinTimer ?? 0) !== 0) return 0;
  if (storageLimitExceeded(state, rootId, 0, resource)) return 0;
  const limit = storageResourceLimit(state, rootId, resource);
  let overflow = 0;
  if (storageLimitExceeded(state, rootId, amount, resource)) {
    overflow = storageyardResourceAmount(state, rootId, resource) + amount - limit;
  }
  const remaining = (amount - overflow) | 0;
  if (remaining <= 0) return remaining;
  for (let delivered = 0; delivered < remaining; delivered += 1) {
    let node = rootId;
    let chosen = 0;
    let best = -1;
    for (let link = 0; link < YARD_BAY_LINKS; link += 1) {
      node = buildingOf(state, node)?.nextPartBuildingId ?? 0;
      if (node <= 0) return 0;
      const bay = state.buildings[node];
      if (bay.subtype !== 0 && bay.subtype !== resource) continue;
      const stock = bay.storedAmount ?? 0;
      if (stock < BAY_CAPACITY && stock > best) {
        best = stock;
        chosen = node;
      }
    }
    if (chosen === 0) return 0;
    const bay = state.buildings[chosen];
    moveCounters(state, resource, 1);
    bay.subtype = resource;
    bay.storedAmount = (((bay.storedAmount ?? 0) + 1) << 16) >> 16;
    setBayImage(state, bay, resource);
  }
  return remaining;
}

/**
 * Takes goods of a resource from a yard (native StorageWithdraw): repeatedly takes from the bay with the smallest stock
 * under 401 that holds the resource, among the eight links after the building, until the amount is met or no bay
 * has stock. The building must be a storage yard; otherwise nothing is taken.
 * @param {Object} state city state with buildings and city
 * @param {number} buildingId yard root building id
 * @param {number} resource resource id
 * @param {number} amount goods to take
 * @returns {number} the goods that were NOT taken (the native return value)
 */
export function storageWithdraw(state, buildingId, resource, amount) {
  if (amount <= 0) return 0;
  if (!isStorageYard(buildingOf(state, buildingId))) return amount;
  let remaining = amount;
  let more;
  do {
    let node = buildingId;
    let chosen = 0;
    let best = BAY_CAPACITY + 1;
    for (let i = 0; i < YARD_BAY_LINKS; i += 1) {
      node = buildingOf(state, node)?.nextPartBuildingId ?? 0;
      if (node <= 0) continue;
      const bay = state.buildings[node];
      if (!bay || bay.subtype !== resource) continue;
      const stock = bay.storedAmount ?? 0;
      if (stock > 0 && stock < best) {
        best = stock;
        chosen = node;
      }
    }
    if (chosen === 0) return remaining;
    const bay = state.buildings[chosen];
    const stock = bay.storedAmount ?? 0;
    more = false;
    if (stock <= remaining) {
      remaining -= stock;
      bay.storedAmount = 0;
      bay.subtype = 0;
      moveCounters(state, resource, -stock);
      more = remaining > 0;
    } else {
      bay.storedAmount = (stock - remaining) << 16 >> 16;
      moveCounters(state, resource, -remaining);
      remaining = 0;
    }
    setBayImage(state, bay, resource);
  } while (more);
  return remaining;
}

/**
 * Takes goods of a resource from the yards of the city (native StorageWithdrawCity): visits the building records in
 * a round from the city's cursor, withdrawing from every in-use yard until the amount is met.
 * @param {Object} state city state with buildings and city (storageCityCursor)
 * @param {number} resource resource id
 * @param {number} amount goods to take
 * @returns {number} the goods taken
 */
export function storageWithdrawCity(state, resource, amount) {
  const city = state.city;
  if (!city) return 0;
  let cursor = city.storageCityCursor ?? 0;
  let remaining = amount;
  for (let i = 1; i < WITHDRAW_CURSOR_END; i += 1) {
    if (remaining <= 0) break;
    cursor += 1;
    if (cursor >= WITHDRAW_CURSOR_END) cursor = WITHDRAW_CURSOR_FIRST;
    const b = state.buildings[cursor];
    if (!b || b.state !== BuildingState.InUse || !isStorageYard(b)) continue;
    city.storageCityCursor = cursor;
    remaining = storageWithdraw(state, cursor, resource, remaining);
  }
  return amount - remaining;
}

/**
 * Removes loads from the bays of a yard (native StorageRemoveLoads): takes from the bays after the yard in link order
 * until the loads are used up; a bay that is emptied loses its resource.
 * @param {Object} state city state with buildings and city
 * @param {number} buildingId yard root building id
 * @param {number} loads goods to remove
 * @returns {void}
 */
export function storageRemoveLoads(state, buildingId, loads) {
  if (!isStorageYard(buildingOf(state, buildingId))) return;
  let left = loads;
  let room = buildingId;
  for (let i = 0; i < YARD_BAY_LINKS; i += 1) {
    if (left < 1) return;
    room = buildingOf(state, room)?.nextPartBuildingId ?? 0;
    const bay = room > 0 ? buildingOf(state, room) : null;
    if (!bay || (bay.storedAmount ?? 0) <= 0) continue;
    const resource = bay.subtype;
    if (left < bay.storedAmount) {
      bay.storedAmount = (bay.storedAmount - left) << 16 >> 16;
      moveCounters(state, resource, -left);
      left = 0;
    } else {
      left -= bay.storedAmount;
      moveCounters(state, resource, -bay.storedAmount);
      bay.storedAmount = 0;
      bay.subtype = 0;
    }
    setBayImage(state, bay, resource);
  }
}

/**
 * Stock of one resource over all storage yards of the city: the city's stored counter (native resourcesStored, which
 * the placement checks of the obelisks and the library compare with the amount they withdraw).
 * @param {{city?: {resourcesStored?: ArrayLike<number>}}} state city state
 * @param {number} resource resource id
 * @returns {number} the stored amount of the resource
 */
export function yardStockOf(state, resource) {
  return state.city?.resourcesStored?.[resource] | 0;
}

/**
 * Withdraws a resource from the yards of the city (native StorageWithdrawCity); thin name kept for the monument callers.
 * @param {Object} state city state with buildings and city
 * @param {number} resource resource id
 * @param {number} amount goods to take
 * @returns {number} the goods taken
 */
export function withdrawFromYards(state, resource, amount) {
  return storageWithdrawCity(state, resource, amount);
}

/** Display mode ids of the native DisplayMode values (game/runtime/DisplayModeIds.h). */
const DISPLAY_MODE_640X480 = 1;
const DISPLAY_MODE_800X600 = 2;
const DISPLAY_MODE_1024X768 = 3;
/** Resource ids that the native NativeResourceIsFood accepts: the foods, pottery, beer, linen and luxury goods. */
const NATIVE_FOOD_RESOURCES = new Set([1, 2, 3, 4, 5, 6, 7, 8, 13, 15, 17, 19]);

/**
 * Rows of the storage orders list that fit a display mode (native StorageOrdersVisibleRows): 15 at 640 by 480, 21 at
 * 800 by 600, 24 at 1024 by 768, otherwise 10.
 * @param {number} displayMode display mode id (DisplayMode values)
 * @returns {number} visible order rows
 */
export function storageOrdersVisibleRows(displayMode) {
  if (displayMode === DISPLAY_MODE_640X480) return 15;
  if (displayMode === DISPLAY_MODE_800X600) return 21;
  if (displayMode === DISPLAY_MODE_1024X768) return 24;
  return 10;
}

/**
 * Whether a resource id counts as a food for the bazaar list (native NativeResourceIsFood).
 * @param {number} resource resource id
 * @returns {boolean} true for the listed ids
 */
export function nativeResourceIsFood(resource) {
  return NATIVE_FOOD_RESOURCES.has(resource);
}

/**
 * Number of rows of the storage orders list (native StorageVisibleResourceCount). A storage yard shows the visible
 * rows of its display mode, or fewer when it holds fewer resources; a bazaar counts the foods among its resources;
 * other buildings give `otherCount`.
 * @param {{buildings: Array<{buildingType: number}>, selectedBuilding: number, displayMode: number,
 *   resourceCount: number, resources: number[], otherCount: number}} c the list inputs
 * @returns {number} row count
 */
export function storageVisibleResourceCount(c) {
  const type = c.buildings[c.selectedBuilding].buildingType;
  if (type === BuildingType.StorageYard || type === BuildingType.StorageYardUp) {
    const visible = storageOrdersVisibleRows(c.displayMode);
    return visible < c.resourceCount ? visible : c.resourceCount;
  }
  if (type !== BuildingType.Bazaar && type !== BuildingType.BazaarUp) return c.otherCount;
  let count = 0;
  for (let i = 0; i < c.resourceCount; i += 1) if (nativeResourceIsFood(c.resources[i])) count += 1;
  return count;
}
