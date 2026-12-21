/**
 * Source search and withdraw of the storage yard warehousemen: the nearest yard that holds a goods kind the yard
 * wants to fetch, the ranking of the goods kinds by how empty the yard is, and the pick-up of a load from a yard
 * chain. Original owners: game/walker/WarehousemanLive.c (YardIdle, Withdraw, PickupAmount, HeavyCart),
 * game/commerce/StorageSource.c (StorageFindSource), game/commerce/StorageGatheringRank.c (StorageGatheringRank),
 * game/commerce/StorageWithdraw.c (StorageWithdraw), game/commerce/StorageQueries.c (StorageyardResourceAmount),
 * game/map/WaterTargets.c (MapDistanceWithPenalty).
 *
 * The yard parts are read through the part links of storage.js (nextPartBuildingId) and their goods kind through
 * resourceId, the field storage.js writes; the native record keeps the kind in subtype. The granary sources of the
 * search are in findYardSource. The goods kinds ranked are the native lists of CityResourceDetermineAvailable
 * (resourceSupply.js determineAvailable): the goods the empire can produce, import or receive by events, or that the
 * player knows, for a yard, and the foods for a granary. The list is rebuilt at each ranking here; when the native
 * rebuilds it is not read from the C source.
 *
 * Read from the city state: buildings (state, buildingType, x, y, roadAccessX, roadAccessY, roadNetworkId,
 * distanceFromEntry, resourceId, storedAmount, nextPartBuildingId, storageId, resourceStock), storages
 * (resourceState, getAmount, buildingId, inUse) and city.resourceStockpiled.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { buildingOf, storageRecordOf, STORAGE_POLICY_GET } from "./storage.js";
import { determineAvailable, supplyFromState } from "./resourceSupply.js";

/** Parts of a storage yard after its root that the native walks (StorageFindSource, StorageWithdraw). */
const YARD_PARTS = 8;
/** Distance that no source beats in the search (native Far). */
const FAR_DISTANCE = 10000;
/** Exclusive upper bound of a part's stored amount in a withdraw (native best starts at 401). */
const WITHDRAW_PART_LIMIT = 401;
/** Pick-up amount of a light load (native PickupAmount). */
const PICKUP_LIGHT = 400;
/** Pick-up amount of a heavy cart load, or of weapons and chariots (native PickupAmount). */
const PICKUP_HEAVY = 100;
/** Walker route state that means the route finished (native RouteFinished, WarehousemanLive.c). */
export const ROUTE_FINISHED = 9;
/** Goods kinds that take a heavy cart (native HeavyCart). */
const HEAVY_RESOURCES = new Set([
  ResourceId.Bricks, ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Granite,
  ResourceId.Sandstone, ResourceId.Marble,
]);
/** Stored amount a granary must hold of a food kind before it is a source (native StorageFindSource FullLoad). */
const FULL_LOAD = 400;
/** Storage yard building types that a withdraw works on (native StorageYard and StorageYardUp). */
const YARD_TYPES = new Set([BuildingType.StorageYard, BuildingType.StorageYardUp]);
/** Number of storage records scanned by the source search (native slot count). */
const STORAGE_SLOTS = 200;

/**
 * Distance between two tiles with the region penalty (native MapDistanceWithPenalty): the larger of the two axis
 * differences plus the difference of the road regions, which is not counted when region1 is -1.
 * @param {number} x1 first tile column
 * @param {number} y1 first tile row
 * @param {number} x2 second tile column
 * @param {number} y2 second tile row
 * @param {number} region1 region of the first tile (-1 for none)
 * @param {number} region2 region of the second tile
 * @returns {number} the distance in tiles
 */
export function mapDistanceWithPenalty(x1, y1, x2, y2, region1, region2) {
  const penalty = region1 === -1 ? 0 : Math.abs(region1 - region2);
  return Math.max(Math.abs(x1 - x2), Math.abs(y1 - y2)) + penalty;
}

/**
 * Stock of a goods kind the player has stockpiled (native Stockpiled); a stockpiled kind is never fetched.
 * @param {{city?: {resourceStockpiled?: number[]}}} state city state
 * @param {number} resource goods kind id
 * @returns {number} the stockpile value (0 when none)
 */
function stockpiledOf(state, resource) {
  return state.city?.resourceStockpiled?.[resource] ?? 0;
}

