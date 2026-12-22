/**
 * Indigenous natives: the native guard (walker type 41) that leaves its hut's meeting place, guards the post, and goes to
 * alert when the natives are restless; the hut and meeting links; the guard spawn from huts; and the missionary visit
 * that calms a native building.
 * Original owners: game/walker/TowerSentryLive.c (WalkerTowerSentryActionLive), game/population/NativeSettlements.c
 * (NativeSettlementsBuild, nearest meeting place), game/building/WalkerGenerationLive.c (WaterService, native spawn),
 * game/walker/UpdateCycleLive.c (per-cycle reset of attackingNatives and the law breach countdown),
 * game/population/ServiceProvision.c (MissionaryVisit), game/walker/WalkerActionIds.h (IndigenousNativeAction).
 *
 * Not in the C reconstruction or not ported here:
 * - The alert destination is the destination of formation record 0 (native cityGuards, set by setEnemyDestination of
 *   enemyArmyPlan.js); state.cityGuards replaces it when the host supplies one.
 * - Leaving the hut frees its walker slot and the guard is then no longer checked against the hut.
 * - A missionary visit clears the shared byte that holds both native anger and house sentiment (a union in the record).
 * - The missionary walker is registered here: it roams on the short roam length and its visit calms the natives.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { WalkerDirection, WalkerType, routeTick, registerWalkerUpdate, serviceRoamTick, speedScheduleStep } from "./walkers.js";
import { gridOffsetOf } from "./migration.js";
import { hasValidSlot, registerBuildingSpawn, spawnAtRoad } from "./walkerSpawn.js";
import { setDead, advanceAnimation } from "./walkerTypes/common.js";
import { NATIVE_SENTRY_IMAGE_GROUP, dyingSoldierImage } from "./walkerImages.js";
import { RING_SLOTS, roadRingOffset, roadRingStep } from "./ringTables.js";
import {
  TERRAIN_ROAD, TERRAIN_GROUNDWATER, TERRAIN_MEADOW, TERRAIN_WELL_ACCESS, TERRAIN_FLOODPLAIN,
} from "./constructionRequirements.js";

/** Walker type id of the indigenous native guard (game/walker/WalkerTypeIds.h IndigenousNative). */
export const INDIGENOUS_NATIVE_TYPE = 41;

/** Indigenous native action states (game/walker/WalkerActionIds.h IndigenousNativeAction). */
export const IndigenousNativeAction = Object.freeze({ goingToPost: 8, returning: 9, atRest: 10, goingToAlert: 11 });

/** Walker action states shared with other walker types (WalkerActionIds.h): fighting and dying. */
const WALKER_ACTION = Object.freeze({ dying: 4, fighting: 5 });
/** Terrain usage that lets a walker attack (game/walker/TerrainUsageIds.h TerrainUsageAttack). */
const TERRAIN_USAGE_ATTACK = 2;
/** Terrain usage that lets a walker go anywhere (TerrainUsageAny). */
const TERRAIN_USAGE_ANY = 0;
/** Terrain usage that keeps a walker on roads (TerrainUsageRoads). */
const TERRAIN_USAGE_ROADS = 1;
/** Terrain flags that block a guard: both bits of the native BlockedTerrain mask must be set. */
const BLOCKED_TERRAIN = 65540;
/** Route length limit of a guard (native maxRoamLength). */
const ROAM_LENGTH = 800;
/** Animation frames of a guard (the frame wraps at this count). */
const ANIMATION_FRAMES = 12;
/** Facing count of a walker (native Directions). */
const DIRECTIONS = 8;
/** Ticks the city law is breached when a guard goes to alert (native SecurityBreachTicks). */
const SECURITY_BREACH_TICKS = 10;
/** Direction value that marks a fighting walker (native DirectionFighting). */
const DIRECTION_FIGHTING = 11;
/** Image offsets of the fighting, dying and alert frames inside the sentry image group (native FightImages, DeathImages, AlertImages). */
const FIGHT_IMAGES = 192;
const DEATH_IMAGES = 240;
const ALERT_IMAGES = 96;
/** Combat delay ticks before a fighting guard changes its image frame (native AnimationFrames on the combat delay). */
const COMBAT_FRAME_DELAY = 12;
/** Image steps per facing of the frame strip (native direction count of the sentry images). */
const FRAME_STEP = 8;
/** Grid row stride of the native map grid (228 cells per row). */
const GRID_STRIDE = 228;
/** Terrain bits that do not keep a tile content (native TerrainMaskNotClear): the groundwater, meadow, well access,
 * floodplain, irrigated and monument site bits are cleared from the mask. */
