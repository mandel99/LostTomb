/**
 * Criminals and the walkers that catch them: the thief (criminal) lurks, goes to a building and steals; the tomb
 * robber does the same at the royal tombs and monuments; the constable and the magistrate patrol from their post and
 * return to it. WALKER_UPDATES maps the walker type id to its update.
 *
 * Original owners: game/walker/CriminalLive.c (WalkerThiefActionLive, ThiefRob, WalkerTombRobberActionLive,
 * TombRobberRob, TombRobberEntry), game/walker/LawWalkersLive.c (WalkerConstableActionLive,
 * WalkerMagistrateActionLive, LocalLawWalkerAction), game/platform/WindowsSimulation.c (image groups).
 *
 * The thief picks the closest building with money (CriminalFindTarget), walks there on the roads at twice its speed and
 * steals a share of the personal savings or of the building's money (ThiefRob). The tomb robber picks the closest
 * monument or royal tomb (WalkerRobberTargetLive), walks to its entry and robs it (TombRobberRob): a finished tomb costs
 * kingdom rating, a site also loses one load of its most valuable burial goods (MonumentConsumeMostValuableResource).
 *
 * The constable looks for enemies and dangerous animals near it while the city has a law breach or an enemy army
 * (ConstableTryEngageEnemy) and chases the one it finds until the target is lost.
 *
 * A fighting constable asks for the police attack sound (walker sound 10, slot 2) in its action step and again when its
 * image is set, as the native code does. Not ported: the text selection of the robber target search (TextSelect of text
 * 307, which has no other effect).
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { WalkerDirection, roamTick } from "../walkers.js";
import { buildingOf } from "../storage.js";
import { setDead, setImage, imageFacing, rawImageFacing, moveWalker, advanceAnimation, findRoadWithin } from "./common.js";
import { meleeTick, corpseWaitTick } from "../military/combat.js";
import { routeToClosest } from "../warehousemanDeliveries.js";
import { createLandRouting, routeFindLandFallbackIndex } from "../vegetationGrowth.js";
import { postCityWarning } from "../cityWarnings.js";
import { changeKingdomRating } from "../debtSteps.js";
import { stepMoneyValues } from "../cityPhases.js";
import { adjustByPercentage } from "../percentage.js";
import { royalTombAccessTile } from "../buildingAccess.js";
import { PYRAMID_ENTRY_ENTRIES, MASTABA_ENTRY_ENTRIES } from "../pyramidEntranceTables.js";
import { burialDelivered, setBurialDelivered } from "../burialGoods.js";
import { tombGoodsComplete } from "../royalTombWorkers.js";
import { royalTombUpdateMap } from "../royalTombImages.js";
import { MIGRANT_CORPSE_OFFSETS, walkerImageFacing } from "../walkerImages.js";
import { setCrossCountry } from "../military/projectiles.js";
import { advanceCrossCountry } from "../pyramidLevelling.js";
import { patrolSetTarget } from "../walkerSpawn.js";
import { citizenRouteEnterable } from "../routingGrids.js";
import { countRouteSearch } from "../routeStatistics.js";
import { requestWalkerSound } from "../walkerSoundRequests.js";

/** Walker type ids of the thieves and the law walkers (game/walker/WalkerTypeIds.h). */
export const CrimeType = Object.freeze({ criminal: 23, tombRobber: 24, constable: 88, magistrate: 89 });

/** Criminal action states (game/walker/WalkerActionIds.h CriminalAction; tomb robber uses the same states). */
export const CriminalAction = Object.freeze({ lurking: 8, goingToTarget: 9, unseenTheft: 10 });
/** Law walker action states (game/walker/WalkerActionIds.h LawWalkerAction). */
export const LawWalkerAction = Object.freeze({
  created: 8,
  enterExit: 9,
  roaming: 10,
  returning: 11,
  chasing: 14,
});

/** Motion states (WalkerMotionIds.h dying 4, fighting 5). */
const DYING = 4;
const FIGHTING = 5;
/** Walker sound and slot of a fighting constable (native playSound 10, 2: police_atk). */
const CONSTABLE_FIGHT_SOUND = 10;
const CONSTABLE_FIGHT_SLOT = 2;

