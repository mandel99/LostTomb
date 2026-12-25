/**
 * Daily walker spawning from buildings: the service roamers (the generic service buildings such as the
 * architect post, the courthouse, the police station, the firehouse, the entertainment schools and the clinics)
 * are created at a building once its laborer share has counted up the spawn delay, and placed on the nearest
 * road tile. Original owner: game/building/WalkerGenerationLive.c (Pass, GenericService, SpawnSlot, Spawn,
 * Interval, Delayed, HasRoadAccess, ValidSlot, Home), with the walker creation of game/walker/Create.c
 * (WalkerCreate).
 *
 * Read from the city state: buildings (state, buildingType, numWorkers, walkerId, walkerSpawnDelay, x, y, size,
 * gridOffset, id), walkers, grids.terrain (road flags) and laborConfig.laborersOf (laborers per building type).
 *
 * Spawned here: the generic services, entertainers, stocked patrols, gatherers, hunters, water carriers, the
 * missionary, the tax collector, the noble, the priests and the fish cart. The storage, industry, guild, work camp,
 * ferry, dock, bazaar, recruiter and native settlement spawns live in their own modules and register here
 * (registerBuildingSpawn). The labor seeker of a building with few houses covered (native
 * WorkCampSpawnFloodplainWalker, walker type 5) is spawnFloodplainWalker, called from roadAccessChecked. The road
 * access is the native ring search (game/map/RoadAccess.c, MapHasRoadAccess) of recruiterSpawn.js.
 *
 * Two native rules shape the spawn helpers. A spawn reads the shared result cells of the latest road search at the
 * moment of its create, and the patrol search of a spawned walker rewrites them: the helpers pass that tile on as
 * `cells`. A full walker table makes the create return id 0, and the native spawn steps then write the unused record
 * zero and carry on (spawnedRecord).
 */
import { updateWaterSupplyImage } from "./waterSupplyImage.js";
import { BuildingState, WalkerField, WalkerState, linkRecordAliases, noteClearedRecord } from "./cityState.js";
import { BuildingType, ResourceId, buildingGroupIndex } from "./buildMenu.js";
import { scaleValueToPercent, adjustByPercentage } from "./percentage.js";
import { roadNear } from "./migration.js";
import { spawnFromRecruiter, recruiterRoadAccess, roadAccessTempleComplex } from "./military/recruiterSpawn.js";
import { updateRecruitType } from "./military/recruitment.js";
import { nativeCropsAdvance } from "./nativeCrops.js";
import { groupRuntimeId } from "./buildingImages.js";
import { isFloodplainFarm } from "./farmTypes.js";
import { spawnMarket } from "./bazaar.js";
import { attachToTile } from "./tileChain.js";
import { spawnDockPushers } from "./walkerTypes/dockPushers.js";
import { createCrtRandom, crtRandomNext } from "./random.js";
import { setWalkerName, WALKER_NAME_COUNTER_COUNT } from "./walkerNames.js";
import { setTutorialFlag } from "./tutorialFlags.js";

/** Width of the city grid in cells (game/map: 228 cells per row). */
const GRID_SIZE = 228;
/** Range of an unsigned byte counter (native uint8 spawn delay wraps at this value). */
const BYTE_RANGE = 256;
/** Walker type numbers used by the service spawns (game/walker/WalkerTypeIds.h). */
export const SpawnWalkerType = Object.freeze({
  architect: 8,
  fireman: 10,
  juggler: 15,
  musician: 16,
  dancer: 17,
  senetPlayer: 18,
  priest: 27,
  dentist: 31,
  physician: 32,
  herbalist: 33,
  missionary: 64,
  waterCarrier: 87,
  constable: 88,
  magistrate: 89,
});
/** Walker action state that a service walker starts with (WalkerActionIds.h, value used by GenericService). */
const ACTION_SERVICE = 8;
/** Walker action state of the clinic walkers, which also patrol (native action 1 with a patrol target). */
const ACTION_CLINIC = 1;
/** Houses-covered limit of the labor seeker check for most spawns (native HasRoadAccess 50). */
const ROAD_LIMIT = 50;
/** Houses-covered limit of the architect, courthouse, police and firehouse spawns (native GenericService 100). */
const SERVICE_LIMIT = 100;

/** Spawn-delay tables by laborer share (native Interval tables, indexed by share band 100, 75, 50, 25, below). */
const FAST_TICKS = Object.freeze([3, 7, 15, 29, 44]);
const MIDDLE_TICKS = Object.freeze([5, 10, 20, 35, 60]);
const VERY_SLOW_TICKS = Object.freeze([7, 15, 30, 60, 90]);
const IMMEDIATE_TICKS = Object.freeze([0, 1, 3, 7, 15]);
/** Delay table of the temple priests (native SpawnPriest ticks). */
const PRIEST_TICKS = Object.freeze([3, 7, 10, 15, 20]);
/** Temple types that send a priest (native SpawnPriest dispatch, WalkerGenerationLive.c). */
const TEMPLE_TYPES = Object.freeze([
  BuildingType.TempleOsiris, BuildingType.TempleRa, BuildingType.TemplePtah, BuildingType.TempleSeth,
  BuildingType.TempleBast, BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa,
  BuildingType.TempleComplexPtah, BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast,
  BuildingType.TempleGod5, BuildingType.TempleComplexGod5,
]);

/**
 * Generic service spawns by building type (GenericService cases of WalkerGenerationLive.c Pass): the walker type,
 * the road-access limit, the delay table, whether an existing walker blocks a new one, the action state and
 * whether the walker patrols.
 * @type {ReadonlyMap<number, {type: number, ticks: readonly number[], checkSlot: boolean, action: number, patrol: boolean}>}
 */
