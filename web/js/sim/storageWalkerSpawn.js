/**
 * Warehouseman spawns of the storage yards and granaries (native WalkerGenerationLive StorageDispatch). A storage
 * building with road access and enough labor first runs the outgoing dispatch (native GenStorageSend): a granary
 * sends a food kind out (GranaryResourceToSend), a storage yard a kind for a workshop or a yard part that is set to
 * be emptied (StorageYardDispatch, with the monument recruiter branch). An outgoing load takes one warehouseman
 * slot (walkerId) and leaves the store at once. Without an outgoing load and when the yard gathers its wanted kind
 * (r equal to 0), the fetch leg sends a warehouseman to the nearest source in the second slot or the first free one.
 *
 * The dispatch writes the gathered kind to state.gatherResource as the native one does; nothing in the native C reads
 * that global back, so it only mirrors the write. Before the dispatch a storage without houses covered is flagged
 * (problemFlag 2), a storage yard copies its problem flag to its parts, and the road access is searched (a granary
 * with the 4x4 ring, MapHasRoadAccessGranary; a yard with its own size, then the 3x3 ring); the labor seeker of the
 * work camp pass then starts on the road tile found.
 *
 * Original owner: game/building/WalkerGenerationLive.c (StorageDispatch, StorageCart, SlotValid),
 * game/commerce/IndustryDelivery.c (StorageYardDispatch), game/commerce/StorageQueries.c (GranaryResourceToSend),
 * game/population/HouseEconomy.c (GranaryRemoveResource).
 *
 * Read from the city state: grids (terrain, buildingIds, roadNetwork), buildings (state, buildingType, numWorkers, walkerId, shipwrightBoatId, x, y, size, housesCovered, roadAccessX,
 * roadAccessY, roadNetworkId, player, storageId, storedAmount, resourceId of an industry, nextPartBuildingId, subtype of a storage bay),
 * walkers, storages (resourceState, getAmount), city.resourceStockpiled, city.workshopSpace, city.granaryFoodTotals
 * and laborConfig.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { WalkerTypeNumber } from "./walkerImages.js";
import { WalkerDirection } from "./walkers.js";
import {
  createWalkerRecord, laborShare, registerBuildingSpawn, spawnFloodplainWalker, spawnedRecord,
} from "./walkerSpawn.js";
import { WarehousemanAction } from "./cargoWalkers.js";
import {
  rankYardGathering, chooseStorageWanted, granaryRemoveResource, withdrawFromYardChain,
} from "./warehouseSearch.js";
import { buildingOf, storageRecordOf, storageyardResourceAmount, STORAGE_POLICY_GET } from "./storage.js";
import { workshopInputModel } from "./workshopInput.js";
import { recruiterCounts, legionCount } from "./warehousemanDeliveries.js";
import { recruiterRoadAccess } from "./military/recruiterSpawn.js";
import { buildingIdsOf, typeGroup } from "./recordIndex.js";

/** Buildings that take industry goods. */
const INDUSTRY_GOODS = typeGroup((type) => acceptsIndustryGoods(type));