/** Frames of the thief walk (ThiefFrames) and the lurk and theft ticks (LurkTicks, UnseenTheftTicks). */
const THIEF_FRAMES = 12;
const LURK_TICKS = 40;
const UNSEEN_THEFT_TICKS = 10;
/** Share in percent of a building's money a thief steals per difficulty level (ThiefStealPercent). */
const THIEF_STEAL_PERCENT = Object.freeze([3, 6, 9, 12, 15]);
/** Kingdom penalty of a robbed tomb per difficulty level (TombRobberKingdomPenalty). */
const TOMB_PENALTY = Object.freeze([-2, -4, -6, -8, -10]);
/** Ticks of the random lurk before a target (RandomGenerator % 10 in the default case). */
const LURK_SPAN = 10;
/** Maximum roam length of a law walker in tiles (LawWalkersLive.c MaxRoam). */
const LAW_MAX_ROAM = 640;
/** Frames of the law walker walk (LawFrames) and the road radius of the home (HomeRoadRadius). */
const LAW_FRAMES = 12;
const HOME_ROAD_RADIUS = 2;
/** Building types of the royal tombs and monuments (BuildingTypeIds.h, the tomb robber's targets). */
const TOMB_TYPES = Object.freeze([BuildingType.Pyramid, BuildingType.Mausoleum, BuildingType.SmallRoyalTomb,
  BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb]);
/** Royal tomb kinds of the access tile rules by building type (RoyalTombGetAccessTile per size). */
const ROYAL_TOMB_KINDS = Object.freeze({
  [BuildingType.SmallRoyalTomb]: "small", [BuildingType.MediumRoyalTomb]: "medium",
  [BuildingType.LargeRoyalTomb]: "large", [BuildingType.GrandRoyalTomb]: "grand",
});
/** Buildings that keep treasury funds (BuildingStoresTreasuryFunds). */
const TREASURY_TYPES = new Set([
  BuildingType.VillagePalace, BuildingType.TownPalace, BuildingType.TaxCollector, BuildingType.TaxCollectorUp,
  BuildingType.Courthouse, BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace,
]);
/** Warnings of the thefts and robberies (WarningIds.h, CriminalLive.c). */
const Warning = Object.freeze({
  savingsTheft: 103, storehouseTheft: 102, palaceTheft: 197, treasuryTheft: 198, unseenTheft: 203,
  tombRobbed: 251, mausoleumRobbed: 252, monumentSiteRobbed: 253, robberCaught: 254,
});
/** Amount an unseen theft counts as stolen (UnseenTheftAmount). */
const UNSEEN_THEFT_AMOUNT = 100;
/** Serial number of a finished monument (MonumentFinished). */
const MONUMENT_FINISHED = -1;
/** Terrain usage of the thief (TerrainUsageRoads) and of the tomb robber (TerrainUsagePreferRoads). */
const THIEF_TERRAIN_USAGE = 1;
const ROBBER_TERRAIN_USAGE = 3;
/** Building slots the thief target search walks (ids 1 to 3999). */
const THIEF_SEARCH_END = 4000;
/** Width of the map grid in tiles. */
const GRID_WIDTH = 228;
/** Pyramid style of the mastabas (pyramid style 5). */
const MASTABA_STYLE = 5;
/** Burial goods a robber can take (eligible resources of WalkerRobberTargetLive and MonumentConsumeMostValuableResource). */
const ROBBABLE_RESOURCES = Object.freeze([1, 8, 10, 13, 15, 17, 18, 19, 20, 23, 24, 25, 26, 28, 30]);

/** Image groups of the criminals and the law walkers (WindowsSimulation.c and ImageGroups.h). */
export const CRIME_IMAGES = Object.freeze({
  thief: { walk: 71, corpse: 72 },
  tombRobber: { walk: 687, corpse: 688 },
  constable: { walk: 59, corpse: 60, attack: 61 },
  magistrate: { walk: 251, corpse: 252 },
});

/**
 * The current player's city record.
 * @param {Object} state city state with city
 * @returns {Object} the city record (an empty one without a city)
 */
function cityOf(state) {
  return state.city ?? (state.city = {});
}

/**
 * Grid index of a map tile (native gridOrigin + x + y * 228).
 * @param {Object} state city state with the optional mapOrigin
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {number} the grid index
 */
function tileOf(state, x, y) {
  return (state.mapOrigin ?? 0) + y * GRID_WIDTH + x;
}

/**
 * Finds the closest building a thief can rob (native CriminalFindTarget): a mansion when the city has personal savings, a
 * treasury building when it has treasury, any of them only with a positive money value; the road search picks the
 * first one it reaches.
 * @param {Object} state city state with buildings, city and grids
 * @param {Object} walker thief walker record
 * @returns {number} the target building id, or 0
 */
