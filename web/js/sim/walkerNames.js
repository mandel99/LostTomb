/**
 * Walker name counters (WalkerNameSet, game/walker/RecordQueries.c) and the created-walker sequence (WalkerCreate, game/walker/Create.c).
 * The 41 name counters are the saved chunks of SavedSceneNameCounter (game/scenario/SavedSceneStorage.c, NameChunk): slot 40 down to 20 are
 * the citizen to fireman chunks, slot 19 down to 4 the architect to bedouin chunks, slot 3 down to 0 the four extra enemy chunks.
 * The new-game setup draws every counter from the C runtime rand (ScenarioWalkerNameInit, game/scenario/ScenarioNewGameSetup.c).
 * A loaded game repairs the name groups of its walkers (SavedWalkerNamesRepair, game/scenario/SavedWalkerNames.c).
 */
import { BuildingType, buildingGroupIndex } from "./buildMenu.js";
import { crtRandomNext } from "./random.js";

/** Name counters of a saved game. */
export const WALKER_NAME_COUNTER_COUNT = 41;

/** Saved chunk of each counter slot, slot 0 first (NameChunk). */
export const WALKER_NAME_CHUNKS = Object.freeze([
  "fourthEnemyExtraNames", "thirdEnemyExtraNames", "secondEnemyExtraNames", "firstEnemyExtraNames",
  "bedouinNames", "enemyShipNames", "enemyType3Names", "enemyType1Names", "enemyType2Names", "enemyType0Names", "enemyType4Names",
  "enemyType5Names", "enemyType6Names", "enemyType7Names", "towerSentryNames", "ferryBoatNames", "magistrateNames", "taxCollectorNames",
  "constableNames", "architectNames",
  "firemanNames", "embalmerNames", "healthWorkerNames", "teacherNames", "bastPriestNames", "sethPriestNames", "ptahPriestNames",
  "raPriestNames", "osirisPriestNames", "dancerNames", "musicianNames", "entertainerNames", "tradeCaravanNames", "tradeShipNames",
  "deliveryBoyNames", "marketNames", "hunterNames", "patricianNames", "laborerNames", "homelessNames", "citizenNames",
]);

/** Name groups of WalkerNameSet (WalkerTextNameGroup). */
const NameGroup = Object.freeze({
  citizen: 254, homeless: 255, laborer: 256, patrician: 257, hunter: 258, market: 259, deliveryBoy: 260, tradeShip: 261,
  tradeCaravan: 262, entertainer: 263, musician: 264, dancer: 265, teacher: 271, healthWorker: 272, embalmer: 273, fireman: 274,
  architect: 275, constable: 276, taxCollector: 277, magistrate: 278, ferryBoat: 279, towerSentry: 280, enemyType7: 281,
  enemyType6: 282, enemyType5: 283, enemyType4: 284, enemyType0: 285, enemyType2: 286, enemyType1: 287, enemyType3: 288,
  enemyShip: 289, bedouin: 290, enemyExtraFirst: 300, enemyExtraLast: 303,
});
/** Counter slot of a group: slot 294 minus the group, or 303 minus the group for the extra enemy groups. */
const GROUP_SLOT_BASE = 294;
/** Value stored in nameId and nameGroup when the enemy type of the formation is out of range. */
const NAME_NONE = -1;
/** Value stored in nameGroup for a walker type without a name group. */
const NAME_GROUP_UNNAMED = -2;
/** Enemy types with a name group: eight types, then the four extra groups. */
const ENEMY_GROUPS = Object.freeze([
  NameGroup.enemyType0, NameGroup.enemyType1, NameGroup.enemyType2, NameGroup.enemyType3, NameGroup.enemyType4, NameGroup.enemyType5,
  NameGroup.enemyType6, NameGroup.enemyType7, 300, 301, 302, 303,
]);
/** Enemy type whose name list holds one more name. */
const ENEMY_TYPE_LONG_NAMES = 3;
/** Names of an enemy group (16, or 17 for the long list). */
const ENEMY_NAME_COUNT = 16;
const ENEMY_NAME_COUNT_LONG = 17;

