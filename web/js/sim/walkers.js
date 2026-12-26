/**
 * Walker tick of the city simulation: roaming service walkers on the roads, walkers that move toward a route
 * destination, the progress-on-tile steps, the facing and the animation frame, and the removal of finished walkers.
 * Original owners: game/walker/ServiceRoamLive.c (WalkerServiceRoamLive), game/walker/ServiceChoicesLive.c
 * (WalkerServiceChoicesLive), game/walker/RecordQueries.c (WalkerMovementAdvanceTick), game/map/RouteExtensions.c
 * (WalkerMoveToNextTile), game/walker/WalkerMotionIds.h (directions) and game/walker/WalkerStateIds.h (states).
 *
 * The service visit of a walker (provideServiceVisit) runs at each tile end of the route and roam ticks, as the native
 * prepare step does. The cross-country moves are in military/projectiles.js (setCrossCountry, crossCountryAdvance),
 * the walker contact and combat in military/contact.js and military/combat.js; the speed and wait schedules
 * (speedScheduleStep, waitScheduleStep) are called by the walker types that use them.
 * After each action the record holds the runtime image id the city draws (walkerImages.js storeWalkerImages).
 */
import { WALKER_CAPACITY, WALKER_RECORD_SIZE, WalkerField, WalkerState, recordOverBytes } from "./cityState.js";
import { provideServiceVisit } from "./serviceProvision.js";
import { citizenRouteEnterable } from "./routingGrids.js";
import { nativeLandRoute, hasNativeLandRoute, TerrainUsage } from "./routeSearch.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";
import { SERVICE_VISIT_CHANNEL_BY_TYPE, serviceVisitGet } from "./serviceDecay.js";
import { BuildingType } from "./buildMenu.js";
import { IMAGE_UNSET, storeWalkerImages } from "./walkerImages.js";
import {
  ROUTE_STEP_LIMIT, firstAvailableSlot, releaseRouteSlot, storeSlotRoute, routeOwners, routeBytes,
} from "./routeSlotTable.js";

/** Route search kinds: citizen grid (destination walkers), road tiles only (service roamers), noncitizen grid (enemies). */
export const RouteKind = Object.freeze({ citizen: 0, road: 1, noncitizen: 2 });

/** Width and height of the city grids (game/map: 228 cells per row). */
const GRID_SIZE = 228;
/** Number of cells in one city grid. */
const GRID_CELLS = GRID_SIZE * GRID_SIZE;
/** Terrain flag of a road tile (TerrainFlag.road in the renderer). */
const ROAD_FLAG = 64;
/** Terrain flags of the on-road test and the bridge test (TerrainFlags.h): water and the monument floor. */
const WATER_FLAG = 4;
const MONUMENT_FLOOR_FLAG = 1073741824;
/** Ticks a walker climbs or descends a bridge (native heightAdjustedTicks of WalkerMoveToNextTile). */
const BRIDGE_CLIMB_TICKS = 18;

/**
 * Height of a walker on a bridge piece (native BridgeHeight, Motion.c): 0 off the bridge, 15 on the ramps 1 and 4, 27 on
 * piece 2, 14 on the pieces 3 and 6 to 10, 30 on the pieces 5 and 13, else 36.
 * @param {number} piece bridge piece byte of the tile (grids.tileDirection)
 * @returns {number} the target height in pixels
 */
function bridgeHeight(piece) {
  switch (piece) {
    case 0: return 0;
    case 1: case 4: return 15;
    case 2: return 27;
    case 3: case 6: case 7: case 8: case 9: case 10: return 14;
    case 5: case 13: return 30;
    default: return 36;
  }
}
/** Progress steps of one tile; the walker chooses its next tile when the progress reaches this value. */
export const PROGRESS_PER_TILE = 15;
/** Progress at which the walker steps onto the next tile (half-way through the tile). */
export const PROGRESS_MOVE_TILE = 8;
/** Ticks a roaming walker keeps its direction before it considers a road turn (ServiceRoamLive.c). */
export const ROAM_TURN_TICKS = 100;
/** Number of facings of a figure (WalkerMotionIds.h). */
export const DIRECTION_COUNT = 8;

/** Walker directions (WalkerMotionIds.h): 0 to 7 are the facings, then the route results. */
export const WalkerDirection = Object.freeze({
  top: 0,
  topRight: 1,
  right: 2,
  bottomRight: 3,
  bottom: 4,
  bottomLeft: 5,
  left: 6,
  topLeft: 7,
  arrived: 8,
  reroute: 9,
  lost: 10,
});

/** Walker type ids used by the roaming and route rules (WalkerTypeIds.h). */
export const WalkerType = Object.freeze({
  taxCollector: 7,
  architect: 8,
  fireman: 10,
  priest: 27,
  teacher: 29,
  librarian: 30,
  waterCarrier: 87,
  missionary: 64,
});

/** Service walker types that roam the roads (ServiceRoamLive.c through the WindowsSimulation roam table). */
export const ROAMING_TYPES = Object.freeze([
  WalkerType.taxCollector,
  WalkerType.architect,
  WalkerType.fireman,
  WalkerType.priest,
  WalkerType.teacher,
  WalkerType.librarian,
  WalkerType.waterCarrier,
  WalkerType.missionary,
]);

/** Column step per facing (the order of the neighbour offsets in WalkerMoveToNextTile). */
const DIRECTION_DX = Object.freeze([0, 1, 1, 1, 0, -1, -1, -1]);
/** Row step per facing. */
const DIRECTION_DY = Object.freeze([-1, -1, 0, 1, 1, 1, 0, -1]);
/** Grid index step per facing. */
const DIRECTION_DELTA = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Orthogonal facings, in the order the roam chooser reads them (top, right, bottom, left). */
const ORTHOGONAL_DIRECTIONS = Object.freeze([0, 2, 4, 6]);
/** All eight facings in order, used by the road-only route search. */
const ALL_DIRECTIONS = Object.freeze([0, 1, 2, 3, 4, 5, 6, 7]);

/** Visit stamps for the route search; a generation number avoids clearing the arrays on every search. */
const visitStamp = new Uint32Array(GRID_CELLS);
/** Route search parent cell of each visited cell. */
const routeParent = new Int32Array(GRID_CELLS);
/** Route search queue. */
const routeQueue = new Int32Array(GRID_CELLS);
/** Current route search generation. */
let routeGeneration = 0;

/**
 * Whether a grid index is a road tile.
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @param {number} index grid index (0 to GRID_CELLS - 1)
 * @returns {boolean} true when the tile carries the road flag
 */
export function isRoadTile(grids, index) {
  if (index < 0 || index >= GRID_CELLS) return false;
  return (grids.terrain[index] & ROAD_FLAG) !== 0;
}

/**
 * Whether stepping from a grid index in a facing stays on the grid.
 * @param {number} index grid index of the tile
 * @param {number} direction facing (0 to 7)
 * @returns {boolean} true when the neighbour exists
 */