function findThiefTarget(state, walker) {
  const city = cityOf(state);
  const mansion = (city.personalSavings | 0) > 0;
  const treasury = (city.treasury | 0) > 0;
  if (!mansion && !treasury) return 0;
  const ids = [];
  const tiles = [];
  const end = Math.min(THIEF_SEARCH_END, state.buildings.length);
  for (let id = 1; id < end; id += 1) {
    const b = state.buildings[id];
    if (!b || !b.state) continue;
    const isMansion = b.buildingType >= BuildingType.PersonalMansion && b.buildingType <= BuildingType.DynastyMansion;
    const isTreasury = TREASURY_TYPES.has(b.buildingType);
    if (!isMansion && !isTreasury) continue;
    if (isMansion && !mansion) continue;
    if (isTreasury && !treasury) continue;
    if ((b.moneyValue | 0) <= 0) continue;
    ids.push(id);
    tiles.push(tileOf(state, b.roadAccessX, b.roadAccessY));
  }
  if (ids.length === 0) return 0;
  const chosen = routeToClosest(state, walker, tiles);
  return chosen > 0 ? ids[chosen - 1] : 0;
}

/**
 * Entry tile of a pyramid for the robber (native PyramidEntryRoadCoordinates): the road access of the entry part of the
 * root's size variant.
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {number} id pyramid part id
 * @returns {{x: number, y: number}} the entry tile
 */
function pyramidEntryRoad(state, id) {
  const root = id - state.buildings[id].subtype;
  const variant = state.buildings[root].pyramidSizeVariant;
  const entries = state.pyramidStyle === MASTABA_STYLE ? MASTABA_ENTRY_ENTRIES : PYRAMID_ENTRY_ENTRIES;
  const entry = state.buildings[root + entries[variant]];
  return { x: entry.roadAccessX, y: entry.roadAccessY };
}

/**
 * Entry tile of a robber target (native TombRobberEntry): the mausoleum entry (origin plus 22, 4), the pyramid entry road
 * or the royal tomb access tile. A tomb part without an access rule keeps the previous tile.
 * @param {Object} state city state with buildings
 * @param {number} id target building id
 * @param {{x: number, y: number}} tile tile updated in place
 * @returns {{x: number, y: number}} the tile
 */
function robberEntry(state, id, tile) {
  const b = state.buildings[id];
  if (b.buildingType === BuildingType.Mausoleum) {
    tile.x = b.originX + 22;
    tile.y = b.originY + 4;
  } else if (b.buildingType === BuildingType.Pyramid) {
    Object.assign(tile, pyramidEntryRoad(state, id));
  } else if (ROYAL_TOMB_KINDS[b.buildingType]) {
    const access = royalTombAccessTile(state.buildings, id, ROYAL_TOMB_KINDS[b.buildingType]);
    if (access) Object.assign(tile, access);
  }
  return tile;
}

/**
 * Tells whether any robbable burial good has been delivered (the "any" test of WalkerRobberTargetLive).
 * @param {Object} state city state with scenarioMetadata
 * @returns {boolean} true when a robbable good is stored
 */
function anyRobbableGoods(state) {
  return ROBBABLE_RESOURCES.some((resource) => burialDelivered(state, resource) > 0);
}

/**
 * Finds the closest monument a tomb robber can rob (native WalkerRobberTargetLive): a finished mausoleum or royal tomb
 * main part, or any of them and the pyramids while robbable goods are stored. The road search runs first and the land
 * search after it (terrain usage prefer roads).
 * @param {Object} state city state with buildings, scenarioMetadata and grids
 * @param {Object} walker tomb robber walker record
 * @returns {number} the target building id, or 0
 */
function findRobberTarget(state, walker) {
  const any = anyRobbableGoods(state);
  const ids = [];
  const tiles = [];
  const tile = { x: 0, y: 0 };
  const highest = Math.min(state.highestBuildingId ?? state.buildings.length - 1, state.buildings.length - 1);
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || !b.state) continue;
    const type = b.buildingType;
    const open = b.serialNumber === MONUMENT_FINISHED || any;
    if (type === BuildingType.Mausoleum ? !open
      : type === BuildingType.Pyramid ? !any
        : !(b.subtype === 0 && open && ROYAL_TOMB_KINDS[type])) continue;
    robberEntry(state, id, tile);
    ids.push(id);
    tiles.push(tileOf(state, tile.x, tile.y));
  }
  if (ids.length === 0) return 0;
  let chosen = routeToClosest(state, walker, tiles);
  if (!chosen && state.grids?.citizenRouting) {
    chosen = routeFindLandFallbackIndex(createLandRouting(state), walker.x, walker.y, Int32Array.from(tiles), 0,
      tiles.length, state.mapOrigin ?? 0);
  }
  return chosen > 0 ? ids[chosen - 1] : 0;
}

/**
 * Lets the walker lurk for a while and then picks its target (native lurk branch of the thief and tomb robber actions).
 * @param {Object} state city state with buildings
 * @param {Object} walker criminal or tomb robber walker record
 * @param {boolean} robber true for the tomb robber (target at the tomb entry)
 * @returns {void}
 */
