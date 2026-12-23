/**
 * What a walker says when the player looks at it: the phrase id of the walker window and speech and the advisor the
 * phrase points to. Original owner: game/ui/WalkerPhraseLive.c (WalkerPhraseUpdate, WalkerPhraseChooseCategory,
 * WalkerPhraseBuildWeights, WalkerPhraseProcessingBlocked) and BuildingInfoActionsNextPhrase of
 * game/ui/BuildingInfoActionsLive.c. The service walkers without a phrase of their own work speak of the state of the
 * city: eight weights (health, food, defence, labour need, gods, kingdom, unemployment, entertainment) pick the subject.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { invasionNext, invasionRunning } from "./constructionWarnings.js";
import { legionCount } from "./warehousemanDeliveries.js";
import { isFarmType, onFloodplain } from "./farmTypes.js";
import { FloodState } from "./flood.js";
import { yardCanExportToTrader, yardCanImportFromTrader } from "./tradeYards.js";

/** Walker types that have phrases (walker/WalkerTypeIds.h). */
const Kind = Object.freeze({
  Immigrant: 1, Emigrant: 2, Homeless: 3, DeliveryMan: 4, Citizen: 5, TaxCollector: 7, Architect: 8, Warehouseman: 9,
  Fireman: 10, Juggler: 15, Musician: 16, Dancer: 17, SenetPlayer: 18, TradeCaravan: 19, TradeShip: 20, CaravanDonkey: 21,
  Protester: 22, Criminal: 23, TombRobber: 24, FishingBoat: 25, BazaarTrader: 26, Priest: 27, Teacher: 29, Librarian: 30,
  Dentist: 31, Physician: 32, Herbalist: 33, Embalmer: 34, Worker: 35, Docker: 38, BazaarBuyer: 39, Scribe: 40, Sentry: 42,
  DeliveryBoy: 66, Hunter: 73, Lumberjack: 75, Transport: 77, Warship: 78, Carpenter: 79, Bricklayer: 80, StoneMason: 81,
  Laborer: 85, WaterCarrier: 87, Constable: 88, Magistrate: 89, ReedGatherer: 90, FestivalPriest: 91, SledPuller: 96,
  PlaguedCitizen: 98, Zookeeper: 105, TombArtisan: 108,
});
/** Action states the phrases ask for (the action enumerations of the walker headers). */
const Action = Object.freeze({
  Fighting: 5, ServiceReturning: 2, HunterReturning: 12, LumberjackReturning: 11, BricklayerGoing: 10, CarpenterGoing: 9,
  BuyerToSource: 8, BuyerReturning: 9, CartWaiting: 8, CartToYard: 9, CartToWorkshop: 11, YardIdle: 8, YardDeliver: 9,
  DockerToImportYard: 11, DockerToExportYard: 12, ShipDocked: 10, ShipLeaving: 13, CaravanTrading: 10, CaravanLeaving: 11,
  Dousing: 13, WarshipHunting: 10, WarshipEvading: 12, TransportEvading: 10,
});
/** Phrase of a fishing boat by its action state (waiting, sailing, fishing, to the wharf, unloading, returning). */
const FISHING_PHRASES = Object.freeze({ 8: 2, 9: 0, 10: 0, 11: 1, 12: 2, 13: 1 });
/** Action states of a laborer that hauls or builds at a monument, the resting and returning ones left out. */
const LABORER_HAULING = new Set([15, 16, 17, 18, 19, 20, 21, 22, 23, 26, 30]);
/** Walkers that speak of the state of the city; the info window offers another phrase for them (WalkerSpeaks). */
const CITY_SPEAKERS = new Set([
  Kind.Citizen, Kind.TaxCollector, Kind.Fireman, Kind.Juggler, Kind.Musician, Kind.Dancer, Kind.SenetPlayer, Kind.Priest,
  Kind.Teacher, Kind.Librarian, Kind.Dentist, Kind.Physician, Kind.Embalmer, Kind.Worker, Kind.BazaarBuyer, Kind.Scribe,
  Kind.WaterCarrier, Kind.Constable, Kind.Magistrate, Kind.Zookeeper,
]);