function hasNeighbour(index, direction) {
  const x = index % GRID_SIZE;
  const y = (index - x) / GRID_SIZE;
  const nx = x + DIRECTION_DX[direction];
  const ny = y + DIRECTION_DY[direction];
  return nx >= 0 && nx < GRID_SIZE && ny >= 0 && ny < GRID_SIZE;
}

/**
 * Returns the facing a walker is drawn with: its direction, else its previous direction, else the top.
 * @param {{direction: number, previousDirection: number}} walker walker record fields
 * @returns {number} facing in 0 to 7
 */
export function walkerFacing(walker) {
  if (walker.direction < DIRECTION_COUNT) return walker.direction;
  if (walker.previousDirection < DIRECTION_COUNT) return walker.previousDirection;
  return WalkerDirection.top;
}

/**
 * Moves a walker one tile in its current direction (WalkerMoveToNextTile): updates x, y, the grid offset,
 * the previous position and the on-road flag (road or monument floor); a road tile on water with a bridge piece starts
 * the climb to the piece's height.
 * @param {Object} walker walker record fields
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @returns {void}
 */
export function moveToNextTile(walker, grids) {
  const direction = walker.direction;
  if (direction < 0 || direction >= DIRECTION_COUNT) return;
  const chain = grids.tileChain;
  const { x: oldX, y: oldY } = walker;
  if (chain) detachFromTile(chain, walker);
  walker.x += DIRECTION_DX[direction];
  walker.y += DIRECTION_DY[direction];
  walker.gridOffset += DIRECTION_DELTA[direction];
  if (chain) attachToTile(chain, walker);
  const terrain = walker.gridOffset >= 0 && walker.gridOffset < GRID_CELLS ? grids.terrain[walker.gridOffset] : 0;
  if ((terrain & (ROAD_FLAG | MONUMENT_FLOOR_FLAG)) === 0) {
    walker.isOnRoad = 0;
  } else {
    walker.isOnRoad = 1;
    const piece = (terrain & WATER_FLAG) !== 0 ? grids.tileDirection?.[walker.gridOffset] ?? 0 : 0;
    if (piece !== 0) {
      walker.heightAdjustedTicks = BRIDGE_CLIMB_TICKS;
      walker.targetHeight = bridgeHeight(piece);
    }
  }
  if (moveContactHook && chain) {
    const owner = stateOfGrids.get(grids);
    if (owner) moveContactHook(owner, walker);
  }
  walker.previousX = oldX;
  walker.previousY = oldY;
}

/** Motion actions of a fighting and a dying walker (WalkerMotionIds.h). */
const COMBAT_FIGHTING = 5;
const COMBAT_DYING = 4;
/** Melee and corpse step of the generic walkers (native roam melee: WalkerMeleeTick and WalkerWaitTick). */
let combatHook = null;

/**
 * Registers the step that a generic walker (no walker action of its own) runs while it fights or lies dying.
 * @param {((state: Object, walker: Object) => void) | null} hook receives the city state and the walker
 * @returns {void}
 */
export function setGenericCombatHook(hook) {
  combatHook = hook;
}

/** Hook run after a walker steps onto a tile (native WalkerMoveToNextTile: WalkerContactChain on the new tile). */
let moveContactHook = null;

/**
 * Registers the contact that starts when a walker steps onto a tile (native WalkerMoveToNextTile calls
 * WalkerContactChain for every walker that is not a ship).
 * @param {((state: Object, walker: Object) => void) | null} hook receives the city state and the moved walker
 * @returns {void}
 */
export function setMoveContactHook(hook) {
  moveContactHook = hook;
}

/**
 * Advances the progress of a walker by one tick, clamped to the tile length, and returns true when the walker
 * has reached the tile length and must choose its next direction.
 * @param {Object} walker walker record fields
 * @returns {boolean} true when the walker has to choose a new direction this tick
 */
export function advanceProgress(walker) {
  walker.progressOnTile += 1;
  if (walker.progressOnTile >= PROGRESS_PER_TILE) {
    walker.progressOnTile = PROGRESS_PER_TILE;
    return true;
  }
  return false;
}

/**
 * General direction from one tile toward another (native MapGeneralDirection, TerrainQueries.c): 0 up, 1 up-right,
 * 2 right, 3 down-right, 4 down, 5 down-left, 6 left, 7 up-left; 8 when the tiles are the same.
 * @param {number} fromX start tile x
 * @param {number} fromY start tile y
 * @param {number} toX target tile x
 * @param {number} toY target tile y
 * @returns {number} the direction 0 to 8
 */
export function generalDirection(fromX, fromY, toX, toY) {
  if (toX < fromX) {
    if (toY < fromY) return 7;
    if (toY === fromY) return 6;
    return 5;
  }
  if (toX === fromX) {
    if (toY < fromY) return 0;
    if (toY > fromY) return 4;
    return 8;
  }
  if (toY < fromY) return 1;
  if (toY === fromY) return 2;
  return 3;
}

/**
 * Turns a roaming walker's facing by its turn direction, stopping at the orthogonal facings (native Rotate).
 * @param {Object} walker walker record fields (direction, roamTurnDirection)
 * @returns {void}
 */
function rotateRoam(walker) {
  const turned = toSignedByte(walker.direction + toSignedByte(walker.roamTurnDirection));
  walker.direction = turned > 6 ? ORTHOGONAL_DIRECTIONS[0] : turned < 0 ? ORTHOGONAL_DIRECTIONS[3] : turned;
}

/**
 * Wraps a number to a signed byte, as the native int8 casts do.
 * @param {number} value any integer
 * @returns {number} the value in -128..127
 */
function toSignedByte(value) {
  return (value << 24) >> 24;
}

/**
 * Picks the road turn of a roaming walker toward its destination (native WalkerChooseRoadTurn): the nearest
 * orthogonal road facing from the general direction of the destination, on the side that needs fewer steps, and the
 * turn direction that goes with it.
 * @param {Object} walker walker record fields (x, y, destinationX, destinationY, gridOffset)
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @returns {void}
 */
function chooseRoadTurn(walker, grids) {
  let initial = generalDirection(walker.x, walker.y, walker.destinationX, walker.destinationY);
  if (initial >= DIRECTION_COUNT) initial = 0;
  let forward = 0;
  let backward = 4;
  let stepsForward = 0;
  let stepsBackward = 0;
  let d = initial;
  for (; stepsForward < DIRECTION_COUNT; stepsForward += 1, d = (d + 1) % DIRECTION_COUNT) {
    if (!(d & 1) && isRoadTile(grids, walker.gridOffset + DIRECTION_DELTA[d])) {
      forward = d;
      break;
    }
  }
  d = initial;
  for (; stepsBackward < DIRECTION_COUNT; stepsBackward += 1, d = (d + DIRECTION_COUNT - 1) % DIRECTION_COUNT) {
    if (!(d & 1) && isRoadTile(grids, walker.gridOffset + DIRECTION_DELTA[d])) {
      backward = d;
      break;
    }
  }
  const takeForward = stepsForward <= stepsBackward;
  walker.direction = takeForward ? forward : backward;
  walker.roamTurnDirection = takeForward ? 2 : 254;
  walker.roamTicksUntilTurn = 5;
}

