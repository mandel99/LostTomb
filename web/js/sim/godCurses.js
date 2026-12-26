/**
 * God curses of the Ra, Ptah, Seth, Bast and Osiris wrath: the building destruction and storage curses, hail, frog
 * and plague curses, and the ship sinking. Original owners: game/religion/GodCurses.c (DestroyWithRouting, CityStartPlague,
 * SethDestroyStrongestFort, DestroyBestHouses, Hailstorm, FrogPlague, PtahMajorCurse, PtahMinorCurse,
 * StorageRemoveLoads), game/religion/GodEffects.c (HousePlagueClear, HousePlagueSpawn, FrogSpawn, FrogFindWater,
 * FrogTrySpawn), game/walker/RecordQueries.c (WalkerSinkAllShips) and game/building/TypeQueries.c
 * (BuildingAdjustHouseSentiment).
 *
 * Inputs: state.buildings (by id), state.walkers, state.formations, state.grids (terrain, random), state.rng,
 * state.city, state.cities and state.currentCity. Hooks: state.fireHooks.sound(state, effect) for the collapse sound
 * and state.fireHooks.refreshRouting(state) for the whole-map rebuild that ends the major curse of Ptah; the cleared
 * tiles take their images from the tile hooks (destruction.js), without a surface refresh.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { destroyByFire, destroyLinkedParts } from "./fire.js";
import { findPlagueHouse } from "./disease.js";
import { createWalkerRecord, patrolSetTarget, spawnedRecord } from "./walkerSpawn.js";
import { setTutorialFlag, tutorialIsDue, TUTORIAL_PLAGUE } from "./tutorialFlags.js";
import { changeCityPopulation, rebuildHouseList } from "./migration.js";
import { crtRandom } from "./gods.js";
import { crtQsort } from "./crtQsort.js";
import { storageyardResourceAmount, storageDeliver, storageRemoveLoads } from "./storage.js";
import { isDangerousAnimal } from "./military/combat.js";
import { TERRAIN_WATER, TERRAIN_MARSHLAND } from "./constructionRequirements.js";
import { WalkerDirection } from "./walkers.js";
import { ringTerrainSearch } from "./animalSearch.js";
import { updateCitizenRect, updateNoncitizenRect } from "./routingGrids.js";
import { walkerTypesChanged } from "./recordIndex.js";

/** Building record count of the native tables (BuildingRecordCount): the id scans stop before it. */
const RECORD_COUNT = 4000;
/** Walker record count scanned by the hail (native loop bound). */
const HAIL_WALKER_LIMIT = 2000;
/** Houses kept by the best-houses curse (native HouseList). */
const HOUSE_LIST = 20;
/** Loads a minor Ptah curse removes from the fullest yard. */
const MINOR_CURSE_LOADS = 16;
/** Frog plague: strength multiplier of the frog countdown and the population share the frogs reach (percent). */
const FROG_SCRATCH_PER_STRENGTH = 816;
const FROG_TARGET_PERCENT = 65;
const FROG_MIN_LEVEL = 9;
const FROG_SPAWN_PERCENT = 50;
const FROG_WAIT_RANGE = 150;
const FROG_TERRAIN_USAGE = 6;
/** Effect slot of a collapse (native SoundCollapse). */
const COLLAPSE_SOUND = 17;
/** Ambient tracks of the hail and the frogs, played looped on stream 2 (native PlayAmbient). */
const HAIL_SOUND = Object.freeze({ track: "AUDIO/ambient/hailstorm.mp3", stream: 2, loop: true });
const FROG_SOUND = Object.freeze({ track: "AUDIO/ambient/frogs.mp3", stream: 2, loop: true });
/** Hail countdown in ticks (native Hailstorm). */
const HAIL_TICKS = 408;
/** Sentiment lost by the houses when a curse plays its ambient sound (native PlayAmbient). */
const CURSE_SENTIMENT = -15;
/** Ticks a plague walker waits at home (native HousePlagueSpawn). */
const PLAGUE_WAIT_TICKS = 500;
/** Hail kill chances in percent (native Hailstorm). */
const HAIL_CHANCE_IDLE_ANIMAL = 25;
const HAIL_CHANCE_SOLDIER = 50;
const HAIL_CHANCE_DANGEROUS = 50;
const HAIL_CHANCE_BOAT = 50;
const HAIL_CHANCE_OTHER = 75;
/** Walker actions and motion of the kill (WalkerActionIds dying value, and the idle animal action). */
const WALKER_ACTION_DYING = 4;
const ANIMAL_ACTION_IDLE = 8;
/** Walker type ids (game/walker/WalkerTypeIds.h). */
export const WalkerKind = Object.freeze({
  archer: 11, infantry: 12, charioteer: 13, enemyArcher: 43, kingdomSoldier: 57, bedouinInfantry: 99,
  fishingBoat: 25, transport: 77, warship: 78, enemyTransport: 92, enemyWarship: 93, egyptianWarship: 100,
  egyptianTransport: 101, shipwreck: 67, plaguedCitizen: 98, frog: 106,
});
/** Walker action of a freshly created plague or frog walker (native ActionCreated in GodEffects.c). */
const ACTION_CREATED = 8;
/** First resource id past the goods a yard stores (native ResourceStorableEnd). */
const STORABLE_END = 36;