/** Advisor slots the phrases point to (0 none; the menu flags and buttons of the advisors). */
const Advisor = Object.freeze({
  None: 0, Labor: 1, Military: 2, Navy: 3, Ratings: 5, Trade: 6, Health: 8, Entertainment: 10, Religion: 11, Finance: 12,
  Summary: 13, Monuments: 14,
});
/** Advisor of each subject: health, food, defence, labour need, gods, kingdom, unemployment, entertainment. */
const SUBJECT_ADVISORS = Object.freeze([
  Advisor.Health, Advisor.Summary, Advisor.Military, Advisor.Labor, Advisor.Religion, Advisor.Ratings, Advisor.Labor,
  Advisor.Entertainment,
]);
/** Number of subjects, the phrase of a content city and the one of a subject without a problem. */
const SUBJECTS = 8;
const PHRASE_CONTENT = 9;
const PHRASE_MODEST = 8;
/** Subjects that hide each other: the labour need and the unemployment. */
const SUBJECT_LABOR = 3;
const SUBJECT_UNEMPLOYED = 6;
/** "No phrase yet" of the shared result, and the byte the walker keeps for it. */
const NO_PHRASE = -1;
const BYTE_MASK = 255;
/** Event flags of the invasion walk that silence the kingdom subject. */
const EVENT_FLAG_FOLLOWED = 16;
const EVENT_FLAG_SILENT = 4;
/** Distance in tiles from which a carrier complains about its way. */
const LONG_WAY = 25;
/** Temple upgrade of the oracle; 3 stands for both upgrades. */
const TEMPLE_ORACLE = 2;
const TEMPLE_BOTH = 3;
/** Military counter of the warships (PlayerCountWarships). */
const COUNT_WARSHIPS = 3;
/** Temple groups in god order (BuildingGroupIndex): Osiris, Ra, Ptah, Seth, Bast. */
const TEMPLE_GROUPS = new Map([
  [BuildingType.TempleOsiris, 0], [BuildingType.TempleComplexOsiris, 0], [BuildingType.TempleRa, 1], [BuildingType.TempleComplexRa, 1],
  [BuildingType.TemplePtah, 2], [BuildingType.TempleComplexPtah, 2], [BuildingType.TempleSeth, 3], [BuildingType.TempleComplexSeth, 3],
  [BuildingType.TempleBast, 4], [BuildingType.TempleComplexBast, 4],
]);

/**
 * Integer percentage toward zero. The original divides without a test for zero and stops with a divide fault; here a
 * zero total gives null and the caller leaves the phrase as it is.
 * @param {number} amount part
 * @param {number} total whole
 * @returns {number|null} the percentage, or null for a zero total
 */
function percent(amount, total) {
  return total === 0 ? null : Math.trunc((amount * 100) / total);
}

/**
 * Weight of a value against rising limits: the first limit above the value gives its weight, else 1.
 * @param {number} value measured value
 * @param {Array<[number, number]>} steps limit and weight pairs
 * @returns {number} the weight
 */
function below(value, steps) {
  return steps.find(([limit]) => value < limit)?.[1] ?? 1;
}

/**
 * Weight of a value against falling limits: the first limit below the value gives its weight, else 1.
 * @param {number} value measured value
 * @param {Array<[number, number]>} steps limit and weight pairs
 * @returns {number} the weight
 */
function above(value, steps) {
  return steps.find(([limit]) => value > limit)?.[1] ?? 1;
}

/**
 * Phrase memory of the info window: the weights of the last subject choice (WalkerPhraseBank) and the last phrase shown.
 * @param {Object} state city state
 * @returns {{weights: number[], shown: number}} the memory, created on first use
 */
export function phraseMemory(state) {
  state.walkerPhrases ??= { weights: new Array(SUBJECTS).fill(0), shown: 0 };
  return state.walkerPhrases;
}

/**
 * Weights of the eight subjects a walker of the city may speak of (WalkerPhraseBuildWeights). A running invasion the
 * city can answer leaves the food weight for the defence subject, as the original keeps its last weight.
 * @param {Object} state city state
 * @returns {{total: number, content: boolean}} sum of the weights and whether no subject has a problem
 */