/** Labor share in percent below which a storage building sends no warehouseman (native ScaleValueToPercent under 50). */
const MIN_LABOR_SHARE = 50;
/** Building fields of the two warehouseman slots (native walkerId and shipwrightBoatId, the second storage slot). */
const FIRST_SLOT = "walkerId";
const SECOND_SLOT = "shipwrightBoatId";
/** Storage order that sends a kind out of the store (native StorageOrderEmpty). */
const STORAGE_ORDER_EMPTY = 3;
/** Cells of a grid row. */
const GRID_SIDE = 228;
/** Goods kinds a yard gathers or sends: the native loops run over kinds 1 to 35. */
const YARD_KIND_END = 36;
/** Parts of a storage yard after its root (native eight-part loops). */
const YARD_PARTS = 8;
/** Load limit of a dispatched kind (native StorageDispatch limit), and the larger limit for the set kinds. */
const LIMIT_SMALL = 100;
const LIMIT_LARGE = 400;
/** Kinds 24 to 35 with the large limit (native special table, indexed from kind 24). */
const LARGE_LIMIT_SPECIAL = [0, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1, 0];
/** Kinds that never take the large limit (native exclusions in StorageDispatch). */
const LARGE_LIMIT_EXCLUDED = new Set([10, 12, 28]);
/** Food kinds a granary sends out: native GranaryResourceToSend loops Grain to GameMeat. */
const GRANARY_KIND_FIRST = ResourceId.Grain;
const GRANARY_KIND_LAST = ResourceId.GameMeat;
/** Stock step a workshop input needs free (native IndustryDelivery loops add 100 per load). */
const WORKSHOP_STEP = 100;
/** Building types that run the storage dispatch: the storage yards and the granaries (native case labels). */
const STORAGE_DISPATCH_TYPES = new Set([
  BuildingType.StorageYard, BuildingType.StorageYardUp, BuildingType.Granary, BuildingType.GranaryUp,
]);
/** Building types that take industry goods (native IndustryAcceptsGoods, besides the Brewery to Potter range). */
const INDUSTRY_GOODS_TYPES = new Set([
  BuildingType.SenetHouse, BuildingType.Mortuary, BuildingType.ScribalSchool, BuildingType.Library,
  BuildingType.Shipwright, BuildingType.CarpentersGuild, BuildingType.BricklayersGuild,
  BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.CattleRanch,
  BuildingType.PapyrusMaker, BuildingType.Brickworks, BuildingType.ChariotMaker, BuildingType.Zoo,
  BuildingType.ArtisansGuild, BuildingType.LampMaker, BuildingType.PaintMaker,
]);

/**
 * Tells whether a warehouseman slot of a building still holds a live warehouseman of the building (native SlotValid).
 * A stale slot is cleared.
 * @param {{walkers: Array<Object>}} state city state
 * @param {Object} building storage building record (the slot field is cleared when stale)
 * @param {string} field name of the slot field on the building
 * @returns {boolean} true when the slot holds a live walker that lives in the building
 */
function liveSlot(state, building, field) {
  const id = building[field] ?? 0;
  if (id <= 0) return false;
  const walker = state.walkers[id];
  if (walker && walker.state !== WalkerState.Unused && (walker.type === WalkerTypeNumber.warehouseman || !walker.type)
    && walker.buildingId === building.id) {
    return true;
  }
  building[field] = 0;
  return false;
}

/**
 * Tells whether a storage building is a granary (native GranaryResourceToSend and StorageDispatch granary flag).
 * @param {Object} building storage building record
 * @returns {boolean} true for a granary or an upgraded granary
 */
function isGranary(building) {
  return building.buildingType === BuildingType.Granary || building.buildingType === BuildingType.GranaryUp;
}

/**
 * Tells whether a goods kind is held back from the yard's outgoing loads (native StorageYardDispatch YardStop).
 * @param {Object} state city state with city.resourceStockpiled
 * @param {number} resource goods kind id
 * @returns {boolean} true when the city stops the kind
 */
function yardStopped(state, resource) {
  return (state.city?.resourceStockpiled?.[resource] ?? 0) !== 0;
}

/**
 * Stock capacity of an industry building (native IndustryCapacity).
 * @param {number} type building type
 * @returns {number} the stock capacity of an input
 */
export function industryCapacity(type) {
  switch (type) {
    case BuildingType.SenetHouse: case BuildingType.ScribalSchool: return 300;
    case BuildingType.Mortuary: case BuildingType.Library: return 500;
    case BuildingType.VillagePalaceUp: case BuildingType.TownPalaceUp: case BuildingType.CityPalace:
    case BuildingType.TaxCollector: case BuildingType.TaxCollectorUp: case BuildingType.Courthouse:
    case BuildingType.VillagePalace: case BuildingType.TownPalace:
      return 100000;
    default: return 200;
  }
}