export const GENERIC_SERVICE_SPAWNS = new Map([
  [BuildingType.Conservatory, { type: SpawnWalkerType.musician, ticks: FAST_TICKS, checkSlot: false, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.DanceSchool, { type: SpawnWalkerType.dancer, ticks: MIDDLE_TICKS, checkSlot: false, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.JugglerSchool, { type: SpawnWalkerType.juggler, ticks: FAST_TICKS, checkSlot: false, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.BullfightSchool, { type: SpawnWalkerType.senetPlayer, ticks: VERY_SLOW_TICKS, checkSlot: false, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.ArchitectPost, { limit: SERVICE_LIMIT, type: SpawnWalkerType.architect, ticks: IMMEDIATE_TICKS, checkSlot: true, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.Courthouse, { limit: SERVICE_LIMIT, type: SpawnWalkerType.magistrate, ticks: IMMEDIATE_TICKS, checkSlot: true, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.PoliceStation, { limit: SERVICE_LIMIT, type: SpawnWalkerType.constable, ticks: IMMEDIATE_TICKS, checkSlot: true, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.Firehouse, { limit: SERVICE_LIMIT, type: SpawnWalkerType.fireman, ticks: IMMEDIATE_TICKS, checkSlot: true, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.Physician, { type: SpawnWalkerType.physician, ticks: FAST_TICKS, checkSlot: true, action: ACTION_CLINIC, patrol: true }],
  [BuildingType.Dentist, { type: SpawnWalkerType.dentist, ticks: FAST_TICKS, checkSlot: true, action: ACTION_CLINIC, patrol: true }],
  [BuildingType.Apothecary, { type: SpawnWalkerType.herbalist, ticks: FAST_TICKS, checkSlot: true, action: ACTION_CLINIC, patrol: true }],
]);

/**
 * Delay band of a laborer share (native Interval): -1 when the share is below 1 percent, else the delay of the band.
 * @param {number} share laborer share in percent
 * @param {readonly number[]} ticks delay table of five bands
 * @returns {number} delay in ticks, or -1 when the building does not spawn
 */
export function spawnInterval(share, ticks) {
  if (share < 1) return -1;
  if (share >= 100) return ticks[0];
  if (share >= 75) return ticks[1];
  if (share >= 50) return ticks[2];
  if (share >= 25) return ticks[3];
  return ticks[4];
}

/**
 * Laborer share of a building in percent (native Percent): workers against the laborers the building type needs.
 * @param {Object} state city state with laborConfig
 * @param {{numWorkers: number, buildingType: number}} building building record fields
 * @returns {number} share in percent, 0 when the type needs no laborers
 */
export function laborShare(state, building) {
  const laborers = state.laborConfig?.laborersOf?.(building.buildingType) ?? 0;
  return scaleValueToPercent(building.numWorkers, laborers).value;
}

/**
 * Advances a building's spawn delay counter (native Delayed) and reports whether it passed the band delay.
 * The counter is an unsigned byte that wraps at BYTE_RANGE.
 * @param {Object} state city state with laborConfig
 * @param {{numWorkers: number, buildingType: number, walkerSpawnDelay: number}} building building record (counter updated)
 * @param {readonly number[]} ticks delay table of the service
 * @returns {boolean} true when the building spawns this day
 */
export function spawnDelayPassed(state, building, ticks, halveShare = false) {
  let share = laborShare(state, building);
  if (halveShare) share = Math.trunc(share / 2);
  const interval = spawnInterval(share, ticks);
  if (interval < 0) return false;
  building.walkerSpawnDelay = ((building.walkerSpawnDelay ?? 0) + 1) % BYTE_RANGE;
  return building.walkerSpawnDelay > interval;
}

/**
 * Finds the road tile a building's walkers enter from (native MapHasRoadAccess, game/map/RoadAccess.c): the ring table
 * of its footprint size is walked in order and the usable road tile of the best road network rank wins
 * (recruiterRoadAccess). Without the city state the tiles carry no building records and no network labels, so every
 * usable road tile is unlisted and the first one in ring order wins.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {{x: number, y: number, size: number}} building building footprint fields
 * @param {number} [origin=0] grid index of map tile (0, 0); tile coordinates are map relative
 * @param {Object} [state] city state with buildings and largestRoadNetworks, for the rank of the road networks
 * @returns {{x: number, y: number} | null} the road tile, or null when no ranked road is near
 */
export function findRoadAccess(grids, building, origin = 0, state = null) {
  const view = state ? { ...state, grids } : { grids, mapOrigin: origin };
  return recruiterRoadAccess(view, building.x, building.y, building.size);
}

/** Walker type id of the labor seeker (game/walker/WalkerTypeIds.h Citizen). */
export const LABOR_SEEKER_TYPE = 5;
/** Action state of a new labor seeker (game/building/WorkCamp.c WorkCampSpawnFloodplainWalker). */
const LABOR_SEEKER_ACTION = 1;

/**
 * Keeps one labor seeker for a building (native WorkCampSpawnFloodplainWalker): none for a floodplain farm or in a city
 * without population; a missing walker is created on the given road tile with a patrol target, and a stale second slot
 * (unused walker, other type or other home) is cleared. The native step puts the road result cells back after the
 * patrol search, so the spawns of the building that follow still start at the given tile.
 * @param {Object} state city state with buildings, walkers and city.population
 * @param {Object} building building record (walkerId2 is the labor seeker slot)
 * @param {{x: number, y: number}} road road tile the building's walkers enter from (native road access result)
 * @returns {void}
 */
export function spawnFloodplainWalker(state, building, road) {
  if (isFloodplainFarm(state, building.id) || (state.city?.population ?? 0) < 1) return;
  const slot = building.walkerId2 ?? 0;
  if (slot === 0) {
    const id = createWalkerRecord(state, { type: LABOR_SEEKER_TYPE, x: road.x, y: road.y, direction: 0, owner: building.player ?? 0, maxRoamLength: 0 });
    building.walkerId2 = id;
    const walker = spawnedRecord(state, id);
    walker.actionState = LABOR_SEEKER_ACTION;
    walker.buildingId = building.id;
    if (state.grids?.terrain) patrolSetTarget(state, walker);
    return;
  }
  const walker = state.walkers[slot];
  if (!walker || walker.state === WalkerState.Unused || walker.type !== LABOR_SEEKER_TYPE || walker.buildingId !== building.id) building.walkerId2 = 0;
}

/**
 * Road access with the labor seeker check (native HasRoadAccess): the road tile of the building, and when its houses
 * covered are at most the limit the labor seeker is kept up (spawnFloodplainWalker).
 * @param {Object} state city state with grids
 * @param {Object} building building record
 * @param {number} limit houses-covered limit (native 50 or 100)
 * @returns {{x: number, y: number} | null} the road tile, or null without road access
 */
export function roadAccessChecked(state, building, limit) {
  const road = findRoadAccess(state.grids, building, state.mapOrigin ?? 0, state);
  if (road && (building.housesCovered ?? 0) <= limit) spawnFloodplainWalker(state, building, road);
  return road;
}

/**
 * Whether the walker slot of a building still holds a live walker of the given type that lives in the building
 * (native ValidSlot). A stale slot is cleared.
 * @param {{walkers: Array<Object>}} state city state
 * @param {{id: number, walkerId: number}} building building record (walkerId cleared when stale)
 * @param {number} type walker type that the slot should hold
 * @returns {boolean} true when the slot already holds a walker of the building
 */
export function hasValidSlot(state, building, type) {
  if (building.walkerId <= 0) return false;
  const walker = state.walkers[building.walkerId];
  if (walker && walker.state !== WalkerState.Unused && (walker.type === type || !walker.type) && walker.buildingId === building.id) {
    return true;
  }
  building.walkerId = 0;
  return false;
}

/** Progress on the tile of a new walker (native WalkerCreate). */
const NEW_WALKER_PROGRESS = 15;
/** Mask of the phrase counter draw (native WalkerCreate takes the low two bits of a C runtime rand). */
const PHRASE_COUNTER_MASK = 3;
/** Pixels of one tile in the walker pixel position (native WalkerCreate multiplies the tile by 15). */
const PIXELS_PER_TILE = 15;

/**
 * Whether a free walker id must stay free, because a ferry queue still names it as a passenger or an active ferry path
 * holds it (native WalkerIdIsReserved, game/core/RingQueue.c).
 * @param {Object} state city state with ferryQueues and ferryPaths
 * @param {number} id walker id
 * @returns {boolean} true when no walker may take the id
 */
export function walkerIdIsReserved(state, id) {
  return (state.ferryQueues ?? []).some((queue) => queue && queue.state && queue.passengers?.includes(id))
    || (state.ferryPaths ?? []).some((path) => path && path.active && path.children?.includes(id));
}

/**
 * A walker record with every WalkerField value at zero (the record native WalkerCreate clears).
 * @param {number} id record id
 * @returns {Object} the record, without its alias links
 */
function blankWalkerRecord(id) {
  const record = { id };
  for (const [name, spec] of Object.entries(WalkerField)) {
    // The flight setup is a view over the monument travel fields (linked with the aliases by the callers).
    if (spec.group) continue;
    record[name] = spec.count ? new Array(spec.count).fill(0) : 0;
  }
  return record;
}

/**
 * The walker record a spawn step writes after a create (native: the record of the id WalkerCreate returned). A full
 * walker table returns id 0, and the native spawn steps then write the unused record zero and carry on. A state that
 * holds no record zero gets a detached blank record, so those writes change nothing else.
 * @param {{walkers: Array<Object>}} state city state
 * @param {number} id walker id returned by createWalkerRecord
 * @returns {Object} the walker record
 */
export function spawnedRecord(state, id) {
  return state.walkers[id] ?? linkRecordAliases(blankWalkerRecord(id), WalkerField);
}

/**
 * Creates a walker in the first unused record slot (native WalkerCreate, slot 0 is never used).
 * The record carries every WalkerField value, zero unless set here.
 * @param {{walkers: Array<Object>}} state city state
 * @param {{type: number, x: number, y: number, direction: number, owner: number, maxRoamLength: number}} fields walker values
 * @returns {number} the new walker id, or 0 when the walker table is full
 */
export function createWalkerRecord(state, fields) {
  for (let id = 1; id < state.walkers.length; id += 1) {
    if (state.walkers[id].state !== WalkerState.Unused || walkerIdIsReserved(state, id)) continue;
    const record = blankWalkerRecord(id);
    Object.assign(record, {
      state: WalkerState.Alive,
      owner: fields.owner,
      type: fields.type,
      x: fields.x,
      y: fields.y,
      previousX: fields.x,
      previousY: fields.y,
      destinationX: fields.x,
      destinationY: fields.y,
      sourceX: fields.x,
      sourceY: fields.y,
      gridOffset: (state.mapOrigin ?? 0) + fields.y * GRID_SIZE + fields.x,
      direction: fields.direction,
      maxRoamLength: fields.maxRoamLength,
      crossCountryX: fields.x * PIXELS_PER_TILE,
      crossCountryY: fields.y * PIXELS_PER_TILE,
      isFriendly: 1,
      requestEventId: -1,
      progressOnTile: NEW_WALKER_PROGRESS,
    });
    // The created sequence is the low 16 bits of the running counter (WalkerCreate), then the phrase counters take one C runtime rand.
    const sequence = state.walkerSequence ?? 0;
    record.createdSequence = (sequence << 16) >> 16;
    state.walkerSequence = (sequence + 1) >>> 0;
    state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
    record.phraseCounter = crtRandomNext(state.crtRandom) & PHRASE_COUNTER_MASK;
    record.phraseCityCounter = record.phraseCounter;
    state.walkerNames ??= new Array(WALKER_NAME_COUNTER_COUNT).fill(0);
    setWalkerName(record, state.walkerNames, state.formations);
    state.walkers[id] = linkRecordAliases(record, WalkerField);
    noteClearedRecord(record);
    if (state.grids?.tileChain) attachToTile(state.grids.tileChain, record);
    return id;
  }
  return 0;
}

/** Distance from the temple to its patrol target, in tiles, and the road search distance around the target (native). */
const PATROL_DISTANCE = 8;
const PATROL_ROAD_DISTANCE = 6;
/** Last patrol direction of the cycle; the next one starts over at 0 (native WalkerPatrolSetTarget). */
const PATROL_LAST_DIRECTION = 6;

/**
 * Gives a walker its patrol target (native WalkerPatrolSetTarget): the next of the four points eight tiles around its
 * home building, clamped to the map, and the road within six tiles of that point as the destination; without such a
 * road the walker roams at once. The road search writes the shared result cells of the native, which the next spawn
 * of the same building reads: the road it found, and after a search without a road the tile one past the corner of
 * the last searched box (the scan counters of MapClosestRoadWithinRadius).
 * @param {Object} state city state with buildings, grids and the map size
 * @param {Object} walker walker record with its home building set
 * @returns {{x: number, y: number} | null} the tile the search leaves in the result cells, or null without a home
 */
export function patrolSetTarget(state, walker) {
  const home = state.buildings[walker.buildingId];
  if (!home) return null;
  const map = { origin: state.gridStart ?? state.mapOrigin ?? 0, width: state.mapWidth ?? GRID_SIZE, height: state.mapHeight ?? GRID_SIZE };
  const cycle = home.walkerRoamDirection ?? 0;
  let x = home.x;
  let y = home.y;
  if (cycle === 0) y -= PATROL_DISTANCE;
  else if (cycle === 2) x += PATROL_DISTANCE;
  else if (cycle === 4) y += PATROL_DISTANCE;
  else if (cycle === 6) x -= PATROL_DISTANCE;
  const next = (cycle + 2) % BYTE_RANGE;
  home.walkerRoamDirection = next > PATROL_LAST_DIRECTION ? 0 : next;
  x = Math.min(map.width - 1, Math.max(0, x));
  y = Math.min(map.height - 1, Math.max(0, y));
  walker.progressOnTile = 15;
  walker.roamChoseDestination = 0;
  walker.roamTicksUntilTurn = 255;
  walker.roamTurnDirection = 2;
  const road = roadNear(state, x, y, 1, PATROL_ROAD_DISTANCE);
  if (road >= 0) {
    walker.destinationX = (road - map.origin) % GRID_SIZE;
    walker.destinationY = Math.trunc((road - map.origin) / GRID_SIZE);
    walker.destinationGridOffset = road;
    return { x: walker.destinationX, y: walker.destinationY };
  }
  walker.roamChoseDestination = 1;
  return {
    x: Math.min(x + PATROL_ROAD_DISTANCE, map.width - 1) + 1,
    y: Math.min(y + PATROL_ROAD_DISTANCE, map.height - 1) + 1,
  };
}

/**
 * Creates a service walker at a building's road access and makes it the building's walker slot (native SpawnSlot
 * with Home): the walker's home is the building and its action state is set. The walker's own action sets its roam
 * length. With a full walker table the slot takes id 0.
 * @param {Object} state city state with grids
 * @param {{id: number, player: number, buildingType: number, walkerSpawnDelay: number, walkerId: number}} building building record
 * @param {{type: number, action: number, patrol?: boolean}} spec service spawn entry
 * @returns {number} the new walker id, or 0 when no walker was created
 */
export function spawnServiceWalker(state, building, spec) {
  const road = findRoadAccess(state.grids, building, state.mapOrigin ?? 0, state);
  if (!road) return 0;
  building.walkerSpawnDelay = 0;
  const walkerId = createWalkerRecord(state, {
    type: spec.type,
    x: road.x,
    y: road.y,
    direction: 0,
    owner: building.player ?? 0,
    maxRoamLength: 0,
  });
  building.walkerId = walkerId;
  const walker = spawnedRecord(state, walkerId);
  walker.actionState = spec.action;
  walker.buildingId = building.id;
  if (spec.patrol) patrolSetTarget(state, walker);
  return walkerId;
}

/** Delay of a temple whose type needs no laborers (native SpawnPriest). */
const PRIEST_UNSTAFFED_DELAY = 7;
/** Name counter slot of the Osiris priests; the other gods count down from it (native PriestNameSlotLast). */
const PRIEST_NAME_SLOT_FIRST = 28;
/** Name group of the Osiris priests; the other gods count up from it. */
const PRIEST_NAME_GROUP_FIRST = 266;
/** Names of a priest group; the counter wraps to 0 when it reaches this. */
const PRIEST_NAME_COUNT = 16;
/** Gods with a priest name counter (Osiris to Bast). */
const PRIEST_NAME_GODS = 5;

/**
 * Sends a priest from a temple (native SpawnPriest): only the head part spawns; the temple shows the no-houses problem,
 * needs a free slot and road access (the border of the complex area for a temple complex), sends a labor seeker while
 * at most 50 houses are covered and spawns after its staffing delay. The priest takes the next name of its god and a
 * patrol target.
 * @param {Object} state city state with grids, walkers, laborConfig and walkerNames
 * @param {Object} building temple record
 * @returns {number} the new priest id, or 0
 */
export function spawnPriest(state, building) {
  if (building.prevPartBuildingId) return 0;
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  if (hasValidSlot(state, building, SpawnWalkerType.priest)) return 0;
  const type = building.buildingType;
  const complex = type >= BuildingType.TempleComplexOsiris && type <= BuildingType.TempleComplexBast;
  const road = complex
    ? roadAccessTempleComplex(state, building.x, building.y, building.industryOrientation ?? 0)
    : findRoadAccess(state.grids, building, state.mapOrigin ?? 0, state);
  if (!road) return 0;
  if ((building.housesCovered ?? 0) <= 50) spawnFloodplainWalker(state, building, road);
  const laborers = state.laborConfig?.laborersOf?.(type) ?? 0;
  const delay = laborers <= 0 ? PRIEST_UNSTAFFED_DELAY : spawnInterval(laborShare(state, building), PRIEST_TICKS);
  if (delay < 0) return 0;
  building.walkerSpawnDelay = ((building.walkerSpawnDelay ?? 0) + 1) % BYTE_RANGE;
  if (building.walkerSpawnDelay <= delay) return 0;
  building.walkerSpawnDelay = 0;
  const walkerId = createWalkerRecord(state, {
    type: SpawnWalkerType.priest, x: road.x, y: road.y, direction: 0, owner: building.player ?? 0, maxRoamLength: 0,
  });
  const priest = spawnedRecord(state, walkerId);
  building.walkerId = walkerId;
  priest.actionState = ACTION_CLINIC;
  priest.buildingId = building.id;
  const god = buildingGroupIndex(building);
  if (god >= 0 && god < PRIEST_NAME_GODS) {
    state.walkerNames ??= new Array(WALKER_NAME_COUNTER_COUNT).fill(0);
    const slot = PRIEST_NAME_SLOT_FIRST - god;
    priest.nameId = state.walkerNames[slot];
    state.walkerNames[slot] += 1;
    priest.nameGroup = PRIEST_NAME_GROUP_FIRST + god;
    if (state.walkerNames[slot] >= PRIEST_NAME_COUNT) state.walkerNames[slot] = 0;
  }
  patrolSetTarget(state, priest);
  return walkerId;
}

/**
 * Runs one generic service building of the daily pass (native GenericService): when the slot is free or
 * unchecked, the building has road access and its delay passed, a service walker is created.
 * @param {Object} state city state
 * @param {Object} building building record
 * @param {{type: number, ticks: readonly number[], checkSlot: boolean, action: number}} spec service spawn entry
 * @returns {void}
 */
export function runGenericService(state, building, spec) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  if (spec.checkSlot && hasValidSlot(state, building, spec.type)) return;
  if (!roadAccessChecked(state, building, spec.limit ?? ROAD_LIMIT)) return;
  if (!spawnDelayPassed(state, building, spec.ticks)) return;
  spawnServiceWalker(state, building, spec);
}

/** Action state a missionary starts with (native SpawnSlot action 1, as the water carrier). */
const MISSIONARY_ACTION = 1;
/** Spawn delay the mission post counts up to before it sends a missionary (native walkerSpawnDelay > 1). */
const MISSIONARY_DELAY = 1;

/**
 * Sends a missionary from a mission post (native WalkerGenerationLive MissionPost): the post needs road access and a
 * city population, its slot must be free, and its spawn delay must pass; the missionary takes a patrol target. The walker's roam length is set by its own
 * update (natives.js), so the spawn keeps the default.
 * @param {Object} state city state with grids, city.population and walkers
 * @param {{id: number, player: number, walkerId: number, walkerSpawnDelay: number}} building mission post record
 * @returns {number} the new walker id, or 0 when no missionary was sent
 */
export function spawnMissionary(state, building) {
  if (hasValidSlot(state, building, SpawnWalkerType.missionary)) return 0;
  if (!findRoadAccess(state.grids, building, state.mapOrigin ?? 0, state)) return 0;
  if ((state.city?.population ?? 0) <= 0) return 0;
  state.city.walkerGenerationSpawnGate = 1;
  building.walkerSpawnDelay = (building.walkerSpawnDelay ?? 0) + 1;
  if (building.walkerSpawnDelay <= MISSIONARY_DELAY) return 0;
  const walkerId = spawnAtRoad(state, building, SpawnWalkerType.missionary, MISSIONARY_ACTION, true);
  building.walkerId = walkerId;
  return walkerId;
}

/** Delay table of the water carrier spawn (WalkerGenerationLive.c SpawnWaterCarrier). */
const WATER_CARRIER_TICKS = Object.freeze([1, 3, 7, 15, 29]);
/** Action state a water carrier starts with (native SpawnSlot action 1). */
const WATER_CARRIER_ACTION = 1;
/** Desirability below which the water carrier spawn share is halved (WalkerGenerationLive.c SpawnWaterCarrier). */
const WATER_CARRIER_LOW_DESIRABILITY = 30;

/**
 * Spawns a water carrier from a water supply (native SpawnWaterCarrier): the supply first refreshes its groundwater
 * access and image (waterSupplyImage.js) and shows the no-houses problem; it needs road access and groundwater (a
 * labor seeker goes out while at most 50 houses are covered), its slot must be free, and its laborer-share delay must have passed. A carrier patrols like a priest
 * (native SpawnSlot patrol flag); the share is halved where the desirability is below 30. The camp floodplain walker
 * is spawnFloodplainWalker.
 * @param {Object} state city state with grids, walkers, laborConfig and desirabilityGrid
 * @param {Object} building water supply record
 * @returns {void}
 */
export function spawnWaterCarrier(state, building) {
  updateWaterSupplyImage(state, building);
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  if (hasValidSlot(state, building, SpawnWalkerType.waterCarrier)) return;
  const road = findRoadAccess(state.grids, building, state.mapOrigin ?? 0, state);
  if (!road || !building.waterAccessState) return;
  if ((building.housesCovered ?? 0) <= 50) spawnFloodplainWalker(state, building, road);
  const desirability = state.desirabilityGrid?.[(state.mapOrigin ?? 0) + building.y * GRID_SIZE + building.x] ?? 0;
  if (!spawnDelayPassed(state, building, WATER_CARRIER_TICKS, desirability < WATER_CARRIER_LOW_DESIRABILITY)) return;
  spawnServiceWalker(state, building, { type: SpawnWalkerType.waterCarrier, action: WATER_CARRIER_ACTION, patrol: true });
}

/** Delay table of the slow stocked spawns (WalkerGenerationLive.c slow). */
const SLOW_TICKS = Object.freeze([7, 15, 30, 50, 80]);
/** Delay table of the triple entertainment spawn (WalkerGenerationLive.c triple). */
const TRIPLE_TICKS = Object.freeze([6, 12, 20, 40, 70]);
/** Walker type ids of the spawned entertainers, gatherers and hunters (game/walker/WalkerTypeIds.h). */
const JUGGLER_TYPE = 15;
const MUSICIAN_TYPE = 16;
const DANCER_TYPE = 17;
const SENET_PLAYER_TYPE = 18;
const ZOOKEEPER_TYPE = 105;
const LUMBERJACK_SPAWN_TYPE = 75;
const REED_GATHERER_SPAWN_TYPE = 90;
const HUNTER_SPAWN_TYPE = 73;
const CART_PUSHER_TYPE = 4;
/** Action state of the stocked and venue entertainers: they start roaming (native SpawnSlot action 12). */
const ENTERTAINER_ROAMING = 12;
const LOOKING_FOR_TREE = 8;
const LOOKING_FOR_REEDS = 8;
const HUNTER_RESTING = 14;
const CART_PUSHER_WAITING = 8;
/** Ticks a cart pusher waits at a gatherer before it moves (WalkerGenerationLive.c Gatherers). */
const CART_WAIT_TICKS = 30;
/** Direction a new cart pusher faces (the native SpawnCart passes 4). */
const CART_DIRECTION = 4;
/** Wood and reed stock needed for a cart load (Gatherers: 100 wood, more than 50 reeds). */
const WOOD_CART_STOCK = 100;
const REED_CART_STOCK = 50;
/** Storage limit of a gatherer's stock (Gatherers and StockGatherers: 500). */
const GATHERER_STORE_LIMIT = 500;
/** Gatherer count above which the byte counter is recounted from the living walkers (Gatherers: more than 5). */
const MAX_TRUSTED_GATHERER_COUNT = 5;
/** God group of Osiris, whose temple complex upgrade 2 doubles a hunting lodge's meat cart (StockGatherers). */
const OSIRIS_GOD = 0;

/**
 * Counts the living walkers of a type that work for a building (native WalkerCountAssignedToBuilding).
 * @param {Object} state city state with walkers
 * @param {number} buildingId building id
 * @param {number} type walker type id
 * @returns {number} the number of walkers of the type assigned to the building
 */
export function countAssignedWalkers(state, buildingId, type) {
  let count = 0;
  for (const walker of state.walkers) {
    if (walker && walker.state === WalkerState.Alive && walker.type === type && walker.buildingId === buildingId) count += 1;
  }
  return count;
}

/**
 * Places a new walker at the tile of the latest road search and sets its home and action (native Spawn with atBuilding
 * false, then Home). The native reads the shared result cells of the road searches at the moment of the create: the
 * road access of the building, unless another search ran since. A caller whose spawns follow each other passes that
 * tile as `cells`; the patrol search of the new walker then rewrites it for the next spawn. Without `cells` the walker
 * starts at the road access of the building.
 * @param {Object} state city state with grids and mapOrigin
 * @param {Object} building building record the walker belongs to
 * @param {number} type walker type id
 * @param {number} action action state the walker starts with
 * @param {boolean} [patrol=false] whether the walker takes a patrol target (native SpawnSlot with patrol)
 * @param {{x: number, y: number} | null} [cells=null] tile of the latest search, updated by the patrol search
 * @returns {number} the new walker id, or 0 when no road or no free walker slot exists
 */
export function spawnAtRoad(state, building, type, action, patrol = false, cells = null) {
  const road = cells ?? findRoadAccess(state.grids, building, state.mapOrigin ?? 0, state);
  if (!road) return 0;
  building.walkerSpawnDelay = 0;
  const walkerId = createWalkerRecord(state, { type, x: road.x, y: road.y, direction: 0, owner: building.player ?? 0, maxRoamLength: 0 });
  const walker = spawnedRecord(state, walkerId);
  walker.actionState = action;
  walker.buildingId = building.id;
  if (patrol) {
    const left = patrolSetTarget(state, walker);
    if (cells && left) {
      cells.x = left.x;
      cells.y = left.y;
    }
  }
  return walkerId;
}

/**
 * Creates a cart pusher waiting at its producer with one load (native SpawnCart): it starts on the road access tile
 * facing direction 4. The callers keep the road search, the slot, the accumulators and the temple bonus.
 * @param {Object} state city state with walkers
 * @param {Object} building producer building record
 * @param {{x: number, y: number}} road road access tile of the producer
 * @param {number} resource resource the cart carries
 * @param {number} amount amount the cart carries
 * @param {number} [id] producer building id (the record's id by default)
 * @returns {number} the walker id, 0 when the walker table is full
 */
export function spawnCart(state, building, road, resource, amount, id = building.id) {
  const walkerId = createWalkerRecord(state, { type: CART_PUSHER_TYPE, x: road.x, y: road.y, direction: CART_DIRECTION,
    owner: building.player ?? 0, maxRoamLength: 0 });
  const cart = spawnedRecord(state, walkerId);
  cart.actionState = CART_PUSHER_WAITING;
  cart.resourceId = resource;
  cart.buildingId = id;
  cart.waitTicks = CART_WAIT_TICKS;
  cart.carriedAmount = amount & 65535;
  return walkerId;
}

/**
 * Spawns the entertainers of a school or a venue (native Entertainment): a booth (1), a bandstand (2) or a pavilion (3)
 * spawns a juggler, a musician and a dancer when their show days and supplies allow it. The entertainers a pavilion
 * sends in one pass follow each other through the road result cells: the first starts at the road access, each next
 * one at the tile the patrol search of the one before left (the road near that patrol point).
 * @param {Object} state city state
 * @param {Object} building venue building record
 * @param {number} count venue count of native Entertainment (1 booth, 2 bandstand, 3 pavilion)
 * @returns {void}
 */
export function spawnEntertainers(state, building, count) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  if (building.prevPartBuildingId) return;
  if (count === 1 && hasValidSlot(state, building, JUGGLER_TYPE)) return;
  const road = roadAccessChecked(state, building, 50);
  if (!road) return;
  const cells = { x: road.x, y: road.y };
  if (count === 1) {
    if (spawnDelayPassed(state, building, FAST_TICKS) && building.jugglerShowDays) {
      building.walkerId = spawnAtRoad(state, building, JUGGLER_TYPE, ENTERTAINER_ROAMING, true, cells);
    }
    return;
  }
  if (building.bazaarPotterySupply && building.bazaarJewelrySupply && (count === 2 || building.bazaarLinenSupply)) return;
  if (!spawnDelayPassed(state, building, count === 2 ? FAST_TICKS : TRIPLE_TICKS)) return;
  if (building.jugglerShowDays && !building.bazaarPotterySupply) {
    building.bazaarPotterySupply = spawnAtRoad(state, building, JUGGLER_TYPE, ENTERTAINER_ROAMING, true, cells);
    if (count === 2) return;
  }
  if (building.musicianShowDays && !building.bazaarJewelrySupply) {
    building.bazaarJewelrySupply = spawnAtRoad(state, building, MUSICIAN_TYPE, ENTERTAINER_ROAMING, true, cells);
  }
  if (count === 3 && building.dancerShowDays && !building.bazaarLinenSupply) {
    building.bazaarLinenSupply = spawnAtRoad(state, building, DANCER_TYPE, ENTERTAINER_ROAMING, true, cells);
  }
}

/**
 * Spawns a stocked entertainer at a senet house or a zoo (native Stocked): the building pays the walker cost from its
 * stored goods (and from the secondary stock for the zoo) on the slow delay.
 * @param {Object} state city state with buildingModels (walkerCost per building type)
 * @param {Object} building senet house or zoo record
 * @param {number} type walker type id (senet player or zookeeper)
 * @param {boolean} second whether the zoo's secondary input stock also pays the cost
 * @returns {void}
 */
export function spawnStockedEntertainer(state, building, type, second) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  if (hasValidSlot(state, building, type)) return;
  if (!hasRoadAccessNear(state, building, 50) || !spawnDelayPassed(state, building, SLOW_TICKS)) return;
  const cost = state.buildingModels?.[building.buildingType]?.walkerCost ?? 0;
  if ((building.storedAmount ?? 0) < cost || (second && (building.secondaryInputStock ?? 0) < cost)) return;
  building.storedAmount = (building.storedAmount ?? 0) - cost;
  if (second) building.secondaryInputStock = (building.secondaryInputStock ?? 0) - cost;
  building.walkerId = spawnAtRoad(state, building, type, ENTERTAINER_ROAMING, true);
}

/** Spawn delay table of the school and the library (StockedPatrol expensive). */
const EXPENSIVE_TICKS = Object.freeze([5, 10, 25, 50, 100]);
/** Walker types of the stocked patrols: teacher, librarian and embalmer (StockedPatrol 29, 30, 34). */
const STOCKED_PATROL_TYPES = Object.freeze({
  [BuildingType.ScribalSchool]: 29,
  [BuildingType.Library]: 30,
  [BuildingType.Mortuary]: 34,
});
/** Temple complex god and upgrade that cut the stock cost (TempleBonus: Seth altar for the mortuary, Ptah oracle else). */
const SETH_GOD = 3;
const PTAH_GOD = 2;
/** Tutorial mission of the school flag and the flags it reads and sets (genTutorialMission 4, flags 11 and 12). */
const SCHOOL_TUTORIAL_MISSION = 4;
const TUTORIAL_READY_FLAG = 11;
const TUTORIAL_SCHOOL_FLAG = 12;
/** Action state of a stocked patrol walker (native Home action 1, the service roamer roaming). */
const STOCKED_PATROL_ACTION = 1;

/**
 * Whether the temple complex of the city has the god and the upgrade that cut a spawn cost (native TempleBonus).
 * @param {Object} state city state with city.templeComplexPlaced, city.templeComplexBuildingId and buildings
 * @param {number} god god index (BuildingGroupIndex)
 * @param {number} upgrade upgrade 1 or 2 (TempleUpgradePresent: 3 means both)
 * @returns {boolean} true when the bonus applies
 */
function templeBonus(state, god, upgrade) {
  const city = state.city ?? {};
  if (!city.templeComplexPlaced) return false;
  const complex = state.buildings[city.templeComplexBuildingId];
  if (buildingGroupIndex(complex) !== god) return false;
  const current = complex.templeUpgrade ?? 0;
  return current === 3 || current === upgrade;
}

/**
 * Spawns the teacher of a scribal school, the librarian of a library or the embalmer of a mortuary (native
 * StockedPatrol): the building's slot must be free, it needs road access and its delay; the walker costs the model's
 * walker cost from the stock (papyrus or linen), cut by the Ptah or Seth temple complex upgrade. The first school
 * walker of the tutorial mission sets its tutorial flag.
 * @param {Object} state city state
 * @param {Object} building school, library or mortuary record
 * @returns {void}
 */
export function spawnStockedPatrol(state, building) {
  const mortuary = building.buildingType === BuildingType.Mortuary;
  const type = STOCKED_PATROL_TYPES[building.buildingType];
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = 2;
  if (hasValidSlot(state, building, type)) return;
  if (!hasRoadAccessNear(state, building, 50)) return;
  if (!spawnDelayPassed(state, building, mortuary ? FAST_TICKS : EXPENSIVE_TICKS)) return;
  let cost = state.buildingModels?.[building.buildingType]?.walkerCost ?? 0;
  if (templeBonus(state, mortuary ? SETH_GOD : PTAH_GOD, mortuary ? 1 : 2)) {
    const bonusType = mortuary ? BuildingType.TempleComplexSeth : BuildingType.TempleComplexPtah;
    cost = adjustByPercentage(cost, state.buildingModels?.[bonusType]?.walkerCost ?? 0);
  }
  if ((building.storedAmount ?? 0) < cost) return;
  building.storedAmount = ((building.storedAmount - cost) << 16) >> 16;
  building.walkerSpawnDelay = 0;
  const flags = state.tutorialFlags ?? [];
  if (building.buildingType === BuildingType.ScribalSchool && !state.scenarioMode
    && state.missionId === SCHOOL_TUTORIAL_MISSION && !flags[TUTORIAL_SCHOOL_FLAG] && flags[TUTORIAL_READY_FLAG]) {
    state.tutorialCounter = 0;
    setTutorialFlag(state, TUTORIAL_SCHOOL_FLAG);
  }
  building.walkerId = spawnAtRoad(state, building, type, STOCKED_PATROL_ACTION, true);
}

/** Walker type and starting action of the tax collector (TaxCollectorWalker, Home action 8). */
const TAX_COLLECTOR_TYPE = 7;
const TAX_COLLECTOR_ACTION = 8;

/**
 * Runs the tax collector case of a palace or a tax collector building (native WalkerGenerationLive palace case): the
 * slot, road access and the immediate delay of the building's labor share are checked; when the delay passes, a tax
 * office (not a palace) sends a tax collector, provided the palace of the city has workers.
 * @param {Object} state city state with city.palaceBuildingId, buildings and laborConfig
 * @param {Object} building palace or tax collector record
 * @returns {void}
 */
export function spawnTaxCollector(state, building) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = 2;
  if (hasValidSlot(state, building, TAX_COLLECTOR_TYPE)) return;
  if (!hasRoadAccessNear(state, building, 50)) return;
  const delay = spawnInterval(laborShare(state, building), IMMEDIATE_TICKS);
  if (delay < 0) return;
  const palace = state.buildings[state.city?.palaceBuildingId ?? 0];
  const palaceShare = palace ? laborShare(state, palace) : 0;
  building.walkerSpawnDelay = ((building.walkerSpawnDelay ?? 0) + 1) % BYTE_RANGE;
  if (building.walkerSpawnDelay <= delay) return;
  building.walkerSpawnDelay = 0;
  const office = building.buildingType === BuildingType.TaxCollector || building.buildingType === BuildingType.TaxCollectorUp;
  if (!office || palaceShare <= 0) return;
  building.walkerId = spawnAtRoad(state, building, TAX_COLLECTOR_TYPE, TAX_COLLECTOR_ACTION, false);
}

/** Walker type, facing and starting action of the noble a manor sends (Scribe, Spawn direction 4, Home action 1). */
const NOBLE_TYPE = 40;
const NOBLE_DIRECTION = 4;
const NOBLE_ACTION = 1;
/** Spawn delay of a manor's noble (walkerSpawnDelay > 40). */
const NOBLE_DELAY = 40;

/**
 * Sends a noble from a manor or an estate (native WalkerGenerationLive manor case): with road access, once its delay
 * passes 40 and no other manor sent one in this pass, the noble starts at the road tile, facing 4, and patrols.
 * @param {Object} state city state with grids, walkers and specialSpawned
 * @param {Object} building manor or estate record
 * @returns {void}
 */
export function spawnNoble(state, building) {
  const road = findRoadAccess(state.grids, building, state.mapOrigin ?? 0, state);
  if (!road) return;
  building.walkerSpawnDelay = ((building.walkerSpawnDelay ?? 0) + 1) % BYTE_RANGE;
  if (building.walkerSpawnDelay <= NOBLE_DELAY || state.specialSpawned) return;
  building.walkerSpawnDelay = 0;
  state.specialSpawned = 1;
  const walkerId = createWalkerRecord(state, { type: NOBLE_TYPE, x: road.x, y: road.y, direction: NOBLE_DIRECTION,
    owner: building.player ?? 0, maxRoamLength: 0 });
  const noble = spawnedRecord(state, walkerId);
  noble.actionState = NOBLE_ACTION;
  noble.buildingId = building.id;
  patrolSetTarget(state, noble);
}

/**
 * Whether a building has a road within the road-access limit of its footprint (native HasRoadAccess with a limit).
 * @param {Object} state city state with grids
 * @param {Object} building building record
 * @param {number} limit houses-covered limit of the native check (kept for the call sites)
 * @returns {boolean} true when a road tile touches the building
 */
function hasRoadAccessNear(state, building, limit) {
  return roadAccessChecked(state, building, limit) !== null;
}

/**
 * Wraps a value to a signed 16-bit record field (the native int16_t building fields).
 * @param {number} value the value
 * @returns {number} the wrapped value
 */
function int16(value) {
  return (value << 16) >> 16;
}

/**
 * Brings the gatherer count of a building back to its living walkers when the byte counter went past 5 (native
 * WalkerCountAssignedToBuilding recount of Gatherers and StockGatherers).
 * @param {Object} state city state with walkers
 * @param {Object} building gatherer building record
 * @param {number} type gatherer walker type
 * @returns {void}
 */
function recountGatherers(state, building, type) {
  if ((building.assignedWalkerCount ?? 0) > MAX_TRUSTED_GATHERER_COUNT) {
    building.assignedWalkerCount = countAssignedWalkers(state, building.id, type) & 255;
  }
}

/**
 * Spawns the gatherers of a woodcutter or a reed gatherer (native Gatherers): nothing while the city stops the
 * building's resource; a cart pusher carries 100 of the stock home, and the gatherers are kept up to the count the
 * laborers allow, counted by the building's assigned-walker byte (each walker deletion lowers it).
 * @param {Object} state city state with rng, city.resourcePermissions and the treesFound and reedsFound flags
 * @param {Object} building woodcutter or reed gatherer record
 * @param {boolean} wood true for the woodcutter, false for the reed gatherer
 * @returns {void}
 */
export function spawnGatherers(state, building, wood) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = 2;
  const road = roadAccessChecked(state, building, 50);
  if (!road) return;
  if ((state.city?.resourcePermissions?.[building.resourceId] ?? 0) !== 0) return;
  const share = laborShare(state, building);
  if (share < 1) return;
  const type = wood ? LUMBERJACK_SPAWN_TYPE : REED_GATHERER_SPAWN_TYPE;
  let want = wood ? (share >= 100 ? 3 : share >= 50 ? 2 : 1) : (share >= 100 ? 5 : share >= 75 ? 4 : share >= 50 ? 2 : 1);
  const stock = building.storedAmount ?? 0;
  const cartStock = wood ? stock >= WOOD_CART_STOCK : stock > REED_CART_STOCK;
  if (!hasValidSlot(state, building, CART_PUSHER_TYPE) && cartStock) {
    building.walkerId = spawnCart(state, building, road, wood ? ResourceId.Wood : ResourceId.Reeds, WOOD_CART_STOCK);
    building.storedAmount = int16(stock - WOOD_CART_STOCK);
    if (wood) building.resourceId = ResourceId.Wood;
  }
  const cost = wood ? 25 : 50;
  const space = GATHERER_STORE_LIMIT - (building.storedAmount ?? 0);
  if (want * cost > space) want = Math.trunc(space / cost);
  recountGatherers(state, building, type);
  if (wood) {
    if ((building.assignedWalkerCount ?? 0) >= want || !state.treesFound) return;
    building.walkerSpawnDelay = 0;
  } else {
    building.walkerSpawnDelay = 0;
    if (!state.reedsFound) return;
  }
  while ((building.assignedWalkerCount ?? 0) < want) {
    const id = spawnAtRoad(state, building, type, wood ? LOOKING_FOR_TREE : LOOKING_FOR_REEDS, false, road);
    const wait = state.rng.advance().random1_15Bit % 30;
    building.assignedWalkerCount = ((building.assignedWalkerCount ?? 0) + 1) & 255;
    spawnedRecord(state, id).waitTicks = wait;
  }
}

/**
 * Keeps the hunters of a hunting lodge at the count the laborers allow (native StockGatherers): a cart pusher carries
 * 100 meat out (200 with the Osiris temple complex upgrade 2) and counts as an import, then the hunters are spawned
 * resting, counted by the lodge's assigned-walker byte.
 * @param {Object} state city state with rng and city
 * @param {Object} building hunting lodge record
 * @returns {void}
 */
export function spawnHunters(state, building) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = 2;
  const road = roadAccessChecked(state, building, 100);
  if (!road) return;
  const share = laborShare(state, building);
  if (share < 1) return;
  let want = share >= 100 ? 3 : share >= 75 ? 2 : share >= 25 ? 1 : 0;
  if (!hasValidSlot(state, building, CART_PUSHER_TYPE) && (building.storedAmount ?? 0) > 0) {
    const cartId = spawnCart(state, building, road, ResourceId.GameMeat, WOOD_CART_STOCK);
    if (state.city) state.city.importsAccumulator = ((state.city.importsAccumulator ?? 0) + WOOD_CART_STOCK) >>> 0;
    building.walkerId = cartId;
    if (templeBonus(state, OSIRIS_GOD, 2)) {
      const cart = spawnedRecord(state, cartId);
      cart.carriedAmount = (cart.carriedAmount * 2) & 65535;
    }
    building.storedAmount = int16((building.storedAmount ?? 0) - WOOD_CART_STOCK);
    building.resourceId = ResourceId.GameMeat;
  }
  const space = GATHERER_STORE_LIMIT - (building.storedAmount ?? 0);
  if (want * WOOD_CART_STOCK > space) want = Math.trunc(space / WOOD_CART_STOCK);
  recountGatherers(state, building, HUNTER_SPAWN_TYPE);
  if ((building.assignedWalkerCount ?? 0) >= want) return;
  building.walkerSpawnDelay = 0;
  while ((building.assignedWalkerCount ?? 0) < want) {
    const id = spawnAtRoad(state, building, HUNTER_SPAWN_TYPE, HUNTER_RESTING, false, road);
    const wait = state.rng.advance().random1_15Bit & 31;
    spawnedRecord(state, id).waitTicks = wait;
    building.assignedWalkerCount = ((building.assignedWalkerCount ?? 0) + 1) & 255;
  }
}

/** Steps run before the building pass of the walker generation (registered by modules that own such a prelude). */
const generationPreludes = [];
/** Spawn steps of building types owned by other modules, run after the generic spawns of the building (native dispatch). */
const buildingSpawnHooks = new Map();

/**
 * Registers a step that runs before the building pass of the walker generation (native Prelude of WalkerGenerationLive).
 * @param {function(Object): void} step step taking the city state
 * @returns {void}
 */
export function registerGenerationPrelude(step) { generationPreludes.push(step); }

/**
 * Registers the spawn step of one building type in the walker generation building pass.
 * @param {number} buildingType building type id
 * @param {function(Object, Object): void} step step taking the city state and the building record
 * @returns {void}
 */
export function registerBuildingSpawn(buildingType, step) { buildingSpawnHooks.set(buildingType, step); }
/* Temples run the native SpawnPriest step. */
for (const type of TEMPLE_TYPES) registerBuildingSpawn(type, spawnPriest);

/** Problem flag of a building that covers no houses (native Warning: problemFlag 2). */
const PROBLEM_NO_HOUSES = 2;
/** Walker types of the boats of the transport and warship wharves (native 77 TransportShip and 78 Warship). */
const TRANSPORT_SHIP_WALKER = 77;
const WARSHIP_WALKER = 78;

/**
 * Generation step of a building that only keeps its labor seeker (the native WaterLift and MilitaryAcademy case):
 * the no-houses problem, then the road check that keeps the seeker while at most 100 houses are covered.
 * @param {Object} state city state with grids
 * @param {Object} building building record
 * @returns {void}
 */
function spawnSeekerOnly(state, building) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  roadAccessChecked(state, building, 100);
}

/**
 * Generation step of a transport or warship wharf (native TransportWharf and WarshipWharf case): the no-houses problem,
 * the wharf forgets a boat that is no longer alive or no longer its kind, and the road check keeps the labor seeker
 * while at most 50 houses are covered.
 * @param {Object} state city state with walkers and grids
 * @param {Object} building wharf building record
 * @returns {void}
 */
function spawnWharf(state, building) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  const boat = building.boatWalkerId ?? 0;
  const kind = building.buildingType === BuildingType.TransportWharf ? TRANSPORT_SHIP_WALKER : WARSHIP_WALKER;
  const walker = state.walkers[boat];
  if (boat && (walker?.state !== WalkerState.Alive || walker?.type !== kind)) building.boatWalkerId = 0;
  roadAccessChecked(state, building, 50);
}