/**
 * Stored amount of a goods kind over the parts after a yard root (native StorageFindSource yard total): the root is
 * skipped and parts with stock of the kind are summed for eight part links.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} rootId root building id of the yard
 * @param {number} resource goods kind id
 * @returns {number} the summed stock
 */
function yardPartTotal(state, rootId, resource) {
  let total = 0;
  let part = rootId;
  for (let k = 0; k < YARD_PARTS; k += 1) {
    part = buildingOf(state, part)?.nextPartBuildingId ?? 0;
    const record = part > 0 ? buildingOf(state, part) : null;
    if (record && (record.storedAmount ?? 0) > 0 && record.resourceId === resource) total += record.storedAmount;
  }
  return total;
}

/**
 * Stored amount of a goods kind in a yard (native StorageyardResourceAmount): eight part links from the building;
 * the link chain ends the count with 0 when a link is missing.
 * @param {{buildings: Array<Object>}} state city state
 * @param {number} buildingId yard building id
 * @param {number} resource goods kind id
 * @returns {number} the stored amount, or 0 when the chain ends early
 */
export function yardResourceAmount(state, buildingId, resource) {
  let total = 0;
  let node = buildingId;
  for (let k = 0; k < YARD_PARTS; k += 1) {
    node = buildingOf(state, node)?.nextPartBuildingId ?? 0;
    if (node < 1) return 0;
    const part = buildingOf(state, node);
    if (part && part.resourceId !== 0 && part.resourceId === resource) total += part.storedAmount ?? 0;
  }
  return total;
}

/**
 * Tells whether a goods kind is a food that a granary keeps (native granaryResource: Grain to GameMeat).
 * @param {number} resource goods kind id
 * @returns {boolean} true for the food kinds
 */
function isGranaryResource(resource) {
  return resource >= ResourceId.Grain && resource <= ResourceId.GameMeat;
}

/**
 * Finds the nearest source a warehouseman can fetch a goods kind from (native StorageFindSource with requireStock 0):
 * the source must be in use, not the home, and on the home's road network unless the home fetches that kind itself.
 * A storage yard source must hold some of the kind and not be set to fetch it; a granary source (food kinds only)
 * must hold a full load and not be set to fetch the kind. The nearest by region distance wins; a tie keeps the
 * first storage record.
 * @param {Object} state city state with buildings, storages and city.resourceStockpiled
 * @param {number} homeId building id of the warehouseman's yard or granary
 * @param {number} resource goods kind id
 * @returns {number} building id of the source, or 0 when none
 */
export function findYardSource(state, homeId, resource) {
  const home = buildingOf(state, homeId);
  if (!home || !state.storages || stockpiledOf(state, resource) !== 0) return 0;
  const homeFetches = (home.buildingType === BuildingType.StorageYard || home.buildingType === BuildingType.Granary)
    && storageRecordOf(state, home)?.resourceState?.[resource] === STORAGE_POLICY_GET;
  const sameNetwork = !homeFetches;
  let best = 0;
  let bestDistance = FAR_DISTANCE;
  for (let slot = 1; slot < Math.min(STORAGE_SLOTS, state.storages.length); slot += 1) {
    const record = state.storages[slot];
    if (!record || !record.inUse || !record.buildingId) continue;
    const id = record.buildingId;
    const source = buildingOf(state, id);
    if (!source || source.state !== BuildingState.InUse || id === homeId) continue;
    if (sameNetwork && source.roadNetworkId !== home.roadNetworkId) continue;
    const policy = record.resourceState?.[resource] ?? 0;
    if (source.buildingType === BuildingType.Granary) {
      if (!isGranaryResource(resource) || policy === STORAGE_POLICY_GET) continue;
      if ((source.granaryResourceStored?.[resource] ?? 0) < FULL_LOAD) continue;
    } else if (source.buildingType === BuildingType.StorageYard) {
      if (yardPartTotal(state, id, resource) <= 0 || policy === STORAGE_POLICY_GET) continue;
    } else {
      continue;
    }
    const distance = mapDistanceWithPenalty(source.x, source.y, home.x, home.y,
      home.distanceFromEntry ?? 0, source.distanceFromEntry ?? 0);
    if (distance < bestDistance) {
      bestDistance = distance;
      best = id;
    }
  }
  return best;
}

