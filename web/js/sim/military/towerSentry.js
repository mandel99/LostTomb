/**
 * Tower sentries (walker type 42): a sentry climbs from the road onto its tower, patrols the wall tiles around the tower,
 * shoots javelins at enemies in range, and dies when it leaves the walls. The tower spawn (SpawnTowerSentry) tells the
 * recruiter that a sentry is due.
 * Original owners: game/walker/WallSentryLive.c (WalkerWallSentryActionLive), game/walker/TargetHerdLive.c
 * (WalkerCheckTargetLive), game/walker/NavigationLive2.c (WalkerFindRoamTile), game/map/TerrainQueries.c
 * (MapFindUnmarkedTile), game/walker/RecordQueries.c (TowerSentryMovementTicks), game/runtime/CityRotation.c
 * (CityRotationRepairSentries), game/building/WalkerGenerationLive.c (SpawnTowerSentry).
 *
 * The ballista of SpawnTowerSentry (walker type 62) is ported here too. The ferry waits of a sentry use the soldier hooks.
 */
import { BuildingState, WalkerState } from "../cityState.js";
import { WalkerDirection, registerWalkerUpdate, speedScheduleStep, routeTick } from "../walkers.js";
import { TERRAIN_WALL, TERRAIN_GATEHOUSE } from "../constructionRequirements.js";
import { ENEMY_CORPSE_OFFSETS } from "../walkerImages.js";
import { requestWalkerSound } from "../walkerSoundRequests.js";
import { detachRouteSlot } from "../walkerRouteSlots.js";
import { detachFromTile, attachToTile } from "../tileChain.js";
import { findCombatTarget } from "./playerSoldierCombat.js";
import { createProjectile, unitTargetDirection, ProjectileType } from "./projectiles.js";
import { BuildingType } from "../buildMenu.js";
import { registerBuildingSpawn, roadAccessChecked, createWalkerRecord } from "../walkerSpawn.js";

/** Walker type of a tower sentry (native WalkerTypeIds.h Sentry). */
const SENTRY_WALKER_TYPE = 42;
/** Walker type of the tower ballista (native Ballista), its actions, image groups and timings (game/walker/ArrowLive.c). */
const BALLISTA_WALKER_TYPE = 62;
const BallistaAction = Object.freeze({ idle: 8, firing: 9 });
export const BALLISTA_GROUP = 594;
export const BALLISTA_FIRING_GROUP = 596;
const BALLISTA_HIGH_LAYER_TICKS = 10;
const BALLISTA_HEIGHT = 45;
const BALLISTA_IDLE_TICKS = 20;
const BALLISTA_THROW_TICK = 10;
const BALLISTA_SHOT_TICKS = 24;
/** Tile offset from the tower tile of the ballista for the view orientations 0, 2, 4 and 6 (native OrientationTop to Left). */
const BALLISTA_CORNERS = Object.freeze({ 0: [0, 0], 2: [1, 0], 4: [1, 1], 6: [0, 1] });

