/**
 * Shipwright repair queue of the city (native BuildingRepairQueueAdd and BuildingRepairQueueRemove, game/building/
 * TypeQueries.c; ShipwrightOrderRank, which the transport ships use through the dockOrderRank hook).
 *
 * The queue has REPAIR_QUEUE_SLOTS slots, state.repairQueue[slot - 1] = {active, buildingId}. A shipyard that enters the
 * queue takes the first inactive slot and records its 1-based number in building.repairQueueId (0 when it has no slot).
 * The order record of a slot, state.shipOrders[slot] = {rank}, gives the rank of the shipyard for the ships; a shipyard
 * without a slot has no rank (-1).
 *
 * Not ported: the debug message of a full queue (the native outputDebug), and ShipFindBestDock, which chooses a dock for a
 * ship from these ranks.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";

/** Number of repair queue slots of the city (native repairQueue[10]). */
export const REPAIR_QUEUE_SLOTS = 10;

/**
 * Makes sure that the queue and its order records exist on a city state.
 * @param {Object} state city state
 * @returns {void}
 */
function ensureQueue(state) {
  if (!state.repairQueue) {
    state.repairQueue = Array.from({ length: REPAIR_QUEUE_SLOTS }, () => ({ active: 0, buildingId: 0 }));
  }
  if (!state.shipOrders) {
    state.shipOrders = Array.from({ length: REPAIR_QUEUE_SLOTS + 1 }, () => ({ rank: 0 }));
  }
}

/**
 * Puts a building into the first free repair queue slot (native BuildingRepairQueueAdd). A full queue leaves the building
 * without a slot.
 * @param {Object} state city state with buildings
 * @param {number} buildingId building id
 * @returns {boolean} true when the building took a slot
 */
export function enqueueRepair(state, buildingId) {
  ensureQueue(state);
  const building = state.buildings[buildingId];
  if (!building) return false;
  for (let index = 0; index < REPAIR_QUEUE_SLOTS; index += 1) {
    const slot = state.repairQueue[index];
    if (slot.active === 0) {
      building.repairQueueId = index + 1;
      slot.active = 1;
      slot.buildingId = buildingId;
      return true;
    }
  }
  return false;
}

/**
 * Frees the repair queue slot of a building and clears its slot number (native BuildingRepairQueueRemove, with the
 * repairQueueId reset that the lifecycle does after it). A building without a slot is unchanged.
 * @param {Object} state city state with buildings
 * @param {number} buildingId building id
 * @returns {void}
 */
export function removeRepair(state, buildingId) {
  ensureQueue(state);
  const building = state.buildings[buildingId];
  if (!building) return;
  const index = (building.repairQueueId ?? 0) - 1;
  if (index >= 0 && index < REPAIR_QUEUE_SLOTS) {
    state.repairQueue[index].active = 0;
    state.repairQueue[index].buildingId = 0;
  }
  building.repairQueueId = 0;
}

/**
 * The rank a ship sees for a shipyard (native ShipwrightOrderRank): -1 when the building is not an in-use shipyard or
 * holds no queue slot, otherwise the rank of its order record.
 * @param {Object} state city state with buildings and shipOrders
 * @param {number} buildingId building id
 * @returns {number} the rank, or -1 when the shipyard cannot take ships
 */
export function dockOrderRank(state, buildingId) {
  const building = state.buildings?.[buildingId];
  if (!building || building.buildingType !== BuildingType.Shipwright || building.state !== BuildingState.InUse
    || !building.repairQueueId) return -1;
  return state.shipOrders?.[building.repairQueueId]?.rank ?? 0;
}
