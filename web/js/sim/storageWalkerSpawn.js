/**
 * Warehouseman spawns of the storage yards and granaries (native WalkerGenerationLive StorageDispatch, the fetch leg).
 * A yard or granary with road access and enough labor sends a warehouseman to fetch the goods kind it is short of
 * from the nearest source. The walker takes one of the two warehouseman slots of the building (walkerId, then
 * walkerId2) and starts idle, so the idle search of cargoWalkers.js walks it to its source.
 *
 * Not ported: the outgoing loads of the native dispatch (StorageYardDispatch for workshops and monument sites, and
 * GranaryResourceToSend for a granary that sends food out), which the native dispatch tries before the fetch leg; a
 * yard that would send goods out spawns its fetch walker here instead. The work camp floodplain walker of the native
 * pass, the problem flag copy to the yard parts, and the granary road check (the road access flag stands in for it).
 *
 * Original owner: game/building/WalkerGenerationLive.c (StorageDispatch, StorageCart, SlotValid).
 *
 * Read from the city state: buildings (state, buildingType, numWorkers, walkerId, walkerId2, hasRoadAccess, roadAccessX,
 * roadAccessY, player, storageId), walkers, storages, city.resourceStockpiled and laborConfig.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { WalkerTypeNumber } from "./walkerImages.js";
import { WalkerDirection } from "./walkers.js";
import { createWalkerRecord, laborShare } from "./walkerSpawn.js";
import { WarehousemanAction } from "./cargoWalkers.js";
import { rankYardGathering, chooseStorageWanted } from "./warehouseSearch.js";

/** Labor share in percent below which a storage building sends no warehouseman (native ScaleValueToPercent under 50). */
const MIN_LABOR_SHARE = 50;
/** Building fields of the two warehouseman slots (native walkerId and shipwrightBoatId, the second storage slot). */
const FIRST_SLOT = "walkerId";
const SECOND_SLOT = "walkerId2";
/** Building types that run the storage dispatch: the storage yards and the granaries (native case labels). */
const STORAGE_DISPATCH_TYPES = new Set([
  BuildingType.StorageYard, BuildingType.StorageYardUp, BuildingType.Granary, BuildingType.GranaryUp,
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
 * Runs the fetch leg of the storage dispatch for one storage building (native StorageDispatch without the outgoing
 * loads): when a slot is free and a goods kind is short with a source, a warehouseman starts idle in the slot.
 * @param {Object} state city state with buildings, walkers, storages and laborConfig
 * @param {Object} building storage yard or granary record
 * @returns {number} the new walker id, or 0 when no walker was created
 */
export function spawnStorageWarehouseman(state, building) {
  if (!state.walkers || !state.storages || building.state !== BuildingState.InUse) return 0;
  if (!building.hasRoadAccess) return 0;
  const first = liveSlot(state, building, FIRST_SLOT);
  const second = liveSlot(state, building, SECOND_SLOT);
  if (first && second) return 0;
  if (laborShare(state, building) < MIN_LABOR_SHARE) return 0;
  const granary = building.buildingType === BuildingType.Granary || building.buildingType === BuildingType.GranaryUp;
  const rank = rankYardGathering(state, building.id);
  const a = rank.first;
  const b = rank.second;
  if (granary && a === 0) return 0;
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
  if (walkerId === 0) return 0;
  const walker = state.walkers[walkerId];
  walker.actionState = WarehousemanAction.idle;
  walker.resourceId = 0;
  walker.carrierStockIndex = resource;
  walker.carriedAmount = 0;
  walker.buildingId = building.id;
  building[slot] = walkerId;
  return walkerId;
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