/** Actions of a sentry (native WallSentryAction) and the shared fighting, dying and ferry actions. */
export const SentryAction = Object.freeze({
  patrolling: 8, walking: 9, shooting: 10, returning: 11, climbing: 12, dying: 4, fighting: 5, onFerry: 6, waitingForFerry: 7,
});
/** Image groups of the sentry: walk, corpse and shoot (native WalkGroup, CorpseGroup, ShootGroup). */
export const TOWER_SENTRY_IMAGE_GROUPS = Object.freeze({ walk: 93, corpse: 94, shoot: 95 });
/** Terrain usage of a sentry on the walls and of one that climbs from the road (TerrainUsageWalls, TerrainUsageSoldier). */
const USAGE_WALLS = 4;
const USAGE_SOLDIER = 10;
/** Route length limit, animation frames, facings, and the grid row stride of the native grid. */
const ROAM_LENGTH = 800;
const ANIMATION_FRAMES = 12;
const DIRECTIONS = 8;
const GRID_WIDTH = 228;
/** Ticks the sentry waits on a wall tile before it picks the next one, and the wait for a ferry. */
const PATROL_WAIT_TICKS = 40;
const FERRY_WAIT_TICKS = 100;
/** Ticks between two target checks (native waitTicksNextTarget limit) and the largest distance that raises the alarm. */
const TARGET_CHECK_TICKS = 40;
const ALARM_DISTANCE = 10;
/** Ticks that the sentry stays on the high drawing layer, the wall height, and the gatehouse timer. */
const HIGH_LAYER_TICKS = 10;
const WALL_HEIGHT = 18;
const GATEHOUSE_TIMER = 24;
/** Sound group and variant of the sentry attack (native PlaySound 9, 2). */
const SENTRY_SOUND = 9;
const SENTRY_VARIANT = 2;
/** Search radii of the roam tile (MapFindUnmarkedTileWithinRadius maximum radius) and the probe distances. */
const ROAM_RADIUS = 6;
const ROAM_FAR = 8;
const ROAM_NEAR = 3;
/** Shot frame offsets per two attack ticks (native walkerShotOffsets; zero past the table). */
const SHOT_OFFSETS = Object.freeze([0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4]);
/** Soldiers value that the tower spawn leaves for the recruiter (native soldiersAvailable). */
const SOLDIERS_DUE = 2;

/**
 * Signed byte reading of a stored direction (the native int8 casts).
 * @param {number} value stored direction
 * @returns {number} the value as a signed byte
 */
function asInt8(value) {
  const byte = ((value % 256) + 256) % 256;
  return byte >= 128 ? byte - 256 : byte;
}

/**
 * First grid index of the map (the origin that map tiles are added to).
 * @param {Object} state city state
 * @returns {number} the grid origin
 */
function originOf(state) {
  return state.gridStart ?? state.mapOrigin ?? 0;
}

/**
 * Moves a sentry at its type speed (native GathererMove through WalkerSpeedScheduleLive): the destination grid offset
 * follows the destination tile and every progress step is one route tick on the wall or soldier routing.
 * @param {Object} state city state with grids and figureSpeeds
 * @param {Object} walker sentry record, updated in place
 * @returns {number} the walker direction after the move
 */
function moveSentry(state, walker) {
  const mode = state.figureSpeeds?.[SENTRY_WALKER_TYPE] ?? 0;
  walker.destinationGridOffset = originOf(state) + walker.destinationY * GRID_WIDTH + walker.destinationX;
  walker.speedPhase ??= 0;
  speedScheduleStep(walker, mode, (w, steps) => {
    for (let step = 0; step < steps; step += 1) {
      routeTick(w, state.grids);
      if (w.direction === WalkerDirection.arrived || w.direction === WalkerDirection.reroute
        || w.direction === WalkerDirection.lost || w.state !== WalkerState.Alive) break;
    }
    return w.direction;
  });
  return walker.direction;
}

/**
 * Advances the cross-country position of a walker by one pixel in its direction and updates the height ramp (native
 * WalkerMovementAdvanceTick).
 * @param {Object} walker walker record, updated in place
 * @returns {void}
 */
function movementAdvanceTick(walker) {
  const dx = [0, 1, 1, 1, 0, -1, -1, -1];
  const dy = [-1, -1, 0, 1, 1, 1, 0, -1];
  const direction = asInt8(walker.direction);
  if (direction >= 0 && direction < DIRECTIONS) {
    walker.crossCountryX = (walker.crossCountryX ?? 0) + dx[direction];
    walker.crossCountryY = (walker.crossCountryY ?? 0) + dy[direction];
  }
  if ((walker.heightAdjustedTicks ?? 0) !== 0) {
    walker.heightAdjustedTicks -= 1;
    if (walker.heightAdjustedTicks === 0) {
      walker.isGhost = 0;
      return;
    }
    walker.isGhost = 1;
    if ((walker.currentHeight ?? 0) < (walker.targetHeight ?? 0)) walker.currentHeight += 1;
    if ((walker.currentHeight ?? 0) > (walker.targetHeight ?? 0)) walker.currentHeight -= 1;
  } else if ((walker.currentHeight ?? 0) !== 0) {
    walker.currentHeight -= 1;
  }
}