/**
 * Ranks the goods kinds a yard should fetch by how full the yard is (native StorageGatheringRank through
 * WarehouseGatheringRank): each kind the yard sets to fetch gets its percent of the fetch limit, and the two
 * kinds with the lowest percent that have a source are returned. The percent starts at 100 and only a lower
 * percent takes a place.
 * @param {Object} state city state with buildings, storages and city.resourceStockpiled
 * @param {number} homeId building id of the yard
 * @returns {{first: number, second: number}} the lowest and the second lowest kind (0 when none)
 */
export function rankYardGathering(state, homeId) {
  const home = buildingOf(state, homeId);
  const record = storageRecordOf(state, home);
  if (!home || !record?.resourceState) return { first: 0, second: 0 };
  state.city ??= {};
  state.city.resourceKnown ??= [];
  state.city.foodKnown ??= [];
  const available = determineAvailable(supplyFromState(state), state.city);
  const isGranary = home.buildingType === BuildingType.Granary || home.buildingType === BuildingType.GranaryUp;
  const kinds = isGranary ? available.foods : available.resources;
  const values = new Map();
  let percent = 100;
  let gather = false;
  for (const r of kinds) {
    values.set(r, 100);
    if (record.resourceState[r] !== STORAGE_POLICY_GET) continue;
    gather = true;
    const capacity = record.getAmount?.[r] ?? 0;
    const amount = home.buildingType === BuildingType.StorageYard
      ? yardResourceAmount(state, homeId, r)
      : (home.resourceStock?.[r] ?? 0);
    if (amount >= capacity) percent = 100;
    else percent = Math.trunc((amount * 100) / capacity);
    values.set(r, percent);
  }
  if (!gather) return { first: 0, second: 0, firstPercent: 100, secondPercent: 100, firstSource: 0, secondSource: 0 };
  let first = 0;
  let second = 0;
  let firstSource = 0;
  let secondSource = 0;
  let firstPercent = 100;
  let secondPercent = 100;
  for (const r of kinds) {
    if (stockpiledOf(state, r) !== 0) continue;
    const source = findYardSource(state, homeId, r);
    if (source === 0) continue;
    const value = values.get(r);
    if (value < firstPercent) {
      secondPercent = firstPercent;
      second = first;
      secondSource = firstSource;
      firstPercent = value;
      first = r;
      firstSource = source;
    } else if (value < secondPercent) {
      secondPercent = value;
      second = r;
      secondSource = source;
    }
  }
  return { first, second, firstPercent, secondPercent, firstSource, secondSource };
}

/**
 * Chooses which of the two ranked goods kinds a warehouseman takes and what it does (native StorageChooseWanted).
 * A single kind takes the first slot when it is below half full (action 2 fetches it), or below full (action 1);
 * with two kinds the percents pick the slots. The outputs keep the native defaults (0) when no rule applies.
 * @param {number} firstPercent fullness percent of the first kind
 * @param {number} secondPercent fullness percent of the second kind
 * @param {number} count number of kinds wanted (StorageCountWanted)
 * @returns {{chooseSecond: number, preferFirst: number, action: number}} the first slot (chooseSecond), the second
 *   slot (preferFirst) and the action (0 none, 1 or 2 the fetch kind)
 */
export function chooseStorageWanted(firstPercent, secondPercent, count) {
  const out = { chooseSecond: 0, preferFirst: 0, action: 0 };
  if (count === 0) return out;
  if (count === 1) {
    out.preferFirst = 1;
    if (firstPercent < 50) {
      out.chooseSecond = 1;
      out.action = 2;
    } else if (firstPercent < 100) {
      out.action = 1;
    }
    return out;
  }
  if (firstPercent > 100 && secondPercent > 100) {
    out.action = 0;
    out.preferFirst = 0;
    out.chooseSecond = 0;
  }
  if (firstPercent < 50 && secondPercent > 100) {
    out.action = 2;
    out.preferFirst = 1;
    out.chooseSecond = 1;
  }
  if (firstPercent < 100) {
    if (secondPercent > 100) {
      out.action = 1;
      out.preferFirst = 1;
      out.chooseSecond = 0;
    }
    if (secondPercent < 100) {
      out.action = 2;
      out.preferFirst = 0;
      out.chooseSecond = 1;
    }
  }
  return out;
}

/**
 * Amount a warehouseman picks up of a goods kind (native PickupAmount): a heavy cart load, weapons and chariots
 * take 100, every other kind 400.
 * @param {number} resource goods kind id
 * @returns {number} the pick-up amount
 */