/**
 * Tells whether an industry building takes goods (native IndustryAcceptsGoods): the Brewery to Potter range and the
 * listed building types.
 * @param {number} type building type
 * @returns {boolean} true when the building takes industry goods
 */
export function acceptsIndustryGoods(type) {
  if (type >= BuildingType.Brewery && type <= BuildingType.Potter) return true;
  return INDUSTRY_GOODS_TYPES.has(type);
}

/**
 * Maximum amount of a kind one outgoing dispatch takes (native StorageDispatch limit): 400 for a kind the storage sets
 * to empty and that is in the large set, else 100.
 * @param {Object|null} record storage record with resourceState
 * @param {number} resource goods kind id
 * @returns {number} the load limit
 */
function outgoingLimit(record, resource) {
  if (record?.resourceState?.[resource] !== STORAGE_ORDER_EMPTY) return LIMIT_SMALL;
  const large = resource < 24 || resource > 35 || LARGE_LIMIT_SPECIAL[resource - 24] === 1;
  return large && !LARGE_LIMIT_EXCLUDED.has(resource) ? LIMIT_LARGE : LIMIT_SMALL;
}

/**
 * Outgoing kind of a granary (native GranaryResourceToSend): with a wanted kind the granary holds nothing out while a
 * kind is set to fetch (0), else the first food kind set to empty that the granary holds.
 * @param {Object} state city state with buildings, storages and laborConfig
 * @param {Object} building granary record
 * @param {number} wanted the kind the warehouseman would fetch (0 for none)
 * @returns {number} the food kind to send out, 0 when the fetch leg runs, or -1 for none
 */
export function granaryResourceToSend(state, building, wanted) {
  if (laborShare(state, building) < MIN_LABOR_SHARE) return -1;
  const modes = storageRecordOf(state, building)?.resourceState ?? [];
  if (wanted !== 0) {
    for (let r = GRANARY_KIND_FIRST; r <= GRANARY_KIND_LAST; r += 1) {
      if (modes[r] === STORAGE_POLICY_GET) return 0;
    }
  }
  for (let r = GRANARY_KIND_FIRST; r <= GRANARY_KIND_LAST; r += 1) {
    if (modes[r] === STORAGE_ORDER_EMPTY && (building.granaryResourceStored?.[r] ?? 0) !== 0) return r;
  }
  return -1;
}

/**
 * Tells whether a workshop of the city takes a load of a kind from a yard part (native IndustryDelivery workshop pass):
 * the workshop must hold room for one more step of the kind as its primary or its secondary input.
 * @param {Object} state city state with buildings and city.workshopSpace
 * @param {number} resource goods kind id
 * @returns {boolean} true when a workshop that takes the kind has room and demand
 */
function workshopNeedsKind(state, resource) {
  const type = workshopInputModel(resource);
  if (type < 0) return false;
  return (state.city?.workshopSpace?.[type] ?? 0) > 0;
}

/**
 * Tells whether a yard part holds a kind that is not stopped (native PartHolds of StorageYardDispatch).
 * @param {Object} state city state
 * @param {number} yardId yard root id
 * @param {number} resource goods kind
 * @returns {boolean} true when one of the eight parts holds the kind
 */
function yardPartHolds(state, yardId, resource) {
  let part = yardId;
  for (let i = 0; i < YARD_PARTS; i += 1) {
    part = buildingOf(state, part)?.nextPartBuildingId ?? 0;
    const p = buildingOf(state, part);
    if (part > 0 && (p?.storedAmount ?? 0) > 0 && !yardStopped(state, p.subtype ?? 0) && (p.subtype ?? 0) === resource) {
      return true;
    }
  }
  return false;
}

/**
 * Monument branch of the yard dispatch (native StorageYardDispatch): with staffed recruiters and legions in the city,
 * a yard on the recruiter's road network sends the weapons or chariots the recruiter is short of, the lower stock first.
 * @param {Object} state city state
 * @param {Object} yard storage yard record
 * @returns {number} the kind to send (weapons or chariots), or 0 when the branch sends nothing
 */
