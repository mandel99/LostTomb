/**
 * Trader caravan spawning at the map entry (TraderSpawnUpdate, land branch). Each open land-trade city with a
 * weight above zero sends one caravan, led by a trade caravan walker with two caravan donkeys behind it, from the
 * kingdom entry. The weight counts the city's resources that have a trade limit, scored by the trade limit of the
 * route (3 for 26 or more, 2 for 16 or more, 1 for more than zero), averaged over the candidates. Each city holds up
 * to three caravans and waits 4 ticks between attempts. Only one caravan starts per update.
 * Original owner: game/commerce/TraderSpawn.c (TraderSpawnUpdate; the land branch).
 * Sea cities send a trade ship from the river entry (state.city.riverEntryX, riverEntryY; -1 or missing means no
 * entry) when the city has a dock; the ship's behaviour is in walkerTypes/tradeShips.js. The sea branch uses the sea
 * entry delay (30 ticks) and the sea cooldown. The update first recounts the luxury goods kinds of the city (countLuxuryKinds,
 * native EmpireCountLuxuryGoodsKinds of LuxuryGoods.c). The no-dock warning is posted at most every 384 ticks.
 * The trade fees come from the route limits (WindowsSimulation.c passes the limits table as tradeFees).
 */
import { EmpireObjectKind, EmpireRouteKind, RESOURCE_COUNT, hasTradeLimit, raTradeValues } from "./empire.js";
import { createWalkerRecord } from "./walkerSpawn.js";
import { createTraderRecord } from "./traderRecords.js";
import { TraderType, TradeCaravanAction } from "./walkerTypes/traders.js";
import { WalkerDirection } from "./walkers.js";
import { BuildingState } from "./cityState.js";
import { MessageId, publish } from "./cityMessages.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { TradeMode } from "./empireTrade.js";
import { luxurySlotOfName } from "./empireCulture.js";
import { SHIP_IMPORT_BALANCE, SHIP_SPAWN_WAIT, TRADE_SHIP_TYPE, TradeShipAction } from "./walkerTypes/tradeShips.js";

/** Fee thresholds of the weight (TraderSpawn.c: 26 for three, 16 for two, above zero for one). */
const FEE_HIGH = 26;
const FEE_MID = 16;
/** Weights per candidate by fee level. */
const WEIGHT_HIGH = 3;
const WEIGHT_MID = 2;
const WEIGHT_LOW = 1;
/** Caravans a city can hold at once (the traderWalkers slots). */
const SLOT_LIMIT = 3;
/** Ticks between spawn attempts of a land city (traderEntryDelay after a try). */
const LAND_ENTRY_DELAY = 4;
/** Ticks a new caravan waits at the border before it looks for a yard. */
const CARAVAN_WAIT_TICKS = 10;
/** Number of donkeys that follow each caravan. */
const DONKEYS_PER_CARAVAN = 2;
/** Ticks between spawn attempts of a sea city (TraderSpawn.c: 30 for a ship, 4 for a caravan). */
const SEA_ENTRY_DELAY = 30;
/** Ticks between repeated no-dock warnings (native dockWarningTimer, 384 ticks). */
const DOCK_WARNING_TICKS = 384;

/**
 * Counts a cooldown down to zero (TraderSpawn.c Cooldown).
 * @param {number} timer cooldown ticks left
 * @returns {number} the cooldown after one tick, never below zero
 */
function cooled(timer) {
  return timer < 1 ? 0 : timer - 1;
}

/**
 * Weight of a city for the spawn: each resource it lists that has a trade limit adds a score by its route limit,
 * and the total is averaged over the candidates (rounded up).
 * @param {{bought: number[], sold: number[], routeId: number}} city decoded city object
 * @param {{limits: number[][], objects: Array<object>}} empire empire data
 * @param {{bonus: number, penalty: number, minorPenalty: number}} ra RA trade values
 * @returns {number} the spawn weight (0 when the city cannot send a caravan)
 */
export function tradeWeight(city, empire, ra) {
  let candidates = 0;
  let weight = 0;
  for (let resource = 1; resource < RESOURCE_COUNT; resource += 1) {
    const listed = city.bought.includes(resource) || city.sold.includes(resource);
    if (!listed || !hasTradeLimit(city, empire.limits, resource, ra)) continue;
    const fee = empire.limits[city.routeId]?.[resource] ?? 0;
    candidates += 1;
    weight += fee >= FEE_HIGH ? WEIGHT_HIGH : fee >= FEE_MID ? WEIGHT_MID : fee > 0 ? WEIGHT_LOW : 0;
  }
  return candidates > 1 ? Math.ceil(weight / candidates) : weight;
}