/**
 * Advances the movement ticks of a walker that stands still (native TowerSentryMovementTicks,.
 * @param {Object} walker walker record, updated in place
 * @param {number} ticks number of ticks
 * @returns {void}
 */
function movementTicks(walker, ticks) {
  for (let n = ticks; n > 0; n -= 1) {
    const next = ((walker.progressOnTile ?? 0) + 1) & 255;
    walker.progressOnTile = next;
    if (asInt8(next) < 15) movementAdvanceTick(walker);
    else walker.progressOnTile = 15;
  }
}

/**
 * Finds the first unmarked tile around a tile, ring by ring up to a radius (native MapFindUnmarkedTileWithinRadius with
 * size one): a tile is unmarked when the wall routing grid holds zero there.
 * @param {Object} state city state with grids.wallRouting, mapWidth and mapHeight
 * @param {number} x map column of the centre
 * @param {number} y map row of the centre
 * @param {number} maximumRadius largest ring radius
 * @returns {{x: number, y: number}|null} the tile, or null when every tile is marked
 */
export function findUnmarkedTile(state, x, y, maximumRadius) {
  const marks = state.grids?.wallRouting;
  if (!marks) return null;
  const width = state.mapWidth ?? GRID_WIDTH;
  const height = state.mapHeight ?? GRID_WIDTH;
  for (let radius = 1; radius <= maximumRadius; radius += 1) {
    const minimumX = Math.max(x - radius, 0);
    const maximumX = Math.min(x + radius, width - 1);
    const minimumY = Math.max(y - radius, 0);
    const maximumY = Math.min(y + radius, height - 1);
    for (let row = minimumY; row <= maximumY; row += 1) {
      for (let column = minimumX; column <= maximumX; column += 1) {
        if (marks[originOf(state) + row * GRID_WIDTH + column] === 0) return { x: column, y: row };
      }
    }
  }
  return null;
}

/**
 * Probes for a wall tile at a distance from the tower in a direction (native Probe of WalkerFindRoamTile).
 * @param {Object} state city state
 * @param {Object} tower tower building record
 * @param {number} direction roam direction 0, 2, 4 or 6
 * @param {number} distance probe distance in tiles
 * @returns {{x: number, y: number}|null} the tile found
 */
function probe(state, tower, direction, distance) {
  let x = tower.x;
  let y = tower.y;
  if (direction === WalkerDirection.top) y -= distance;
  else if (direction === WalkerDirection.right) x += distance;
  else if (direction === WalkerDirection.bottom) y += distance;
  else if (direction === WalkerDirection.left) x -= distance;
  x = Math.min(Math.max(x, 0), (state.mapWidth ?? GRID_WIDTH) - 1);
  y = Math.min(Math.max(y, 0), (state.mapHeight ?? GRID_WIDTH) - 1);
  return findUnmarkedTile(state, x, y, ROAM_RADIUS);
}

/**
 * Turns the roam direction of a tower by one quarter (native Turn: plus two, above six back to zero).
 * @param {Object} tower tower building record, updated in place
 * @returns {void}
 */
function turn(tower) {
  tower.walkerRoamDirection = ((tower.walkerRoamDirection ?? 0) + 2) & 255;
  if (tower.walkerRoamDirection > 6) tower.walkerRoamDirection = 0;
}

