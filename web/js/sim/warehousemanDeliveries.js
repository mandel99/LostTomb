/**
 * Delivery destinations of a loaded warehouseman and the unload that follows (native WarehousemanLive.c YardIdle and
 * UnloadAt, WalkerWarehousemanUnloadLive, IndustryDelivery.c, StorageDeliveryDestination.c, RouteClosest.c).
 * The destination search runs in the native order: the monument recruiter, a workshop that takes the kind, a granary
 * that takes a food kind, a granary that gets the kind, a storage yard, a building that requests the kind. Each search
 * lists candidate tiles and WalkerRouteToClosest picks the one that the road route reaches first.
 *
 * Original owners: game/walker/RouteClosest.c (WalkerRouteToClosest), game/map/RouteTargetsAndPaths.c
 * (MapRouteFindRoad), game/commerce/IndustryDelivery.c (IndustryDeliveryDestination, IndustryMonumentDestination),
 * game/commerce/StorageDeliveryDestination.c (StorageDeliveryDestination, FoodDeliveryDestination),
 * game/walker/WarehousemanLive.c (GranaryGettingDestinationLive, BuildingRequestDestinationLive,
 * WalkerWarehousemanUnloadLive), game/population/HouseEconomy.c (BuildingRecruiterAddInput),
 * game/commerce/GranaryRepair.c (GranaryAddResource).
 *
 * Not modelled, with the reason: the route slot of WalkerRouteToClosest (the web builds the route while it walks, see
 * walkers.js routeTick), the shared understaffed counter of the destination searches (only the cart pusher reads it
 * and it resets it before its own search), and the kingdom grain supply flag that stops the food searches (the web
 * keeps no such flag, so the food searches run). The pending delivery counters destinationWalkerCount and
 * destinationPayloadTotal of the receiving buildings are plain properties that are not saved with the city.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { buildingOf, storageRecordOf, storageAmount, storageRootOf, addStorageLoad, STORAGE_POLICY_GET }
  from "./storage.js";
import { laborShare, findRoadAccess } from "./walkerSpawn.js";
import { workshopInputModel, addWorkshopInput, WORKSHOP_INPUT_MODEL } from "./workshopInput.js";
import { acceptsIndustryGoods, industryCapacity } from "./storageWalkerSpawn.js";

/** Row length of the city grid (native 228 tiles per row). */
const GRID_WIDTH = 228;
/** Number of grid cells. */
const GRID_CELLS = GRID_WIDTH * GRID_WIDTH;
/** Neighbour steps of the road search in native order: up, right, down, left (MapRouteFindRoad steps). */
const ROAD_STEPS = [-GRID_WIDTH, 1, GRID_WIDTH, -1];
/** Highest citizen routing cost the road search enters (MapRouteFindRoad: costs 0 to 2). */
const ROAD_COST_LIMIT = 2;
/** Stock step of one load (native IndustryDelivery: 100 per load). */
const LOAD_STEP = 100;
/** Food kinds a granary takes (native Grain to GameMeat). */
const FOOD_FIRST = ResourceId.Grain;
const FOOD_LAST = ResourceId.GameMeat;
/** Policy value of a kind the store takes up to its accept amount (native StorageOrderAccept). */
const POLICY_ACCEPT = 0;
/** Share of the labor a building needs before it takes deliveries, in percent. */
const FULL_STAFF = 100;
/** Free granary space a getter granary needs left, over this value (native GranaryGettingDestinationLive). */
const GETTER_FREE_SPACE = 100;
/** Stock that a part holds at most (native part limit 400 of Accepts). */
const PART_LIMIT = 400;
/** Footprint size used for the road access of storage yards (native MapHasRoadAccess size 3). */
const YARD_ACCESS_SIZE = 3;
/** Footprint size used for the road access of granaries (native MapHasRoadAccessGranary: size 4). */
const GRANARY_ACCESS_SIZE = 4;
/** Candidate tile offset of a getter granary: one tile right and one down of its corner (native + 229). */
const GRANARY_CENTER_OFFSET = GRID_WIDTH + 1;

const visitStamp = new Uint32Array(GRID_CELLS);
const searchQueue = new Int32Array(GRID_CELLS);
let searchGeneration = 0;