const TERRAIN_IRRIGATED = 16777216;
const TERRAIN_MONUMENT_SITE = 268435456;
const TERRAIN_NOT_CLEAR = ~(TERRAIN_GROUNDWATER | TERRAIN_MEADOW | TERRAIN_WELL_ACCESS | TERRAIN_FLOODPLAIN
  | TERRAIN_IRRIGATED | TERRAIN_MONUMENT_SITE);
/** Route length of a missionary (native ShortRoam). */
const MISSIONARY_ROAM = 192;
/** Radius in tiles of a missionary visit (native HouseServiceMissionary scans with radius 4). */
const MISSIONARY_RADIUS = 4;
/** Spawn delay ticks of a hut before it sends out a guard (native walkerSpawnDelay > 4). */
const NATIVE_HUT_SPAWN_DELAY = 4;
/** Distance that no meeting place can be farther than when a hut links to it (native best = 1000). */
const NO_LINK_DISTANCE = 1000;
/** Meeting places the link search reads (native meetingIds size). */
const MAX_MEETINGS = 499;

/**
 * Whether a walker direction says it has arrived, rerouted or lost its way (native LostOrArrived).
 * @param {number} direction walker direction value
 * @returns {boolean} true when the route is over
 */
function lostOrArrived(direction) {
  return direction === WalkerDirection.arrived || direction === WalkerDirection.reroute || direction === WalkerDirection.lost;
}

/**
 * Sets the walker's route to a tile (the destination grid offset of the route tick).
 * @param {Object} state city state with gridStart
 * @param {Object} walker walker record
 * @param {number} x destination tile x
 * @param {number} y destination tile y
 * @returns {void}
 */
function routeTo(state, walker, x, y) {
  walker.destinationX = x;
  walker.destinationY = y;
  walker.destinationGridOffset = gridOffsetOf(x, y, state.gridStart ?? 0);
}

/**
 * Walks a route for the progress steps of one tick: one route tick per step, stopping when the route is over.
 * @param {Object} state city state with grids
 * @param {Object} walker walker record, updated in place
 * @param {number} steps progress steps this tick (from the speed schedule)
 * @returns {number} the walker direction after the steps
 */
function advanceGuard(state, walker, steps) {
  for (let step = 0; step < steps; step += 1) {
    if (!state.grids?.terrain || !walker.destinationGridOffset) break;
    routeTick(walker, state.grids);
    if (lostOrArrived(walker.direction)) break;
  }
  return walker.direction;
}

/**
 * Moves a guard at its type speed (native GathererMove through WalkerSpeedScheduleLive): the figure speed of the type
 * gives the speed mode, and the speed schedule turns the mode into progress steps.
 * @param {Object} state city state with figureSpeeds and grids
 * @param {Object} walker walker record, updated in place
 * @returns {number} the walker direction after the move
 */
function moveGuard(state, walker) {
  const mode = (state.figureSpeeds && state.figureSpeeds[INDIGENOUS_NATIVE_TYPE]) || 0;
  walker.speedPhase = walker.speedPhase ?? 0;
  speedScheduleStep(walker, mode, (w, steps) => advanceGuard(state, w, steps));
  return walker.direction;
}

/**
 * Whether a tile can hold a native post or a sentry: a road tile or a tile with no content bits (native
 * MapFindPermittedNeighbor). Tiles outside the grid are not permitted.
 * @param {ArrayLike<number>} terrain terrain flags of the grid
 * @param {number} index grid index of the tile
 * @returns {boolean} true when the tile is permitted
 */