/**
 * Tells whether a building is a storage yard or its upgrade (native IsYard).
 * @param {Object} b building record
 * @returns {boolean} true for a storage yard
 */
export function isYard(b) {
  return b.buildingType === BuildingType.StorageYard || b.buildingType === BuildingType.StorageYardUp;
}

/**
 * Tells whether a building is a house type (native IsHouse: between ClearLand and Bandstand).
 * @param {Object} b building record
 * @returns {boolean} true for a house
 */
export function isHouse(b) {
  return b.buildingType > BuildingType.ClearLand && b.buildingType < BuildingType.Bandstand;
}

/**
 * Tells whether a walker type is a boat (native WalkerTypeIsBoat).
 * @param {number} type walker type id
 * @returns {boolean} true for the fishing boats, transports and warships
 */
function isBoatType(type) {
  return type === WalkerKind.fishingBoat || type === WalkerKind.transport || type === WalkerKind.warship ||
    type === WalkerKind.enemyTransport || type === WalkerKind.enemyWarship ||
    type === WalkerKind.egyptianWarship || type === WalkerKind.egyptianTransport;
}

/**
 * Wraps a value into a signed byte (the native int8 store).
 * @param {number} value value to wrap
 * @returns {number} value in -128..127
 */
function int8(value) {
  return (value << 24) >> 24;
}

/**
 * Adds a delta to the sentiment of every house in use, clamped to 0..100 (native BuildingAdjustHouseSentiment).
 * @param {Object} state city state with buildings
 * @param {number} delta sentiment change
 * @returns {void}
 */
export function adjustHouseSentiment(state, delta) {
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || b.houseSize === 0) continue;
    const value = int8(((b.houseSentiment ?? 0) + delta) & 255);
    b.houseSentiment = Math.min(100, Math.max(0, value));
  }
}

/** Locust countdown value of an announced plague (native -1; locusts.js COUNTDOWN_ARMED). */
const LOCUSTS_ARMED = -1;
/** Sentiment change of every house when a locust plague is announced (native CityLocustsStart). */
const LOCUST_SENTIMENT = -15;

/**
 * Announces a locust plague (native CityLocustsStart): the locust countdown is armed, so the daily locust step starts
 * the swarm in a matching flood month, and every house loses sentiment.
 * @param {Object} state city state with buildings
 * @returns {void}
 */
export function cityLocustsStart(state) {
  state.locustCountdown = LOCUSTS_ARMED;
  adjustHouseSentiment(state, LOCUST_SENTIMENT);
}