/** Resource of every workshop input model (native IndustryMaterialResource), the inverse of WORKSHOP_INPUT_MODEL. */
const MODEL_RESOURCE = new Map(Object.entries(WORKSHOP_INPUT_MODEL).map(([resource, model]) => [model, Number(resource)]));

/**
 * Resource of a workshop input model (native IndustryMaterialResource).
 * @param {number} model input model id
 * @returns {number} the resource id, or -1 when the model has none
 */
export function industryMaterialResource(model) {
  return MODEL_RESOURCE.get(model) ?? -1;
}

/**
 * Grid index of a map tile (native gridStart + y * 228 + x).
 * @param {Object} state city state with mapOrigin
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {number} the grid index
 */
function tileIndex(state, x, y) {
  return (state.mapOrigin ?? 0) + y * GRID_WIDTH + x;
}

/**
 * Whether the city stops a goods kind (native PlayerStop, resourceStockpiled).
 * @param {Object} state city state
 * @param {number} resource goods kind id
 * @returns {boolean} true when the kind is stopped
 */
function stopped(state, resource) {
  return (state.city?.resourceStockpiled?.[resource] ?? 0) !== 0;
}

/**
 * Finds the first candidate tile that the road search reaches (native WalkerRouteToClosest for the road terrain usage,
 * MapRouteFindRoad): a breadth search over the citizen routing grid from the walker's tile in the steps up, right, down,
 * left, entering tiles of cost 0 to 2. When several candidates share a tile the last one listed wins.
 * @param {Object} state city state with grids.citizenRouting and mapOrigin
 * @param {{x: number, y: number}} walker the walker that searches
 * @param {number[]} tiles candidate grid indices
 * @returns {number} the 1 based index of the reached candidate, or 0 when none is reached
 */
export function routeToClosest(state, walker, tiles) {
  const routing = state.grids?.citizenRouting;
  if (!routing || tiles.length === 0) return 0;
  const source = tileIndex(state, walker.x, walker.y);
  searchGeneration += 1;
  let head = 0;
  let tail = 1;
  searchQueue[0] = source;
  visitStamp[source] = searchGeneration;
  while (head !== tail) {
    const tile = searchQueue[head];
    for (let i = tiles.length - 1; i >= 0; i -= 1) {
      if (tiles[i] === tile) return i + 1;
    }
    for (const step of ROAD_STEPS) {
      const next = tile + step;
      if (next < 0 || next >= GRID_CELLS || visitStamp[next] === searchGeneration) continue;
      const cost = routing[next];
      if (cost < 0 || cost > ROAD_COST_LIMIT) continue;
      visitStamp[next] = searchGeneration;
      searchQueue[tail] = next;
      tail = (tail + 1) % GRID_CELLS;
    }
    head = (head + 1) % GRID_CELLS;
  }
  return 0;
}

/**
 * Writes the road access tile of a building footprint into the result pair (native MapHasRoadAccess with the result
 * copied to the surface pair).
 * @param {Object} state city state with grids
 * @param {{x: number, y: number}} result result pair that is written when a road tile is found
 * @param {{x: number, y: number}} at footprint corner
 * @param {number} size footprint size
 * @returns {boolean} true when a road tile was found
 */
function roadAccessOf(state, result, at, size) {
  const road = findRoadAccess(state.grids, { x: at.x, y: at.y, size }, state.mapOrigin ?? 0, state);
  if (!road) return false;
  result.x = road.x;
  result.y = road.y;
  return true;
}

/**
 * Result pair of the destination searches (native surface areaX and areaY), kept on the state.
 * @param {Object} state city state
 * @returns {{x: number, y: number}} the pair
 */
export function destinationResult(state) {
  if (!state.destinationResult) state.destinationResult = { x: 0, y: 0 };
  return state.destinationResult;
}

/**
 * Adds one to a pending delivery counter of a building.
 * @param {Object} building building record
 * @param {string} field counter field
 * @param {number} delta amount to add
 * @returns {void}
 */
function bump(building, field, delta) {
  building[field] = (building[field] ?? 0) + delta;
}

/**
 * Number of legions of the city (native FormationCalculateLegionTotals: in-use formations with the legion flag).
 * @param {{formations?: Array<Object>}} state city state with formations
 * @returns {number} the legion count
 */
