/**
 * Trader caravan spawning at the map entry (TraderSpawnUpdate, land branch). Each open land-trade city with a
 * weight above zero sends one caravan, led by a trade caravan walker with two caravan donkeys behind it, from the
 * kingdom entry. The weight counts the city's resources that have a trade limit, scored by the trade limit of the
 * route (3 for 26 or more, 2 for 16 or more, 1 for more than zero), averaged over the candidates. Each city holds up
 * to three caravans and waits 4 ticks between attempts. Only one caravan starts per update.
 * Original owner: game/commerce/TraderSpawn.c (TraderSpawnUpdate; the land branch).
 * Not ported: the trade ships of the sea routes (the dock gate, the river entry and the sea counters), the luxury
 * kinds count and the dock warning. Sea cities are skipped, so their entry delays do not run. The trade fees come from
 * the route limits (WindowsSimulation.c passes the limits table as tradeFees).
 */
import { EmpireObjectKind, EmpireRouteKind, RESOURCE_COUNT, hasTradeLimit, raTradeValues } from "./empire.js";
import { createWalkerRecord } from "./walkerSpawn.js";
import { TraderType, TradeCaravanAction } from "./walkerTypes/traders.js";
import { WalkerDirection } from "./walkers.js";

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
 * Runs one spawn update over the empire (TraderSpawnUpdate, land branch). Needs `state.empire` and the city state;
 * without them nothing spawns. Only the first ready city sends a caravan, and the update then ends.
 * @param {{city: object, empire?: object, walkers: Array<object>}} state city state with the empire data
 * @returns {number} the caravan leader's walker id, or 0 when none started
 */
export function spawnTradeCaravans(state) {
  const empire = state.empire;
  const entry = state.city;
  if (!empire || !entry) return 0;
  entry.landTraderCooldown = cooled(entry.landTraderCooldown ?? 0);
  entry.seaTraderCooldown = cooled(entry.seaTraderCooldown ?? 0);
  entry.landTradeCities = 0;
  const ra = raTradeValues(state);
  for (const city of empire.objects) {
    if (!city || city.kind !== EmpireObjectKind.City || city.index < 1 || !city.isOpen) continue;
    if (empire.routes[city.routeId]?.kind !== EmpireRouteKind.Land) continue;
    entry.landTradeCities += 1;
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
    city.traderEntryDelay = LAND_ENTRY_DELAY;
    if (entry.landTraderCooldown !== 0 || (entry.raNoTradeMonths ?? 0) >= 1) continue;
    const leader = spawnCaravan(state, city);
    if (leader === 0) continue;
    city.traderWalkers[slot] = leader;
    return leader;
  }
  return 0;
}