/**
 * Destroys a building the way the curses do (native DestroyWithRouting): the building and its linked parts are
 * destroyed, the collapse sounds, and the citizen and the noncitizen routes are refreshed around the record. The record
 * is read after the destruction, when a ruin on land has shrunk to one tile: the refreshed square then reaches one tile
 * around the building's first tile, and the other tiles of a larger building keep their routes until a later refresh.
 * A building that stood on water keeps its size. The wall grid is left as it is.
 * @param {Object} state city state with buildings, grids and fireHooks (sound)
 * @param {number} id building id
 * @returns {void}
 */
export function destroyWithRouting(state, id) {
  if (state.disaster) state.disaster.messageFlag = false;
  destroyByFire(state, id, 0);
  destroyLinkedParts(state, id, 1);
  state.fireHooks?.sound?.(state, COLLAPSE_SOUND);
  const b = state.buildings[id];
  const size = b.size;
  if (state.grids?.citizenRouting) updateCitizenRect(state, b.x - size, b.y - size, b.x + size, b.y + size, 1);
  if (state.grids?.noncitizenRouting) updateNoncitizenRect(state, b.x - size, b.y - size, b.x + size, b.y + size);
}

/**
 * Plays the collapse sound and rebuilds the routes of the whole map (the end of native PtahMajorCurse).
 * @param {Object} state city state with fireHooks (sound, refreshRouting)
 * @returns {void}
 */
function finishCollapse(state) {
  const hooks = state.fireHooks ?? {};
  hooks.sound?.(state, COLLAPSE_SOUND);
  hooks.refreshRouting?.(state);
}

/**
 * Replaces the ambient sound by the track of a curse and lowers the sentiment of the houses (native PlayAmbient). The
 * countdown of the curse ends the track.
 * @param {Object} state city state with buildings
 * @param {{track: string, stream: number, loop: boolean}} sound the ambient request
 * @returns {void}
 */
function playAmbient(state, sound) {
  state.ambientPlaying = 1;
  state.locustSound = { ...sound };
  adjustHouseSentiment(state, CURSE_SENTIMENT);
}

/**
 * Starts a plague in a house (native CityStartPlague). A forced start with no plagued candidate picks a random
 * occupied house by reservoir sampling.
 * @param {Object} state city state
 * @param {number} force 1 forces a house when the plague risk finds none, 0 uses the risk only
 * @returns {number} 1 when the plague started, 0 otherwise
 */
export function cityStartPlague(state, force) {
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  let house = findPlagueHouse(state.buildings, highest);
  if (force !== 0 && house === 0) {
    let seen = 0;
    for (let id = 1; id <= highest; id += 1) {
      const b = state.buildings[id];
      if (!b || b.state === BuildingState.Unused || b.housePopulation === 0 || b.houseSize === 0) continue;
      seen += 1;
      if (state.rng.advance().random1_15Bit % seen === 0) house = id;
    }
  }
  if (!housePlagueSpawn(state, house)) return 0;
  state.plagueHouse = house;
  state.plagueActive = 1;
  return 1;
}

/**
 * Empties a house struck by a disease and marks it sick (native HousePlagueClear): its people leave the city, the
 * disease state starts with a countdown of 2, the plague and malaria risks reset, and the plague tutorial is set when
 * it is due. The disease spread infects houses through it (state.diseaseHooks.infectHouse, native DiseaseInfect).
 * @param {Object} state city state
 * @param {number} house house id
 * @returns {void}
 */
export function housePlagueClear(state, house) {
  const b = state.buildings[house];
  changeCityPopulation(state, state.currentCity, -(b.housePopulation ?? 0));
  b.housePopulation = 0;
  b.houseDiseaseState = 1;
  b.houseDiseaseCountdown = 2;
  b.housePlagueRisk = 0;
  b.houseMalariaRisk = 0;
  if (tutorialIsDue(state, TUTORIAL_PLAGUE)) setTutorialFlag(state, TUTORIAL_PLAGUE);
}