/** Walker types of the fishing wharf: its boat (native FishingBoat) and its fish cart (native DeliveryMan). */
const FISHING_BOAT_WALKER = 25;
const FISH_CART_WALKER = 4;
/** Fish of one catch, doubled by the Osiris temple complex upgrade 2 (native TempleBonus(0, 2)). */
const FISH_CATCH = 100;
const FISH_CATCH_BLESSED = 200;
/** Temple complex upgrade of Osiris that doubles the catch (native TempleBonus(0, 2)). */
const OSIRIS_CATCH_UPGRADE = 2;

/**
 * Generation step of a fishing wharf (native GoldCarrier): the no-houses problem, the wharf forgets a boat that is no
 * longer alive or no longer a fishing boat, and once a boat has unloaded (walkerSpawnDelay set) a fish cart leaves from
 * the road access with the catch: 100 fish, 200 with the Osiris temple complex upgrade. The catch counts toward the
 * yearly exports of the city.
 * @param {Object} state city state with walkers, grids and city
 * @param {Object} building fishing wharf building record
 * @returns {void}
 */
function spawnFishCart(state, building) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  const boat = building.boatWalkerId ?? 0;
  const walker = state.walkers[boat];
  if (boat && (walker?.state !== WalkerState.Alive || walker?.type !== FISHING_BOAT_WALKER)) building.boatWalkerId = 0;
  const road = roadAccessChecked(state, building, 50);
  if (!road || hasValidSlot(state, building, FISH_CART_WALKER) || !building.walkerSpawnDelay) return;
  building.walkerSpawnDelay = 0;
  building.wharfCatches = 0;
  if (state.city) state.city.exportsAccumulator = ((state.city.exportsAccumulator ?? 0) + FISH_CATCH) >>> 0;
  building.resourceId = ResourceId.Fish;
  const id = spawnCart(state, building, road, ResourceId.Fish, FISH_CATCH);
  if (templeBonus(state, OSIRIS_GOD, OSIRIS_CATCH_UPGRADE)) spawnedRecord(state, id).carriedAmount = FISH_CATCH_BLESSED;
  building.walkerId = id;
}

