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
 * Not ported yet: the patrol target of the clinic walkers, the stocked and entertainment spawns (they need the
 * stored goods, the show days and the bazaar slots), the priest, tax collector, water, granary, market, guild,
 * camp, dock, ferry, shipwright, gatherer and recruit spawns, and the missionary (it needs the population and the
 * spawn gate). The labor seeker is not spawned here: the native creates it from the house service visit
 * (game/population/ServiceProvision.c, HouseServiceLaborSeeker). The road access is an approximation of the
 * native ring search (game/map/RoadAccess.c), which uses size-dependent ring tables not yet ported.
 */
import { BuildingState, WalkerField, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { scaleValueToPercent } from "./percentage.js";
import { isRoadTile } from "./walkers.js";

/** Width of the city grid in cells (game/map: 228 cells per row). */
const GRID_SIZE = 228;
/** Range of an unsigned byte counter (native uint8 spawn delay wraps at this value). */
const BYTE_RANGE = 256;
/** Outermost ring searched for a road tile around a building footprint. */
const ROAD_ACCESS_RADIUS = 4;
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
  constable: 88,
  magistrate: 89,
});
/** Walker action state that a service walker starts with (WalkerActionIds.h, value used by GenericService). */
const ACTION_SERVICE = 8;
/** Walker action state of the clinic walkers, which also patrol (native action 1 with a patrol target). */
const ACTION_CLINIC = 1;
/** Roam length of a service walker, in tiles (ServiceRoamersLive.c LongRoam). */
const LONG_ROAM = 384;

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
  [BuildingType.ArchitectPost, { type: SpawnWalkerType.architect, ticks: IMMEDIATE_TICKS, checkSlot: true, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.Courthouse, { type: SpawnWalkerType.magistrate, ticks: IMMEDIATE_TICKS, checkSlot: true, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.PoliceStation, { type: SpawnWalkerType.constable, ticks: IMMEDIATE_TICKS, checkSlot: true, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.Firehouse, { type: SpawnWalkerType.fireman, ticks: IMMEDIATE_TICKS, checkSlot: true, action: ACTION_SERVICE, patrol: false }],
  [BuildingType.Physician, { type: SpawnWalkerType.physician, ticks: FAST_TICKS, checkSlot: true, action: ACTION_CLINIC, patrol: true }],
  [BuildingType.Dentist, { type: SpawnWalkerType.dentist, ticks: FAST_TICKS, checkSlot: true, action: ACTION_CLINIC, patrol: true }],
  [BuildingType.Apothecary, { type: SpawnWalkerType.herbalist, ticks: FAST_TICKS, checkSlot: true, action: ACTION_CLINIC, patrol: true }],
]);
/* Temples spawn a priest from their head part only (SpawnPriest returns for the parts with a previous part). */
for (const type of TEMPLE_TYPES) {
  GENERIC_SERVICE_SPAWNS.set(type, { type: SpawnWalkerType.priest, ticks: PRIEST_TICKS, checkSlot: true, action: ACTION_CLINIC, patrol: true, headOnly: true });
}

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
export function spawnDelayPassed(state, building, ticks) {
  const interval = spawnInterval(laborShare(state, building), ticks);
  if (interval < 0) return false;
  building.walkerSpawnDelay = ((building.walkerSpawnDelay ?? 0) + 1) % BYTE_RANGE;
  return building.walkerSpawnDelay > interval;
}

/**
 * Finds the road tile a building's walkers enter from: the nearest road tile in the rings around its footprint
 * (an approximation of the native MapHasRoadAccess ring search).
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {{x: number, y: number, size: number}} building building footprint fields
 * @param {number} [origin=0] grid index of map tile (0, 0); tile coordinates are map relative
 * @returns {{x: number, y: number} | null} the road tile, or null when no road is near
 */
export function findRoadAccess(grids, building, origin = 0) {
  const size = Math.max(1, building.size | 0);
  for (let ring = 1; ring <= ROAD_ACCESS_RADIUS; ring += 1) {
    for (let y = building.y - ring; y < building.y + size + ring; y += 1) {
      for (let x = building.x - ring; x < building.x + size + ring; x += 1) {
        const onRing = x === building.x - ring || x === building.x + size - 1 + ring
          || y === building.y - ring || y === building.y + size - 1 + ring;
        if (!onRing || x < 0 || y < 0 || x >= GRID_SIZE || y >= GRID_SIZE) continue;
        if (isRoadTile(grids, origin + y * GRID_SIZE + x)) return { x, y };
      }
    }
  }
  return null;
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

/**
 * Creates a walker in the first unused record slot (native WalkerCreate, slot 0 is never used).
 * The record carries every WalkerField value, zero unless set here.
 * @param {{walkers: Array<Object>}} state city state
 * @param {{type: number, x: number, y: number, direction: number, owner: number, maxRoamLength: number}} fields walker values
 * @returns {number} the new walker id, or 0 when the walker table is full
 */
export function createWalkerRecord(state, fields) {
  for (let id = 1; id < state.walkers.length; id += 1) {
    if (state.walkers[id].state !== WalkerState.Unused) continue;
    const record = { id };
    for (const [name, spec] of Object.entries(WalkerField)) {
      record[name] = spec.count ? new Array(spec.count).fill(0) : 0;
    }
    Object.assign(record, {
      state: WalkerState.Alive,
      owner: fields.owner,
      type: fields.type,
      x: fields.x,
      y: fields.y,
      previousX: fields.x,
      previousY: fields.y,
      gridOffset: (state.mapOrigin ?? 0) + fields.y * GRID_SIZE + fields.x,
      direction: fields.direction,
      previousDirection: fields.direction,
      maxRoamLength: fields.maxRoamLength,
    });
    state.walkers[id] = record;
    return id;
  }
  return 0;
}

/**
 * Finds the nearest road tile in the rings from minRing to maxRing around a tile, clipped to the map (native
 * MapRoadExistsWithinDistance), searching the rings in order and each ring in row order.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {{x: number, y: number}} tile centre tile, map relative
 * @param {{origin: number, width: number, height: number}} map grid origin and map size
 * @param {number} minRing smallest ring distance
 * @param {number} maxRing largest ring distance
 * @returns {{x: number, y: number} | null} the road tile, or null when none is within range
 */
export function findRoadWithin(grids, tile, map, minRing, maxRing) {
  for (let ring = minRing; ring <= maxRing; ring += 1) {
    for (let y = tile.y - ring; y <= tile.y + ring; y += 1) {
      for (let x = tile.x - ring; x <= tile.x + ring; x += 1) {
        const onRing = x === tile.x - ring || x === tile.x + ring || y === tile.y - ring || y === tile.y + ring;
        if (!onRing || x < 0 || y < 0 || x >= map.width || y >= map.height) continue;
        if (isRoadTile(grids, map.origin + y * GRID_SIZE + x)) return { x, y };
      }
    }
  }
  return null;
}

/** Distance from the temple to its patrol target, in tiles, and the road search rings around the target (native). */
const PATROL_DISTANCE = 8;
const PATROL_RING_MIN = 1;
const PATROL_RING_MAX = 6;
/** Patrol target of a priest: the next of the four points around the home temple (native WalkerPatrolSetTarget). */
export function patrolSetTarget(state, walker) {
  const home = state.buildings[walker.buildingId];
  if (!home) return;
  const map = { origin: state.mapOrigin ?? 0, width: state.mapWidth ?? GRID_SIZE, height: state.mapHeight ?? GRID_SIZE };
  const cycle = home.walkerRoamDirection ?? 0;
  let x = home.x;
  let y = home.y;
  if (cycle === 0) y -= PATROL_DISTANCE;
  else if (cycle === 2) x += PATROL_DISTANCE;
  else if (cycle === 4) y += PATROL_DISTANCE;
  else if (cycle === 6) x -= PATROL_DISTANCE;
  home.walkerRoamDirection = cycle + 2 > 6 ? 0 : cycle + 2;
  x = Math.min(map.width - 1, Math.max(0, x));
  y = Math.min(map.height - 1, Math.max(0, y));
  walker.progressOnTile = 15;
  walker.roamChoseDestination = 0;
  walker.roamTicksUntilTurn = 255;
  walker.roamTurnDirection = 2;
  const road = findRoadWithin(state.grids, { x, y }, map, PATROL_RING_MIN, PATROL_RING_MAX);
  if (road) {
    walker.destinationX = road.x;
    walker.destinationY = road.y;
    walker.destinationGridOffset = map.origin + road.y * GRID_SIZE + road.x;
  } else {
    walker.roamChoseDestination = 1;
  }
}

/**
 * Creates a service walker at a building's road access and makes it the building's walker slot (native SpawnSlot
 * with Home): the walker's home is the building and its action state is set.
 * @param {Object} state city state with grids
 * @param {{id: number, player: number, buildingType: number, walkerSpawnDelay: number, walkerId: number}} building building record
 * @param {{type: number, action: number}} spec service spawn entry
 * @returns {number} the new walker id, or 0 when no walker was created
 */
export function spawnServiceWalker(state, building, spec) {
  const road = findRoadAccess(state.grids, building, state.mapOrigin ?? 0);
  if (!road) return 0;
  building.walkerSpawnDelay = 0;
  const walkerId = createWalkerRecord(state, {
    type: spec.type,
    x: road.x,
    y: road.y,
    direction: 0,
    owner: building.player ?? 0,
    maxRoamLength: LONG_ROAM,
  });
  if (walkerId === 0) return 0;
  state.walkers[walkerId].actionState = spec.action;
  state.walkers[walkerId].buildingId = building.id;
  building.walkerId = walkerId;
  if (spec.type === SpawnWalkerType.priest) patrolSetTarget(state, state.walkers[walkerId]);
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
  if (spec.headOnly && building.prevPartBuildingId) return;
  if (spec.checkSlot && hasValidSlot(state, building, spec.type)) return;
  if (!findRoadAccess(state.grids, building, state.mapOrigin ?? 0)) return;
  if (!spawnDelayPassed(state, building, spec.ticks)) return;
  spawnServiceWalker(state, building, spec);
}

/**
 * Runs the walker spawns of the daily tick for every building in use, in building order (native
 * WalkerGenerationLive). Buildings are skipped when the city has no terrain grid, because road access needs it.
 * @param {Object} state city state with buildings, walkers, grids.terrain and laborConfig
 * @returns {number} number of walkers created this day
 */
export function spawnWalkers(state) {
  if (!state?.buildings || !state.walkers || !state.grids?.terrain) return 0;
  const before = state.walkers.filter((walker) => walker && walker.state !== WalkerState.Unused).length;
  for (let id = 1; id < state.buildings.length; id += 1) {
    const building = state.buildings[id];
    if (!building || building.state !== BuildingState.InUse) continue;
    const spec = GENERIC_SERVICE_SPAWNS.get(building.buildingType);
    if (spec) runGenericService(state, building, spec);
  }
  const after = state.walkers.filter((walker) => walker && walker.state !== WalkerState.Unused).length;
  return after - before;
}