/**
 * Finds the next wall tile of a patrol (native WalkerFindRoamTile): eight tiles ahead in the roam direction, otherwise
 * three tiles in each of the four directions in turn.
 * @param {Object} state city state with buildings and grids.wallRouting
 * @param {Object} walker sentry record
 * @returns {{x: number, y: number}|null} the tile, or null when none is free
 */
function findRoamTile(state, walker) {
  const tower = state.buildings[walker.buildingId];
  if (!tower) return null;
  const first = probe(state, tower, tower.walkerRoamDirection ?? 0, ROAM_FAR);
  if (first) {
    turn(tower);
    return first;
  }
  for (let i = 0; i < 4; i += 1) {
    const old = tower.walkerRoamDirection ?? 0;
    turn(tower);
    const found = probe(state, tower, old, ROAM_NEAR);
    if (found) return found;
  }
  return null;
}

/**
 * Looks for a target and starts shooting (native WalkerCheckTargetLive): only while enemy soldiers exist, every 40 ticks,
 * when a target in missile range is within ten tiles.
 * @param {Object} state city state with formationTotals, formations, walkerTypes and walkers
 * @param {Object} walker sentry record, updated in place
 * @returns {boolean} true when the sentry starts shooting
 */
function checkTarget(state, walker) {
  if ((state.formationTotals?.[3] ?? 0) <= 0) return false;
  if (walker.actionState === SentryAction.fighting || walker.actionState === SentryAction.dying
    || walker.crossCountryTerrainTimer) return false;
  walker.waitTicksNextTarget = ((walker.waitTicksNextTarget ?? 0) + 1) & 255;
  if (walker.waitTicksNextTarget < TARGET_CHECK_TICKS) return false;
  walker.waitTicksNextTarget = 0;
  const range = state.walkerTypes?.[walker.type]?.missileRange ?? 0;
  const target = state.formations?.[walker.formationIndex ?? 0] ? findCombatTarget(state, walker, range) : 0;
  if (target <= 0) return false;
  const other = state.walkers[target];
  if (Math.max(Math.abs(walker.x - other.x), Math.abs(walker.y - other.y)) > ALARM_DISTANCE) return false;
  walker.actionState = SentryAction.shooting;
  walker.destinationX = walker.x;
  walker.destinationY = walker.y;
  return true;
}

/**
 * Sends the sentry back to its source tile (native ReturnHome).
 * @param {Object} state city state
 * @param {Object} walker sentry record, updated in place
 * @returns {void}
 */
function returnHome(state, walker) {
  walker.actionState = SentryAction.returning;
  walker.destinationX = walker.sourceX;
  walker.destinationY = walker.sourceY;
  detachRouteSlot(state, walker);
}

/**
 * Walks from the road to the tower and steps onto it (native Climb): the route ends at the tile beside the tower, then the
 * sentry is placed on the tower tile and patrols.
 * @param {Object} state city state with the tile chain
 * @param {Object} walker sentry record, updated in place
 * @param {Object} tower tower building record
 * @returns {void}
 */
function climb(state, walker, tower) {
  walker.terrainUsage = USAGE_SOLDIER;
  walker.isGhost = 0;
  walker.heightAdjustedTicks = 0;
  const direction = moveSentry(state, walker);
  if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) {
    walker.state = WalkerState.Dead;
  } else if (direction === WalkerDirection.arrived) {
    const chain = state.grids?.tileChain;
    if (chain) detachFromTile(chain, walker);
    walker.x = tower.x;
    walker.sourceX = tower.x;
    walker.y = tower.y;
    walker.sourceY = tower.y;
    walker.gridOffset = originOf(state) + walker.x + walker.y * GRID_WIDTH;
    if (chain) attachToTile(chain, walker);
    walker.actionState = SentryAction.patrolling;
    detachRouteSlot(state, walker);
  }
}

/**
 * Throws a javelin when the reload is over (native Shoot): the sentry keeps its tile, aims at the target and launches;
 * without a target it returns home.
 * @param {Object} state city state with walkerTypes, walkers and formations
 * @param {Object} walker sentry record, updated in place
 * @returns {void}
 */