function lurk(state, walker, robber) {
  walker.waitTicks += 1;
  if (walker.waitTicks <= LURK_TICKS) return;
  const target = robber ? findRobberTarget(state, walker) : findThiefTarget(state, walker);
  if (!target) {
    setDead(walker);
    return;
  }
  walker.actionState = CriminalAction.goingToTarget;
  walker.criminalTargetId = target;
  if (robber) {
    const tile = robberEntry(state, target, { x: 0, y: 0 });
    walker.destinationX = tile.x;
    walker.destinationY = tile.y;
  } else {
    walker.destinationX = state.buildings[target].roadAccessX;
    walker.destinationY = state.buildings[target].roadAccessY;
  }
  walker.waitTicks = 0;
}

/**
 * Counts a robbery on the city record (native CountRobbery): the event popup, the robbery count, the crime level and
 * the stolen totals (the year's total shares the criminals field).
 * @param {Object} state city state with city
 * @param {number} amount stolen amount
 * @returns {void}
 */
function countRobbery(state, amount) {
  const city = cityOf(state);
  state.eventPopup = 1;
  city.robberyCount = ((city.robberyCount ?? 0) + 1) << 16 >> 16;
  city.crimeLevel = ((city.crimeLevel ?? 0) + 1) | 0;
  city.stolenAmountTotal = ((city.stolenAmountTotal ?? 0) + amount) | 0;
  city.criminals = ((city.criminals ?? 0) + amount) | 0;
}

/**
 * Steals from a building the criminal reached (native ThiefRob): a mansion loses the difficulty share of the personal
 * savings, a treasury building the share of its money value from the treasury; each posts its warning.
 * @param {Object} state city state with buildings, city and difficulty
 * @param {number} buildingId target building id
 * @returns {void}
 */
export function thiefRob(state, buildingId) {
  const building = buildingOf(state, buildingId);
  if (!buildingId || !building || building.state !== BuildingState.InUse) return;
  const percent = THIEF_STEAL_PERCENT[state.difficulty ?? 0];
  const city = cityOf(state);
  if (building.buildingType >= BuildingType.PersonalMansion && building.buildingType <= BuildingType.DynastyMansion) {
    const amount = adjustByPercentage(city.personalSavings | 0, percent);
    if (amount === 0) return;
    city.crimeLevel = ((city.crimeLevel ?? 0) + 1) | 0;
    city.personalSavings = ((city.personalSavings | 0) - amount) | 0;
    city.savingsLost = ((city.savingsLost ?? 0) + amount) | 0;
    postCityWarning(state, Warning.savingsTheft);
  } else {
    if (!TREASURY_TYPES.has(building.buildingType)) return;
    const amount = adjustByPercentage(building.moneyValue | 0, percent);
    if (amount === 0) return;
    stepMoneyValues(state);
    countRobbery(state, amount);
    city.treasury = ((city.treasury | 0) - amount) | 0;
    switch (building.buildingType) {
      case BuildingType.VillagePalace: case BuildingType.TownPalace: case BuildingType.TaxCollector:
      case BuildingType.TaxCollectorUp:
        postCityWarning(state, Warning.palaceTheft);
        break;
      case BuildingType.Courthouse:
        postCityWarning(state, Warning.treasuryTheft);
        break;
      case BuildingType.VillagePalaceUp: case BuildingType.TownPalaceUp: case BuildingType.CityPalace:
        postCityWarning(state, Warning.storehouseTheft);
        break;
      default:
        break;
    }
  }
  city.walkerContactCounter = ((city.walkerContactCounter ?? 0) + 1) >>> 0;
}

/**
 * Updates one thief for one tick (native WalkerThiefActionLive).
 * @param {Object} state city state with buildings, city, rng, orientation and grids
 * @param {Object} walker criminal walker record
 * @returns {void}
 */
export function updateCriminal(state, walker) {
  walker.terrainUsage = THIEF_TERRAIN_USAGE;
  walker.cartImageId = 0;
  advanceAnimation(walker, THIEF_FRAMES);
  switch (walker.actionState) {
    case DYING:
      corpseWaitTick(state, walker);
      break;
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case CriminalAction.lurking:
      lurk(state, walker, false);
      break;
    case CriminalAction.goingToTarget:
      moveWalker(state, walker, 2);
      if (walker.direction === WalkerDirection.arrived) {
        thiefRob(state, walker.criminalTargetId);
        setDead(walker);
      } else if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        setDead(walker);
      }
      break;
    case CriminalAction.unseenTheft:
      walker.waitTicks += 1;
      if (walker.waitTicks <= UNSEEN_THEFT_TICKS) break;
      countRobbery(state, UNSEEN_THEFT_AMOUNT);
      postCityWarning(state, Warning.unseenTheft);
      setDead(walker);
      break;
    default:
      walker.actionState = CriminalAction.lurking;
      walker.waitTicks = state.rng.advance().random1_15Bit % LURK_SPAN;
      break;
  }
  setCrimeImage(state, walker, CRIME_IMAGES.thief);
}