function recruiterKindToSend(state, yard) {
  const { id, active } = recruiterCounts(state);
  if (active <= 0 || legionCount(state) === 0) return 0;
  const m = buildingOf(state, id);
  if (!m || yard.roadNetworkId !== m.roadNetworkId) return 0;
  const first = m.storedAmount ?? 0;
  const second = m.secondaryInputStock ?? 0;
  const cap = industryCapacity(m.buildingType);
  const needsChariots = second + (m.destinationPayloadTotal ?? 0) * WORKSHOP_STEP < cap
    && yardPartHolds(state, yard.id, ResourceId.Chariots);
  const needsWeapons = first + (m.destinationWalkerCount ?? 0) * WORKSHOP_STEP < cap
    && yardPartHolds(state, yard.id, ResourceId.Weapons);
  if (second < first) {
    if (needsChariots) return ResourceId.Chariots;
    if (needsWeapons) return ResourceId.Weapons;
  } else {
    if (needsWeapons) return ResourceId.Weapons;
    if (needsChariots) return ResourceId.Chariots;
  }
  return 0;
}

/**
 * Outgoing kind of a storage yard (native StorageYardDispatch): with a wanted
 * kind the yard holds and the wanted kind is at or under its fetch limit, it gathers (0). Else the weapons or chariots
 * the monument recruiter is short of (recruiterKindToSend), else the first kind of a
 * part that a workshop of the yard's road network takes with room (the workshop stock or its secondary stock), else the
 * first part kind that the yard sets to empty (-1 when none).
 * @param {Object} state city state with buildings, storages, city.resourceStockpiled and city.workshopSpace
 * @param {Object} building storage yard record
 * @param {number} wanted the kind the warehouseman would fetch (0 for none)
 * @returns {number} the kind to send out, 0 when the fetch leg runs, or -1 for none
 */
export function yardResourceToSend(state, building, wanted) {
  if (laborShare(state, building) < MIN_LABOR_SHARE) return -1;
  const record = storageRecordOf(state, building);
  const modes = record?.resourceState ?? [];
  if (wanted !== 0) {
    for (let r = 1; r < YARD_KIND_END; r += 1) {
      if (modes[r] !== STORAGE_POLICY_GET || yardStopped(state, r)) continue;
      if (storageyardResourceAmount(state, building.id, r) <= (record?.getAmount?.[r] ?? 0)) {
        state.gatherResource = r;
        return 0;
      }
    }
  }
  const monument = recruiterKindToSend(state, building);
  if (monument !== 0) return monument;
  // The network is read from the road tile of the yard, as the original does; its own label serves without the grid.
  const access = (state.mapOrigin ?? 0) + (building.roadAccessY ?? 0) * GRID_SIDE + (building.roadAccessX ?? 0);
  const network = state.grids?.roadNetwork?.[access] ?? building.roadNetworkId;
  for (const id of buildingIdsOf(state, INDUSTRY_GOODS)) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || (b.numWorkers ?? 0) === 0 || !acceptsIndustryGoods(b.buildingType)
      || (state.city?.resourcePermissions?.[b.resourceId ?? 0] ?? 0) !== 0) {
      continue;
    }
    const cap = industryCapacity(b.buildingType);
    let part = building.id;
    for (let i = 0; i < YARD_PARTS; i += 1) {
      part = buildingOf(state, part)?.nextPartBuildingId ?? 0;
      const p = part > 0 ? buildingOf(state, part) : null;
      if (!p || (p.storedAmount ?? 0) <= 0 || b.roadNetworkId !== network) continue;
      const resource = p.subtype ?? 0;
      if (yardStopped(state, resource) || !workshopNeedsKind(state, resource)) continue;
      const type = workshopInputModel(resource);
      if (b.subtype === type) {
        if ((b.storedAmount ?? 0) < cap && (b.storedAmount ?? 0) + WORKSHOP_STEP <= cap) return resource;
      } else if ((b.secondaryResourceModel ?? 0) !== 0 && b.secondaryResourceModel === type) {
        if ((b.secondaryInputStock ?? 0) < cap && (b.secondaryInputStock ?? 0) + WORKSHOP_STEP <= cap) return resource;
      }
    }
  }
  let part = building.id;
  for (let i = 0; ; i += 1) {
    part = buildingOf(state, part)?.nextPartBuildingId ?? 0;
    const p = part >= 1 ? buildingOf(state, part) : null;
    if (p && (p.storedAmount ?? 0) >= 1 && modes[p.subtype ?? 0] === STORAGE_ORDER_EMPTY) return p.subtype ?? 0;
    if (i >= YARD_PARTS - 1) return -1;
  }
}