function shoot(state, walker) {
  movementTicks(walker, 1);
  walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & 255;
  const properties = state.walkerTypes?.[walker.type] ?? {};
  if (walker.attackTimer <= (properties.missileDelay ?? 0)) return;
  const targetId = state.formations?.[walker.formationIndex ?? 0] ? findCombatTarget(state, walker, properties.missileRange ?? 0) : 0;
  if (targetId === 0) {
    returnHome(state, walker);
    return;
  }
  const target = state.walkers[targetId];
  requestWalkerSound(state, walker, SENTRY_SOUND, SENTRY_VARIANT);
  const aim = unitTargetDirection(walker.x, walker.y, target.x, target.y);
  if (aim.status === 0) walker.direction = aim.direction;
  walker.attackTimer = 0;
  createProjectile(state, walker.id, walker.x, walker.y, target.x, target.y, ProjectileType.javelin);
}

/**
 * Sets the image of a sentry (native Image): walk by frame, shooting by the shot offset, dying by the corpse offset.
 * @param {Object} state city state with imageGroupBases and orientation
 * @param {Object} walker sentry record, updated in place
 * @returns {void}
 */
function setImage(state, walker) {
  const bases = state.imageGroupBases ?? {};
  let dir = asInt8(walker.direction) - (state.orientation ?? 0);
  if (dir < 0) dir += DIRECTIONS;
  if (walker.actionState === SentryAction.dying) {
    const index = Math.min(Math.trunc((walker.waitTicks ?? 0) / 2), ENEMY_CORPSE_OFFSETS.length - 1);
    walker.imageId = (bases[TOWER_SENTRY_IMAGE_GROUPS.corpse] ?? 0) + ENEMY_CORPSE_OFFSETS[Math.max(index, 0)];
  } else if (walker.actionState === SentryAction.shooting) {
    const shot = SHOT_OFFSETS[(walker.attackTimer ?? 0) >> 1] ?? 0;
    walker.imageId = (bases[TOWER_SENTRY_IMAGE_GROUPS.shoot] ?? 0) + shot * DIRECTIONS + dir;
  } else {
    walker.imageId = (bases[TOWER_SENTRY_IMAGE_GROUPS.walk] ?? 0) + walker.animationFrame * DIRECTIONS + dir;
  }
}

/**
 * Updates one tower sentry for one tick (native WalkerWallSentryActionLive).
 * @param {Object} state city state with buildings, grids, walkers and the soldier hooks
 * @param {Object} walker sentry record, updated in place
 * @returns {void}
 */