export function legionCount(state) {
  let count = 0;
  const formations = state.formations ?? [];
  for (let id = 1; id < formations.length && id < 50; id += 1) {
    if (formations[id].state === BuildingState.InUse && formations[id].isLegion !== 0) count += 1;
  }
  return count;
}

/**
 * Recruiter state of the city (native SceneCounts: the last recruiter building in use or being created, and the
 * number of recruiters that hold workers).
 * @param {{buildings: Array<Object>}} state city state
 * @returns {{id: number, active: number}} the last recruiter id and the count of staffed recruiters
 */
export function recruiterCounts(state) {
  let id = 0;
  let active = 0;
  for (let i = 1; i < state.buildings.length; i += 1) {
    const b = state.buildings[i];
    if (!b || (b.state !== BuildingState.InUse && b.state !== BuildingState.Created)) continue;
    if (b.buildingType !== BuildingType.Recruiter) continue;
    id = i;
    if ((b.numWorkers ?? 0) > 0) active += 1;
  }
  return { id, active };
}

/**
 * Monument recruiter destination (native IndustryMonumentDestination): weapons and chariots go to the recruiter when it
 * has room, the city has staffed recruiters and legions, and the recruiter lies on the walker's road network.
 * @param {Object} state city state
 * @param {number} resource goods kind carried
 * @param {number} network road network of the walker
 * @param {{x: number, y: number}} result result pair, written with the recruiter's road tile
 * @returns {number} the recruiter building id, or 0 when none takes the load
 */
export function monumentDestination(state, resource, network, result) {
  const { id, active } = recruiterCounts(state);
  const type = workshopInputModel(resource);
  if (resource !== ResourceId.Weapons && resource !== ResourceId.Chariots) return 0;
  if (stopped(state, resource) || active <= 0) return 0;
  const b = buildingOf(state, id);
  if (!b) return 0;
  const cap = industryCapacity(b.buildingType);
  if (b.subtype === type) {
    const stock = b.storedAmount ?? 0;
    if (stock >= cap) return 0;
    const pending = b.destinationWalkerCount ?? 0;
    if (pending > 0 && cap - pending * LOAD_STEP - stock <= 0) return 0;
  }
  if (b.secondaryResourceModel === type) {
    const stock = b.secondaryInputStock ?? 0;
    if (stock >= cap) return 0;
    const pending = b.destinationPayloadTotal ?? 0;
    if (pending > 0 && cap - pending * LOAD_STEP - stock <= 0) return 0;
  }
  if (legionCount(state) <= 0 || !roadAccessOf(state, result, b, b.size ?? 1) || b.roadNetworkId !== network) return 0;
  if (b.subtype === type) bump(b, "destinationWalkerCount", 1);
  if (b.secondaryResourceModel === type) bump(b, "destinationPayloadTotal", 1);
  return id;
}

/**
 * Workshop destination (native IndustryDeliveryDestination): the staffed workshop of the walker's road network that
 * takes the kind, holds the least of it and has the fewest deliveries pending, reached first by road.
 * @param {Object} state city state
 * @param {Object} walker the carrying walker
 * @param {number} resource goods kind carried
 * @param {number} network road network of the walker
 * @param {{x: number, y: number}} result result pair, written with the workshop's road access tile
 * @returns {number} the workshop building id, or 0 when none takes the load
 */