/**
 * Empties a house, sets the plague tutorial when it is due, and creates its plagued citizen with the patrol target of
 * its home (native HousePlagueSpawn with HousePlagueClear and WalkerPatrolSetTarget).
 * @param {Object} state city state
 * @param {number} house house id, 0 for none
 * @returns {boolean} true when a plague was started in the house
 */
function housePlagueSpawn(state, house) {
  if (house === 0) return false;
  const b = state.buildings[house];
  const player = state.currentCity;
  housePlagueClear(state, house);
  const city = state.cities?.[player];
  if (city) city.plagueWalkers = (city.plagueWalkers ?? 0) + 1;
  const walkerId = createWalkerRecord(state, {
    type: WalkerKind.plaguedCitizen, x: b.x, y: b.y, direction: WalkerDirection.top, owner: player, maxRoamLength: 0,
  });
  if (walkerId) {
    const walker = state.walkers[walkerId];
    walker.waitTicks = PLAGUE_WAIT_TICKS;
    walker.buildingId = house;
    walker.actionState = ACTION_CREATED;
    patrolSetTarget(state, walker);
  }
  return true;
}

/**
 * Destroys the fortified legion that is strongest (native SethDestroyStrongestFort): its members die and its fort
 * building is destroyed. The legion record is picked by the largest strength, the last one on ties.
 * @param {Object} state city state with formations, walkers and buildings
 * @returns {number} 1 when a fort was destroyed, 0 when no legion qualifies
 */
export function sethDestroyStrongestFort(state) {
  let strongest = 0;
  let target = 0;
  const formations = state.formations ?? [];
  for (let f = 1; f < formations.length && f < 50; f += 1) {
    const formation = formations[f];
    if (formation.state === 1 && formation.isLegion !== 0 && strongest <= formation.strength) {
      target = formation.buildingId;
      strongest = formation.strength;
    }
  }
  if (target === 0) return 0;
  // The native code reads the record at the building id; past the end of the table there is nothing to read here.
  const members = formations[target]?.memberIds ?? [];
  for (let i = 0; i < 16; i += 1) {
    const walker = members[i] ?? 0;
    if (walker === 0) break;
    state.walkers[walker].state = WalkerState.Dead;
  }
  destroyWithRouting(state, target);
  return 1;
}

/**
 * Destroys the twenty houses of the highest house level (native DestroyBestHouses): the first twenty houses in use
 * are sorted by level, then every later house in use replaces the lowest-level entry when it is higher.
 * @param {Object} state city state with buildings
 * @returns {void}
 */
export function destroyBestHouses(state) {
  const buildings = state.buildings;
  const list = [];
  for (let id = 1; id < RECORD_COUNT && list.length < HOUSE_LIST; id += 1) {
    const b = buildings[id];
    if (b && isHouse(b) && b.state === BuildingState.InUse) list.push(id);
  }
  if (list.length >= HOUSE_LIST) {
    crtQsort(list, (a, b) => buildings[a].subtype - buildings[b].subtype);
    for (let id = HOUSE_LIST + 1; id < RECORD_COUNT; id += 1) {
      const b = buildings[id];
      if (!b || !isHouse(b) || b.state !== BuildingState.InUse ||
          buildings[list[HOUSE_LIST - 1]].subtype >= b.subtype) continue;
      let insertAt = HOUSE_LIST - 1;
      for (let i = 0; i < HOUSE_LIST; i += 1) {
        if (buildings[list[i]].subtype < b.subtype) {
          insertAt = i;
          break;
        }
      }
      for (let i = HOUSE_LIST - 1; i > insertAt; i -= 1) list[i] = list[i - 1];
      list[insertAt] = id;
    }
  }
  for (const id of list) destroyWithRouting(state, id);
}