export function updateTowerSentry(state, walker) {
  walker.terrainUsage = USAGE_WALLS;
  walker.useCrossCountry = 0;
  walker.isGhost = 1;
  walker.heightAdjustedTicks = HIGH_LAYER_TICKS;
  walker.maxRoamLength = ROAM_LENGTH;
  const tower = state.buildings[walker.buildingId];
  if (!tower || tower.state !== BuildingState.InUse || tower.walkerId !== walker.id) walker.state = WalkerState.Dead;
  walker.animationFrame += 1;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  const onTower = walker.actionState === SentryAction.climbing || walker.actionState === SentryAction.waitingForFerry
    || walker.actionState === SentryAction.onFerry;
  if (!onTower) checkTarget(state, walker);
  switch (walker.actionState) {
    case SentryAction.fighting:
      requestWalkerSound(state, walker, SENTRY_SOUND, SENTRY_VARIANT);
      state.soldierHooks?.melee?.(state, walker);
      break;
    case SentryAction.dying:
      state.soldierHooks?.corpseTick?.(state, walker);
      break;
    case SentryAction.patrolling: {
      walker.animationFrame = 0;
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks <= PATROL_WAIT_TICKS) break;
      walker.waitTicks = 0;
      const tile = findRoamTile(state, walker);
      if (!tile) break;
      walker.actionState = SentryAction.walking;
      walker.destinationX = tile.x;
      walker.destinationY = tile.y;
      detachRouteSlot(state, walker);
      break;
    }
    case SentryAction.climbing:
      if (tower) climb(state, walker, tower);
      break;
    case SentryAction.walking: {
      const direction = moveSentry(state, walker);
      if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) walker.actionState = SentryAction.patrolling;
      else if (direction === WalkerDirection.arrived) returnHome(state, walker);
      break;
    }
    case SentryAction.returning: {
      const direction = moveSentry(state, walker);
      if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) walker.state = WalkerState.Dead;
      else if (direction === WalkerDirection.arrived) walker.actionState = SentryAction.patrolling;
      break;
    }
    case SentryAction.shooting:
      shoot(state, walker);
      break;
    case SentryAction.onFerry:
      walker.terrainUsage = USAGE_SOLDIER;
      walker.imageId = 0;
      walker.cartImageId = 0;
      break;
    case SentryAction.waitingForFerry:
      walker.terrainUsage = USAGE_SOLDIER;
      walker.animationFrame = 0;
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks > FERRY_WAIT_TICKS) {
        walker.waitTicks = 0;
        if (!state.soldierHooks?.queuedForFerry?.(state, walker)) walker.state = WalkerState.Dead;
      }
      break;
    default:
      walker.actionState = SentryAction.patrolling;
      break;
  }
  const flags = state.grids.terrain[walker.gridOffset] ?? 0;
  if ((flags & TERRAIN_WALL) !== 0) walker.currentHeight = WALL_HEIGHT;
  else if ((flags & TERRAIN_GATEHOUSE) !== 0) walker.crossCountryTerrainTimer = GATEHOUSE_TIMER;
  else if (!(walker.actionState === SentryAction.climbing || walker.actionState === SentryAction.waitingForFerry
    || walker.actionState === SentryAction.onFerry)) walker.state = WalkerState.Dead;
  if (walker.crossCountryTerrainTimer) {
    walker.crossCountryTerrainTimer -= 1;
    walker.heightAdjustedTicks = 0;
  }
  setImage(state, walker);
}

/**
 * Tower spawn of the daily tick (native SpawnTowerSentry): a tower with workers and road access that holds no sentry
 * tells the recruiter that one is due. The tower keeps a sentry slot only while its walker is alive.
 * @param {Object} state city state with buildings and walkers; soldiersAvailable is set when a sentry is due
 * @param {Object} building tower building record
 * @param {boolean} hasRoad whether the tower has road access
 * @returns {void}
 */
export function spawnTowerSentry(state, building, hasRoad) {
  if (!hasRoad || (building.numWorkers ?? 0) <= 0) return;
  const slot = building.walkerId;
  if (slot > 0) {
    const walker = state.walkers[slot];
    if (!(walker && walker.state !== WalkerState.Unused && (walker.type === SENTRY_WALKER_TYPE || !walker.type)
      && walker.buildingId === building.id)) building.walkerId = 0;
  }
  if (building.walkerId <= 0) state.soldiersAvailable = SOLDIERS_DUE;
}

/**
 * Creates the ballista of a tower when it has none and its sentry slot is taken (native SpawnTowerSentry first branch). The
 * ballista slot is cleared when its walker is gone (native Lifecycle ballista cleanup, done at the spawn here).
 * @param {Object} state city state with buildings, walkers and the grids
 * @param {Object} building tower building record with workers
 * @returns {void}
 */