/** Walker types that take no name (WalkerNameSet returns at once). */
const UNNAMED_TYPES = new Set([6, 14, 63, 65, 72, 95, 97]);
/** Name group and name count of each named walker type (WalkerNameSet). */
const NAMED_TYPES = new Map();
for (const type of [1, 2, 4, 5, 9, 35, 38, 54, 55, 56, 75, 79, 80, 81, 85, 87, 90, 96, 98, 108]) NAMED_TYPES.set(type, [NameGroup.citizen, 128]);
for (const [types, group, count] of [
  [[3], NameGroup.homeless, 32], [[7], NameGroup.taxCollector, 16], [[8], NameGroup.architect, 16], [[10], NameGroup.fireman, 16],
  [[15, 18, 105], NameGroup.entertainer, 32], [[16], NameGroup.musician, 32], [[17], NameGroup.dancer, 16],
  [[19, 21], NameGroup.tradeCaravan, 16], [[20], NameGroup.tradeShip, 16], [[22, 23], NameGroup.laborer, 16],
  [[26, 39], NameGroup.market, 32], [[29, 30], NameGroup.teacher, 32], [[31, 32, 33], NameGroup.healthWorker, 32],
  [[34], NameGroup.embalmer, 16], [[40], NameGroup.patrician, 32], [[42], NameGroup.towerSentry, 32], [[66], NameGroup.deliveryBoy, 16],
  [[73], NameGroup.hunter, 16], [[76], NameGroup.ferryBoat, 16], [[88], NameGroup.constable, 16], [[89], NameGroup.magistrate, 16],
  [[92, 93, 100, 101], NameGroup.enemyShip, 16], [[99], NameGroup.bedouin, 16],
]) for (const type of types) NAMED_TYPES.set(type, [group, count]);
/** Walker types of the enemy soldiers, named by the enemy type of their formation (EnemyArcher, EnemyInfantry, EnemyChariot). */
const ENEMY_SOLDIER_TYPES = new Set([43, 44, 45]);

/**
 * Decodes the name counters of a saved game (counter slot 0 first).
 * @param {{sections: Object<string, {data: Uint8Array}>}} parsed parsed saved game
 * @returns {number[]} the 41 counters, zero for a chunk the file lacks
 */
export function loadWalkerNames(parsed) {
  return WALKER_NAME_CHUNKS.map((name) => {
    const data = parsed?.sections?.[name]?.data;
    return data && data.length >= 4 ? new DataView(data.buffer, data.byteOffset, data.byteLength).getInt32(0, true) : 0;
  });
}

/**
 * Draws the name counters of a new game (ScenarioWalkerNameInit): slot 40 first, each the low four bits of the next C runtime rand.
 * @param {{seed: number}} crtRandom C runtime rand state
 * @returns {number[]} the 41 counters, slot 0 first
 */
export function drawWalkerNames(crtRandom) {
  const names = new Array(WALKER_NAME_COUNTER_COUNT).fill(0);
  for (let index = 0; index < WALKER_NAME_COUNTER_COUNT; index += 1) {
    names[WALKER_NAME_COUNTER_COUNT - 1 - index] = crtRandomNext(crtRandom) & 15;
  }
  return names;
}

/**
 * Takes the next name of a group (WalkerAssignName): the counter is the name id and wraps at the group's name count.
 * @param {Object} walker walker record, gets nameId and nameGroup
 * @param {number[]} counters name counters by slot
 * @param {number} group name group
 * @param {number} count names of the group
 * @returns {void}
 */
function assignName(walker, counters, group, count) {
  const slot = group >= NameGroup.enemyExtraFirst ? NameGroup.enemyExtraLast - group : GROUP_SLOT_BASE - group;
  walker.nameId = counters[slot] | 0;
  walker.nameGroup = group;
  counters[slot] += 1;
  if (counters[slot] >= count) counters[slot] = 0;
}

/**
 * Gives a new walker its name (WalkerNameSet).
 * @param {Object} walker walker record with its type and, for an enemy soldier, the formation index
 * @param {number[]} counters name counters by slot (updated in place)
 * @param {Array<{enemyType: number}|undefined>} formations formation records
 * @returns {void}
 */
