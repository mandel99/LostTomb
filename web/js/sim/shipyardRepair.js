/**
 * Shipwright repair of the damaged ships (the repair branch of native SpawnFromShipwright, game/building/
 * WalkerGenerationLive.c, with BuildingQueuePop of game/core/RingQueue.c). A damaged ship sails to the best shipyard and
 * joins its queue (shipyardQueue.js enqueueShip, state.shipQueues[repairQueueId]); an idle shipyard takes the first
 * ship of its queue as its order, and the order heals the ship by the staffing rate each day until it is whole.
 *
 * The order of a shipyard is the boatOrder field, which shares the native record slot with boatWalkerId (a shipyard has
 * no boat walker): the order kind in the top four bits (ORDER_BUILD for a new boat, ORDER_REPAIR for a repair) and the
 * walker id of the ship below them.
 * The boat building branch (boat demand, wharf choice, launch and boat initialisation) is in this file and
 * shipwrightBoats.js.
 * The free repair of the cheat mode (native freeBoats) reads state.cheatAllowAll, the allow-all switch of the debug keys (cheatSession.js).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { laborShare, roadAccessChecked, createWalkerRecord, registerBuildingSpawn, spawnedRecord } from "./walkerSpawn.js";
import { waterTileNextTo } from "./ferryLanding.js";
import {
  BoatType, shipwrightBoatNeeded, shipwrightBoatDestination, boatInitTransport, boatInitCombat,
} from "./shipwrightBoats.js";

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
/** Stored goods one transport ship or warship costs (native 100). */
const BOAT_GOODS = 100;
/** Build progress at which a boat is launched (native 160). */
const BUILD_THRESHOLD = 160;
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
 * Runs one shipyard for one day (native SpawnFromShipwright): an idle shipyard takes the next ship of its queue as a
 * repair order, or else the boat the city needs as a build order (transports and warships need 100 stored goods). A build
 * order accumulates progress by the staffing rate and then launches the boat to a wharf without one; a repair order heals
 * the ship by the staffing rate each day, using one unit of the stored goods unless the cheat mode is on, and releases the
 * ship when it is whole.
 * @param {Object} state city state with walkers, buildings, grids, shipQueues and laborConfig
 * @param {Object} shipwright shipyard building record (boatWalkerId holds its order)
 * @returns {void}
 */
export function serveShipQueue(state, shipwright) {
  if ((shipwright.housesCovered ?? 0) <= 0) shipwright.problemFlag = PROBLEM_NO_COVERAGE;
  if (!roadAccessChecked(state, shipwright, ROAD_LIMIT)) return;
  const order = (shipwright.boatWalkerId ?? 0) & 65535;
  const kind = order & ORDER_KIND_MASK;
  const free = Boolean(state.cheatAllowAll);
  if (!kind) {
    const shipId = popShipOrder(state, shipwright);
    if (shipId) {
      shipwright.boatWalkerId = (shipId | ORDER_REPAIR) << 16 >> 16;
      return;
    }
    const needed = shipwrightBoatNeeded(state);
    if (needed !== null && ((needed !== BoatType.Transport && needed !== BoatType.Warship) || shipwright.storedAmount >= BOAT_GOODS)) {
      shipwright.boatWalkerId = (needed | ORDER_BUILD) << 16 >> 16;
    }
    return;
  }
  if (kind !== ORDER_BUILD && kind !== ORDER_REPAIR) {
    shipwright.boatWalkerId = 0;
    return;
  }
  const rate = repairRate(laborShare(state, shipwright));
  const type = order & ORDER_ID_MASK;
  if (kind === ORDER_BUILD) {
    buildBoat(state, shipwright, type, rate, free);
    return;
  }
  const ship = state.walkers[type];
  if (!ship || ship.state === WalkerState.Dead) {
    shipwright.boatWalkerId = 0;
    return;
  }
  if (shipwright.storedAmount < 1 && !free) return;
  const hitPoints = (ship.hitPoints + rate) | 0;
  ship.hitPoints = hitPoints;
  if (!free) shipwright.storedAmount = (shipwright.storedAmount - 1) << 16 >> 16;
  if (hitPoints >= ship.maximumHitPoints) {
    ship.hitPoints = ship.maximumHitPoints;
    shipwright.boatWalkerId = 0;
    ship.actionState = WAITING_ACTION;
  }
}

/**
 * The build order branch of the shipyard spawn (native SpawnFromShipwright, order kind 4096): without a wharf for the
 * boat the order is dropped; progress grows by the staffing rate (none for a transport or warship without stored goods
 * and without free boats; the order is dropped when a fishing boat is what the city needs) and at the threshold the boat
 * is created on the water tile beside the shipyard (the native spawn reads the result cell of the water search), if there is one.
 * @param {Object} state city state
 * @param {Object} shipwright shipyard record
 * @param {number} type boat walker type of the order
 * @param {number} rate progress per day by staffing
 * @param {boolean} free whether boats cost nothing (cheat mode)
 * @returns {void}
 */
function buildBoat(state, shipwright, type, rate, free) {
  const destination = shipwrightBoatDestination(state, type);
  if (!destination) {
    shipwright.boatWalkerId = 0;
    shipwright.farmProgress = 0;
    return;
  }
  let progressRate = rate;
  if (shipwright.storedAmount < BOAT_GOODS && !free && type !== BoatType.Fishing) {
    progressRate = 0;
    if (shipwrightBoatNeeded(state) === BoatType.Fishing) {
      shipwright.boatWalkerId = 0;
      shipwright.farmProgress = 0;
    }
  }
  shipwright.farmProgress = ((shipwright.farmProgress ?? 0) + progressRate) << 16 >> 16;
  if (shipwright.farmProgress < BUILD_THRESHOLD) return;
  shipwright.farmProgress = 0;
  const water = waterTileNextTo(state.grids, shipwright.x, shipwright.y, shipwright.size);
  if (!water) return;
  const walkerId = createWalkerRecord(state, { type, x: water.x, y: water.y, direction: 0, owner: shipwright.player ?? 0, maxRoamLength: 0 });
  // The native step does not test the new id: with a full walker table it writes the unused record zero and the order ends.
  const boat = spawnedRecord(state, walkerId);
  boat.actionState = WAITING_ACTION;
  if (type === BoatType.Fishing) {
    const maximum = state.walkerTypes?.[BoatType.Fishing]?.maximumDamage ?? 0;
    boat.unusedCombatCell = 0;
    boat.hitPoints = maximum;
    boat.maximumHitPoints = maximum;
  } else {
    shipwright.storedAmount = (shipwright.storedAmount - BOAT_GOODS) << 16 >> 16;
    if (type === BoatType.Transport) boatInitTransport(state, walkerId);
    else boatInitCombat(state, walkerId);
  }
  boat.buildingId = destination;
  state.buildings[destination].shipwrightBoatId = walkerId;
  shipwright.boatWalkerId = 0;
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

/* The walker generation pass runs the shipwright step once a day in building order (native Pass case Shipwright:
 * SpawnFromShipwright). */
registerBuildingSpawn(BuildingType.Shipwright, serveShipQueue);