/**
 * Hail kills walkers by a kind-dependent chance and starts the hail countdown (native Hailstorm). Idle animals die
 * on a 25 percent roll, soldiers, dangerous animals and boats on 50, other walkers on 75.
 * @param {Object} state city state with walkers and rng
 * @returns {void}
 */
export function hailstorm(state) {
  const limit = Math.min(HAIL_WALKER_LIMIT, state.walkers.length);
  for (let id = 1; id < limit; id += 1) {
    const w = state.walkers[id];
    if (!w || w.state === WalkerState.Unused) continue;
    const roll = state.rng.advance().random1_15Bit % 100;
    const type = w.type;
    let chance;
    if (w.actionState === ANIMAL_ACTION_IDLE) {
      chance = HAIL_CHANCE_IDLE_ANIMAL;
    } else if (type === WalkerKind.archer || type === WalkerKind.infantry || type === WalkerKind.charioteer ||
        (type > WalkerKind.enemyArcher - 1 && type < WalkerKind.kingdomSoldier + 1) ||
        type === WalkerKind.bedouinInfantry) {
      chance = HAIL_CHANCE_SOLDIER;
    } else if (isDangerousAnimal(type)) {
      chance = HAIL_CHANCE_DANGEROUS;
    } else {
      chance = isBoatType(type) ? HAIL_CHANCE_BOAT : HAIL_CHANCE_OTHER;
    }
    if (roll <= chance) w.actionState = WALKER_ACTION_DYING;
  }
  playAmbient(state, HAIL_SOUND);
  state.hailstormCountdown = HAIL_TICKS;
}

/**
 * Finds the first tile of a terrain kind in the square-ring search around a building (native MapRingActorSearch with a flag
 * mask and the larger map dimension as the ring limit) and its truncated distance (native DistanceTo).
 * @param {Object} state city state with grids and map size
 * @param {Object} b building record
 * @param {number} flag terrain bit to find
 * @returns {{x: number, y: number, distance: number}|null} the tile found or null when none is in range
 */
function nearestTerrain(state, b, flag) {
  const limit = Math.max(state.mapWidth ?? 0, state.mapHeight ?? 0);
  const found = ringTerrainSearch(state, b.x, b.y, flag, limit);
  if (!found) return null;
  const dx = b.x - found.x;
  const dy = b.y - found.y;
  return { x: found.x, y: found.y, distance: Math.trunc(Math.sqrt(dx * dx + dy * dy)) };
}

/**
 * Finds the water tile a frog hops to: the nearest marsh or water tile, the water winning when it is nearer
 * (native FrogFindWater).
 * @param {Object} state city state
 * @param {Object} b house building record
 * @returns {{x: number, y: number}|null} the frog's water tile or null
 */
function frogWater(state, b) {
  const marsh = nearestTerrain(state, b, TERRAIN_MARSHLAND);
  const water = nearestTerrain(state, b, TERRAIN_WATER);
  const limit = Math.max(state.mapWidth ?? 0, state.mapHeight ?? 0);
  const first = marsh ? marsh.distance : limit;
  const second = water ? water.distance : limit;
  if (second < first && second < limit) return water;
  if (first < second && first < limit) return marsh;
  return null;
}

/**
 * Sends a frog from a house to the nearest water (native FrogTrySpawn and FrogSpawn): half of the attempts succeed.
 * With a full walker table the house's walker slot takes id 0 and the wait draw still advances the random generator.
 * @param {Object} state city state
 * @param {number} houseId house the frog heads for
 * @returns {void}
 */