export function setWalkerName(walker, counters, formations) {
  if (UNNAMED_TYPES.has(walker.type)) return;
  const named = NAMED_TYPES.get(walker.type);
  if (named) {
    assignName(walker, counters, named[0], named[1]);
  } else if (ENEMY_SOLDIER_TYPES.has(walker.type)) {
    const enemyType = formations?.[walker.formationIndex]?.enemyType ?? 0;
    if (enemyType < 0 || enemyType >= ENEMY_GROUPS.length) {
      walker.nameId = NAME_NONE;
      walker.nameGroup = NAME_NONE;
    } else {
      assignName(walker, counters, ENEMY_GROUPS[enemyType], enemyType === ENEMY_TYPE_LONG_NAMES ? ENEMY_NAME_COUNT_LONG : ENEMY_NAME_COUNT);
    }
  } else {
    walker.nameGroup = NAME_GROUP_UNNAMED;
  }
}

/** Walker types the repair treats apart (Priest, TombRobber and FestivalPriest); a tomb robber counts as a laborer name. */
const PRIEST = 27;
const TOMB_ROBBER = 24;
const FESTIVAL_PRIEST = 91;
/** First name group of the priests, one per god, and the names of each. */
const PRIEST_GROUP_FIRST = 266;
const SHORT_NAME_COUNT = 16;
/** Walker type whose walker a festival priest stands for, by the type of its building; any other building gives a scribe. */
const FESTIVAL_SCRIBE = 40;
const FESTIVAL_WALKERS = new Map();
for (const [replacement, names] of [
  [16, ["Bandstand", "Conservatory"]],
  [15, ["Booth", "SenetHouse", "JugglerSchool", "Zoo"]],
  [17, ["Pavilion", "DanceSchool"]],
  [29, ["ScribalSchool", "Library"]],
  [PRIEST, ["TempleOsiris", "TempleRa", "TemplePtah", "TempleSeth", "TempleBast", "TempleComplexOsiris", "TempleComplexRa",
    "TempleComplexPtah", "TempleComplexSeth", "TempleComplexBast", "TempleGod5", "TempleComplexGod5"]],
]) for (const name of names) FESTIVAL_WALKERS.set(BuildingType[name], replacement);

/**
 * Finds the name group of a walker type and the names of the group, for the repair.
 * @param {Object} state city state with buildings and formations
 * @param {Object} walker walker record
 * @param {number} type walker type whose names apply
 * @returns {[number, number] | null} name group and name count, or null for a priest without a temple, who stays as he is
 */
function repairedGroup(state, walker, type) {
  if (type === PRIEST) {
    const god = buildingGroupIndex(state.buildings[walker.buildingId]);
    return god < 0 ? null : [PRIEST_GROUP_FIRST + god, SHORT_NAME_COUNT];
  }
  if (ENEMY_SOLDIER_TYPES.has(type)) {
    const enemyType = state.formations?.[walker.formationIndex]?.enemyType ?? 0;
    if (enemyType >= ENEMY_GROUPS.length) return [NAME_NONE, 0];
    return [ENEMY_GROUPS[enemyType], enemyType === ENEMY_TYPE_LONG_NAMES ? ENEMY_NAME_COUNT_LONG : ENEMY_NAME_COUNT];
  }
  if (type === TOMB_ROBBER) return [NameGroup.laborer, SHORT_NAME_COUNT];
  return NAMED_TYPES.get(type) ?? [NAME_GROUP_UNNAMED, 0];
}

/**
 * Repairs the names of a loaded game (SavedWalkerNamesRepair): every walker record gets the name group of its type again, a
 * festival priest the walker type he stands for, and a counter past the names of its group restarts.
 * @param {{walkers: Array<Object>, buildings: Array<Object>, formations?: Array<Object>, walkerNames?: number[]}} state city state
 * @returns {void}
 */
export function repairWalkerNames(state) {
  const counters = state.walkerNames;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const walker = state.walkers[id];
    if (!walker) continue;
    let { type } = walker;
    if (type === FESTIVAL_PRIEST) {
      type = FESTIVAL_WALKERS.get(state.buildings[walker.buildingId]?.buildingType) ?? FESTIVAL_SCRIBE;
      walker.resourceId = type;
    }
    const found = repairedGroup(state, walker, type);
    if (!found) continue;
    const [group, count] = found;
    walker.nameGroup = group;
    if (group === NAME_GROUP_UNNAMED) {
      walker.nameId = NAME_NONE;
    } else if (group >= 0 && counters) {
      const slot = group >= NameGroup.enemyExtraFirst ? NameGroup.enemyExtraLast - group : GROUP_SLOT_BASE - group;
      if (counters[slot] >= count) counters[slot] = 0;
    }
  }
}
