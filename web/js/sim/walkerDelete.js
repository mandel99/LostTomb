/**
 * Deletion of a walker record (native WalkerDelete with ReleaseWalkerLinks, game/building/Lifecycle.c): the links that
 * the walker holds in buildings, formations, the city record, the trade cities, the ferry paths and the shipyard queues
 * are released by type, its route slot and tile chain link are freed, and the record is cleared.
 *
 * Union fields of the native walker record have one web name each: the destination building (destinationBuildingId)
 * is walker.entertainmentBuildingId, the child group (childGroupId, sharing formationId and ferryPathId) is
 * walker.ferryPathId or walker.formationId. The building union of the entertainer ids (entertainerWalkerIds) is
 * building.bazaarSupply, and the floodplain farm's boat walker (boatWalkerId) is building.farmLaborerId.
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { WorkshopInput } from "./workshopInputIds.js";
import { isCountedKind } from "./destinationCounters.js";
import { isFloodplainFarm } from "./farmTypes.js";
import { detachRouteSlot } from "./walkerRouteSlots.js";
import { detachFromTile } from "./tileChain.js";
import { WalkerState, noteClearedRecord } from "./cityState.js";
import { cityTraderRecord } from "./empire.js";

/** Native walker type ids that the release reads (WalkerTypeIds.h). */
const Type = Object.freeze({
  DeliveryMan: 4, Citizen: 5, Warehouseman: 9, Juggler: 15, Dancer: 17, Docker: 38, BazaarBuyer: 39, KingdomSoldier: 57,
  Ballista: 62, Hunter: 73, Lumberjack: 75, Transport: 77, Warship: 78, Laborer: 85, ReedGatherer: 90, EnemyTransport: 92,
  EnemyWarship: 93, PlaguedCitizen: 98, EgyptianWarship: 100, EgyptianTransport: 101,
});
/** Walker types that hold no home link (native WalkerHasNoHomeCleanup): effects, standard bearers, missiles, animals,
 * the mummy, the delivery boy and the scribe. */
const NO_HOME_TYPES = new Set([6, 14, 59, 60, 61, 71, 65, 68, 82, 70, 84, 83, 103, 104, 102, 109, 66, 40]);
/** Dock walker slots of a dock (native dockWalkerIds[3]). */
const DOCK_SLOTS = 3;
/** Trader slots of a trade city that the release scans (native traderWalkers, first three). */
const TRADER_SLOTS = 3;
/** Shipyard queue ids that hold a queue (native repairQueueId 1 to 9). */
const QUEUE_LIMIT = 10;

/** Resource of a workshop input model (native WorkshopResourceForKind); an input outside the list has none (-1). */
const INPUT_RESOURCE = new Map([
  [WorkshopInput.Flax, ResourceId.Flax], [WorkshopInput.PlainStone, ResourceId.PlainStone], [WorkshopInput.Wood, ResourceId.Wood],
  [WorkshopInput.Clay, ResourceId.Clay], [WorkshopInput.Limestone, ResourceId.Limestone], [WorkshopInput.Bricks, ResourceId.Bricks],
  [WorkshopInput.Weapons, ResourceId.Weapons], [WorkshopInput.Barley, ResourceId.Barley], [WorkshopInput.Gems, ResourceId.Gems],
  [WorkshopInput.Reeds, ResourceId.Reeds], [WorkshopInput.Papyrus, ResourceId.Papyrus], [WorkshopInput.Straw, ResourceId.Straw],
  [WorkshopInput.Chariots, ResourceId.Chariots], [WorkshopInput.Gold, ResourceId.Gold], [WorkshopInput.Linen, ResourceId.Linen],
  [WorkshopInput.Copper, ResourceId.Copper], [WorkshopInput.Sandstone, ResourceId.Sandstone], [WorkshopInput.Henna, ResourceId.Henna],
  [WorkshopInput.Meat, ResourceId.Meat], [WorkshopInput.GameMeat, ResourceId.GameMeat], [WorkshopInput.Oil, ResourceId.Oil],
  [WorkshopInput.Pottery, ResourceId.Pottery], [WorkshopInput.Paint, ResourceId.Paint], [WorkshopInput.Lamps, ResourceId.Lamps],
]);

/**
 * Wraps a value to a signed 16-bit record field.
 * @param {number} value the value
 * @returns {number} the wrapped value
 */
function int16(value) {
  return (value << 16) >> 16;
}

/**
 * Takes a ship out of the repair queue of its shipyard (native WalkerLeaveDockQueue with DynamicQueueRemoveValue).
 * @param {Object} state city state with buildings and shipQueues
 * @param {Object} walker the ship
 * @returns {boolean} true when the shipyard holds a queue
 */
function leaveDockQueue(state, walker) {
  const queueId = state.buildings[walker.entertainmentBuildingId]?.repairQueueId ?? 0;
  if (queueId === 0 || queueId >= QUEUE_LIMIT) return false;
  const queue = state.shipQueues?.[queueId];
  if (!queue) return true;
  if (typeof queue.removeValue === "function") queue.removeValue(walker.id);
  else if (queue.indexOf(walker.id) >= 0) queue.splice(queue.indexOf(walker.id), 1);
  return true;
}

/**
 * Lowers the pending delivery counters of a cart's destination (the delivery man and warehouseman tail of native
 * ReleaseWalkerLinks). The native code reads the carried amount and destination of the walker being updated, not of
 * the deleted one; the same walker is read here.
 * @param {Object} state city state with buildings, walkers and currentWalkerId
 * @param {Object} walker the deleted walker
 * @returns {void}
 */