export function industryDestination(state, walker, resource, network, result) {
  if (stopped(state, resource)) return 0;
  const type = workshopInputModel(resource);
  if (type < 0) return 0;
  const permissions = state.city?.resourcePermissions;
  const ids = [];
  const tiles = [];
  let bestStock = 10000;
  let bestPending = 10000;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || (permissions?.[b.resourceId ?? 0] ?? 0) !== 0) continue;
    const kind = b.buildingType;
    if (!acceptsIndustryGoods(kind) || !b.hasRoadAccess || (b.distanceFromEntry ?? 0) <= 0
      || (b.subtype !== type && b.secondaryResourceModel !== type) || b.roadNetworkId !== network) continue;
    if ((kind === BuildingType.VillagePalaceUp || kind === BuildingType.TownPalaceUp || kind === BuildingType.CityPalace)
      && (b.numWorkers ?? 0) === 0) continue;
    let stock;
    let pending;
    if ((b.secondaryResourceModel ?? 0) !== 0 && b.secondaryResourceModel === type) {
      stock = b.secondaryInputStock ?? 0;
      pending = b.destinationPayloadTotal ?? 0;
    } else {
      stock = b.storedAmount ?? 0;
      pending = b.destinationWalkerCount ?? 0;
    }
    const limit = industryCapacity(kind);
    if (stock + LOAD_STEP > limit || (pending > 0 && limit - pending * LOAD_STEP - stock <= 0)) continue;
    if (pending > bestPending || stock > bestStock) continue;
    if (stock < bestStock) {
      ids.length = 0;
      tiles.length = 0;
      bestStock = stock;
      bestPending = pending;
    }
    ids.push(id);
    tiles.push(tileIndex(state, b.roadAccessX, b.roadAccessY));
  }
  const index = routeToClosest(state, walker, tiles);
  const selected = index !== 0 ? ids[index - 1] : 0;
  const b = buildingOf(state, selected);
  if (!b) return 0;
  result.x = b.roadAccessX;
  result.y = b.roadAccessY;
  if (selected !== 0) {
    if (b.buildingType === BuildingType.Brickworks && resource === industryMaterialResource(b.secondaryResourceModel)) {
      bump(b, "destinationPayloadTotal", 1);
    } else {
      bump(b, "destinationWalkerCount", 1);
    }
  }
  return selected;
}

/**
 * Whether a granary takes more of a food kind (native GranaryAccepts).
 * @param {Object} state city state with storages
 * @param {Object} granary granary record
 * @param {number} resource food kind
 * @returns {boolean} true when the granary has room and free space
 */
function granaryAccepts(state, granary, resource) {
  const record = storageRecordOf(state, granary);
  const policy = record?.resourceState?.[resource] ?? POLICY_ACCEPT;
  const stock = granary.granaryResourceStored?.[resource] ?? 0;
  if (policy !== POLICY_ACCEPT && policy !== STORAGE_POLICY_GET) return false;
  const limit = policy === POLICY_ACCEPT ? record?.acceptAmount?.[resource] ?? 0 : record?.getAmount?.[resource] ?? 0;
  if (stock >= limit) return false;
  if ((granary.destinationWalkerCount ?? 0) >= 1 && limit - (granary.destinationPayloadTotal ?? 0) - stock <= 0) return false;
  return (granary.granaryResourceStored?.[0] ?? 0) > LOAD_STEP - 1;
}

/**
 * Granary destination for a food kind (native FoodDeliveryDestination): a fully staffed granary of the road network
 * that takes the kind, reached first by road. The chosen granary gets the walker's load as pending.
 * @param {Object} state city state
 * @param {Object} walker the carrying walker
 * @param {number} force 1 to ignore a stop of the kind
 * @param {number} resource food kind carried
 * @param {number} network road network of the walker
 * @param {{x: number, y: number}} result result pair, written with the granary's road access tile
 * @returns {number} the granary id, or 0 when none takes the load
 */
export function foodDestination(state, walker, force, resource, network, result) {
  if (resource < FOOD_FIRST || resource > FOOD_LAST) return 0;
  if (stopped(state, resource) && force === 0) return 0;
  const ids = [];
  const tiles = [];
  for (let id = 1; id < state.buildings.length; id += 1) {
    const g = state.buildings[id];
    if (!g || g.state !== BuildingState.InUse) continue;
    if ((g.buildingType !== BuildingType.Granary && g.buildingType !== BuildingType.GranaryUp) || !g.hasRoadAccess
      || (g.distanceFromEntry ?? 0) <= 0 || g.roadNetworkId !== network) continue;
    if (laborShare(state, g) < FULL_STAFF) continue;
    if (!granaryAccepts(state, g, resource)) continue;
    ids.push(id);
    roadAccessOf(state, result, g, GRANARY_ACCESS_SIZE);
    tiles.push(tileIndex(state, result.x, result.y));
  }
  if (ids.length === 0) return 0;
  const index = routeToClosest(state, walker, tiles);
  if (index === 0) return 0;
  const selected = ids[index - 1];
  const b = state.buildings[selected];
  result.x = b.roadAccessX;
  result.y = b.roadAccessY;
  bump(b, "destinationWalkerCount", 1);
  bump(b, "destinationPayloadTotal", walker.carriedAmount ?? 0);
  return selected;
}