/**
 * Sets the image of a criminal or tomb robber: the corpse frame of the wait count while it dies, else the walk frame.
 * @param {Object} state city state with orientation
 * @param {Object} walker walker record
 * @param {{walk: number, corpse: number}} images image groups of the type
 * @returns {void}
 */
function setCrimeImage(state, walker, images) {
  if (walker.actionState === DYING) {
    setImage(walker, images.corpse, MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2) & 63]);
    return;
  }
  setImage(walker, images.walk, walker.animationFrame * 8 + rawImageFacing(walker, state));
}

/**
 * Takes one load of the most valuable stored burial good (native MonumentConsumeMostValuableResource): the robbable
 * good with the highest buy price loses one; while the provisions are still short every royal tomb part below the
 * highest id is redrawn.
 * @param {Object} state city state with scenarioMetadata, trade prices and buildings
 * @returns {void}
 */
function consumeMostValuableGood(state) {
  if (!state.scenarioMetadata || !state.trade?.prices) return;
  let highestPrice = 0;
  let selected = 0;
  for (const resource of ROBBABLE_RESOURCES) {
    const price = state.trade.prices[resource * 2] | 0;
    if (burialDelivered(state, resource) !== 0 && price > highestPrice) {
      highestPrice = price;
      selected = resource;
    }
  }
  if (selected > 0) setBurialDelivered(state, selected, (burialDelivered(state, selected) - 1) | 0);
  if (tombGoodsComplete(state)) return;
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id < highest; id += 1) {
    if (ROYAL_TOMB_KINDS[state.buildings[id]?.buildingType]) royalTombUpdateMap(state, id);
  }
}

/**
 * Robs the monument a tomb robber reached (native TombRobberRob): a finished mausoleum or royal tomb costs the kingdom
 * penalty of the difficulty, a monument site loses one load of its best burial goods and half the penalty. Every robbery
 * counts, also at a building that is no monument (then without a penalty).
 * @param {Object} state city state with buildings, city and difficulty
 * @param {number} buildingId target building id
 * @returns {void}
 */
export function tombRob(state, buildingId) {
  const building = buildingOf(state, buildingId);
  if (!buildingId || !building || building.state !== BuildingState.InUse) return;
  const type = building.buildingType;
  const royalTomb = Boolean(ROYAL_TOMB_KINDS[type]);
  const fullPenalty = TOMB_PENALTY[state.difficulty ?? 0];
  let penalty = 0;
  if (type === BuildingType.Mausoleum && building.serialNumber === MONUMENT_FINISHED) {
    postCityWarning(state, Warning.mausoleumRobbed);
    penalty = fullPenalty;
  } else if (royalTomb && building.serialNumber === MONUMENT_FINISHED) {
    postCityWarning(state, Warning.tombRobbed);
    penalty = fullPenalty;
  } else if (type === BuildingType.Pyramid || type === BuildingType.Mausoleum || royalTomb) {
    postCityWarning(state, Warning.monumentSiteRobbed);
    consumeMostValuableGood(state);
    penalty = Math.trunc(fullPenalty / 2);
  }
  const city = cityOf(state);
  city.robberyCount = ((city.robberyCount ?? 0) + 1) << 16 >> 16;
  city.crimeLevel = ((city.crimeLevel ?? 0) + 1) | 0;
  city.walkerContactCounter = ((city.walkerContactCounter ?? 0) + 1) >>> 0;
  changeKingdomRating(city, penalty);
}

/**
 * Updates one tomb robber for one tick (native WalkerTombRobberActionLive). A robber killed by an opponent raises the
 * kingdom rating by one and posts the caught warning.
 * @param {Object} state city state with buildings, grids, rng and orientation
 * @param {Object} walker tomb robber walker record
 * @returns {void}
 */
export function updateTombRobber(state, walker) {
  walker.terrainUsage = ROBBER_TERRAIN_USAGE;
  walker.cartImageId = 0;
  advanceAnimation(walker, THIEF_FRAMES);
  switch (walker.actionState) {
    case DYING:
      corpseWaitTick(state, walker);
      if (walker.state === WalkerState.Dead && walker.opponentId > 0) {
        changeKingdomRating(cityOf(state), 1);
        postCityWarning(state, Warning.robberCaught);
      }
      break;
    case FIGHTING:
      meleeTick(state, walker);
      break;
    case CriminalAction.lurking:
      lurk(state, walker, true);
      break;
    case CriminalAction.goingToTarget:
      moveWalker(state, walker, 2);
      if (walker.direction === WalkerDirection.arrived) {
        tombRob(state, walker.criminalTargetId);
        setDead(walker);
      } else if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        setDead(walker);
      }
      break;
    default:
      walker.actionState = CriminalAction.lurking;
      walker.waitTicks = state.rng.advance().random1_15Bit % LURK_SPAN;
      break;
  }
  setCrimeImage(state, walker, CRIME_IMAGES.tombRobber);
}