function frogTrySpawn(state, houseId) {
  if (state.rng.advance().random1_15Bit % 100 >= FROG_SPAWN_PERCENT) return;
  const house = state.buildings[houseId];
  const spot = frogWater(state, house);
  if (!spot) return;
  const walkerId = createWalkerRecord(state, {
    type: WalkerKind.frog, x: spot.x, y: spot.y, direction: WalkerDirection.top, owner: state.currentCity,
    maxRoamLength: 0,
  });
  const walker = spawnedRecord(state, walkerId);
  walker.actionState = ACTION_CREATED;
  walker.targetBuildingId = houseId;
  house.immigrantWalkerId = walkerId;
  walker.waitTicks = state.rng.advance().random1_15Bit % FROG_WAIT_RANGE;
  walker.displacedPeople = 0;
  walker.terrainUsage = FROG_TERRAIN_USAGE;
}

/**
 * Frog plague (native FrogPlague): the houses of the highest level hold the frogs, up to 65 percent of the
 * population, from the highest level down to level nine.
 * @param {Object} state city state with buildings
 * @param {number} strength plague strength (sets the frog countdown)
 * @returns {void}
 */
export function frogPlague(state, strength) {
  state.frogsCountdown = strength * FROG_SCRATCH_PER_STRENGTH;
  // The plague rebuilds the house list of the city, which the migration steps read afterwards.
  const houses = rebuildHouseList(state);
  let level = 0;
  let total = 0;
  for (const id of houses) {
    const b = state.buildings[id];
    if (level < b.buildingType) level = b.buildingType;
    total += b.housePopulation;
  }
  if (houses.length > 0 && level > FROG_MIN_LEVEL) {
    const target = Math.trunc((total * FROG_TARGET_PERCENT) / 100);
    let affected = 0;
    do {
      if (target <= affected) break;
      for (const id of houses) {
        const b = state.buildings[id];
        if (b.buildingType !== level) continue;
        affected += b.housePopulation;
        if (affected <= target) frogTrySpawn(state, id);
      }
      level -= 1;
    } while (level > FROG_MIN_LEVEL);
  }
  playAmbient(state, FROG_SOUND);
}

/**
 * Stock of every storable good of a yard (native StorageyardResourceAmount summed over the goods), used to choose
 * the fullest yard.
 * @param {Object} state city state
 * @param {number} id yard building id
 * @returns {number} total goods stored in the yard
 */
function yardTotal(state, id) {
  let total = 0;
  for (let resource = 1; resource < STORABLE_END; resource += 1) total += storageyardResourceAmount(state, id, resource);
  return total;
}

/**
 * Minor Ptah curse (native PtahMinorCurse): the fullest storage yard, the last one on ties, is destroyed or loses
 * sixteen loads.
 * @param {Object} state city state with buildings
 * @param {number} destroy 1 destroys the yard, 0 removes its loads
 * @returns {void}
 */
export function ptahMinorCurse(state, destroy) {
  let most = 0;
  let yard = 0;
  for (let id = 1; id < RECORD_COUNT && id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !isYard(b)) continue;
    const total = yardTotal(state, id);
    if (most <= total) {
      yard = id;
      most = total;
    }
  }
  if (yard === 0) return;
  if (destroy === 1) {
    destroyWithRouting(state, yard);
    return;
  }
  storageRemoveLoads(state, yard, MINOR_CURSE_LOADS);
}

/** Industries the major Ptah curse picks from, with the resource their staffed buildings are counted under. */
const PTAH_INDUSTRIES = Object.freeze([
  { type: BuildingType.GoldMine, resource: ResourceId.Gold }, { type: BuildingType.GemstoneMine, resource: ResourceId.Gems },
  { type: BuildingType.ClayPit, resource: ResourceId.Clay }, { type: BuildingType.Shipwright, resource: 0 },
  { type: BuildingType.Weaver, resource: ResourceId.Linen }, { type: BuildingType.Jeweler, resource: ResourceId.LuxuryGoods },
]);

/**
 * Whether the building counts hold an industry: buildings of its type, or staffed ones counted under its resource.
 * @param {Object} state city state with totalBuildings and serviceActives (countActiveBuildings)
 * @param {{type: number, resource: number}} industry building type and resource, 0 for none
 * @returns {boolean} true when present
 */