/**
 * Whether a storage room takes a load (native StorageDeliveryDestination Accepts): the root of the room must have its
 * policy and room, be fully staffed, and the room itself must hold the kind or nothing and under 400.
 * @param {Object} state city state with storages
 * @param {number} source building id of the sending yard (0 for none)
 * @param {number} id storage room building id
 * @param {number} resource goods kind
 * @returns {boolean} true when the room accepts the kind
 */
function roomAccepts(state, source, id, resource) {
  const part = state.buildings[id];
  const root = storageRootOf(state, id);
  const rootBuilding = state.buildings[root];
  const record = storageRecordOf(state, rootBuilding);
  const policy = record?.resourceState?.[resource] ?? POLICY_ACCEPT;
  if (source === root && policy !== STORAGE_POLICY_GET) return false;
  if (policy !== POLICY_ACCEPT && policy !== STORAGE_POLICY_GET) return false;
  const limit = policy === POLICY_ACCEPT ? record?.acceptAmount?.[resource] ?? 0 : record?.getAmount?.[resource] ?? 0;
  if (storageAmount(state, root, resource) >= limit) return false;
  if (laborShare(state, rootBuilding) < FULL_STAFF) return false;
  const kind = part.resourceId ?? 0;
  return !(kind !== 0 && (kind !== resource || (part.storedAmount ?? 0) >= PART_LIMIT));
}

/**
 * Storage yard destination (native StorageDeliveryDestination): the storage room of the road network that accepts the
 * kind and whose yard is reached first by road.
 * @param {Object} state city state
 * @param {number} source building id of the sending yard (0 for none)
 * @param {Object} walker the carrying walker
 * @param {number} resource goods kind carried
 * @param {number} network road network of the walker
 * @param {{x: number, y: number}} result result pair, written with the yard's road access tile
 * @returns {number} the storage room id, or 0 when none takes the load
 */
export function storageDestination(state, source, walker, resource, network, result) {
  if (resource === ResourceId.Gold) return 0;
  const ids = [];
  const tiles = [];
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || b.buildingType !== BuildingType.StorageRoom || !b.hasRoadAccess
      || (b.distanceFromEntry ?? 0) <= 0 || b.roadNetworkId !== network || !roomAccepts(state, source, id, resource)) continue;
    const root = state.buildings[storageRootOf(state, id)];
    if (root.hasRoadAccess === 1) {
      ids.push(id);
      tiles.push(tileIndex(state, root.roadAccessX, root.roadAccessY));
    } else if (roadAccessOf(state, result, root, YARD_ACCESS_SIZE)) {
      ids.push(id);
      tiles.push(tileIndex(state, result.x, result.y));
    }
  }
  if (ids.length === 0) return 0;
  const index = routeToClosest(state, walker, tiles);
  if (index === 0) return 0;
  const selected = ids[index - 1];
  const root = state.buildings[storageRootOf(state, selected)];
  result.x = root.roadAccessX;
  result.y = root.roadAccessY;
  if (root.hasRoadAccess === 1 || roadAccessOf(state, result, root, YARD_ACCESS_SIZE)) return selected;
  return 0;
}

/**
 * Granary that gets a food kind (native GranaryGettingDestinationLive): a fully staffed granary of the road network
 * that gets the kind, is under its fetch limit and has over 100 free, reached first by road. Its result tile is the tile
 * one right and one down of the granary corner.
 * @param {Object} state city state with storages
 * @param {Object} walker the carrying walker
 * @param {number} resource food kind carried
 * @param {number} network road network of the walker
 * @param {{x: number, y: number}} result result pair
 * @returns {number} the granary id, or 0 when none gets the kind
 */