/**
 * Sends out a load of a kind from a storage building (native StorageDispatch outgoing branch): a warehouseman takes
 * the first slot, carries the amount up to the limit and the store gives the amount up at once (the granary removal
 * or the yard withdraw).
 * @param {Object} state city state with buildings, walkers and storages
 * @param {Object} building storage building record
 * @param {number} resource goods kind id sent out
 * @returns {number} the new walker id, or 0 when no walker was created
 */
function sendOutgoingLoad(state, building, resource) {
  const granary = isGranary(building);
  const limit = outgoingLimit(storageRecordOf(state, building), resource);
  const stock = granary
    ? (building.granaryResourceStored?.[resource] ?? 0)
    : storageyardResourceAmount(state, building.id, resource);
  const amount = Math.min(stock, limit);
  const walkerId = createWalkerRecord(state, {
    type: WalkerTypeNumber.warehouseman,
    x: building.roadAccessX,
    y: building.roadAccessY,
    direction: WalkerDirection.bottom,
    owner: building.player ?? 0,
    maxRoamLength: 0,
  });
  // The native step does not test the new id: with a full walker table it writes the unused record zero, the slot
  // takes id 0 and the store still gives the load up.
  const walker = spawnedRecord(state, walkerId);
  walker.actionState = WarehousemanAction.idle;
  walker.resourceId = resource;
  walker.carriedAmount = amount;
  walker.buildingId = building.id;
  building[FIRST_SLOT] = walkerId;
  if (granary) granaryRemoveResource(state, building, resource, amount);
  else withdrawFromYardChain(state, building.id, resource, amount);
  return walkerId;
}

/**
 * Runs the fetch leg of the storage dispatch for one storage building (native StorageDispatch fetch branch): when a
 * slot is free and a goods kind is short with a source, a warehouseman starts idle in the slot.
 * @param {Object} state city state with buildings, walkers, storages and laborConfig
 * @param {Object} building storage yard or granary record
 * @param {Object} rank the gathering ranking of the building (rankYardGathering)
 * @param {boolean} first whether the first slot is taken
 * @param {boolean} second whether the second slot is taken
 * @returns {number} the new walker id, or 0 when no walker was created
 */
function fetchLeg(state, building, rank, first, second) {
  const a = rank.first;
  const b = rank.second;
  const count = (a !== 0 ? 1 : 0) + (b !== 0 ? 1 : 0);
  if (count === 0) return 0;
  const choice = chooseStorageWanted(rank.firstPercent ?? 100, rank.secondPercent ?? 100, count);
  if (choice.action === 0) return 0;
  let slot;
  let resource;
  if (!first) {
    if (!rank.firstSource) return 0;
    slot = FIRST_SLOT;
    resource = a;
  } else {
    if (!choice.chooseSecond || second) return 0;
    if (choice.preferFirst) {
      if (!rank.firstSource) return 0;
      resource = a;
    } else {
      if (!rank.secondSource) return 0;
      resource = b;
    }
    slot = SECOND_SLOT;
  }
  const walkerId = createWalkerRecord(state, {
    type: WalkerTypeNumber.warehouseman,
    x: building.roadAccessX,
    y: building.roadAccessY,
    direction: WalkerDirection.bottom,
    owner: building.player ?? 0,
    maxRoamLength: 0,
  });
  // As in the outgoing branch, a full walker table leaves id 0 in the slot and the fields in record zero.
  const walker = spawnedRecord(state, walkerId);
  walker.actionState = WarehousemanAction.idle;
  walker.resourceId = 0;
  walker.carrierStockIndex = resource;
  walker.carriedAmount = 0;
  walker.buildingId = building.id;
  building[slot] = walkerId;
  return walkerId;
}