/** Terrain flags a roaming walker may step on (native TerrainFlagRoad and TerrainFlagAccessRamp) and the building flag. */
const ROAM_TERRAIN = ROAD_FLAG | 1024;
const BUILDING_FLAG = 8;
/** Walker type of a plagued citizen, which may pass a roadblock (WalkerTypeIds.h PlaguedCitizen). */
const PLAGUED_CITIZEN_TYPE = 98;
/** Largest visit count of a channel, the starting minimum of the crossing test (native minimum = 7). */
const VISIT_COUNT_MAX = 7;

/**
 * Whether a building on a neighbouring road stops a roaming walker (native Blocked of ServiceChoicesLive.c): a
 * gatehouse, a roadblock unless the walker is a plagued citizen, or a ferry landing.
 * @param {number} type building type on the tile
 * @param {number} walkerType walker type
 * @returns {boolean} true when the walker may not enter
 */
function roamBlockedBy(type, walkerType) {
  return type === BuildingType.Gatehouse || type === BuildingType.GatehouseUp
    || (type === BuildingType.Roadblock && walkerType !== PLAGUED_CITIZEN_TYPE) || type === BuildingType.FerryLanding;
}

/**
 * Open roads around a roaming walker (native WalkerServiceChoicesLive): the four orthogonal neighbours with a road or
 * access ramp that no blocking building stands on. At a crossing of three or more open roads, only the roads with the
 * fewest visits of the walker's service channel stay open.
 * @param {Object} walker walker record fields (gridOffset, type)
 * @param {{terrain: ArrayLike<number>, buildingIds?: ArrayLike<number>, serviceVisits?: ArrayLike<number>}} grids city grids
 * @param {Object | null} state city state with the building records
 * @returns {boolean[]} the open flags of the facings 0, 2, 4 and 6
 */
function roamChoices(walker, grids, state) {
  const open = ORTHOGONAL_DIRECTIONS.map((d) => {
    if (!hasNeighbour(walker.gridOffset, d)) return false;
    const cell = walker.gridOffset + DIRECTION_DELTA[d];
    const terrain = grids.terrain[cell] ?? 0;
    if ((terrain & ROAM_TERRAIN) === 0) return false;
    if ((terrain & BUILDING_FLAG) !== 0) {
      const type = state?.buildings?.[grids.buildingIds?.[cell] ?? 0]?.buildingType ?? 0;
      if (roamBlockedBy(type, walker.type)) return false;
    }
    return true;
  });
  const visitsGrid = grids.serviceVisits;
  if (open.filter(Boolean).length >= 3 && visitsGrid) {
    const channel = SERVICE_VISIT_CHANNEL_BY_TYPE[walker.type] ?? -1;
    const visits = ORTHOGONAL_DIRECTIONS.map((d) => serviceVisitGet(visitsGrid, channel, walker.gridOffset + DIRECTION_DELTA[d]));
    let minimum = VISIT_COUNT_MAX;
    for (let i = 0; i < open.length; i += 1) if (open[i] && visits[i] <= minimum) minimum = visits[i];
    for (let i = 0; i < open.length; i += 1) if (open[i] && visits[i] > minimum) open[i] = false;
  }
  return open;
}

/**
 * Chooses the facing a roaming walker takes at the end of a tile (native WalkerServiceRoamLive): one road leads on,
 * two roads turn toward the destination on a road-turn chooser, three or more take the tile's random facing when it
 * is a road and not the way back. A turn that has no road rotates until one is found. Sets walker.direction.
 * @param {Object} walker walker record fields (direction, previousDirection, roamRandomCounter, roamTicksUntilTurn)
 * @param {{terrain: ArrayLike<number>, random?: ArrayLike<number>}} grids city grids with terrain and the random byte
 * @param {Object | null} [state] city state with the building records (the blocking buildings)
 * @returns {number} the facing 0 to 7, or -1 when no road leads on
 */
export function chooseRoamDirection(walker, grids, state = null) {
  const open = roamChoices(walker, grids, state);
  const isOpen = (d) => open[d >> 1];
  const count = open.filter(Boolean).length;
  if (count <= 0) return -1;
  if (count === 1) {
    walker.direction = ORTHOGONAL_DIRECTIONS[open.indexOf(true)];
    return walker.direction;
  }
  let reverse = (walker.previousDirection + 4) % DIRECTION_COUNT;
  let search = true;
  if (count === 2) {
    if (walker.roamTicksUntilTurn === 255) {
      chooseRoadTurn(walker, grids);
      reverse = -1;
    }
  } else {
    walker.direction = ((grids.random?.[walker.gridOffset] ?? 0) + walker.roamRandomCounter) & 6;
    if (isOpen(walker.direction) && walker.direction !== reverse) {
      search = false;
    } else {
      walker.roamTicksUntilTurn = (walker.roamTicksUntilTurn - 1) & 255;
      if (toSignedByte(walker.roamTicksUntilTurn) <= 0) {
        chooseRoadTurn(walker, grids);
        reverse = -1;
      }
    }
  }
  if (search) {
    for (let turns = 0; !isOpen(walker.direction) || walker.direction === reverse; turns += 1) {
      rotateRoam(walker);
      if (turns >= 4) break;
    }
  }
  return walker.direction;
}

/**
 * Starts the roaming of a walker that has arrived, got lost or must reroute (ServiceRoamLive start step).
 * @param {Object} walker walker record fields
 * @returns {boolean} true when the walker now roams and moves this tick
 */
export function startRoaming(walker) {
  if (walker.roamChoseDestination) return true;
  if (walker.direction === WalkerDirection.arrived) {
    walker.roamChoseDestination = 1;
    walker.roamLength = 0;
  } else if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
    walker.roamChoseDestination = 1;
  }
  if (!walker.roamChoseDestination) return false;
  walker.roamTicksUntilTurn = ROAM_TURN_TICKS;
  walker.direction = walker.previousDirection;
  return true;
}

/**
 * One tick of a roaming service walker: progress on its tile, a new direction at the tile end, and the step onto
 * the next tile at half progress. A walker with no road ahead has used up its roam and stands.
 * @param {Object} walker walker record fields
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @param {Object | null} [state] city state; default: the state updateWalkers last ran for these grids
 * @returns {void}
 */