/**
 * Whether a building type is a royal tomb or monument for the tomb robber.
 * @param {number} type building type id
 * @returns {boolean} true for the tomb types
 */
export function isTombTarget(type) {
  return TOMB_TYPES.includes(type);
}

/** Walker types a constable engages and their distance multipliers (ConstableFindClosestEnemy). */
const ENEMY_ARCHER = 43;
const KINGDOM_SOLDIER = 57;
const BEDOUIN_INFANTRY = 99;
const INDIGENOUS_NATIVE = 41;
const NATIVE_GOING_TO_ALERT = 11;
const DANGEROUS_ANIMALS = new Set([82, 83, 84, 103, 104, 102, 109]);
/** Search radius of the constable, the candidate limit and the ticks between two searches. */
const ENGAGE_DISTANCE = 30;
const ENGAGE_CANDIDATES = 100;
const ENGAGE_INTERVAL = 10;
/** Action states in which a law walker does not search (dying, fighting, created, enter/exit, 12, 13, chasing, 15). */
const NO_ENGAGE_ACTIONS = new Set([DYING, FIGHTING, 8, 9, 12, 13, 14, 15]);
/** Cross-country pixels per tile. */
const CROSS_COUNTRY_TILE = 15;
/** Terrain usage of a chasing law walker (TerrainUsageAny). */
const CHASE_TERRAIN_USAGE = 0;
/** Walker record slots the enemy search walks (ids 1 to 1999). */
const WALKER_SEARCH_END = 2000;
/** Neighbour steps of the citizen search (up, right, down, left). */
const CITIZEN_STEPS = Object.freeze([-GRID_WIDTH, 1, GRID_WIDTH, -1]);

/**
 * Walks the citizen routing grid from a tile until it reaches one of the target tiles (native
 * MapRoutingCitizenFindFirstOfAny): the targets are compared from the last one, and tiles of fighting friendly walkers
 * are not entered.
 * @param {Object} state city state with grids and the optional mapOrigin
 * @param {number} x source column
 * @param {number} y source row
 * @param {number[]} targets candidate grid indices
 * @returns {number} the 1 based position of the reached target, or 0
 */
function citizenFindFirstOfAny(state, x, y, targets) {
  const grids = state.grids;
  if (!grids?.citizenRouting) return 0;
  const blocked = createLandRouting(state).blocked;
  const cells = GRID_WIDTH * GRID_WIDTH;
  const distance = new Int32Array(cells);
  const queue = new Int32Array(cells);
  const source = tileOf(state, x, y);
  countRouteSearch();
  distance[source] = 1;
  queue[0] = source;
  let head = 0;
  let tail = 1;
  do {
    const current = queue[head];
    for (let i = targets.length - 1; i >= 0; i -= 1) if (targets[i] === current) return i + 1;
    for (const step of CITIZEN_STEPS) {
      const next = current + step;
      if (next < 0 || next >= cells || distance[next] !== 0 || blocked.has(next)) continue;
      if (!citizenRouteEnterable(grids.citizenRouting[next], grids.terrain[next])) continue;
      distance[next] = distance[current] + 1;
      queue[tail] = next;
      tail = (tail + 1) % cells;
    }
    head = (head + 1) % cells;
  } while (head !== tail);
  return 0;
}

/**
 * Finds the closest enemy or dangerous animal within a distance (native ConstableFindClosestEnemy): an alerting native
 * counts its distance once, an enemy soldier twice, an animal three times; the citizen search picks the first one it
 * reaches. Walkers already targeted are skipped.
 * @param {Object} state city state with walkers and grids
 * @param {number} x search column
 * @param {number} y search row
 * @param {number} maxDistance distance limit
 * @returns {number} the walker id, or 0
 */
function findClosestEnemy(state, x, y, maxDistance) {
  const ids = [];
  const tiles = [];
  const walkers = state.walkers ?? [];
  const end = Math.min(WALKER_SEARCH_END, walkers.length);
  for (let id = 1; id < end; id += 1) {
    const w = walkers[id];
    if (!w || w.state !== WalkerState.Alive || (w.targetedByWalkerId ?? 0) !== 0) continue;
    if (ids.length >= ENGAGE_CANDIDATES) break;
    let multiplier;
    if (w.type === INDIGENOUS_NATIVE && w.actionState === NATIVE_GOING_TO_ALERT) multiplier = 1;
    else if ((w.type >= ENEMY_ARCHER && w.type <= KINGDOM_SOLDIER) || w.type === BEDOUIN_INFANTRY) multiplier = 2;
    else if (DANGEROUS_ANIMALS.has(w.type)) multiplier = 3;
    else continue;
    const distance = Math.max(Math.abs(x - w.x), Math.abs(y - w.y)) * multiplier;
    if (distance < maxDistance) {
      ids.push(id);
      tiles.push(w.gridOffset);
    }
  }
  if (ids.length === 0) return 0;
  const index = citizenFindFirstOfAny(state, x, y, tiles);
  return index > 0 ? ids[index - 1] : 0;
}