export function industryPresent(state, { type, resource }) {
  return (state.totalBuildings?.[type] ?? 0) > 0 || (resource > 0 && (state.serviceActives?.[resource] ?? 0) > 0);
}

/**
 * Major Ptah curse (native PtahMajorCurse): one random industry that is present loses every building of its kind; the
 * collapse sounds once and the routing is rebuilt at the end.
 * @param {Object} state city state with buildings and the building counts
 * @returns {number} 1 when industries were destroyed, 0 otherwise
 */
export function ptahMajorCurse(state) {
  const present = PTAH_INDUSTRIES.filter((industry) => industryPresent(state, industry));
  if (present.length === 0) return 0;
  const { type } = present[crtRandom(state) % present.length];
  for (let id = 1; id < RECORD_COUNT && id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (b && b.state === BuildingState.InUse && b.buildingType === type) {
      destroyByFire(state, id, 0);
      destroyLinkedParts(state, id, 1);
    }
  }
  if (state.disaster) state.disaster.messageFlag = false;
  finishCollapse(state);
  return 1;
}

/** Luxury goods that the Seth storage curse refills (native SethStorageCurse list). */
const SETH_LUXURIES = Object.freeze([ResourceId.Gems, ResourceId.Clay, ResourceId.Pottery, ResourceId.Flax,
  ResourceId.Linen, ResourceId.LuxuryGoods]);
/** Start value of the minimum searches of the Seth storage curse (native 10000). */
const SETH_SEARCH_START = 10000;

/**
 * Seth storage curse (native SethStorageCurse): the yard with the least luxury goods in stock is refilled for its
 * least-stocked luxury up to the yard's accept amount.
 * @param {Object} state city state with buildings and storages
 * @returns {number} the yard building id, 0 when no yard holds a luxury
 */
export function sethStorageCurse(state) {
  let bestTotal = SETH_SEARCH_START;
  let bestYard = 0;
  const highest = Math.min(RECORD_COUNT, state.buildings.length);
  for (let id = 1; id < highest; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !isYard(b)) continue;
    let total = 0;
    for (const resource of SETH_LUXURIES) total += storageyardResourceAmount(state, id, resource);
    if (total !== 0 && total < bestTotal) {
      bestYard = id;
      bestTotal = total;
    }
  }
  if (bestYard === 0 || bestTotal === 0) return bestYard;
  let lowest = SETH_SEARCH_START;
  let resource = ResourceId.ResourceNone;
  for (const candidate of SETH_LUXURIES) {
    const amount = storageyardResourceAmount(state, bestYard, candidate);
    if (amount !== 0 && amount < lowest) {
      lowest = amount;
      resource = candidate;
    }
  }
  if (resource !== ResourceId.ResourceNone) {
    const capacity = state.storages?.[state.buildings[bestYard].storageId ?? 0]?.acceptAmount?.[resource] ?? 0;
    const missing = capacity - lowest;
    storageDeliver(state, bestYard, resource, missing < 0 ? 0 : missing);
  }
  return bestYard;
}

/**
 * Sinks every fishing boat, transport and warship (native WalkerSinkAllShips): each becomes a shipwreck.
 * @param {Object} state city state with walkers and buildings
 * @returns {void}
 */
export function sinkAllShips(state) {
  for (let id = 1; id < state.walkers.length; id += 1) {
    const w = state.walkers[id];
    if (!w || w.state !== WalkerState.Alive) continue;
    if (w.type !== WalkerKind.fishingBoat && w.type !== WalkerKind.transport && w.type !== WalkerKind.warship) continue;
    const building = w.buildingId;
    w.buildingId = 0;
    w.type = WalkerKind.shipwreck;
    walkerTypesChanged();
    w.waitTicks = 0;
    if (state.buildings[building]) state.buildings[building].farmLaborerId = 0;
  }
}