export function roamTick(walker, grids, state = null) {
  /* Until it roams, the walker moves on its route to the patrol target at its type speed (native WalkerServiceRoamLive
   * runs WalkerSpeedScheduleLive); arrival, a reroute or a lost route starts the roam, and a lost route does not end it. */
  if (!walker.roamChoseDestination) {
    const owner = state ?? stateOfGrids.get(grids) ?? null;
    const mode = (owner?.figureSpeeds && owner.figureSpeeds[walker.type]) || 0;
    // Native walker move mode: 1 while the roamer routes to its target (WalkerServiceRoamLive). Only the route ticks clear
    // it (WalkerRouteTicksLive), so a tick without a step of the speed schedule leaves it set for the next moving walker.
    if (owner) owner.walkerMoveMode = 1;
    speedScheduleStep(walker, mode, (w, steps) => routeTicks(w, grids, steps, RouteKind.road, owner));
  }
  if (!startRoaming(walker)) return;
  if (advanceProgress(walker)) {
    walker.roamRandomCounter = (walker.roamRandomCounter + 1) & 255;
    const owner = state ?? stateOfGrids.get(grids) ?? null;
    if (owner) provideServiceVisit(owner, walker);
    const next = chooseRoamDirection(walker, grids, owner);
    // No open road: the roam is used up and the walker's action decides what follows (native count <= 0).
    if (next < 0) {
      walker.roamLength = walker.maxRoamLength;
      return;
    }
    walker.direction = next;
    walker.previousDirection = next;
    walker.routeProgress += 1;
    walker.progressOnTile = 0;
  }
  /* The native roam moves the pixels before the tile step (the route ticks do it the other way round). */
  advanceMovementPixels(walker, walker.direction);
  if (walker.progressOnTile === PROGRESS_MOVE_TILE) moveToNextTile(walker, grids);
}

/** Action of a service roamer that walks back to the road next to its home (native ServiceRoamerActionReturning). */
export const SERVICE_RETURNING_ACTION = 2;
/** Road distance from a home building that ends a service roam (native MapRoadExistsWithinDistance 2). */
const SERVICE_HOME_ROAD_RADIUS = 2;

/**
 * Finds the road tile nearest to a building within the native home road distance (MapRoadExistsWithinDistance):
 * the rings of tiles around its footprint are read outward, and the first road tile on a ring is taken.
 * @param {{terrain: ArrayLike<number>}} grids city grids with the terrain flags
 * @param {{x: number, y: number, size: number}} building home building footprint fields (map coordinates)
 * @param {number} [origin=0] grid index of map tile (0, 0) (state.gridStart)
 * @returns {{x: number, y: number, gridOffset: number} | null} the road tile, or null when none is that near
 */
function roadTileNearHome(grids, building, origin = 0) {
  const size = Math.max(1, building.size | 0);
  for (let ring = 1; ring <= SERVICE_HOME_ROAD_RADIUS; ring += 1) {
    for (let y = building.y - ring; y < building.y + size + ring; y += 1) {
      for (let x = building.x - ring; x < building.x + size + ring; x += 1) {
        const onRing = x === building.x - ring || x === building.x + size - 1 + ring
          || y === building.y - ring || y === building.y + size - 1 + ring;
        if (!onRing || x < 0 || y < 0 || x >= GRID_SIZE || y >= GRID_SIZE) continue;
        const gridOffset = origin + y * GRID_SIZE + x;
        if (isRoadTile(grids, gridOffset)) return { x, y, gridOffset };
      }
    }
  }
  return null;
}

/**
 * One tick of a service roamer (native WalkerUpdateServiceRoaming). Each tick while roaming adds one to the roam
 * length; at the roam length the walker walks back to the road next to its home and is removed on arrival, or is
 * removed at once when no road is near the home. The tiles it walks do not count toward the roam length.
 * @param {{grids: Object, buildings: Array<Object>}} state city state with grids and buildings
 * @param {Object} walker a living service roamer (roamLength, maxRoamLength, buildingId, actionState)
 * @returns {void}
 */
export function serviceRoamTick(state, walker) {
  const grids = state.grids;
  if (walker.actionState === SERVICE_RETURNING_ACTION) {
    routeTick(walker, grids, RouteKind.road);
    if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.reroute
      || walker.direction === WalkerDirection.lost) {
      walker.state = WalkerState.Dead;
    }
    return;
  }
  walker.roamLength += 1;
  if (walker.roamLength >= walker.maxRoamLength) {
    const home = state.buildings?.[walker.buildingId];
    const road = home ? roadTileNearHome(grids, home, state.mapOrigin ?? 0) : null;
    if (!road) {
      walker.state = WalkerState.Dead;
      return;
    }
    walker.actionState = SERVICE_RETURNING_ACTION;
    walker.roamLength = 0;
    walker.destinationX = road.x;
    walker.destinationY = road.y;
    routeTick(walker, grids, RouteKind.road);
    return;
  }
  roamTick(walker, grids);
}

/**
 * The native route of a walker (native WalkerRouteToDestinationLive land branch) when its kind and grids allow it.
 * @param {Object} grids city grids
 * @param {number} start grid index of the walker's tile
 * @param {number} destination grid index of the destination tile
 * @param {number} kind route kind (RouteKind)
 * @param {number} [usage] native terrain usage; defaults from the kind
 * @param {Object | null} [state] city state for the fighting tests of the search
 * @returns {Uint8Array | null | undefined} the facings, null when no route exists, undefined when the web search applies
 */
function nativePath(grids, start, destination, kind, usage, state = null) {
  if (kind === RouteKind.noncitizen || !grids.citizenRouting) return undefined;
  const useUsage = usage !== undefined && hasNativeLandRoute(usage)
    ? usage : (kind === RouteKind.road ? TerrainUsage.roads : TerrainUsage.any);
  return nativeLandRoute(grids, start, destination, useUsage, state);
}

/**
 * Finds the facing of the first step of a shortest route from a tile to a destination tile. The citizen and noncitizen
 * kinds search the four orthogonal facings over the tiles their routing grid lets a walker enter (native
 * MapRoutingCitizenFindFirstOfAny); the road kind walks the road tiles in all eight facings, as service roamers do.
 * A kind whose grid is missing falls back to the road search.
 * @param {{terrain: ArrayLike<number>, citizenRouting?: ArrayLike<number>, noncitizenRouting?: ArrayLike<number>}} grids
 *   city grids holding the terrain flags and routing grids
 * @param {number} start grid index of the walker's tile
 * @param {number} destination grid index of the destination tile
 * @param {number} [kind=RouteKind.citizen] route kind (RouteKind)
 * @param {number} [usage] native terrain usage of the walker; the citizen and road kinds then use the native distance
 *   fill and path build of routeSearch.js (default: roads for the road kind, any for the citizen kind)
 * @returns {number} facing 0 to 7 of the first step, or -1 when the destination cannot be reached
 */
export function routeFirstDirection(grids, start, destination, kind = RouteKind.citizen, usage = undefined) {
  if (start === destination) return -1;
  const native = nativePath(grids, start, destination, kind, usage);
  if (native !== undefined) return native ? native[0] : -1;
  let routing = null;
  if (kind === RouteKind.citizen) routing = grids.citizenRouting ?? null;
  else if (kind === RouteKind.noncitizen) routing = grids.noncitizenRouting ?? null;
  const steps = routing ? ORTHOGONAL_DIRECTIONS : ALL_DIRECTIONS;
  const enterable = (cell) => (routing
    ? citizenRouteEnterable(routing[cell], grids.terrain[cell]) || cell === destination
    : isRoadTile(grids, cell) || cell === destination);
  routeGeneration += 1;
  let head = 0;
  let tail = 0;
  visitStamp[start] = routeGeneration;
  routeQueue[tail++] = start;
  let found = false;
  while (head < tail && !found) {
    const cell = routeQueue[head++];
    for (let k = 0; k < steps.length && !found; k += 1) {
      const d = steps[k];
      if (!hasNeighbour(cell, d)) continue;
      const next = cell + DIRECTION_DELTA[d];
      if (visitStamp[next] === routeGeneration) continue;
      if (!enterable(next)) continue;
      visitStamp[next] = routeGeneration;
      routeParent[next] = cell;
      routeQueue[tail++] = next;
      if (next === destination) found = true;
    }
  }
  if (!found) return -1;
  let cell = destination;
  while (routeParent[cell] !== start) cell = routeParent[cell];
  for (let d = 0; d < DIRECTION_COUNT; d += 1) {
    if (hasNeighbour(start, d) && start + DIRECTION_DELTA[d] === cell) return d;
  }
  return -1;
}