/** Image group of the native crops stages (the native genGroups[325], GenNativeCrops). */
const NATIVE_CROPS_GROUP = 325;

/**
 * Generation step of native crops (native GenNativeCrops through NativeCropsAdvance): the crops move on one stage.
 * @param {Object} state city state with grids and evolveContext.imageContext
 * @param {Object} building native crops building record
 * @returns {void}
 */
function advanceNativeCrops(state, building) {
  nativeCropsAdvance(state, building.id, groupRuntimeId(state.evolveContext?.imageContext, NATIVE_CROPS_GROUP));
}

/**
 * Generation step of a fort (native GenRecruitType, FormationUpdateRecruitType): the legion of the fort sets the recruit
 * type it asks for, in building order with the recruiters of the same pass.
 * @param {Object} state city state with formations and walkers
 * @param {Object} building fort building record
 * @returns {void}
 */
function updateFortRecruit(state, building) {
  if (!state.formations?.length || !(building.formationId > 0)) return;
  const legion = state.formations[building.formationId];
  if (legion) updateRecruitType(legion, building, state.walkers);
}

/** Building types with an entertainer, gatherer or hunter spawn (native Pass cases not in GENERIC_SERVICE_SPAWNS). */
export const SPECIAL_SPAWNS = Object.freeze({
  [BuildingType.Booth]: (state, building) => spawnEntertainers(state, building, 1),
  [BuildingType.Bandstand]: (state, building) => spawnEntertainers(state, building, 2),
  [BuildingType.Pavilion]: (state, building) => spawnEntertainers(state, building, 3),
  [BuildingType.SenetHouse]: (state, building) => spawnStockedEntertainer(state, building, SENET_PLAYER_TYPE, false),
  [BuildingType.Zoo]: (state, building) => spawnStockedEntertainer(state, building, ZOOKEEPER_TYPE, true),
  [BuildingType.WoodCutter]: (state, building) => spawnGatherers(state, building, true),
  [BuildingType.ReedGatherer]: (state, building) => spawnGatherers(state, building, false),
  [BuildingType.HuntingLodge]: (state, building) => spawnHunters(state, building),
  [BuildingType.WaterSupply]: (state, building) => spawnWaterCarrier(state, building),
  [BuildingType.MissionPost]: (state, building) => spawnMissionary(state, building),
  [BuildingType.ScribalSchool]: (state, building) => spawnStockedPatrol(state, building),
  [BuildingType.HouseCommonManor]: (state, building) => spawnNoble(state, building),
  [BuildingType.HouseSpaciousManor]: (state, building) => spawnNoble(state, building),
  [BuildingType.HouseElegantManor]: (state, building) => spawnNoble(state, building),
  [BuildingType.HouseStatelyManor]: (state, building) => spawnNoble(state, building),
  [BuildingType.HouseModestEstate]: (state, building) => spawnNoble(state, building),
  [BuildingType.HousePalatialEstate]: (state, building) => spawnNoble(state, building),
  [BuildingType.VillagePalace]: (state, building) => spawnTaxCollector(state, building),
  [BuildingType.TownPalace]: (state, building) => spawnTaxCollector(state, building),
  [BuildingType.VillagePalaceUp]: (state, building) => spawnTaxCollector(state, building),
  [BuildingType.TownPalaceUp]: (state, building) => spawnTaxCollector(state, building),
  [BuildingType.CityPalace]: (state, building) => spawnTaxCollector(state, building),
  [BuildingType.TaxCollector]: (state, building) => spawnTaxCollector(state, building),
  [BuildingType.TaxCollectorUp]: (state, building) => spawnTaxCollector(state, building),
  [BuildingType.Library]: (state, building) => spawnStockedPatrol(state, building),
  [BuildingType.Mortuary]: (state, building) => spawnStockedPatrol(state, building),
  [BuildingType.Recruiter]: (state, building) => spawnFromRecruiter(state, building.id),
  [BuildingType.Dock]: (state, building) => spawnDockPushers(state, building),
  [BuildingType.DockUp]: (state, building) => spawnDockPushers(state, building),
  [BuildingType.FishingWharf]: spawnFishCart,
  [BuildingType.NativeCrops]: advanceNativeCrops,
  [BuildingType.Fort]: updateFortRecruit,
  [BuildingType.TransportWharf]: spawnWharf,
  [BuildingType.WarshipWharf]: spawnWharf,
  [BuildingType.WaterLift]: spawnSeekerOnly,
  [BuildingType.MilitaryAcademy]: spawnSeekerOnly,
  [BuildingType.MilitaryAcademy2]: spawnSeekerOnly,
  [BuildingType.MilitaryAcademy3]: spawnSeekerOnly,
});