export function pickupAmount(resource) {
  return HEAVY_RESOURCES.has(resource) || resource === ResourceId.Weapons || resource === ResourceId.Chariots
    ? PICKUP_HEAVY
    : PICKUP_LIGHT;
}

/** Number of city food totals, one per granary food kind (native granaryFoodTotals[9]). */
const GRANARY_TOTAL_COUNT = 9;

/**
 * Removes an amount of a food kind from a granary (native GranaryRemoveResource). The granary's stock of the kind
 * drops by the amount taken, and the city's food total of the kind drops with it. A stock smaller than the amount
 * empties the kind and returns the rest. The native code also adds the amount taken to granary slot 0 (the first
 * stock word, which belongs to no food kind); that credit is kept here.
 * @param {Object|null} state city state with city.granaryFoodTotals (null skips the city totals)
 * @param {{granaryResourceStored?: number[]}} granary granary building record
 * @param {number} resource goods kind id (a food kind)
 * @param {number} amount amount to take
 * @returns {number} the amount that was NOT taken (0 when the stock covered it)
 */
export function granaryRemoveResource(state, granary, resource, amount) {
  if (amount <= 0 || !granary?.granaryResourceStored) return 0;
  const stored = granary.granaryResourceStored;
  const stock = stored[resource] ?? 0;
  const totals = state?.city?.granaryFoodTotals;
  const inTotals = totals !== undefined && resource >= 0 && resource < GRANARY_TOTAL_COUNT;
  if (stock <= amount) {
    if (inTotals) totals[resource] = (totals[resource] ?? 0) - stock;
    stored[0] = (stored[0] ?? 0) + stock;
    stored[resource] = 0;
    return amount - stock;
  }
  if (inTotals) totals[resource] = (totals[resource] ?? 0) - amount;
  stored[0] = (stored[0] ?? 0) + amount;
  stored[resource] = stock - amount;
  return 0;
}

/**
 * Takes up to an amount of a food kind from a granary's stock (the warehouseman's pick-up from a granary source), with
 * the native granary removal (granaryRemoveResource). Without a city state the city food totals are not changed.
 * @param {{granaryResourceStored?: number[]}} granary granary building record
 * @param {number} resource goods kind id
 * @param {number} amount amount to take
 * @param {Object|null} [state=null] city state with city.granaryFoodTotals
 * @returns {number} the amount that was NOT taken (the same convention as withdrawFromYardChain)
 */
export function withdrawFromGranary(granary, resource, amount, state = null) {
  if (amount <= 0 || !granary?.granaryResourceStored) return Math.max(0, amount);
  return granaryRemoveResource(state, granary, resource, amount);
}

/**
 * Takes up to an amount of a goods kind from a yard chain (native StorageWithdraw): repeatedly takes from the part
 * with the smallest stock below the limit that holds the kind, among the eight parts after the given building, until
 * the amount is met or no part has stock. The building must be a storage yard; otherwise nothing is taken.
 * @param {Object} state city state with buildings
 * @param {number} buildingId yard building id the chain starts after
 * @param {number} resource goods kind id
 * @param {number} amount amount to take
 * @returns {number} the amount that was NOT taken (the native return value)
 */
export function withdrawFromYardChain(state, buildingId, resource, amount) {
  if (amount <= 0) return 0;
  const root = buildingOf(state, buildingId);
  if (!root || !YARD_TYPES.has(root.buildingType)) return amount;
  let remaining = amount;
  let more;
  do {
    let node = buildingId;
    let chosen = 0;
    let best = WITHDRAW_PART_LIMIT;
    for (let i = 0; i < YARD_PARTS; i += 1) {
      node = buildingOf(state, node)?.nextPartBuildingId ?? 0;
      const part = node > 0 ? buildingOf(state, node) : null;
      if (!part || part.resourceId !== resource) continue;
      const stock = part.storedAmount ?? 0;
      if (stock > 0 && stock < best) {
        best = stock;
        chosen = node;
      }
    }
    if (chosen === 0) return remaining;
    const part = buildingOf(state, chosen);
    const stock = part.storedAmount ?? 0;
    more = false;
    if (stock <= remaining) {
      remaining -= stock;
      part.storedAmount = 0;
      part.resourceId = 0;
      more = remaining > 0;
    } else {
      part.storedAmount = stock - remaining;
      remaining = 0;
    }
  } while (more);
  return remaining;
}