/**
 * Lists the grid cells of the road route from a start cell to a destination, in walking order. The route is the one
 * routeFirstDirection searches, so the cells match the first step the walker would take.
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @param {number} start grid index the walker stands on (not listed)
 * @param {number} destination grid index of the route end (listed last)
 * @param {number} [kind=RouteKind.citizen] route kind, as in routeFirstDirection
 * @returns {number[] | null} the cells after start up to and including destination, [] when they are equal, or null
 *   when no route exists
 */
export function routeCellsTo(grids, start, destination, kind = RouteKind.citizen, usage = undefined) {
  if (start === destination) return [];
  const native = nativePath(grids, start, destination, kind, usage);
  if (native !== undefined) {
    if (!native) return null;
    const route = [];
    let cell = start;
    for (const facing of native) {
      cell += DIRECTION_DELTA[facing];
      route.push(cell);
    }
    return route;
  }
  if (routeFirstDirection(grids, start, destination, kind) < 0) return null;
  const cells = [];
  for (let cell = destination; cell !== start; cell = routeParent[cell]) cells.push(cell);
  return cells.reverse();
}

/**
 * Moves the walker's pixel position one pixel along a facing (native WalkerMovementAdvanceTick): the pixel position
 * (crossCountryX, crossCountryY) follows every road step, so a walker that leaves the road starts from where it stands.
 * The height then steps: while a bridge climb lasts the walker is a ghost moving one pixel toward its target height and
 * shows again when the climb ends; otherwise a raised walker sinks one pixel.
 * @param {{crossCountryX?: number, crossCountryY?: number, x: number, y: number}} walker walker record fields
 * @param {number} heading facing of the step; values outside 0 to 7 leave the position unchanged
 * @returns {void}
 */
export function advanceMovementPixels(walker, heading) {
  if (heading >= 0 && heading < DIRECTION_COUNT) {
    const x = walker.crossCountryX ?? walker.x * PROGRESS_PER_TILE;
    const y = walker.crossCountryY ?? walker.y * PROGRESS_PER_TILE;
    walker.crossCountryX = x + DIRECTION_DX[heading];
    walker.crossCountryY = y + DIRECTION_DY[heading];
  }
  if (walker.heightAdjustedTicks) {
    walker.heightAdjustedTicks -= 1;
    if (walker.heightAdjustedTicks === 0) {
      walker.isGhost = 0;
      return;
    }
    walker.isGhost = 1;
    if (walker.currentHeight < walker.targetHeight) walker.currentHeight += 1;
    if (walker.currentHeight > walker.targetHeight) walker.currentHeight -= 1;
  } else if (walker.currentHeight) {
    walker.currentHeight -= 1;
  }
}

/**
 * Routes of the walkers that stand outside a city's walker table (tools and tests): {path, index}. A walker of a city keeps
 * its route in its route slot alone (slotLinkId, routeProgress, routeLength), as the native game does, so a walker of a
 * loaded game goes on along the route it was saved with.
 */
const heldRoutes = new WeakMap();

/**
 * Gives up the route of a walker and its route slot (native WalkerDetachSlotLink): the next step searches a new route.
 * @param {Object} walker walker record
 * @returns {void}
 */
export function removeHeldRoute(walker) {
  heldRoutes.delete(walker);
  releaseRouteSlot(walker);
}

/**
 * Whether a walker keeps its route in a route slot of its city: it is a record of the city's walker table.
 * @param {Object | null} state city state
 * @param {Object} walker walker record
 * @returns {boolean} true for a record of state.walkers
 */
function usesRouteSlots(state, walker) {
  return Boolean(state?.walkers) && walker.id > 0 && state.walkers[walker.id] === walker;
}

/**
 * Grid index of the destination tile of a walker, counted from the walker's own tile (the native route search reads the
 * destination column and row, never a grid offset).
 * @param {Object} walker walker record (x, y, gridOffset, destinationX, destinationY)
 * @returns {number} grid index of the destination tile
 */
export function destinationCellOf(walker) {
  return walker.gridOffset + (walker.destinationY - walker.y) * GRID_SIZE + (walker.destinationX - walker.x);
}

/**
 * Whether a walker stands on its destination tile (native MapGeneralDirection giving 8).
 * @param {Object} walker walker record
 * @returns {boolean} true on the destination tile
 */
function standsOnDestination(walker) {
  return generalDirection(walker.x, walker.y, walker.destinationX, walker.destinationY) === WalkerDirection.arrived;
}

/**
 * Searches the route of a walker from its tile to its destination tile (native WalkerRouteToDestinationLive, land branch).
 * A city without routing grids has no native route, so the web shortest route stands in.
 * @param {Object} walker walker record
 * @param {Object} grids city grids
 * @param {number} kind route kind (RouteKind)
 * @param {Object | null} state city state for the fighting tests of the search
 * @returns {Uint8Array | null} the facing of every step, or null without a route
 */
function searchRoute(walker, grids, kind, state) {
  const usage = walker.terrainUsage ? walker.terrainUsage : undefined;
  const destination = destinationCellOf(walker);
  const native = nativePath(grids, walker.gridOffset, destination, kind, usage, state);
  if (native !== undefined) return native;
  const cells = routeCellsTo(grids, walker.gridOffset, destination, kind);
  if (!cells || cells.length === 0 || cells.length >= ROUTE_STEP_LIMIT) return null;
  let previous = walker.gridOffset;
  return Uint8Array.from(cells, (cell) => {
    const facing = DIRECTION_DELTA.indexOf(cell - previous);
    previous = cell;
    return facing;
  });
}

/**
 * Starts the route of a city walker (native WalkerRouteToDestinationLive): the slot, the progress and the length are
 * cleared, and a found route is stored in the first free route slot. Without a free slot or a route the walker keeps none.
 * @param {Object} walker walker record of state.walkers
 * @param {Object} grids city grids
 * @param {number} kind route kind (RouteKind)
 * @param {Object} state city state
 * @returns {void}
 */
function startSlotRoute(walker, grids, kind, state) {
  walker.slotLinkId = 0;
  walker.routeProgress = 0;
  walker.routeLength = 0;
  const slot = firstAvailableSlot(state, walker);
  if (slot === 0) return;
  const path = searchRoute(walker, grids, kind, state);
  if (path && path.length > 0) storeSlotRoute(state, walker, slot, path);
}