export function gettingDestination(state, walker, resource, network, result) {
  if (resource <= ResourceId.ResourceNone || resource > FOOD_LAST || stopped(state, resource)) return 0;
  const ids = [];
  const tiles = [];
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse) continue;
    if ((b.buildingType !== BuildingType.Granary && b.buildingType !== BuildingType.GranaryUp) || !b.hasRoadAccess
      || (b.distanceFromEntry ?? 0) <= 0 || b.roadNetworkId !== network) continue;
    if (laborShare(state, b) < FULL_STAFF) continue;
    const record = storageRecordOf(state, b);
    if (record?.resourceState?.[resource] !== STORAGE_POLICY_GET) continue;
    const limit = record?.getAmount?.[resource] ?? 0;
    if (limit <= (b.granaryResourceStored?.[resource] ?? 0) || (b.granaryResourceStored?.[0] ?? 0) <= GETTER_FREE_SPACE) continue;
    ids.push(id);
    tiles.push(tileIndex(state, b.x, b.y) + GRANARY_CENTER_OFFSET);
  }
  if (ids.length === 0) return 0;
  const index = routeToClosest(state, walker, tiles);
  if (index === 0) return 0;
  const selected = ids[index - 1];
  result.x = state.buildings[selected].x + 1;
  result.y = state.buildings[selected].y + 1;
  return selected;
}

/**
 * Building that requests the kind (native BuildingRequestDestinationLive): an in-use goods building of the road network
 * whose input subtype is the kind's input model, reached first by road to its corner tile.
 * @param {Object} state city state
 * @param {Object} walker the carrying walker
 * @param {number} resource goods kind carried
 * @param {number} network road network of the walker
 * @param {{x: number, y: number}} result result pair, written with the building's road access tile
 * @returns {number} the building id, or 0 when none requests the kind
 */
export function requestDestination(state, walker, resource, network, result) {
  if (stopped(state, resource) || resource < ResourceId.Meat || resource - ResourceId.Meat > 32) return 0;
  const kind = workshopInputModel(resource);
  if (kind <= 0) return 0;
  const ids = [];
  const tiles = [];
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !acceptsIndustryGoods(b.buildingType) || !b.hasRoadAccess
      || (b.distanceFromEntry ?? 0) <= 0 || b.subtype !== kind || b.roadNetworkId !== network) continue;
    ids.push(id);
    tiles.push(tileIndex(state, b.x, b.y));
  }
  if (ids.length === 0) return 0;
  const index = routeToClosest(state, walker, tiles);
  if (index <= 0) return 0;
  const id = ids[index - 1];
  result.x = state.buildings[id].roadAccessX;
  result.y = state.buildings[id].roadAccessY;
  return id;
}

/**
 * Chooses the next destination of a warehouseman that holds a load after a partial unload (native
 * DeliveryChooseDestinationLive): the monument recruiter, a workshop, a storage yard, then a granary (without and with
 * the stop override). The chosen id is stored in the walker's entertainmentBuildingId.
 * @param {Object} state city state
 * @param {Object} walker the carrying walker
 * @param {number} network road network of the walker
 * @returns {number} the destination building id, or 0
 */
export function chooseDeliveryDestination(state, walker, network) {
  const result = destinationResult(state);
  const resource = walker.resourceId ?? 0;
  let id = monumentDestination(state, resource, network, result);
  if (!id) id = industryDestination(state, walker, resource, network, result);
  if (!id) id = storageDestination(state, 0, walker, resource, network, result);
  if (!id) id = foodDestination(state, walker, 0, resource, network, result);
  if (!id) id = foodDestination(state, walker, 1, resource, network, result);
  walker.entertainmentBuildingId = id;
  return id;
}

/**
 * Adds a load to a granary (native GranaryAddResource with the produced flag 0): the granary takes up to its free space
 * and its policy limit.
 * @param {Object} state city state with storages
 * @param {number} buildingId granary id
 * @param {number} resource food kind
 * @param {number} amount amount to add
 * @returns {number} the amount added
 */
export function granaryAddResource(state, buildingId, resource, amount) {
  if (buildingId < 1) return 1;
  const b = buildingOf(state, buildingId);
  if (!b || (b.buildingType !== BuildingType.Granary && b.buildingType !== BuildingType.GranaryUp)
    || resource < FOOD_FIRST || resource > FOOD_LAST) return 0;
  const stored = b.granaryResourceStored;
  let free = stored?.[0] ?? 0;
  if (free <= 0) return 0;
  const record = storageRecordOf(state, b);
  const policy = record?.resourceState?.[resource] ?? POLICY_ACCEPT;
  if (policy === POLICY_ACCEPT && stored[resource] >= (record?.acceptAmount?.[resource] ?? 0)) return 0;
  if (policy === STORAGE_POLICY_GET && stored[resource] >= (record?.getAmount?.[resource] ?? 0)) return 0;
  if (amount < free) {
    stored[resource] += amount;
    stored[0] -= amount;
    return amount;
  }
  stored[resource] += free;
  free = stored[0];
  stored[0] = 0;
  return free;
}