/** Problem flag of a storage without houses covered (native Warning of WalkerGenerationLive). */
const NO_HOUSES_PROBLEM = 2;
/** Road ring of the granary road search (native MapHasRoadAccessGranary, a 4x4 ring). */
const GRANARY_ROAD_RING = 4;
/** Road ring a storage yard falls back to (native MapHasRoadAccess with size 3). */
const YARD_ROAD_RING = 3;
/** Part links a storage yard follows to copy its problem flag (native loop of eight). */
const YARD_PART_LINKS = 8;
/** Houses-covered limit under which a storage keeps its labor seeker (native StorageDispatch 100). */
const FLOODPLAIN_WALKER_LIMIT = 100;

/**
 * Runs the storage dispatch of one storage yard or granary (native StorageDispatch): the outgoing dispatch first
 * (sendOutgoingLoad), then the fetch leg when the dispatch gathers (0).
 * @param {Object} state city state with buildings, walkers, storages and laborConfig
 * @param {Object} building storage yard or granary record
 * @returns {number} the new walker id, or 0 when no walker was created
 */
export function spawnStorageWarehouseman(state, building) {
  if (!state.walkers || !state.storages || building.state !== BuildingState.InUse) return 0;
  const first = liveSlot(state, building, FIRST_SLOT);
  const second = liveSlot(state, building, SECOND_SLOT);
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = NO_HOUSES_PROBLEM;
  let road;
  if (isGranary(building)) {
    road = recruiterRoadAccess(state, building.x, building.y, GRANARY_ROAD_RING);
  } else {
    let link = building.id;
    for (let part = 0; part < YARD_PART_LINKS; part += 1) {
      link = state.buildings[link]?.nextPartBuildingId ?? 0;
      if (link) state.buildings[link].problemFlag = building.problemFlag;
    }
    road = recruiterRoadAccess(state, building.x, building.y, building.size)
      ?? recruiterRoadAccess(state, building.x, building.y, YARD_ROAD_RING);
  }
  if (!road) return 0;
  if ((building.housesCovered ?? 0) <= FLOODPLAIN_WALKER_LIMIT) spawnFloodplainWalker(state, building, road);
  if (first && second) return 0;
  const rank = rankYardGathering(state, building.id);
  const sent = isGranary(building)
    ? granaryResourceToSend(state, building, rank.first)
    : yardResourceToSend(state, building, rank.first);
  if (sent < 0) return 0;
  if (sent > 0) {
    if (first) return 0;
    return sendOutgoingLoad(state, building, sent);
  }
  return fetchLeg(state, building, rank, first, second);
}

/**
 * Runs the storage dispatch of every storage yard and granary in building order (native WalkerGenerationLive pass).
 * @param {Object} state city state with buildings, walkers, storages and laborConfig
 * @returns {number} number of warehousemen created this day
 */
export function spawnStorageWarehousemen(state) {
  if (!state?.buildings || !state.walkers) return 0;
  let created = 0;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building || !STORAGE_DISPATCH_TYPES.has(building.buildingType)) continue;
    if (spawnStorageWarehouseman(state, building)) created += 1;
  }
  return created;
}

/* The walker generation pass runs the warehouseman step of each storage building once a day in building order (native
 * Pass cases StorageYard and Granary: StorageDispatch). */
for (const type of STORAGE_DISPATCH_TYPES) registerBuildingSpawn(type, spawnStorageWarehouseman);