function isPermittedTile(terrain, index) {
  if (index < 0 || index >= terrain.length) return false;
  const flags = terrain[index] & TERRAIN_NOT_CLEAR;
  return (flags & TERRAIN_ROAD) !== 0 || flags === 0;
}

/**
 * Finds the first permitted tile on the ring of a footprint, in ring order (native MapFindPermittedNeighbor, the free
 * tile search of the guard post and the water gate of the native spawns). A zero ring offset ends the ring.
 * @param {Object} state city state with grids.terrain and gridStart
 * @param {number} x footprint column in map coordinates
 * @param {number} y footprint row in map coordinates
 * @param {number} size footprint size, 0 to 6
 * @returns {{x: number, y: number} | null} the tile in map coordinates, or null when the ring holds none
 */
export function permittedNeighbourTile(state, x, y, size) {
  const terrain = state.grids?.terrain;
  if (!terrain) return null;
  const base = (state.gridStart ?? 0) + y * GRID_STRIDE + x;
  for (let slot = 0; slot < RING_SLOTS; slot += 1) {
    const delta = roadRingOffset(size, slot);
    if (delta === 0) return null;
    if (isPermittedTile(terrain, base + delta)) {
      const [dx, dy] = roadRingStep(size, slot);
      return { x: x + dx, y: y + dy };
    }
  }
  return null;
}

/**
 * Leaves the hut: the hut's walker slot is freed and the guard is no longer checked against the hut (see the header).
 * @param {Object} hut hut building record
 * @param {Object} walker walker record
 * @returns {void}
 */
function detachFromHut(hut, walker) {
  if (hut.walkerId === walker.id) hut.walkerId = 0;
  walker.detached = true;
}

/**
 * Facing of a guard for its image, relative to the city orientation (native TowerSentry direction block).
 * @param {Object} state city state with the optional orientation
 * @param {Object} walker walker record
 * @returns {number} facing in 0..7
 */
function guardFacing(state, walker) {
  let direction;
  if (walker.actionState === WALKER_ACTION.fighting || walker.direction === DIRECTION_FIGHTING) {
    direction = walker.attackDirection;
  } else if (walker.direction >= DIRECTIONS) {
    direction = walker.previousDirection;
  } else {
    direction = walker.direction;
  }
  return (direction - (state.orientation ?? 0) + DIRECTIONS) % DIRECTIONS;
}

/**
 * Sets the image id of a guard for its facing and frame (native TowerSentry image block).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function setGuardImage(state, walker) {
  const direction = guardFacing(state, walker);
  let image;
  if (walker.actionState === WALKER_ACTION.dying) {
    image = dyingSoldierImage(walker.waitTicks ?? 0, DEATH_IMAGES);
  } else if (walker.actionState === WALKER_ACTION.fighting) {
    const combatDelay = walker.combatDelay ?? 0;
    image = direction + FIGHT_IMAGES;
    if (combatDelay >= COMBAT_FRAME_DELAY) image += Math.trunc((combatDelay - COMBAT_FRAME_DELAY) / 2) * FRAME_STEP;
  } else if (walker.direction === DIRECTION_FIGHTING) {
    image = direction + (walker.animationFrame >> 1) * DIRECTIONS + FIGHT_IMAGES;
  } else if (walker.actionState === IndigenousNativeAction.goingToAlert) {
    image = direction + walker.animationFrame * DIRECTIONS + ALERT_IMAGES;
  } else {
    image = direction + walker.animationFrame * DIRECTIONS;
  }
  // The native adds the runtime first image of the group (sentryImage), not the group number.
  const base = state.imageGroupBases?.[NATIVE_SENTRY_IMAGE_GROUP];
  if (base !== undefined) walker.imageId = image + base;
}

/**
 * Starts a guard toward alert: a restless city sends it to the city guards' tile (native alert branch of AtRest).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {boolean} true when the guard set out (the city supplies a target)
 */
function setAlertRoute(state, walker) {
  const target = state.cityGuards ?? state.formations?.[0];
  if (!target) return false;
  walker.actionState = IndigenousNativeAction.goingToAlert;
  routeTo(state, walker, target.destinationX ?? target.x, target.destinationY ?? target.y);
  walker.criminalTargetId = target.destinationBuildingId ?? target.buildingId ?? 0;
  return true;
}