/**
 * Adds weapons or chariots to the recruiter (native BuildingRecruiterAddInput, including its native return of the
 * excess: a load that overfills is added as the excess over the limit).
 * @param {Object} state city state
 * @param {number} buildingId recruiter id
 * @param {number} amount amount delivered
 * @param {number} resource goods kind
 * @returns {number} the amount counted as delivered
 */
export function recruiterAddInput(state, buildingId, amount, resource) {
  if (buildingId < 1) return 1;
  const b = buildingOf(state, buildingId);
  if (!b) return 0;
  const limit = industryCapacity(b.buildingType);
  const weapons = resource === ResourceId.Weapons;
  const field = weapons ? "storedAmount" : "secondaryInputStock";
  const orders = weapons ? "destinationWalkerCount" : "destinationPayloadTotal";
  const stock = b[field] ?? 0;
  if (stock >= limit) return 0;
  let added = amount;
  if (stock + added > limit) added = added + stock - limit;
  b[field] = stock + added;
  bump(b, orders, -1);
  return added;
}

/**
 * Unloads the carried goods at the building the walker stands at (native UnloadAt switch): a granary, a storage yard,
 * the recruiter or a workshop takes the load.
 * @param {Object} state city state
 * @param {Object} walker warehouseman record
 * @returns {number} the amount the building took
 */
export function unloadIntoBuilding(state, walker) {
  const target = walker.entertainmentBuildingId;
  const b = buildingOf(state, target);
  const load = walker.carriedAmount ?? 0;
  const resource = walker.resourceId ?? 0;
  switch (b?.buildingType) {
    case BuildingType.Granary: case BuildingType.GranaryUp:
      return granaryAddResource(state, target, resource, load);
    case BuildingType.StorageYard: case BuildingType.StorageRoom: case BuildingType.StorageYardUp:
      return addStorageLoad(state, target, resource, load);
    case BuildingType.Recruiter:
      return recruiterAddInput(state, target, load, resource);
    default:
      return addWorkshopInput(state, target, load, resource);
  }
}

/**
 * Finishes an unload (native WalkerWarehousemanUnloadLive): releases the pending delivery of the destination, then either
 * ends the walker (all delivered), walks it home, or looks for the next destination for the rest of the load.
 * @param {Object} state city state
 * @param {Object} walker warehouseman record
 * @param {number} amount the amount the building took
 * @param {number} network road network of the walker
 * @param {boolean} finish true when a delivery of everything removes the walker at once
 * @param {Object} hooks route helpers: {setRoute(walker, x, y)}
 * @returns {void}
 */
export function finishUnload(state, walker, amount, network, finish, hooks) {
  const b = buildingOf(state, walker.entertainmentBuildingId);
  if (b) {
    const type = b.buildingType;
    if (acceptsIndustryGoods(type)) {
      const material = industryMaterialResource(b.secondaryResourceModel);
      if (type === BuildingType.Brickworks && (walker.resourceId ?? 0) === material) bump(b, "destinationPayloadTotal", -1);
      else bump(b, "destinationWalkerCount", -1);
    } else if (type === BuildingType.Granary) {
      bump(b, "destinationWalkerCount", -1);
      bump(b, "destinationPayloadTotal", -(walker.carriedAmount ?? 0));
    }
  }
  const load = walker.carriedAmount ?? 0;
  if (amount === load) {
    walker.waitTicks = 0;
    if (finish) {
      walker.state = WalkerState.Dead;
      return;
    }
    walker.actionState = hooks.leaveAction;
    walker.carriedAmount = 0;
    hooks.setRoute(walker, walker.sourceX ?? walker.x, walker.sourceY ?? walker.y);
    return;
  }
  walker.carriedAmount = load - amount;
  const result = destinationResult(state);
  if (chooseDeliveryDestination(state, walker, network) !== 0) {
    walker.actionState = hooks.deliverAction;
    walker.waitTicks = 0;
    hooks.setRoute(walker, result.x, result.y);
  } else {
    walker.actionState = hooks.idleAction;
    walker.waitReason = 2;
    walker.waitTicks = 0;
  }
}