/**
 * The next facing of a city walker, read from its route slot (the route start of native WalkerRouteTicksLive, then
 * WalkerUpdateRouteDirection): a walker without a slot searches a route; one that still has none has arrived when it stands
 * on its destination tile and is lost anywhere else; a walker that used up its steps gives the slot up and has arrived.
 * The slot is followed to its end whatever the destination tile is by then, as in the native game.
 * @param {Object} walker walker record of state.walkers
 * @param {Object} grids city grids
 * @param {number} kind route kind (RouteKind)
 * @param {Object} state city state
 * @returns {number} the facing 0 to 7, or the arrived or lost direction
 */
function slotRouteFacing(walker, grids, kind, state) {
  if ((walker.slotLinkId ?? 0) <= 0) startSlotRoute(walker, grids, kind, state);
  const slot = walker.slotLinkId;
  if (slot <= 0) return standsOnDestination(walker) ? WalkerDirection.arrived : WalkerDirection.lost;
  if (walker.routeProgress >= walker.routeLength) {
    releaseRouteSlot(walker, routeOwners(state));
    return WalkerDirection.arrived;
  }
  return routeBytes(state)[slot * ROUTE_STEP_LIMIT + walker.routeProgress];
}

/**
 * The next facing of a walker outside a city's walker table: the rules of slotRouteFacing, with the route kept in heldRoutes.
 * @param {Object} walker walker record
 * @param {Object} grids city grids
 * @param {number} kind route kind (RouteKind)
 * @param {Object | null} state city state for the fighting tests of the search
 * @returns {number} the facing 0 to 7, or the arrived or lost direction
 */
function heldRouteFacing(walker, grids, kind, state) {
  let held = heldRoutes.get(walker);
  if (!held) {
    walker.routeProgress = 0;
    walker.routeLength = 0;
    const path = searchRoute(walker, grids, kind, state);
    if (path && path.length > 0) {
      held = { path, index: 0 };
      heldRoutes.set(walker, held);
      walker.routeLength = path.length;
    }
  }
  if (!held) return standsOnDestination(walker) ? WalkerDirection.arrived : WalkerDirection.lost;
  if (held.index >= held.path.length) {
    heldRoutes.delete(walker);
    return WalkerDirection.arrived;
  }
  return held.path[held.index];
}

/** City state of each grids object, set by updateWalkers; the terrain check of the route tick reads buildings and queues from it. */
const stateOfGrids = new WeakMap();

/** The native terrain check of the next step (walkerRouteSlots.js checkNextTerrain), installed by the simulation tick. */
let terrainCheckHook = null;

/**
 * Installs the terrain check that the route tick runs on each step (native WalkerCheckNextTerrainLive).
 * @param {((state: Object, walker: Object, link: Object | null) => void) | null} hook hook, or null to remove it
 * @returns {void}
 */
export function setTerrainCheckHook(hook) {
  terrainCheckHook = hook;
}

/** Next facing of a boat walker, installed by shipRouting.js (a registration keeps this module free of its imports). */
let boatFacingHook = null;

/**
 * Installs the route step of the boats (native WalkerRouteToDestinationLive boat branch, WalkerUpdateRouteDirection and
 * the boat branch of WalkerCheckNextTerrainLive): a walker with isBoat set follows the water route of its route slot.
 * @param {((state: Object, walker: Object) => number) | null} hook returns the facing of the step, arrived, lost or reroute
 * @returns {void}
 */
export function setBoatFacingHook(hook) {
  boatFacingHook = hook;
}

/**
 * The route link of a held route, as the ferry branch of the terrain check reads and moves it.
 * @param {Object} walker walker record
 * @param {{path: Uint8Array, index: number}} held the route the walker holds
 * @returns {Object} the link (progress, length, facingAt, detach, advance)
 */
function heldLink(walker, held) {
  return {
    progress: held.index,
    length: held.path.length,
    facingAt: (position) => held.path[position],
    detach: () => removeHeldRoute(walker),
    advance: () => {
      if (held.index >= held.path.length) {
        removeHeldRoute(walker);
        walker.direction = WalkerDirection.arrived;
      } else {
        walker.direction = held.path[held.index];
      }
      walker.previousDirection = walker.direction;
      held.index += 1;
      walker.routeProgress = held.index;
    },
  };
}

/**
 * The route ticks of a walker (native WalkerRouteTicksLive): up to the given number of progress steps, ended by a walker
 * that arrives, is lost or must reroute. The native walker move mode is cleared at the end, also without a step.
 * @param {Object} walker walker record fields
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @param {number} steps progress steps
 * @param {number} [kind=RouteKind.citizen] route kind, as in routeFirstDirection
 * @param {Object | null} [state] city state; default: the state updateWalkers last ran for these grids
 * @returns {number} the walker direction after the steps
 */
export function routeTicks(walker, grids, steps, kind = RouteKind.citizen, state = null) {
  const owner = state ?? stateOfGrids.get(grids) ?? null;
  for (let step = 0; step < steps; step += 1) if (!routeStepOnce(walker, grids, kind, owner)) break;
  if (owner) owner.walkerMoveMode = 0;
  return walker.direction;
}

/** Native current walker at the next map start: 0 until a walker cycle ran in this session, then one past the last record. */
let sessionCurrentWalkerId = 0;

/**
 * The walker id that the native current-walker cell holds (it outlives a city, unlike state.currentWalkerId).
 * @param {{currentWalkerId?: number}} state city state
 * @returns {number} walker id; 0 before the first walker cycle, WALKER_CAPACITY (no record) after one
 */
export function currentWalkerCell(state) {
  return state.currentWalkerId ?? sessionCurrentWalkerId;
}

/** The record one past the walker table, by the route table whose first bytes hold it. */
const recordsPastTable = new WeakMap();

/**
 * The walker record that the native current-walker cell names: the walker whose action runs, or the record that the last
 * walker loop of the program left there. One past the walker table the native memory holds the route table, so that
 * record reads and writes the first bytes of the first route row (the row of slot 0, which no walker holds), and the
 * saved game keeps what is written there.
 * @param {{walkers: Object[], currentWalkerId?: number, routeBytes?: Uint8Array}} state city state
 * @returns {Object | undefined} walker record; undefined when the walker table of the state does not reach the id
 */
export function currentWalkerRecord(state) {
  const cell = currentWalkerCell(state);
  if (cell !== WALKER_CAPACITY) return state.walkers[cell];
  const bytes = routeBytes(state);
  let record = recordsPastTable.get(bytes);
  if (!record) {
    record = recordOverBytes(new DataView(bytes.buffer, bytes.byteOffset, WALKER_RECORD_SIZE), 0, WalkerField);
    record.id = WALKER_CAPACITY;
    recordsPastTable.set(bytes, record);
  }
  return record;
}

/** Speed mode of one progress step per tick, used by a state without the figure table (tests and tools). */
const SPEED_MODE_WITHOUT_TABLE = 6;