/**
 * Updates one indigenous native guard for one tick (native WalkerTowerSentryActionLive): a guard on a blocked tile dies,
 * a guard whose hut no longer holds it dies, and the guard rests, goes to its post, returns, or goes to alert.
 * @param {Object} state city state with grids, buildings, city (the active city record) and gridStart
 * @param {Object} walker indigenous native walker record
 * @returns {void}
 */
export function updateIndigenousNative(state, walker) {
  const terrain = state.grids?.terrain;
  if (terrain && (terrain[walker.gridOffset] & BLOCKED_TERRAIN) === BLOCKED_TERRAIN) {
    setDead(walker);
    return;
  }
  const city = state.city;
  walker.terrainUsage = TERRAIN_USAGE_ANY;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = ROAM_LENGTH;
  const hut = state.buildings[walker.buildingId];
  if (!hut || hut.state !== BuildingState.InUse || (!walker.detached && hut.walkerId !== walker.id)) setDead(walker);
  if (walker.state !== WalkerState.Alive) return;
  advanceAnimation(walker, ANIMATION_FRAMES);

  switch (walker.actionState) {
    case WALKER_ACTION.fighting:
      state.soldierHooks?.melee?.(state, walker);
      break;
    case WALKER_ACTION.dying:
      state.soldierHooks?.corpseTick?.(state, walker);
      break;
    case IndigenousNativeAction.goingToAlert:
      city.lawBreach = SECURITY_BREACH_TICKS;
      city.attackingNatives = (city.attackingNatives ?? 0) + 1;
      walker.terrainUsage = TERRAIN_USAGE_ATTACK;
      if (lostOrArrived(moveGuard(state, walker))) walker.actionState = IndigenousNativeAction.atRest;
      break;
    case IndigenousNativeAction.atRest:
      walker.animationFrame = 0;
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > (walker.id & 3) + 10) {
        const meeting = state.buildings[hut.subtype];
        walker.waitTicks = 0;
        if (city.nativesRestless !== 0) {
          setAlertRoute(state, walker);
        } else if (meeting) {
          const post = permittedNeighbourTile(state, meeting.x, meeting.y, meeting.size);
          if (post) {
            walker.actionState = IndigenousNativeAction.goingToPost;
            routeTo(state, walker, post.x, post.y);
          }
        }
        detachFromHut(hut, walker);
      }
      break;
    case IndigenousNativeAction.goingToPost: {
      const direction = moveGuard(state, walker);
      if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) {
        setDead(walker);
      } else if (direction === WalkerDirection.arrived) {
        walker.actionState = IndigenousNativeAction.returning;
        routeTo(state, walker, walker.sourceX, walker.sourceY);
      }
      break;
    }
    case IndigenousNativeAction.returning:
      if (lostOrArrived(moveGuard(state, walker))) setDead(walker);
      break;
    default:
      walker.actionState = IndigenousNativeAction.atRest;
      break;
  }
  if (walker.state === WalkerState.Alive) setGuardImage(state, walker);
}

/**
 * Starts a guard at the road beside its hut and records where it returns to (native SpawnSlot for IndigenousNative).
 * @param {Object} state city state
 * @param {Object} hut native hut building record, linked to a meeting place
 * @returns {number} the new walker id, or 0 when no road or no slot exists
 */
export function spawnIndigenousNative(state, hut) {
  const walkerId = spawnAtRoad(state, hut, INDIGENOUS_NATIVE_TYPE, IndigenousNativeAction.atRest);
  if (walkerId === 0) return 0;
  const walker = state.walkers[walkerId];
  walker.sourceX = walker.x;
  walker.sourceY = walker.y;
  hut.walkerId = walkerId;
  return walkerId;
}

/** Spawn delay ticks of a meeting place before it sends a native trader (native walkerSpawnDelay > 8). */
const MEETING_SPAWN_DELAY = 8;
/** Walker type id of the native trader (WalkerTypeIds.h). */
const NATIVE_TRADER_TYPE = 58;
/** Action state a native trader starts with (native SpawnSlot action 10, NativeTraderAction searching). */
const NATIVE_TRADER_START_ACTION = 10;

