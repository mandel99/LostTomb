/**
 * Boat demand, wharf choice and boat initialisation of the shipyard (native ShipwrightBoatNeeded, game/military/
 * ShipwrightDemand.c; ShipwrightBoatDestination, game/building/TypeQueries.c; BoatInitTransport, game/walker/
 * RecordQueries.c; WalkerResetCombat, game/walker/CombatReset.c). shipyardRepair.js uses them in the boat building branch
 * of the shipyard spawn.
 *
 * A wharf names its boat in shipwrightBoatId. The walker type rows come from state.walkerTypes (the figure model).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { adjustByPercentage } from "./percentage.js";
import { spawnedRecord } from "./walkerSpawn.js";

/** Walker type ids of the boats (game/walker/WalkerTypeIds.h FishingBoat, Transport, Warship). */
export const BoatType = Object.freeze({ Fishing: 25, Transport: 77, Warship: 78 });
/** Order bits of a boat built for the city (native BoatOrderForCity). */
export const BOAT_ORDER_FOR_CITY = 4096;
/** Percent the attack is raised by in the combat bonus (native AdjustByPercentage(attack, 20)). */
const ATTACK_BONUS_PERCENT = 20;
/** Walker type none (WalkerTypeIds.h): an empty record that still matches a wharf's boat. */
const WALKER_NONE = 0;

/**
 * Checks the boat a wharf lists (native ValidWharfBoat): it must be a used walker of the expected type (or none) that
 * belongs to the wharf; a stale entry is cleared.
 * @param {Object} state city state with walkers
 * @param {Object} wharf wharf building record
 * @param {number} expectedType boat walker type
 * @returns {number} 1 when the wharf holds a valid boat, otherwise 0
 */
function validWharfBoat(state, wharf, expectedType) {
  const walkerId = wharf.shipwrightBoatId ?? 0;
  if (walkerId <= 0) return 0;
  const walker = state.walkers[walkerId];
  if (!walker || walker.state === WalkerState.Unused || (walker.type !== expectedType && walker.type !== WALKER_NONE)
    || walker.buildingId !== wharf.id) {
    wharf.shipwrightBoatId = 0;
    return 0;
  }
  return 1;
}

/**
 * Finds the boat type the shipyards are to build next (native ShipwrightBoatNeeded): the first type, in the order fishing
 * boat, transport, warship, whose staffed wharves outnumber its boats plus the boat orders of the shipyards.
 * @param {Object} state city state with buildings and walkers
 * @returns {number | null} the boat walker type, or null when no boat is needed
 */
export function shipwrightBoatNeeded(state) {
  const wharves = [0, 0, 0];
  const boats = [0, 0, 0];
  const orders = [0, 0, 0];
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !b.numWorkers) continue;
    if (b.buildingType === BuildingType.FishingWharf) {
      wharves[0] += 1;
      boats[0] += validWharfBoat(state, b, BoatType.Fishing);
    } else if (b.buildingType === BuildingType.TransportWharf) {
      wharves[1] += 1;
      boats[1] += validWharfBoat(state, b, BoatType.Transport);
    } else if (b.buildingType === BuildingType.WarshipWharf) {
      wharves[2] += 1;
      boats[2] += validWharfBoat(state, b, BoatType.Warship);
    } else if (b.buildingType === BuildingType.Shipwright && (b.boatWalkerId ?? 0) !== 0) {
      const order = b.boatWalkerId << 16 >> 16;
      orders[0] += order === (BOAT_ORDER_FOR_CITY | BoatType.Fishing) ? 1 : 0;
      orders[1] += order === (BOAT_ORDER_FOR_CITY | BoatType.Transport) ? 1 : 0;
      orders[2] += order === (BOAT_ORDER_FOR_CITY | BoatType.Warship) ? 1 : 0;
    }
  }
  if (orders[0] + boats[0] < wharves[0]) return BoatType.Fishing;
  if (orders[1] + boats[1] < wharves[1]) return BoatType.Transport;
  if (orders[2] + boats[2] < wharves[2]) return BoatType.Warship;
  return null;
}

/**
 * Finds the wharf that receives a new boat (native ShipwrightBoatDestination): the first wharf of the boat's kind, not
 * unused, that lists no valid boat. A stale boat entry is cleared.
 * @param {Object} state city state with buildings and walkers
 * @param {number} boatType boat walker type
 * @returns {number} the wharf building id, or 0 when every wharf has a boat
 */
export function shipwrightBoatDestination(state, boatType) {
  let wharfType = BuildingType.WarshipWharf;
  if (boatType === BoatType.Fishing) wharfType = BuildingType.FishingWharf;
  else if (boatType === BoatType.Transport) wharfType = BuildingType.TransportWharf;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state === BuildingState.Unused || b.buildingType !== wharfType) continue;
    const walkerId = b.shipwrightBoatId ?? 0;
    if (walkerId < 1) return id;
    const walker = state.walkers[walkerId];
    if (!walker || walker.state === WalkerState.Unused || (walker.type !== boatType && walker.type !== WALKER_NONE)
      || walker.buildingId !== id) {
      b.shipwrightBoatId = 0;
      return id;
    }
  }
  return 0;
}

/**
 * Figure model row of a walker type (the native WalkerTypeProperties); zeros when the model is not loaded.
 * @param {Object} state city state with walkerTypes
 * @param {number} type walker type id
 * @returns {Object} the columns
 */
function modelOf(state, type) {
  return state.walkerTypes?.[type] ?? {};
}

/**
 * Initialises a new transport ship (native BoatInitTransport): hit points from the model, no legion aboard, model speed.
 * @param {Object} state city state with walkers and walkerTypes
 * @param {number} walkerId the new ship
 * @returns {void}
 */
export function boatInitTransport(state, walkerId) {
  const walker = spawnedRecord(state, walkerId);
  const model = modelOf(state, walker.type);
  walker.unusedCombatCell = 0;
  walker.hitPoints = model.maximumDamage ?? 0;
  walker.maximumHitPoints = model.maximumDamage ?? 0;
  walker.hasLegionAboard = 0;
  walker.movementSpeed = model.speed ?? 0;
  walker.movementPhase = 0;
}

/**
 * Initialises a new warship (native WalkerResetCombat, which leaves the player counters alone): hit points, speed, run
 * limit, frame timing and attack with its bonus from the model.
 * @param {Object} state city state with walkers and walkerTypes
 * @param {number} walkerId the new ship
 * @returns {void}
 */
export function boatInitCombat(state, walkerId) {
  const walker = spawnedRecord(state, walkerId);
  const model = modelOf(state, walker.type);
  walker.unusedCombatCell = 0;
  walker.hitPoints = model.maximumDamage ?? 0;
  walker.maximumHitPoints = model.maximumDamage ?? 0;
  walker.hasLegionAboard = 0;
  walker.hunterBuildingId = 0;
  walker.marchTilesMoved = 0;
  walker.movementSpeed = model.speed ?? 0;
  walker.fastRunTileLimit = model.fastRunTileLimit ?? 0;
  walker.framesPerImage = model.modelColumnM ?? 0;
  walker.frameTick = model.modelColumnN ?? 0;
  walker.combatAttack = model.attack ?? 0;
  walker.movementPhase = 0;
  walker.combatAttackBonus = adjustByPercentage(model.attack ?? 0, ATTACK_BONUS_PERCENT);
}