function buildWeights(state) {
  const { city } = state;
  const weights = phraseMemory(state).weights.fill(0);
  let silent = false;
  for (let event = invasionNext(state, null); event; event = invasionNext(state, event)) {
    if ((event.flags & EVENT_FLAG_FOLLOWED) === 0) continue;
    silent = (event.flags & EVENT_FLAG_SILENT) !== 0;
    break;
  }
  const invaded = invasionRunning(state);
  let content = true;
  /** Stores a weight; any weight but 1 means the city has a problem. */
  const put = (index, weight) => {
    weights[index] = weight;
    if (weight !== 1) content = false;
  };
  put(0, below(city.healthRating, [[20, 8], [30, 6], [40, 4]]));
  put(1, below(city.foodMonths, [[1, 6], [2, 4]]));
  if (!invaded) weights[2] = 1;
  else if (legionCount(state) === 0 && city.militaryCounts[COUNT_WARSHIPS] === 0) put(2, 8);
  else weights[2] = weights[1];
  const allocated = city.laborCategories.reduce((sum, row) => sum + row.allocated, 0);
  const demand = city.laborCategories.reduce((sum, row) => sum + row.demand, 0);
  put(SUBJECT_LABOR, demand === 0 ? 1 : above(100 - percent(allocated, demand), [[20, 8], [10, 6], [5, 4]]));
  put(4, below(Math.min(100, ...city.godDisplayedMoods), [[21, 6], [31, 4]]));
  if (!silent) put(5, below(city.kingdomRating, [[1, 8], [20, 6], [40, 4]]));
  put(SUBJECT_UNEMPLOYED, city.population === 0 ? 1 : above(percent(city.laborFreeWorkers, city.population), [[17, 8], [10, 6], [5, 4]]));
  put(7, below(city.averageEntertainment, [[1, 6], [20, 4]]));
  if (weights[SUBJECT_LABOR] === 1 && weights[SUBJECT_UNEMPLOYED] >= 1) weights[SUBJECT_LABOR] = 0;
  else if (weights[SUBJECT_LABOR] > 1 && weights[SUBJECT_UNEMPLOYED] === 1) weights[SUBJECT_UNEMPLOYED] = 0;
  return { total: weights.reduce((sum, weight) => sum + weight, 0), content };
}

/**
 * Subject a walker of the city speaks of (WalkerPhraseChooseCategory): drawn by the weights with the random number of the
 * last tick, masked (not divided) by the percentage sum.
 * @param {Object} state city state with rng
 * @returns {number} the subject, 8 for a subject without a problem and 9 for a content city
 */
function chooseSubject(state) {
  const { total, content } = buildWeights(state);
  const { weights } = phraseMemory(state);
  const shares = weights.map((weight) => percent(weight, total) ?? 0);
  if (content) return PHRASE_CONTENT;
  const selector = (state.rng?.values?.random1_7Bit ?? 0) & shares.reduce((sum, share) => sum + share, 0);
  let reached = 0;
  let index = shares.findIndex((share) => selector <= (reached += share));
  if (index === -1) index = SUBJECTS - 1;
  return weights[index] === 1 ? PHRASE_MODEST : index;
}

/**
 * Whether a floodplain farm waits without a laborer while the fields can be worked (WalkerPhraseProcessingBlocked).
 * @param {Object} state city state
 * @returns {boolean} true when such a farm of a resource that is not stopped exists
 */
function farmWithoutLaborer(state) {
  const flood = state.flood?.state;
  if (flood === FloodState.Imminent || flood === FloodState.Rising || flood === FloodState.Crest) return false;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const farm = state.buildings[id];
    if (farm?.state !== BuildingState.InUse || !isFarmType(farm.buildingType) || !onFloodplain(state, id) || farm.farmLaborerId) continue;
    if ((state.city.resourcePermissions?.[farm.resourceId] ?? 0) === 0) return true;
  }
  return false;
}

/**
 * Advances the phrase counter of a walker (CycleCounter): at the limit it starts again at `reset`.
 * @param {Object} walker walker record
 * @param {number} limit first value that starts again
 * @param {number} [reset] value to start again at
 * @returns {number} the counter
 */
function cycle(walker, limit, reset = 0) {
  const next = ((walker.phraseCounter ?? 0) + 1) & BYTE_MASK;
  walker.phraseCounter = next >= limit ? reset : next;
  return walker.phraseCounter;
}

/**
 * Tiles between the source and the destination of a carrier (TargetDistance).
 * @param {Object} walker walker record
 * @returns {number} the larger of the column and row distance
 */
function wayLength(walker) {
  return Math.max(Math.abs(walker.destinationX - walker.sourceX), Math.abs(walker.destinationY - walker.sourceY));
}

/**
 * What a trade ship does at its dock (TradeShipDockActivity): 1 when a docker of the dock still unloads or sets out, 2
 * when one loads or returns, 0 when none works. The states are the ship action numbers the original compares.
 * @param {Object} state city state
 * @param {Object} ship trade ship
 * @returns {number} 0, 1 or 2
 */