/**
 * Sends a native trader from a meeting place (native WaterService for NativeMeeting): the spawn gate set by a mission post
 * must be positive, the place must have no live trader and a permitted tile on its ring, and its delay must pass.
 * @param {Object} state city state with city, buildings and walkers
 * @param {Object} meeting native meeting place record
 * @returns {void}
 */
function stepMeetingPlaceSpawn(state, meeting) {
  if ((state.city?.walkerGenerationSpawnGate ?? 0) <= 0 || hasValidSlot(state, meeting, NATIVE_TRADER_TYPE)) return;
  if (!permittedNeighbourTile(state, meeting.x, meeting.y, meeting.size)) return;
  meeting.walkerSpawnDelay = (meeting.walkerSpawnDelay ?? 0) + 1;
  if (meeting.walkerSpawnDelay <= MEETING_SPAWN_DELAY) return;
  const walkerId = spawnAtRoad(state, meeting, NATIVE_TRADER_TYPE, NATIVE_TRADER_START_ACTION);
  if (walkerId !== 0) meeting.walkerId = walkerId;
}

/**
 * Counts the spawn delay of each native hut and sends a guard out when the delay passes and the hut has no live guard
 * (native WaterService for NativeHut). A hut without a meeting link, or without a permitted tile on its ring (the
 * water gate of the native service), does not count its delay.
 * @param {Object} state city state with buildings and walkers
 * @returns {void}
 */
export function stepNativeSpawns(state) {
  for (let id = 1; id < state.buildings.length; id += 1) {
    const hut = state.buildings[id];
    if (hut && hut.state === BuildingState.InUse) spawnNativeSettlement(state, hut);
  }
}

/**
 * Walker generation step of a native hut or meeting place (native WaterService, run once a day in building order by
 * the walker generation pass): a meeting place sends its trader (stepMeetingPlaceSpawn); a hut linked to a meeting
 * place counts its spawn delay while it has no live guard and a permitted tile on its ring, and sends the guard out
 * when the delay passes. The native step also rewrites the ground image of the hut and the meeting place with the
 * values their placement already wrote (buildingImages.js).
 * @param {Object} state city state with buildings and walkers
 * @param {Object} hut native hut or meeting place record
 * @returns {void}
 */
export function spawnNativeSettlement(state, hut) {
  if (hut.buildingType === BuildingType.NativeMeeting) {
    stepMeetingPlaceSpawn(state, hut);
    return;
  }
  if (hut.buildingType !== BuildingType.NativeHut) return;
  if (!(hut.subtype > 0) || hasValidSlot(state, hut, INDIGENOUS_NATIVE_TYPE)) return;
  if (!permittedNeighbourTile(state, hut.x, hut.y, hut.size)) return;
  hut.walkerSpawnDelay = (hut.walkerSpawnDelay ?? 0) + 1;
  if (hut.walkerSpawnDelay > NATIVE_HUT_SPAWN_DELAY) spawnIndigenousNative(state, hut);
}

registerBuildingSpawn(BuildingType.NativeHut, spawnNativeSettlement);
registerBuildingSpawn(BuildingType.NativeMeeting, spawnNativeSettlement);

/**
 * Links each native hut to the nearest native meeting place (native NativeSettlementsBuild). The distance is the larger
 * of the two axis differences; the first meeting place wins ties, and a hut with no meeting place within the limit keeps
 * subtype 0. Only the first MAX_MEETINGS meeting places take part.
 * @param {Object} state city state with buildings
 * @returns {void}
 */