/**
 * Runs the walker spawns of the daily tick for every building in use, in building order (native
 * WalkerGenerationLive). Buildings are skipped when the city has no terrain grid, because road access needs it.
 * @param {Object} state city state with buildings, walkers, grids.terrain and laborConfig
 * @returns {number} number of walkers created this day
 */
export function spawnWalkers(state) {
  if (!state?.buildings || !state.walkers || !state.grids?.terrain) return 0;
  /* The prelude clears the flag of the one noble a pass may send (native Prelude specialSpawned), the Osiris harvest
   * flag (resetPlayerFlag, set by a doubled harvest) and counts down the soldiers the recruiter may still take. */
  state.specialSpawned = 0;
  state.osirisDoubleYieldUsed = false;
  if ((state.soldiersAvailable ?? 0) > 0) state.soldiersAvailable -= 1;
  for (const prelude of generationPreludes) prelude(state);
  const before = state.walkers.filter((walker) => walker && walker.state !== WalkerState.Unused).length;
  let marketSerial = 0;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building || building.state !== BuildingState.InUse) continue;
    // Native Pass: every building but a storage room starts the pass with no problem shown.
    if (building.buildingType !== BuildingType.StorageRoom) building.problemFlag = 0;
    if (building.buildingType === BuildingType.Bazaar || building.buildingType === BuildingType.BazaarUp) {
      marketSerial += 1;
      spawnMarket(state, building, marketSerial);
      continue;
    }
    const spec = GENERIC_SERVICE_SPAWNS.get(building.buildingType);
    if (spec) runGenericService(state, building, spec);
    const special = SPECIAL_SPAWNS[building.buildingType];
    if (special) special(state, building);
    buildingSpawnHooks.get(building.buildingType)?.(state, building);
  }
  // Native end of the pass: a harvest doubled by Osiris uses up the blessing.
  if (state.osirisDoubleYieldUsed) state.city.osirisDoubleFarmYield = 0;
  const after = state.walkers.filter((walker) => walker && walker.state !== WalkerState.Unused).length;
  return after - before;
}