function dockActivity(state, ship) {
  const dock = state.buildings[ship.entertainmentBuildingId];
  if (dock?.state !== BuildingState.InUse || (dock.buildingType !== BuildingType.Dock && dock.buildingType !== BuildingType.DockUp)) return 1;
  for (const id of dock.dockWalkerIds ?? []) {
    const docker = id ? state.walkers[id] : null;
    if (docker?.state !== WALKER_ALIVE) continue;
    if ([9, 11, 14, 15].includes(docker.actionState)) return 1;
    if ([10, 12, 13, 16].includes(docker.actionState)) return 2;
  }
  return 0;
}

/** State of a living walker (WalkerStateAlive). */
const WALKER_ALIVE = 1;

/**
 * Whether a trader leaves without any trade (its trader record counts no goods bought and none sold).
 * @param {Object} state city state with traderRecords
 * @param {Object} walker caravan or trade ship
 * @returns {boolean} true when nothing was traded
 */
function tradedNothing(state, walker) {
  const record = state.traderTable?.records?.[walker.traderRecordId];
  return !record?.soldCount && !record?.boughtCount;
}

/**
 * Phrase of a priest by the god of its temple, or null when it speaks of the city.
 * @param {Object} state city state
 * @param {Object} walker priest
 * @param {boolean} invaded whether an invasion is running
 * @returns {[number, number]|null} phrase and advisor
 */
function priestPhrase(state, walker, invaded) {
  const { city } = state;
  const temple = state.buildings[walker.buildingId];
  switch (TEMPLE_GROUPS.get(temple?.buildingType)) {
    case 0: return (state.flood?.settings?.quality ?? 0) >= 60 || !state.flood?.hasFloodplain ? null : [11, Advisor.Summary];
    case 1: return city.kingdomRating >= 20 ? null : [11, Advisor.Ratings];
    case 2: return city.laborUnfilled <= 10 ? null : [11, Advisor.Labor];
    case 3: return invaded ? [11, Advisor.Military] : null;
    case 4:
      if (temple.templeUpgrade === TEMPLE_BOTH || temple.templeUpgrade === TEMPLE_ORACLE) return [13, Advisor.Health];
      if (city.happiness < 60) return [11, Advisor.Summary];
      return city.averageEntertainment >= 60 ? null : [12, Advisor.Entertainment];
    default: return null;
  }
}

/**
 * Phrase of a trade caravan or its donkeys: what its city buys and sells here, or a remark that changes on every look.
 * @param {Object} state city state
 * @param {Object} walker caravan walker
 * @returns {[number, number]} phrase and advisor
 */
function caravanPhrase(state, walker) {
  const remark = cycle(walker, 3, 1) + 1;
  if (walker.actionState === Action.CaravanLeaving && tradedNothing(state, walker)) return [0, Advisor.Trade];
  if (walker.actionState === Action.CaravanTrading) {
    if (yardCanExportToTrader(state, walker, walker.entertainmentBuildingId, walker.tradeCityId)) return [4, Advisor.Trade];
    if (yardCanImportFromTrader(state, walker, walker.entertainmentBuildingId, walker.tradeCityId)) return [3, Advisor.Trade];
  }
  return [remark, Advisor.Trade];
}

/**
 * Phrase of a policeman: fighting a criminal or protester, another fight, or the crime it saw on its round.
 * @param {Object} state city state
 * @param {Object} walker constable
 * @returns {[number, number]} phrase and advisor
 */
function constablePhrase(state, walker) {
  const counter = cycle(walker, 4);
  if (walker.actionState === Action.Fighting) {
    const target = state.walkers[walker.targetWalkerId]?.type;
    const attacker = state.walkers[walker.targetedByWalkerId]?.type;
    const chased = [target, attacker].some((type) => type === Kind.Criminal || type === Kind.Protester);
    return chased ? [13, Advisor.Summary] : [counter + 14, Advisor.None];
  }
  /* The risk is a byte, so the original's limit of 500 is never reached. */
  if (walker.serviceMetric >= 500) return [12, Advisor.Summary];
  return walker.serviceMetric < 100 ? [10, Advisor.None] : [11, Advisor.Summary];
}

/**
 * Phrase of a walker of a kind (the cases of WalkerPhraseUpdate).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {[number, number]|null|undefined} phrase and advisor, null when the walker speaks of the city, undefined
 *   when its kind has no phrases
 */