/**
 * Creates a caravan leader at the kingdom entry with its two donkeys (TraderSpawn.c land branch). The donkeys follow
 * the leader, then each other.
 * @param {Object} state city state with walkers and city (kingdomEntryX, kingdomEntryY)
 * @param {{index: number}} city decoded city object that sends the caravan
 * @returns {number} the leader's walker id, or 0 when the walker table is full
 */
function spawnCaravan(state, city) {
  const entry = state.city;
  const leaderSpec = { x: entry.kingdomEntryX, y: entry.kingdomEntryY, direction: WalkerDirection.top, owner: 0, maxRoamLength: 0 };
  const leader = createWalkerRecord(state, { type: TraderType.tradeCaravan, ...leaderSpec });
  if (leader === 0) return 0;
  const caravan = state.walkers[leader];
  caravan.tradeCityId = city.index;
  createTraderRecord(state, caravan);
  caravan.actionState = TradeCaravanAction.waiting;
  caravan.waitTicks = CARAVAN_WAIT_TICKS;
  let follower = leader;
  for (let donkey = 0; donkey < DONKEYS_PER_CARAVAN; donkey += 1) {
    const id = createWalkerRecord(state, { type: TraderType.caravanDonkey, ...leaderSpec });
    if (id === 0) break;
    state.walkers[id].actionState = TradeCaravanAction.waiting;
    state.walkers[id].leadingWalkerId = follower;
    follower = id;
  }
  return leader;
}

/**
 * Creates a trade ship at the river entry (TraderSpawn.c sea branch): it waits at the entry with its cargo balance
 * and its trade city.
 * @param {Object} state city state with walkers and city (riverEntryX, riverEntryY)
 * @param {{index: number}} city decoded city object that sends the ship
 * @returns {number} the ship's walker id, or 0 when the walker table is full
 */
function spawnShip(state, city) {
  const entry = state.city;
  const ship = createWalkerRecord(state, {
    type: TRADE_SHIP_TYPE, x: entry.riverEntryX, y: entry.riverEntryY, direction: WalkerDirection.top,
    owner: 0, maxRoamLength: 0,
  });
  if (ship === 0) return 0;
  const record = state.walkers[ship];
  record.shipImportBalance = SHIP_IMPORT_BALANCE;
  record.tradeLoadsHeld = 0;
  record.tradeCityId = city.index;
  createTraderRecord(state, record);
  record.actionState = TradeShipAction.waiting;
  record.waitTicks = SHIP_SPAWN_WAIT;
  record.carrierStockIndex = 0;
  return ship;
}

/**
 * Posts the no-working-dock warning of a sea city (TraderSpawn.c): the popup is raised and the message published when
 * the warning timer has run out; otherwise the timer counts down. The timer lives in state.dockWarningTimer.
 * @param {Object} state city state with the message queue (cityMessages) and dockWarningTimer
 * @returns {void}
 */
function warnNoWorkingDock(state) {
  const timer = state.dockWarningTimer ?? 0;
  if (timer >= 1) {
    state.dockWarningTimer = timer - 1;
    return;
  }
  state.eventPopup = 1;
  if (state.cityMessages) publish(state, MessageId.NoWorkingDock);
  state.dockWarningTimer = DOCK_WARNING_TICKS;
}

/**
 * Tells whether the state has a river entry for the ships (TraderSpawn.c: the entry coordinates are not -1).
 * @param {{city: Object}} state city state
 * @returns {boolean} true when the entry is set
 */
function hasRiverEntry(state) {
  const entry = state.city;
  return entry.riverEntryX !== undefined && entry.riverEntryY !== undefined
    && !(entry.riverEntryX === -1 && entry.riverEntryY === -1);
}

/**
 * Counts the docks in use (TraderSpawn.c dockCount).
 * @param {{buildings?: Array<Object>}} state city state
 * @returns {number} the number of docks that are in use
 */
function countDocks(state) {
  let count = 0;
  for (const building of state.buildings ?? []) {
    if (!building || building.state !== BuildingState.InUse) continue;
    if (building.buildingType === BuildingType.Dock || building.buildingType === BuildingType.DockUp) count += 1;
  }
  return count;
}

/** Luxury slots of the culture table (native LuxuryKindCount) and the last empire city scanned (LuxuryCityLimit less one). */
const LUXURY_KIND_COUNT = 16;
const LUXURY_LAST_CITY = 60;
/** Service count slot of the jewelers (SceneCounts.c ServiceSlot): a city with one counts its own luxury kind. */
const JEWELER_SERVICE_SLOT = 19;