/**
 * Lets a constable look for an enemy to chase (native ConstableTryEngageEnemy through LawEngage): only while the city has
 * a law breach or an enemy army, not while it is busy, and once every ten calls.
 * @param {Object} state city state with city, formationTotals and walkers
 * @param {Object} walker constable walker record
 * @returns {boolean} true when the constable starts a chase
 */
function constableTryEngage(state, walker) {
  if ((state.city?.lawBreach | 0) < 1 && (state.formationTotals?.[3] ?? 0) < 1) return false;
  if (NO_ENGAGE_ACTIONS.has(walker.actionState)) return false;
  walker.waitTicksNextTarget = ((walker.waitTicksNextTarget ?? 0) + 1) & 255;
  if (walker.waitTicksNextTarget < ENGAGE_INTERVAL) return false;
  walker.waitTicksNextTarget = 0;
  const enemyId = findClosestEnemy(state, walker.x, walker.y, ENGAGE_DISTANCE);
  if (enemyId < 1) return false;
  const enemy = state.walkers[enemyId];
  walker.actionState = LawWalkerAction.chasing;
  walker.destinationX = enemy.x;
  walker.destinationY = enemy.y;
  walker.destinationGridOffset = 0;
  walker.targetWalkerId = enemyId;
  enemy.targetedByWalkerId = walker.id;
  walker.targetWalkerCreatedSequence = enemy.createdSequence;
  return true;
}

/**
 * Whether the chased walker is still alive, not dying and the same record (native WalkerLinkedTargetValid).
 * @param {Object} state city state with walkers
 * @param {Object} walker chasing walker record
 * @returns {boolean} true when the target is valid
 */
function targetValid(state, walker) {
  const targetId = walker.targetWalkerId ?? 0;
  if (targetId <= 0) return false;
  const target = state.walkers[targetId];
  if (!target || target.state !== WalkerState.Alive || target.actionState === DYING) return false;
  return target.createdSequence === walker.targetWalkerCreatedSequence;
}

/**
 * Sets up the cross-country walk of a law walker to its destination tile (native ConstableCrossToDestination).
 * @param {Object} walker law walker record
 * @returns {void}
 */
function crossToDestination(walker) {
  setCrossCountry(walker, walker.crossCountryX ?? walker.x * CROSS_COUNTRY_TILE,
    walker.crossCountryY ?? walker.y * CROSS_COUNTRY_TILE, walker.destinationX * CROSS_COUNTRY_TILE,
    walker.destinationY * CROSS_COUNTRY_TILE, false);
  walker.roamLength = 0;
}

/**
 * Sends a law walker back to the road next to its home (the return branch of the roam end and of a lost chase), or
 * removes it when no road lies within the home radius.
 * @param {Object} state city state
 * @param {Object} walker law walker record
 * @param {Object} home home building record
 * @returns {boolean} true when the walker returns
 */
function returnHome(state, walker, home) {
  const road = home ? findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS) : null;
  if (!road) {
    setDead(walker);
    return false;
  }
  walker.actionState = LawWalkerAction.returning;
  walker.destinationX = road.x;
  walker.destinationY = road.y;
  walker.destinationGridOffset = 0;
  return true;
}

/**
 * Updates one constable or magistrate for one tick (native LocalLawWalkerAction): created at the post, crosses to the
 * road, patrols and roams, returns home and crosses back in; a constable also chases the enemies it finds.
 * @param {Object} state city state with buildings, walkers, grids, rng and orientation
 * @param {Object} walker law walker record
 * @param {boolean} constable whether the walker is a constable (it also looks for enemies)
 * @returns {void}
 */