function ownPhrase(state, walker) {
  const { city } = state;
  const action = walker.actionState;
  const metric = walker.serviceMetric ?? 0;
  switch (walker.type) {
    case Kind.Immigrant: return [cycle(walker, 3), Advisor.None];
    case Kind.Emigrant:
      switch (city.sentimentLowMoodCause) {
        case 1: return [1, Advisor.Labor];
        case 2: return [0, Advisor.Labor];
        case 3: return [2, Advisor.Finance];
        default: return [3, Advisor.Labor];
      }
    case Kind.Homeless: return [cycle(walker, 2), Advisor.Summary];
    case Kind.Criminal: return [cycle(walker, 4), Advisor.Summary];
    case Kind.TombRobber: return [cycle(walker, 2), Advisor.Monuments];
    case Kind.PlaguedCitizen: return [0, Advisor.Health];
    case Kind.Hunter: return [action === Action.HunterReturning ? 1 : 0, Advisor.None];
    case Kind.FishingBoat: return FISHING_PHRASES[action] === undefined ? null : [FISHING_PHRASES[action], Advisor.None];
    case Kind.Laborer:
      if (farmWithoutLaborer(state)) return [11, Advisor.None];
      return LABORER_HAULING.has(action) ? [12, Advisor.Monuments] : null;
    case Kind.SledPuller: return [12, Advisor.Monuments];
    case Kind.Citizen:
      if (city.unemploymentRate > 5) return [10, Advisor.None];
      return city.laborUnfilled > 5 ? [11, Advisor.None] : null;
    case Kind.Lumberjack: case Kind.ReedGatherer: return [action === Action.LumberjackReturning ? 1 : 0, Advisor.Trade];
    case Kind.Bricklayer: return [action !== Action.BricklayerGoing ? 1 : 0, Advisor.Monuments];
    case Kind.Carpenter: case Kind.StoneMason: case Kind.TombArtisan: return [action !== Action.CarpenterGoing ? 1 : 0, Advisor.Monuments];
    case Kind.BazaarBuyer:
      if (action === Action.BuyerToSource) return [10, Advisor.Trade];
      return action === Action.BuyerReturning ? [11, Advisor.Trade] : null;
    case Kind.BazaarTrader: return [action !== Action.ServiceReturning ? 1 : 0, Advisor.Trade];
    case Kind.DeliveryBoy: return [cycle(walker, 3), Advisor.Trade];
    case Kind.DeliveryMan:
      if (action === Action.CartWaiting && metric === 2) return [0, Advisor.Labor];
      if (action === Action.CartWaiting && metric === 1) return [1, Advisor.None];
      return action >= Action.CartToYard && action <= Action.CartToWorkshop && wayLength(walker) >= LONG_WAY ? [2, Advisor.None] : null;
    case Kind.Warehouseman:
      if (action === Action.YardIdle && metric === 2) return [1, Advisor.None];
      return action === Action.YardDeliver && wayLength(walker) >= LONG_WAY ? [2, Advisor.None] : null;
    case Kind.Docker:
      if (action !== Action.DockerToImportYard && action !== Action.DockerToExportYard) return null;
      return [wayLength(walker) >= LONG_WAY ? 2 : NO_PHRASE, Advisor.Trade];
    case Kind.TradeShip:
      if (action === Action.ShipLeaving) return [tradedNothing(state, walker) ? 2 : 4, Advisor.Trade];
      if (action === Action.ShipDocked) return [[2, 1, 0][dockActivity(state, walker)], Advisor.Trade];
      return [3, Advisor.Trade];
    case Kind.TradeCaravan: case Kind.CaravanDonkey: return caravanPhrase(state, walker);
    case Kind.FestivalPriest: return [10, Advisor.Religion];
    case Kind.Priest: return priestPhrase(state, walker, invasionRunning(state));
    case Kind.Physician: return city.healthRating >= 40 ? null : [10, Advisor.Health];
    case Kind.Embalmer: return city.healthRating >= 30 ? null : [10, Advisor.Health];
    /* The seen need is a byte: the original's limits of 800, 600 and 500 are never reached. */
    case Kind.Herbalist: return [metric > 800 ? 2 : 1, Advisor.Health];
    case Kind.Fireman: {
      const counter = cycle(walker, 13);
      return action === Action.Dousing ? [counter, Advisor.None] : null;
    }
    case Kind.Architect: return [metric >= 600 ? 11 : 10, Advisor.None];
    case Kind.Constable: return constablePhrase(state, walker);
    case Kind.TaxCollector: {
      const taxed = city.taxPopulationCollected[0] + city.taxPopulationCollected[1];
      const share = percent(taxed, taxed + city.taxPopulationUncollected[0] + city.taxPopulationUncollected[1]);
      if (share === null) return [0, Advisor.None];
      if (share < 50) return [10, Advisor.Finance];
      if (metric >= 7) return [11, Advisor.Finance];
      return metric >= 1 ? [12, Advisor.Finance] : null;
    }
    case Kind.Magistrate:
      if (city.reservedWaitFlag !== 0) return [11, Advisor.None];
      if (metric >= 500) return [14, Advisor.Summary];
      return metric >= 100 ? [13, Advisor.Summary] : [12, Advisor.None];
    case Kind.Warship:
      if (city.enemiesInCity !== 0 && action === Action.WarshipHunting) return [0, Advisor.Navy];
      if (city.enemiesInCity !== 0 && action === Action.WarshipEvading) return [1, Advisor.Navy];
      if (city.boatsOut !== 0 && action !== Action.WarshipHunting && action !== Action.WarshipEvading) return [2, Advisor.Navy];
      return [invasionRunning(state) ? 3 : 4, Advisor.Navy];
    case Kind.Transport:
      if (city.enemiesInCity !== 0 && action === Action.TransportEvading) return [0, Advisor.Navy];
      if (city.boatsOut !== 0) return [1, Advisor.Navy];
      return [invasionRunning(state) ? 2 : 3, Advisor.Navy];
    case Kind.Sentry:
      if (city.enemiesInCity === 0) return [0, Advisor.Military];
      if (invasionRunning(state)) return [1, Advisor.Military];
      if (city.enemiesInCity <= 10) return [2, Advisor.Military];
      return city.enemiesInCity <= 30 ? [3, Advisor.Military] : null;
    case Kind.Juggler: case Kind.Musician: case Kind.Dancer: case Kind.SenetPlayer: case Kind.Teacher: case Kind.Librarian:
    case Kind.Dentist: case Kind.Scribe: case Kind.WaterCarrier: case Kind.Zookeeper: return null;
    default: return undefined;
  }
}

