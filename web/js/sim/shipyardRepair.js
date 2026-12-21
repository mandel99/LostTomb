/**
 * Shipwright repair of the damaged ships (the repair branch of native SpawnFromShipwright, game/building/
 * WalkerGenerationLive.c, with BuildingQueuePop of game/core/RingQueue.c). A damaged ship sails to the best shipyard and
 * joins its queue (shipyardQueue.js enqueueShip, state.shipQueues[repairQueueId]); an idle shipyard takes the first
 * ship of its queue as its order, and the order heals the ship by the staffing rate each day until it is whole.
 *
 * The order of a shipyard is the boatOrder field, which shares the native record slot with boatWalkerId (a shipyard has
 * no boat walker): the order kind in the top four bits (ORDER_BUILD for a new boat, ORDER_REPAIR for a repair) and the
 * walker id of the ship below them.
 * Not ported: the boat building branch (ShipwrightBoatNeeded, ShipwrightBoatDestination and the new boat spawn), which
 * the shipyard also runs from this function. An order of the build kind is left untouched, as no web code creates one.
 * The free repair of the cheat mode (native freeBoats) reads state.cheatAllowAll, which no web code sets.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { laborShare, roadAccessChecked } from "./walkerSpawn.js";

/** Order kinds in the top four bits of the order. */
const ORDER_BUILD = 4096;
const ORDER_REPAIR = 8192;
const ORDER_KIND_MASK = 61440;
const ORDER_ID_MASK = 4095;
/** Staffing shares and the hit points a repair order heals per day at each (native rate table 10, 8, 6, 4, 2). */
const FULL_SHARE = 100;
const THREE_QUARTERS = 75;
const HALF_SHARE = 50;
const QUARTER_SHARE = 25;
/** Road access limit of the shipyard (native HasRoadAccess limit 50). */
const ROAD_LIMIT = 50;
/** Action state of a repaired ship: it waits at its wharf or building (WalkerMotionIds.h waiting, 8). */
const WAITING_ACTION = 8;
/** Problem flag of an unstaffed building without houses covered (native Warning). */
const PROBLEM_NO_COVERAGE = 2;

/**
 * Takes the first ship out of the queue of a shipyard (native BuildingQueuePop, DynamicQueuePop).
 * @param {Object} state city state with shipQueues
 * @param {Object} building shipyard record (repairQueueId names its queue)
 * @returns {number} the walker id of the ship, or 0 when the shipyard has no queue or the queue is empty
 */
export function popShipOrder(state, building) {
  const queueId = building.repairQueueId ?? 0;
  if (!queueId) return 0;
  return state.shipQueues?.[queueId]?.shift() ?? 0;
}

/**
 * Hit points a repair order heals per day by the staffing of the shipyard (native rate: 10 at full staffing, 8 from three
 * quarters, 6 from half, 4 from a quarter, 2 with any staff, 0 without).
 * @param {number} share staffing share in percent
 * @returns {number} hit points per day
 */
export function repairRate(share) {
  if (share >= FULL_SHARE) return 10;
  if (share >= THREE_QUARTERS) return 8;
  if (share >= HALF_SHARE) return 6;
  if (share >= QUARTER_SHARE) return 4;
  return share > 0 ? 2 : 0;
}

/**
 * Runs the repair branch of one shipyard for one day (native SpawnFromShipwright): an idle shipyard with road access takes
 * the next ship of its queue; a shipyard with a repair order heals that ship, using one unit of the stored goods per day
 * unless the cheat mode is on, and releases the ship when it is whole.
 * @param {Object} state city state with walkers, shipQueues and laborConfig
 * @param {Object} shipwright shipyard building record (boatWalkerId holds its order)
 * @returns {void}
 */
export function serveShipQueue(state, shipwright) {
  if ((shipwright.housesCovered ?? 0) <= 0) shipwright.problemFlag = PROBLEM_NO_COVERAGE;
  if (!roadAccessChecked(state, shipwright, ROAD_LIMIT)) return;
  const order = (shipwright.boatWalkerId ?? 0) & 65535;
  const kind = order & ORDER_KIND_MASK;
  if (!kind) {
    const shipId = popShipOrder(state, shipwright);
    if (shipId) shipwright.boatWalkerId = (shipId | ORDER_REPAIR) << 16 >> 16;
    return;
  }
  if (kind !== ORDER_BUILD && kind !== ORDER_REPAIR) {
    shipwright.boatWalkerId = 0;
    return;
  }
  if (kind === ORDER_BUILD) return;
  const ship = state.walkers[order & ORDER_ID_MASK];
  if (!ship || ship.state === WalkerState.Dead) {
    shipwright.boatWalkerId = 0;
    return;
  }
  const free = Boolean(state.cheatAllowAll);
  if (shipwright.storedAmount < 1 && !free) return;
  const hitPoints = (ship.hitPoints + repairRate(laborShare(state, shipwright))) | 0;
  ship.hitPoints = hitPoints;
  if (!free) shipwright.storedAmount = (shipwright.storedAmount - 1) << 16 >> 16;
  if (hitPoints >= ship.maximumHitPoints) {
    ship.hitPoints = ship.maximumHitPoints;
    shipwright.boatWalkerId = 0;
    ship.actionState = WAITING_ACTION;
  }
}

/**
 * Runs the shipyard repair of every shipyard in use, in building order (the shipwright case of the native walker
 * generation pass).
 * @param {Object} state city state with buildings, walkers and shipQueues
 * @returns {void}
 */
export function serveShipQueues(state) {
  if (!state?.buildings || !state.walkers || !state.grids) return;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building || building.state !== BuildingState.InUse || building.buildingType !== BuildingType.Shipwright) continue;
    serveShipQueue(state, building);
  }
}