function releaseDelivery(state, walker) {
  const current = state.walkers[state.currentWalkerId ?? 0] ?? {};
  let target = state.buildings[walker.entertainmentBuildingId];
  if (target && isCountedKind(target.buildingType) && (current.carriedAmount ?? 0) !== 0) {
    const source = state.buildings[current.entertainmentBuildingId];
    const resource = INPUT_RESOURCE.get(source?.secondaryResourceModel) ?? -1;
    if (target.buildingType === BuildingType.Brickworks && walker.resourceId === resource) {
      target.destinationPayloadTotal = int16((target.destinationPayloadTotal ?? 0) - 1);
    } else {
      target.destinationWalkerCount = int16((target.destinationWalkerCount ?? 0) - 1);
    }
    return;
  }
  target = state.buildings[current.entertainmentBuildingId];
  if (target && target.buildingType === BuildingType.Granary && (current.carriedAmount ?? 0) !== 0) {
    target.destinationWalkerCount = int16((target.destinationWalkerCount ?? 0) - 1);
    target.destinationPayloadTotal = int16((target.destinationPayloadTotal ?? 0) - current.carriedAmount);
  }
}

/**
 * Releases the links a walker holds, by type (native ReleaseWalkerLinks).
 * @param {Object} state city state with buildings, formations, city, shipQueues and walkers
 * @param {Object} walker the walker being deleted
 * @returns {void}
 */
export function releaseWalkerLinks(state, walker) {
  const id = walker.id;
  const city = state.city ?? {};
  const type = walker.type;
  const buildings = state.buildings;
  if (type === Type.KingdomSoldier) city.rescuedCount = (city.rescuedCount ?? 0) + 1;
  if (type === Type.EnemyWarship || type === Type.EgyptianWarship) city.boatsOut = (city.boatsOut ?? 0) - 1;
  if ((type === Type.EnemyTransport || type === Type.EgyptianTransport || type === Type.Transport) && walker.shipFormationId) {
    const formation = state.formations?.[walker.shipFormationId];
    if (formation) formation.shipWalkerId = 0;
  }
  if (type === Type.Citizen || type === Type.BazaarBuyer) {
    if (walker.buildingId && buildings[walker.buildingId]) buildings[walker.buildingId].walkerId2 = 0;
    return;
  }
  if (type === Type.Warship || type === Type.Transport) {
    leaveDockQueue(state, walker);
    return;
  }
  if (type === Type.Ballista) {
    if (buildings[walker.buildingId]) buildings[walker.buildingId].walkerId4 = 0;
    return;
  }
  if (NO_HOME_TYPES.has(type)) return;
  const workplace = buildings[walker.buildingId];
  if (type === Type.Lumberjack || type === Type.ReedGatherer || (type === Type.Hunter && (workplace?.assignedWalkerCount ?? 0) !== 0)) {
    if (workplace) workplace.assignedWalkerCount = ((workplace.assignedWalkerCount ?? 0) - 1) & 255;
    return;
  }
  if (type === Type.PlaguedCitizen) {
    city.plagueWalkers = (city.plagueWalkers ?? 0) < 1 ? 0 : city.plagueWalkers - 1;
    return;
  }
  if (type >= Type.Juggler && type <= Type.Dancer) {
    if (workplace?.bazaarSupply) workplace.bazaarSupply[type - Type.Juggler] = 0;
    return;
  }
  if (type === Type.Laborer) {
    const site = walker.entertainmentBuildingId;
    if (isFloodplainFarm(state, site) && buildings[site]) buildings[site].farmLaborerId = 0;
    return;
  }
  const home = walker.buildingId;
  if (type === Type.Docker) {
    const dock = buildings[home];
    for (let slot = 0; slot < DOCK_SLOTS; slot += 1) if (dock?.dockWalkerIds?.[slot] === id) dock.dockWalkerIds[slot] = 0;
    return;
  }
  if (!home || !buildings[home]) return;
  if (buildings[home].walkerId === id) buildings[home].walkerId = 0;
  else if (buildings[home].thirdStorageWalkerId === id) buildings[home].thirdStorageWalkerId = 0;
  if (type !== Type.DeliveryMan && type !== Type.Warehouseman) return;
  releaseDelivery(state, walker);
}

/**
 * Deletes a walker (native WalkerDelete): its links are released, its trade city slot, ferry path and immigrant link
 * are freed, its route slot and tile chain link are dropped and every field of the record is cleared to zero (the
 * record keeps its id).
 * @param {Object} state city state with walkers, buildings, empire, ferryPaths and grids
 * @param {number} id walker id
 * @returns {void}
 */
export function deleteWalker(state, id) {
  const walker = state.walkers[id];
  if (!walker) return;
  releaseWalkerLinks(state, walker);
  if (walker.tradeCityId) {
    const city = cityTraderRecord(state.empire, walker.tradeCityId);
    if (city) {
      city.traderBlocked = 0;
      const slots = city.traderWalkers ?? [];
      for (let slot = 0; slot < TRADER_SLOTS; slot += 1) {
        if (slots[slot] === id) {
          slots[slot] = 0;
          break;
        }
      }
    }
  }
  const childGroup = walker.ferryPathId || walker.formationId || 0;
  if (childGroup && state.ferryPaths?.[childGroup]) state.ferryPaths[childGroup].active = 0;
  if (walker.targetBuildingId && state.buildings[walker.buildingId]) state.buildings[walker.buildingId].immigrantWalkerId = 0;
  detachRouteSlot(state, walker);
  if (state.grids?.tileChain) detachFromTile(state.grids.tileChain, walker);
  for (const key of Object.keys(walker)) {
    if (key === "id") continue;
    const value = walker[key];
    if (Array.isArray(value)) value.fill(0);
    else if (ArrayBuffer.isView(value)) value.fill(0);
    else walker[key] = 0;
  }
  walker.state = WalkerState.Unused;
  noteClearedRecord(walker);
}