/**
 * Chooses the phrase and the advisor of a walker the info window lists (WalkerPhraseUpdate).
 * @param {Object} state city state
 * @param {Object} walker walker record; its phraseId, phraseGroup and phraseCounter are written
 * @returns {void}
 */
export function updateWalkerPhrase(state, walker) {
  const own = ownPhrase(state, walker);
  let [phrase, advisor] = own ?? [NO_PHRASE, Advisor.None];
  if (own === null && CITY_SPEAKERS.has(walker.type)) {
    phrase = chooseSubject(state);
    advisor = SUBJECT_ADVISORS[phrase] ?? Advisor.Summary;
  }
  walker.phraseId = phrase & BYTE_MASK;
  walker.phraseGroup = advisor;
  phraseMemory(state).shown = phrase;
}

/**
 * Whether the window offers another phrase of a walker (PhraseButton): the walker speaks of the city and a subject other
 * than the one shown still has a weight above 1.
 * @param {Object} state city state
 * @param {Object} walker the walker shown
 * @returns {boolean} true when the button is drawn
 */
export function hasOtherPhrase(state, walker) {
  const { weights, shown } = phraseMemory(state);
  return CITY_SPEAKERS.has(walker.type) && weights.some((weight, index) => index !== shown && weight > 1);
}

/**
 * Gives a walker its next phrase (BuildingInfoActionsNextPhrase). The original compares the weight of a subject with the
 * index of the best one so far, not with its weight; the order of the phrases follows from that.
 * @param {Object} state city state
 * @param {Object} walker the walker shown
 * @returns {void}
 */
export function nextWalkerPhrase(state, walker) {
  const memory = phraseMemory(state);
  const { weights } = memory;
  if (walker.phraseId === PHRASE_CONTENT) return;
  if (walker.phraseId < SUBJECTS) weights[walker.phraseId] = 0;
  let candidate = 0;
  for (let index = 0; index < SUBJECTS; index += 1) if (weights[index] > candidate) candidate = index;
  if (weights[candidate] <= 1) return;
  weights[candidate] = 0;
  walker.phraseId = candidate;
  memory.shown = candidate;
  walker.phraseGroup = SUBJECT_ADVISORS[candidate];
}