/**
 * Moves a walker along its route for one tick at the speed of its type (native WalkerSpeedScheduleLive into
 * WalkerRouteTicksLive, the move callback of the walker actions).
 * @param {Object} state city state with grids and figureSpeeds
 * @param {Object} walker walker record with a destination
 * @param {number} [kind=RouteKind.citizen] route kind, as in routeFirstDirection
 * @param {number} [speed] speed mode; default: the figure speed of the walker type
 * @returns {number} the walker direction after the move
 */
export function moveAtTypeSpeed(state, walker, kind = RouteKind.citizen, speed = undefined) {
  if (!state.grids?.terrain) return walker.direction;
  const mode = speed ?? (state.figureSpeeds ? state.figureSpeeds[walker.type] ?? 0 : SPEED_MODE_WITHOUT_TABLE);
  walker.speedPhase ??= 0;
  speedScheduleStep(walker, mode, (w, steps) => routeTicks(w, state.grids, steps, kind, state));
  return walker.direction;
}

/**
 * One route tick of a walker that moves toward its destination tile (destinationX, destinationY). At each tile end it reads
 * the next facing of its route, where it arrives when the route is used up and is lost when no route exists, and gets the
 * direction reroute (9) when the native terrain check refuses the next tile (the walker action decides what follows, as in
 * the native code).
 * @param {Object} walker walker record fields (x, y, gridOffset, destinationX, destinationY, direction)
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @param {number} [kind=RouteKind.citizen] route kind, as in routeFirstDirection
 * @param {Object | null} [state] city state; default: the state updateWalkers last ran for these grids
 * @returns {void}
 */
export function routeTick(walker, grids, kind = RouteKind.citizen, state = null) {
  routeTicks(walker, grids, 1, kind, state);
}

/**
 * One progress step of the route ticks (the loop body of native WalkerRouteTicksLive).
 * @param {Object} walker walker record fields
 * @param {{terrain: ArrayLike<number>}} grids city grids holding the terrain flags
 * @param {number} kind route kind (RouteKind)
 * @param {Object | null} owner city state
 * @returns {boolean} true when the walker goes on, false when its route ended (direction 8 or above)
 */
function routeStepOnce(walker, grids, kind, owner) {
  if (advanceProgress(walker)) {
    if (owner) provideServiceVisit(owner, walker);
    if (walker.isBoat && boatFacingHook && owner) {
      walker.direction = boatFacingHook(owner, walker);
      if (walker.direction >= DIRECTION_COUNT) return false;
    } else {
      const slots = usesRouteSlots(owner, walker);
      walker.direction = slots ? slotRouteFacing(walker, grids, kind, owner) : heldRouteFacing(walker, grids, kind, owner);
      const held = slots ? null : heldRoutes.get(walker) ?? null;
      if (terrainCheckHook) terrainCheckHook(owner ?? { grids }, walker, held ? heldLink(walker, held) : null);
      if (walker.direction >= DIRECTION_COUNT) return false;
      if (slots) {
        walker.routeProgress = (walker.routeProgress ?? 0) + 1;
      } else if (held && heldRoutes.get(walker) === held) {
        held.index += 1;
        walker.routeProgress = held.index;
      }
    }
    walker.previousDirection = walker.direction;
    walker.progressOnTile = 0;
  }
  if (walker.progressOnTile === PROGRESS_MOVE_TILE) moveToNextTile(walker, grids);
  advanceMovementPixels(walker, walker.direction);
  return true;
}

/**
 * Moves a follower one step behind its predecessor (native WalkerFollowChainSteps with one step): the walker advances
 * its tile progress, and at the tile end it turns toward the tile the predecessor just left. A follower that still stands
 * on its start tile stays hidden.
 * @param {{grids: Object}} state city state with grids
 * @param {Object} walker follower record
 * @param {Object} leader the predecessor
 * @returns {void}
 */
export function followChainStep(state, walker, leader) {
  if (walker.x === walker.sourceX && walker.y === walker.sourceY) walker.isGhost = 1;
  walker.progressOnTile += 1;
  if (walker.progressOnTile >= PROGRESS_PER_TILE) {
    walker.progressOnTile = PROGRESS_PER_TILE;
    walker.direction = generalDirection(walker.x, walker.y, leader.previousX, leader.previousY);
    if (walker.direction >= DIRECTION_COUNT) return;
    walker.previousDirection = walker.direction;
    walker.progressOnTile = 0;
  }
  advanceMovementPixels(walker, walker.direction);
  if (walker.progressOnTile === PROGRESS_MOVE_TILE) moveToNextTile(walker, state.grids);
}

/** Signed 16-bit range bounds of the native wait counter (WalkerWaitScheduleLive keeps an int16). */
const INT16_RANGE = 65536;
const INT16_MAX = 32767;
/** Wait counter value above which the native counter resets to 0 (WalkerWaitScheduleLive). */
const WAIT_RESET_TICKS = 100;
/** Speed modes that leave the phase untouched and advance by 0, 1, 2 or 3 steps (WalkerSpeedScheduleLive). */
const SPEED_MODE_ZERO = 0;
const SPEED_MODE_SIX = 6;
const SPEED_MODE_TWELVE = 12;
const SPEED_MODE_LAST_PLAIN = 17;
/** Speed modes 4 to 17 use one rule each, indexed by mode - SPEED_MODE_FIRST_RULE. */
const SPEED_MODE_FIRST_RULE = 4;
/** Phase rules of speed modes 4 to 17: threshold (phase below it advances), active steps, reset steps (-1 none). */
const SPEED_RULES = Object.freeze([
  { threshold: 2, active: 1, reset: -1 }, { threshold: 3, active: 1, reset: -1 }, { threshold: 0, active: 0, reset: -1 },
  { threshold: 3, active: 1, reset: 2 }, { threshold: 2, active: 1, reset: 2 }, { threshold: 1, active: 1, reset: 2 },
  { threshold: 2, active: 2, reset: 1 }, { threshold: 3, active: 2, reset: 1 }, { threshold: 0, active: 0, reset: -1 },
  { threshold: 3, active: 2, reset: 3 }, { threshold: 2, active: 2, reset: 3 }, { threshold: 1, active: 3, reset: 2 },
  { threshold: 2, active: 3, reset: 2 }, { threshold: 3, active: 3, reset: 2 },
]);

/**
 * Wraps a number into the signed 16-bit range, the native int16 store of the wait counter.
 * @param {number} value integer to wrap
 * @returns {number} the value as a signed 16-bit integer
 */
function wrapInt16(value) {
  const wrapped = ((value % INT16_RANGE) + INT16_RANGE) % INT16_RANGE;
  return wrapped > INT16_MAX ? wrapped - INT16_RANGE : wrapped;
}

/**
 * Speed schedule of a walker (WalkerSpeedScheduleLive): each mode decides how many progress steps the walker
 * advances this tick, using the walker's speedPhase. Modes 0, 6, 12 and above 17 advance by a fixed count (0, 1,
 * 2 or 3) and leave the phase untouched.
 * @param {{speedPhase: number}} walker walker record fields (speedPhase is updated)
 * @param {number} mode speed mode of the walker type
 * @param {(walker: Object, steps: number) => number} advance advances the walker by steps and returns its result
 * @returns {number} the value returned by advance
 */