export function spawnTowerBallista(state, building) {
  const slot = building.walkerId4 ?? 0;
  if (slot > 0) {
    const walker = state.walkers[slot];
    if (!(walker && walker.state !== WalkerState.Unused && walker.type === BALLISTA_WALKER_TYPE && walker.buildingId === building.id)) building.walkerId4 = 0;
  }
  if ((building.walkerId4 ?? 0) !== 0 || !building.walkerId) return;
  const id = createWalkerRecord(state, { type: BALLISTA_WALKER_TYPE, x: building.x, y: building.y, direction: 0, owner: building.player ?? 0, maxRoamLength: 0 });
  if (id === 0) return;
  building.walkerId4 = id;
  state.walkers[id].buildingId = building.id;
  state.walkers[id].actionState = BallistaAction.idle;
}

/**
 * Updates one tower ballista for one tick (native WalkerBallistaActionLive): it sits on a corner of its tower chosen by the
 * view orientation, dies with its tower, workers or sentry, and while idle looks for a target every twenty ticks; a firing
 * ballista throws a javelin at the tenth tick of its shot and rests after the twenty-fourth.
 * @param {Object} state city state with buildings, walkers, grids, orientation and the walker types
 * @param {Object} walker ballista record, updated in place
 * @returns {void}
 */
export function updateTowerBallista(state, walker) {
  walker.terrainUsage = USAGE_WALLS;
  walker.useCrossCountry = 0;
  walker.isGhost = 1;
  walker.heightAdjustedTicks = BALLISTA_HIGH_LAYER_TICKS;
  walker.currentHeight = BALLISTA_HEIGHT;
  const tower = state.buildings[walker.buildingId];
  if (!tower || tower.state !== BuildingState.InUse || tower.walkerId4 !== walker.id) walker.state = WalkerState.Dead;
  if (!tower || tower.numWorkers <= 0) walker.state = WalkerState.Dead;
  if (!tower || tower.walkerId <= 0) walker.state = WalkerState.Dead;
  const chain = state.grids.tileChain;
  if (chain) detachFromTile(chain, walker);
  const orientation = state.orientation ?? 0;
  if (tower) {
    const corner = BALLISTA_CORNERS[orientation];
    if (corner) {
      walker.x = tower.x + corner[0];
      walker.y = tower.y + corner[1];
    }
  }
  walker.gridOffset = originOf(state) + walker.x + walker.y * GRID_WIDTH;
  if (chain) attachToTile(chain, walker);
  const properties = state.walkerTypes?.[walker.type] ?? {};
  let firing = false;
  if (walker.actionState === SentryAction.dying) {
    walker.state = WalkerState.Dead;
  } else if (walker.actionState === BallistaAction.idle) {
    walker.waitTicks = (walker.waitTicks ?? 0) + 1;
    if (walker.waitTicks > BALLISTA_IDLE_TICKS) {
      walker.waitTicks = 0;
      if (ballistaTarget(state, walker, properties.missileRange ?? 0) !== 0) {
        walker.actionState = BallistaAction.firing;
        walker.attackTimer = (properties.missileDelay ?? 0) & 255;
      }
    }
  } else if (walker.actionState === BallistaAction.firing) {
    walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & 255;
    if (walker.attackTimer > (properties.missileDelay ?? 0)) {
      firing = true;
      const targetId = ballistaTarget(state, walker, properties.missileRange ?? 0);
      if (targetId !== 0) {
        const target = state.walkers[targetId];
        walker.waitTicks = (walker.waitTicks ?? 0) + 1;
        const aim = unitTargetDirection(walker.x, walker.y, target.x, target.y);
        if (aim.status === 0) walker.direction = aim.direction;
        if (walker.waitTicks === BALLISTA_THROW_TICK) {
          createProjectile(state, walker.id, walker.x, walker.y, target.x, target.y, ProjectileType.javelin);
        } else if (walker.waitTicks >= BALLISTA_SHOT_TICKS) {
          walker.waitTicks = 0;
          walker.attackTimer = 0;
        }
      } else {
        walker.actionState = BallistaAction.idle;
      }
    }
  } else {
    walker.actionState = BallistaAction.idle;
  }
  let dir = asInt8(walker.direction) - orientation;
  if (dir < 0) dir += DIRECTIONS;
  const bases = state.imageGroupBases ?? {};
  walker.imageId = walker.actionState === BallistaAction.firing && firing
    ? (bases[BALLISTA_FIRING_GROUP] ?? 0) + Math.trunc((walker.waitTicks ?? 0) / 2) * DIRECTIONS + dir
    : (bases[BALLISTA_GROUP] ?? 0) + dir;
}