function lawWalkerAction(state, walker, constable) {
  const images = constable ? CRIME_IMAGES.constable : CRIME_IMAGES.magistrate;
  walker.terrainUsage = THIEF_TERRAIN_USAGE;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = LAW_MAX_ROAM;
  const home = buildingOf(state, walker.buildingId);
  if (!home || home.state !== BuildingState.InUse || home.walkerId !== walker.id) setDead(walker);
  walker.animationFrame += 1;
  if (walker.animationFrame >= LAW_FRAMES) {
    walker.animationFrame = 0;
    if (constable) constableTryEngage(state, walker);
  }
  switch (walker.actionState) {
    case FIGHTING:
      if (constable) requestWalkerSound(state, walker, CONSTABLE_FIGHT_SOUND, CONSTABLE_FIGHT_SLOT);
      meleeTick(state, walker);
      break;
    case DYING:
      corpseWaitTick(state, walker);
      break;
    case LawWalkerAction.created: {
      walker.isGhost = 1;
      walker.animationFrame = 0;
      walker.waitTicks -= 1;
      if (walker.waitTicks > 0) break;
      const road = home ? findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS) : null;
      if (!road) {
        setDead(walker);
        break;
      }
      walker.actionState = LawWalkerAction.enterExit;
      walker.destinationX = road.x;
      walker.destinationY = road.y;
      crossToDestination(walker);
      break;
    }
    case LawWalkerAction.enterExit:
      walker.useCrossCountry = 1;
      walker.isGhost = 1;
      if (advanceCrossCountry(state, walker) !== 1) break;
      if (state.grids?.buildingIds?.[walker.gridOffset] === walker.buildingId) {
        setDead(walker);
        break;
      }
      walker.actionState = LawWalkerAction.roaming;
      patrolSetTarget(state, walker);
      walker.roamLength = 0;
      break;
    case LawWalkerAction.roaming:
      walker.isGhost = 0;
      walker.roamLength += 1;
      /* The native roam step also runs after the walker turned home or was removed. */
      if (walker.roamLength >= walker.maxRoamLength) returnHome(state, walker, home);
      if (state.grids?.terrain) roamTick(walker, state.grids);
      break;
    case LawWalkerAction.returning:
      moveWalker(state, walker, 1);
      if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (walker.direction === WalkerDirection.arrived && home) {
        walker.actionState = LawWalkerAction.enterExit;
        walker.destinationX = home.x;
        walker.destinationY = home.y;
        crossToDestination(walker);
      }
      break;
    case LawWalkerAction.chasing:
      walker.terrainUsage = CHASE_TERRAIN_USAGE;
      if (!targetValid(state, walker) && returnHome(state, walker, buildingOf(state, walker.buildingId))) {
        walker.roamLength = 0;
      }
      moveWalker(state, walker, 1);
      if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (walker.direction === WalkerDirection.arrived) {
        const target = state.walkers[walker.targetWalkerId];
        walker.destinationX = target?.x ?? walker.destinationX;
        walker.destinationY = target?.y ?? walker.destinationY;
        walker.destinationGridOffset = 0;
      }
      break;
    default:
      walker.actionState = LawWalkerAction.created;
      break;
  }
  setLawImage(state, walker, images, constable);
}

/**
 * Sets the image of a law walker: the attack frames toward the attack direction while it fights, the corpse while it
 * dies, else the walk frame.
 * @param {Object} state city state with orientation
 * @param {Object} walker law walker record
 * @param {{walk: number, corpse: number, attack?: number}} images image groups of the type
 * @param {boolean} constable true for a constable, which asks for its attack sound while it fights
 * @returns {void}
 */
function setLawImage(state, walker, images, constable) {
  const facing = walker.actionState === FIGHTING
    ? walkerImageFacing(walker.attackDirection ?? 0, state.orientation ?? 0) : imageFacing(walker, state);
  if (walker.actionState === FIGHTING) {
    if (constable) requestWalkerSound(state, walker, CONSTABLE_FIGHT_SOUND, CONSTABLE_FIGHT_SLOT);
    const attack = images.attack ?? images.walk;
    const frame = walker.combatDelay ?? 0;
    setImage(walker, attack, frame < 12 ? facing : Math.floor((frame - 12) / 2) * 8 + facing);
  } else if (walker.actionState === DYING) {
    setImage(walker, images.corpse, MIGRANT_CORPSE_OFFSETS[Math.trunc(walker.waitTicks / 2) & 63]);
  } else {
    setImage(walker, images.walk, walker.animationFrame * 8 + facing);
  }
}

/**
 * Updates one constable for one tick (native WalkerConstableActionLive).
 * @param {Object} state city state
 * @param {Object} walker constable walker record
 * @returns {void}
 */
export function updateConstable(state, walker) {
  lawWalkerAction(state, walker, true);
}

/**
 * Updates one magistrate for one tick (native WalkerMagistrateActionLive).
 * @param {Object} state city state
 * @param {Object} walker magistrate walker record
 * @returns {void}
 */
export function updateMagistrate(state, walker) {
  lawWalkerAction(state, walker, false);
}

/**
 * Update function per criminal and law walker type id; the walker tick uses it instead of the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [CrimeType.criminal]: updateCriminal,
  [CrimeType.tombRobber]: updateTombRobber,
  [CrimeType.constable]: updateConstable,
  [CrimeType.magistrate]: updateMagistrate,
});