export function speedScheduleStep(walker, mode, advance) {
  if (mode === SPEED_MODE_ZERO || mode === SPEED_MODE_SIX || mode === SPEED_MODE_TWELVE || mode > SPEED_MODE_LAST_PLAIN) {
    const fixed = mode === SPEED_MODE_ZERO ? 0 : mode === SPEED_MODE_SIX ? 1 : mode === SPEED_MODE_TWELVE ? 2 : 3;
    return advance(walker, fixed);
  }
  if (mode === 1) {
    if (walker.speedPhase > 2) {
      const result = advance(walker, 1);
      walker.speedPhase = 0;
      return result;
    }
    walker.speedPhase += 1;
    return 0;
  }
  if (mode === 2) {
    if (walker.speedPhase > 1) {
      walker.speedPhase = 0;
      return advance(walker, 1);
    }
    walker.speedPhase += 1;
    return 0;
  }
  if (mode === 3) {
    if (walker.speedPhase === 0) {
      const result = advance(walker, 1);
      walker.speedPhase = 1;
      return result;
    }
    walker.speedPhase = 0;
    return 0;
  }
  const rule = SPEED_RULES[mode - SPEED_MODE_FIRST_RULE];
  if (walker.speedPhase < rule.threshold) {
    const result = advance(walker, rule.active);
    walker.speedPhase += 1;
    return result;
  }
  const result = rule.reset >= 0 ? advance(walker, rule.reset) : 0;
  walker.speedPhase = 0;
  return result;
}

/**
 * Wait schedule of a walker (WalkerWaitScheduleLive): counts the walker's wait ticks and advances it once every
 * interval ticks. An interval of 1 or less advances every tick.
 * @param {{waitTicks: number}} walker walker record fields (waitTicks is updated)
 * @param {number} interval ticks between two advances
 * @param {(walker: Object, steps: number) => number} advance advances the walker by steps and returns its result
 * @returns {number} the value returned by advance, or the number of advances due this tick
 */
export function waitScheduleStep(walker, interval, advance) {
  if (interval <= 1) return advance(walker, 1);
  walker.waitTicks = wrapInt16(walker.waitTicks + 1);
  const count = walker.waitTicks;
  if (count % interval !== 0) return advance(walker, 1);
  if (count > WAIT_RESET_TICKS) walker.waitTicks = 0;
  return Math.trunc(count / interval);
}

/**
 * Picks the image of a walker from its image group: the group's base image plus the facing times the frame count,
 * plus the animation frame. A group has the form { base, frames } with eight facings per type.
 * @param {Object} walker walker record fields (direction, previousDirection, animationFrame)
 * @param {{base: number, frames: number}} group image group of the walker's type
 * @returns {number} the image id of the current facing and frame
 */
export function selectWalkerImage(walker, group) {
  const frames = Math.max(1, group.frames | 0);
  const frame = walker.animationFrame % frames;
  return (group.base + walkerFacing(walker) * frames + frame) | 0;
}

/** Per-type walker actions registered by other modules (migrants, cargo walkers), by walker type id. */
const walkerUpdates = new Map();

/**
 * Registers the action of one walker type; such walkers run it instead of the generic roaming and route movement.
 * @param {number} type walker type id
 * @param {(state: Object, walker: Object) => void} update action run once per tick for each living walker of the type
 * @returns {void}
 */
export function registerWalkerUpdate(type, update) {
  walkerUpdates.set(type, update);
}

/** Walk frames of a walker animation (native AnimationFrames 12). */
const WALK_FRAMES = 12;

/**
 * Advances the walk frame of a walker by one tick, wrapping at WALK_FRAMES (native per-tick frame step of the walker
 * actions; the native movement does not touch the frame).
 * @param {Object} walker walker record (animationFrame is updated)
 * @returns {void}
 */
function advanceWalkFrame(walker) {
  walker.animationFrame = (walker.animationFrame + 1) & 255;
  if (walker.animationFrame >= WALK_FRAMES) walker.animationFrame = 0;
}

/**
 * Frees a walker from the walker that targets it when that one is no longer alive or targets another walker (native
 * WalkerUpdateCycleLive).
 * @param {Array<Object>} walkers walker records
 * @param {Object} walker walker record (targetedByWalkerId is updated)
 * @returns {void}
 */
function releaseStaleTargeting(walkers, walker) {
  if (!walker.targetedByWalkerId) return;
  const hunter = walkers[walker.targetedByWalkerId];
  if (hunter?.state !== WalkerState.Alive || hunter.targetWalkerId !== walker.id) walker.targetedByWalkerId = 0;
}

/**
 * Runs the walker tick for every live walker of the city, in record order: each walker runs the action of its type
 * (the roaming service walkers roam), its picture is stored as a runtime image id, and finished walkers are removed.
 * A walker that another one marked dead runs its action once more and is then deleted, as in the native cycle.
 * @param {Object} state city state with walkers, and grids (terrain) once the city screen sets them
 * @returns {void}
 */
export function updateWalkers(state) {
  const grids = state.grids;
  const walkers = state.walkers;
  if (!grids || !grids.terrain || !walkers) return;
  stateOfGrids.set(grids, state);
  // The tile lists of a city just loaded: the actions read the heads of the tiles (native walkerIds grid).
  if (!grids.walkerIds) ensureTileChain(state);
  const imageBases = new Map();
  for (let id = 1; id < walkers.length; id += 1) {
    const walker = walkers[id];
    if (!walker || !walker.state) continue;
    releaseStaleTargeting(walkers, walker);
    /* Native currentWalkerId: the walker whose action runs (read by the sentry repair of a collapse). */
    state.currentWalkerId = id;
    /* The action ends by storing its picture; an action that writes no image id leaves the mark for storeWalkerImages. */
    const storedImage = walker.imageId;
    walker.imageId = IMAGE_UNSET;
    const custom = walkerUpdates.get(walker.type);
    if (custom) {
      custom(state, walker);
    } else if (combatHook && (walker.actionState === COMBAT_FIGHTING || walker.actionState === COMBAT_DYING)) {
      combatHook(state, walker);
    } else if (ROAMING_TYPES.includes(walker.type)) {
      // Native RoamerWithHomeWalker: the walk frame advances every tick (the movement itself keeps the frame).
      advanceWalkFrame(walker);
      serviceRoamTick(state, walker);
    }
    storeWalkerImages(state, walker, storedImage, imageBases);
    /* Native UpdateCycleLive: a walker that died this tick is deleted, which frees its building's walker slot. */
    if (walker.state === WalkerState.Dead) {
      if (state.deleteWalker) {
        state.deleteWalker(state, id);
      } else {
        if (grids.tileChain) detachFromTile(grids.tileChain, walker);
        walker.state = WalkerState.Unused;
      }
    }
  }
  // The native loop leaves currentWalkerId one past the last record: no walker is current between two ticks.
  state.currentWalkerId = WALKER_CAPACITY;
  sessionCurrentWalkerId = WALKER_CAPACITY;
}