/**
 * Finds a target for a ballista within a range (native BallistaTarget, WalkerCombatTargetLive): the enemy check must be on.
 * @param {Object} state city state
 * @param {Object} walker ballista record
 * @param {number} range missile range
 * @returns {number} the id of the target walker, or 0
 */
function ballistaTarget(state, walker, range) {
  return state.formations?.[walker.formationIndex ?? 0] ? findCombatTarget(state, walker, range) : 0;
}

/** Tiles around a sentry that the repair searches for an unmarked tile (native radius 2) and the cross-country pixels per tile. */
const REPAIR_RADIUS = 2;
const TILE_PIXELS = 15;

/**
 * Moves the sentries that stand on a marked wall tile (native CityRotationRepairSentries, run after a collapse or a
 * rotation): a sentry with an unmarked tile within two tiles steps there and the walker that is running (native
 * currentWalkerId) is sent to its source tile; a sentry without one is put back on its tower and patrols.
 * @param {Object} state city state with walkers, buildings, grids.wallRouting and the tile chain
 * @returns {void}
 */
export function repairSentries(state) {
  const marks = state.grids?.wallRouting;
  if (!marks) return;
  const chain = state.grids.tileChain;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const walker = state.walkers[id];
    if (!walker || walker.type !== SENTRY_WALKER_TYPE || marks[walker.gridOffset] === 0) continue;
    const found = findUnmarkedTile(state, walker.x, walker.y, REPAIR_RADIUS);
    if (!found) {
      walker.actionState = SentryAction.patrolling;
      if (chain) detachFromTile(chain, walker);
      const tower = state.buildings[walker.buildingId];
      walker.x = tower.x;
      walker.sourceX = tower.x;
      walker.y = tower.y;
      walker.sourceY = tower.y;
      walker.gridOffset = originOf(state) + walker.x + walker.y * GRID_WIDTH;
      if (chain) attachToTile(chain, walker);
      walker.actionState = SentryAction.patrolling;
      detachRouteSlot(state, walker);
    } else {
      const current = state.walkers[state.currentWalkerId ?? id] ?? walker;
      detachRouteSlot(state, current);
      walker.progressOnTile = 0;
      if (chain) detachFromTile(chain, walker);
      walker.x = found.x;
      walker.previousX = found.x;
      walker.y = found.y;
      walker.previousY = found.y;
      walker.crossCountryX = found.x * TILE_PIXELS;
      walker.crossCountryY = found.y * TILE_PIXELS;
      walker.gridOffset = originOf(state) + found.x + found.y * GRID_WIDTH;
      if (chain) attachToTile(chain, walker);
      current.actionState = SentryAction.returning;
      current.destinationX = current.sourceX;
      current.destinationY = current.sourceY;
    }
  }
}

registerWalkerUpdate(SENTRY_WALKER_TYPE, updateTowerSentry);
registerWalkerUpdate(BALLISTA_WALKER_TYPE, updateTowerBallista);
for (const type of [BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Tower]) {
  registerBuildingSpawn(type, (state, building) => {
    // Native Warning: a tower without covered houses shows the no-houses problem.
    if ((building.housesCovered ?? 0) <= 0) building.problemFlag = 2;
    const hasRoad = roadAccessChecked(state, building, 50) !== null;
    // Native SpawnTowerSentry: the ballista is created first, only for a tower with road access and workers.
    if (hasRoad && (building.numWorkers ?? 0) > 0) spawnTowerBallista(state, building);
    spawnTowerSentry(state, building, hasRoad);
  });
}
