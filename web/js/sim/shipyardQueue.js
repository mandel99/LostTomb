/**
 * Shipwright repair queue of the city (native BuildingRepairQueueAdd and BuildingRepairQueueRemove, game/building/
 * TypeQueries.c; ShipwrightOrderRank, which the transport ships use through the dockOrderRank hook).
 *
 * The queue has REPAIR_QUEUE_SLOTS slots, state.repairQueue[slot - 1] = {active, buildingId}. A shipyard that enters the
 * queue takes the first inactive slot and records its 1-based number in building.repairQueueId (0 when it has no slot).
 * The native slot lies over the header of the queue of ships waiting for that shipyard (BuildingRepairQueueEntry over the
 * queue of game/core/RingQueue.h), so the active flag is the flag byte of that queue and a saved game keeps it.
 * The order record of a slot, state.shipOrders[slot] = {rank}, gives the rank of the shipyard for the ships; a shipyard
 * without a slot has no rank (-1).
 *
 * Ships choose a shipyard from these ranks (shipFindBestDock) and join its queue (enqueueShip, state.shipQueues).
 * The native also writes a line to an attached debugger when the queue is full (outputDebug), which a page has no use for.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { DynamicQueueList } from "./dynamicQueue.js";

/** Number of repair queue slots of the city (native repairQueue[10]). */
export const REPAIR_QUEUE_SLOTS = 10;

/**
 * Makes one repair queue slot. Its active flag is the flag byte of the queue of ships waiting for that shipyard
 * (state.shipQueues, one slot number later); a state without that queue keeps the flag in the slot.
 * @param {Object} state city state with shipQueues
 * @param {number} index slot index
 * @returns {{active: number, buildingId: number}} the slot
 */
function repairSlot(state, index) {
  let own = 0;
  const waitingQueue = () => {
    const queue = state.shipQueues?.[index + 1];
    return queue instanceof DynamicQueueList ? queue : null;
  };
  const slot = { buildingId: 0 };
  Object.defineProperty(slot, "active", {
    enumerable: true,
    get: () => waitingQueue()?.ringFlag ?? own,
    set: (value) => {
      const queue = waitingQueue();
      if (queue) queue.ringFlag = value;
      else own = value;
    },
  });
  return slot;
}

/**
 * Makes sure that the queue and its order records exist on a city state.
 * @param {Object} state city state
 * @returns {void}
 */
export function ensureRepairQueue(state) {
  if (!state.repairQueue) {
    state.repairQueue = Array.from({ length: REPAIR_QUEUE_SLOTS }, (_, index) => repairSlot(state, index));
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
  ensureRepairQueue(state);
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
  ensureRepairQueue(state);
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

/**
 * Chooses the shipyard a ship sails to for repair (native ShipFindBestDock): among the in-use, staffed shipyards that hold
 * a rank, the lowest rank wins and the squared tile distance to the ship breaks ties. The native comparison is made on
 * signed 32-bit values; the starting bounds are rank 200 and distance 100000.
 * @param {Object} state city state with buildings and shipOrders
 * @param {Object} walker the ship
 * @returns {number} the shipyard building id, 0 when none qualifies
 */
export function shipFindBestDock(state, walker) {
  let bestId = 0;
  let bestRank = 200;
  let bestDistance = 100000;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    const rank = dockOrderRank(state, id);
    if (!building || building.state !== BuildingState.InUse || building.buildingType !== BuildingType.Shipwright
      || !building.numWorkers || rank < 0 || rank > bestRank) continue;
    const dx = building.x - walker.x;
    const dy = building.y - walker.y;
    const distance = (dx * dx + dy * dy) | 0;
    if (rank < bestRank || distance < bestDistance) {
      bestId = id;
      bestRank = rank;
      bestDistance = distance;
    }
  }
  return bestId;
}

/**
 * Puts a ship into the queue of a shipyard (native WalkerEnqueueForBuilding): a shipyard without a queue slot and a dying
 * ship are not queued. The queue is state.shipQueues[repairQueueId], the walker ids in arrival order.
 * @param {Object} state city state with buildings
 * @param {Object} walker the ship
 * @param {number} buildingId shipyard building id
 * @returns {boolean} true when the ship was queued
 */
export function enqueueShip(state, walker, buildingId) {
  const queueId = state.buildings[buildingId]?.repairQueueId ?? 0;
  if (!queueId || walker.actionState === DYING_ACTION) return false;
  state.shipQueues ??= [];
  (state.shipQueues[queueId] ??= []).push(walker.id);
  return true;
}

/** Walker action state of a dying walker (native WalkerActionDying). */
const DYING_ACTION = 4;