/** Distance bound of the getter source search (native bestDistance start) and the stock under which the distance doubles. */
const GETTER_FAR_DISTANCE = 10000;
const GETTER_NEAR_STOCK = 400;
/** Most food a getter granary takes in one trip (native GranaryTakeFoodLive limit). */
const TAKE_FOOD_LIMIT = 800;
/** Last food kind the getter granary policies read (native loop r <= 8). */
const GETTER_FOOD_LAST = 8;

/**
 * Finds the granary that holds the most food a getter granary wants (native GranaryGettingSourceLive): the granaries of the
 * last granary supply list on the getter's road network that hold some food the getter gets and the source does not get;
 * under 401 units the distance counts double. The native passes the getter's road x as both of its coordinates of the
 * distance. The result tile is the source granary's road access.
 * @param {Object} state city state with buildings, storages and granarySupply (food.js calculateGranarySupply)
 * @param {number} getterId building id of the getter granary
 * @param {{x: number, y: number}} result result pair, written with the source's road access tile
 * @returns {number} the source granary id, or 0 when none holds food for the getter
 */
export function granaryGettingSource(state, getterId, result) {
  const getter = buildingOf(state, getterId);
  const wanted = storageRecordOf(state, getter)?.resourceState ?? [];
  let count = 0;
  for (let r = 1; r <= GETTER_FOOD_LAST; r += 1) if (wanted[r] === STORAGE_POLICY_GET) count += 1;
  if (!getter || count <= 0) return 0;
  const supply = state.granarySupply;
  let best = 0;
  let bestDistance = GETTER_FAR_DISTANCE;
  for (let i = 0; i < (supply?.candidateCount ?? 0); i += 1) {
    const id = supply.candidateIds[i];
    const source = buildingOf(state, id);
    if (!source || source.roadNetworkId !== getter.roadNetworkId) continue;
    const held = storageRecordOf(state, source)?.resourceState ?? [];
    let stock = 0;
    for (let r = 1; r <= GETTER_FOOD_LAST; r += 1) {
      if (wanted[r] === STORAGE_POLICY_GET && held[r] !== STORAGE_POLICY_GET) stock += source.granaryResourceStored?.[r] ?? 0;
    }
    if (stock <= 0) continue;
    let distance = mapDistanceWithPenalty(source.roadAccessX, source.roadAccessY, getter.roadAccessX, getter.roadAccessX,
      getter.distanceFromEntry ?? 0, source.distanceFromEntry ?? 0);
    if (stock <= GETTER_NEAR_STOCK) distance += distance;
    if (distance < bestDistance) {
      bestDistance = distance;
      best = id;
    }
  }
  const chosen = buildingOf(state, best);
  result.x = chosen?.roadAccessX ?? 0;
  result.y = chosen?.roadAccessY ?? 0;
  return best;
}

/**
 * Takes the food a getter granary wants most from a source granary (native GranaryTakeFoodLive): the food kind with the
 * largest stock among the kinds the getter gets and the source does not get, at most 800 and the getter's free space
 * (its stock slot 0), removed from the source.
 * @param {Object} state city state
 * @param {number} getterId building id of the getter granary
 * @param {number} sourceId building id of the source granary
 * @returns {{amount: number, food: number}} the amount taken and its food kind (0 when nothing)
 */
export function granaryTakeFood(state, getterId, sourceId) {
  const getter = buildingOf(state, getterId);
  const source = buildingOf(state, sourceId);
  const wanted = storageRecordOf(state, getter)?.resourceState ?? [];
  const held = storageRecordOf(state, source)?.resourceState ?? [];
  let best = 0;
  let food = 0;
  for (let r = 1; r <= GETTER_FOOD_LAST; r += 1) {
    if (wanted[r] !== STORAGE_POLICY_GET || held[r] === STORAGE_POLICY_GET) continue;
    if ((source?.granaryResourceStored?.[r] ?? 0) > best) {
      best = source.granaryResourceStored[r];
      food = r;
    }
  }
  if (best > TAKE_FOOD_LIMIT) best = TAKE_FOOD_LIMIT;
  const space = getter?.granaryResourceStored?.[0] ?? 0;
  if (best > space) best = space;
  granaryRemoveResource(state, source, food, best);
  return { amount: best, food };
}