export function linkNativeHuts(state) {
  const meetings = [];
  for (let id = 1; id < state.buildings.length && meetings.length < MAX_MEETINGS; id += 1) {
    const b = state.buildings[id];
    if (b && b.state === BuildingState.InUse && b.buildingType === BuildingType.NativeMeeting) meetings.push(id);
  }
  if (meetings.length === 0) return;
  const city = state.cities?.[state.currentCity ?? 0];
  if (city && !city.meetingPointX) {
    city.meetingPointX = state.buildings[meetings[0]].x;
    city.meetingPointY = state.buildings[meetings[0]].y;
  }
  for (let id = 1; id < state.buildings.length; id += 1) {
    const hut = state.buildings[id];
    if (!hut || hut.state !== BuildingState.InUse || hut.buildingType !== BuildingType.NativeHut) continue;
    let best = NO_LINK_DISTANCE;
    let nearest = 0;
    for (const meetingId of meetings) {
      const m = state.buildings[meetingId];
      const dx = Math.abs(hut.x - m.x);
      const dy = Math.abs(hut.y - m.y);
      const distance = dy <= dx ? dx : dy;
      if (distance < best) {
        nearest = meetingId;
        best = distance;
      }
    }
    hut.subtype = nearest;
  }
}

/**
 * Calms a native hut or meeting place after a missionary visit (native MissionaryVisit). The shared byte is cleared.
 * @param {Object} building building record the missionary reached
 * @returns {boolean} true when the building is a native hut or meeting place
 */
export function pacifyNativeBuilding(building) {
  if (building.buildingType !== BuildingType.NativeHut && building.buildingType !== BuildingType.NativeMeeting) return false;
  building.houseSentiment = 0;
  return true;
}

/**
 * Calms every native hut and meeting place within the missionary radius of a tile (native HouseServiceMissionary through
 * ServiceScan, clipped to the map). Map coordinates; the building ids come from the grid.
 * @param {Object} state city state with grids.buildingIds, buildings, gridStart and the map size
 * @param {number} x tile column of the missionary, map coordinates
 * @param {number} y tile row of the missionary, map coordinates
 * @returns {number} the number of native buildings calmed
 */
export function missionaryVisit(state, x, y) {
  const ids = state.grids?.buildingIds;
  if (!ids) return 0;
  const width = state.mapWidth ?? GRID_STRIDE;
  const height = state.mapHeight ?? GRID_STRIDE;
  const origin = state.mapOrigin ?? 0;
  let calmed = 0;
  for (let row = Math.max(0, y - MISSIONARY_RADIUS); row <= Math.min(height - 1, y + MISSIONARY_RADIUS); row += 1) {
    for (let column = Math.max(0, x - MISSIONARY_RADIUS); column <= Math.min(width - 1, x + MISSIONARY_RADIUS); column += 1) {
      const id = ids[origin + row * GRID_STRIDE + column] ?? 0;
      const building = id > 0 ? state.buildings[id] : null;
      if (building && pacifyNativeBuilding(building)) calmed += 1;
    }
  }
  return calmed;
}

/**
 * Runs one tick of a missionary (native WalkerMissionaryActionLive): the walker dies when its mission post no longer
 * holds it, roams on the short roam length, and calms the natives around it.
 * @param {Object} state city state with buildings, grids and the map size
 * @param {Object} walker missionary walker record, updated in place
 * @returns {void}
 */
function updateMissionary(state, walker) {
  walker.terrainUsage = TERRAIN_USAGE_ROADS;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = MISSIONARY_ROAM;
  const post = state.buildings[walker.buildingId];
  if (!post || post.state !== BuildingState.InUse || post.walkerId !== walker.id) setDead(walker);
  if (walker.state !== WalkerState.Alive) return;
  advanceAnimation(walker, ANIMATION_FRAMES);
  serviceRoamTick(state, walker);
  if (walker.state === WalkerState.Alive) missionaryVisit(state, walker.x, walker.y);
}

/**
 * Starts a city tick's walker cycle for natives: resets the attacking native count and counts down the law breach
 * (native WalkerUpdateCycleLive).
 * @param {Object} state city state with the active city record
 * @returns {void}
 */
export function beginNativeCycle(state) {
  const city = state.city;
  city.attackingNatives = 0;
  city.animalCount = 0;
  if ((city.lawBreach ?? 0) > 0) city.lawBreach -= 1;
}

registerWalkerUpdate(INDIGENOUS_NATIVE_TYPE, updateIndigenousNative);
registerWalkerUpdate(WalkerType.missionary, updateMissionary);