/**
 * Number of luxury goods kinds the city gets (native EmpireCountLuxuryGoodsKinds with the first slot preset by the
 * jewelers): the city's own jewelry counts when it has a jeweler; while luxury goods are imported, every open city that
 * sells them within a trade limit adds its culture's luxury slot. The result is the number of filled slots.
 * @param {Object} state city state with empire, city.tradeStatus and serviceTotals
 * @returns {number} the luxury kinds, 0 to 16
 */
export function countLuxuryKinds(state) {
  const counts = new Array(LUXURY_KIND_COUNT).fill(0);
  counts[0] = (state.serviceTotals?.[JEWELER_SERVICE_SLOT] ?? 0) > 0 ? 1 : 0;
  const status = state.city?.tradeStatus?.[ResourceId.LuxuryGoods] ?? 0;
  if (status === TradeMode.import || status === TradeMode.importAsNeeded) {
    const ra = raTradeValues(state);
    for (const city of state.empire?.objects ?? []) {
      if (!city || city.kind !== EmpireObjectKind.City || city.index < 1 || city.index > LUXURY_LAST_CITY || !city.isOpen) continue;
      if (!(city.sold ?? []).includes(ResourceId.LuxuryGoods)) continue;
      if (!hasTradeLimit(city, state.empire.limits ?? [], ResourceId.LuxuryGoods, ra)) continue;
      const slot = luxurySlotOfName(city.nameId);
      if (slot >= 0 && slot < LUXURY_KIND_COUNT) counts[slot] += 1;
    }
  }
  return counts.filter((value) => value !== 0).length;
}

/**
 * Runs one spawn update over the empire (TraderSpawnUpdate). Needs `state.empire` and the city state; without them
 * nothing spawns. Only the first ready city sends a caravan or a ship, and the update then ends. A land city sends a
 * caravan from the kingdom entry; a sea city sends a ship from the river entry when it has a dock.
 * @param {{city: object, empire?: object, walkers: Array<object>, buildings?: Array<object>}} state city state
 * @returns {number} the walker id of the caravan leader or ship, or 0 when none started
 */
export function spawnTradeCaravans(state) {
  const empire = state.empire;
  const entry = state.city;
  if (!empire || !entry) return 0;
  entry.luxuryKindsAvailable = countLuxuryKinds(state);
  entry.landTraderCooldown = cooled(entry.landTraderCooldown ?? 0);
  entry.seaTraderCooldown = cooled(entry.seaTraderCooldown ?? 0);
  entry.landTradeCities = 0;
  entry.seaTradeCities = 0;
  const ra = raTradeValues(state);
  const docks = countDocks(state);
  for (const city of empire.objects) {
    if (!city || city.kind !== EmpireObjectKind.City || city.index < 1 || !city.isOpen) continue;
    const sea = empire.routes[city.routeId]?.kind === EmpireRouteKind.Sea;
    if (sea) {
      if (docks < 1) {
        warnNoWorkingDock(state);
        continue;
      }
      if (!hasRiverEntry(state)) continue;
      entry.seaTradeCities += 1;
    } else {
      if (empire.routes[city.routeId]?.kind !== EmpireRouteKind.Land) continue;
      entry.landTradeCities += 1;
    }
    const weight = tradeWeight(city, empire, ra);
    if (weight <= 0 || city.traderBlocked) continue;
    city.traderWalkers ??= new Array(SLOT_LIMIT).fill(0);
    let slot = 0;
    while (slot < weight && slot < SLOT_LIMIT && city.traderWalkers[slot] !== 0) slot += 1;
    if (slot >= weight || slot >= SLOT_LIMIT) continue;
    if ((city.traderEntryDelay ?? 0) >= 1) {
      city.traderEntryDelay -= 1;
      continue;
    }
    city.traderEntryDelay = sea ? SEA_ENTRY_DELAY : LAND_ENTRY_DELAY;
    if (sea) {
      if (entry.seaTraderCooldown !== 0 || (entry.raNoTradeMonths ?? 0) >= 1) continue;
      const ship = spawnShip(state, city);
      if (ship === 0) continue;
      city.traderWalkers[slot] = ship;
      return ship;
    }
    if (entry.landTraderCooldown !== 0 || (entry.raNoTradeMonths ?? 0) >= 1) continue;
    const leader = spawnCaravan(state, city);
    if (leader === 0) continue;
    city.traderWalkers[slot] = leader;
    return leader;
  }
  return 0;
}
