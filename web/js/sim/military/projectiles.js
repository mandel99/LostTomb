/**
 * Projectiles of the soldiers and the ranged targeting of the enemy soldier tick (native ProjectileCreate.c,
 * ProjectilePath.c, ProjectileDirection.c, ProjectileAngle.c, UnitCommandUi.c UnitTargetDirection, RangedAttackLive.c,
 * SpearLive.c, ArrowLive.c, RecordQueries.c WalkerFindNearestUnassignedSoldier, WalkerSelectProjectileTarget,
 * WalkerFindCombatTargetOnTile and WalkerFindProjectileVictimOnTile, Motion.c WalkerCrossCountryAdvance).
 * createProjectileHooks returns the four soldier hooks that soldierTick.js reads (findNearestUnassigned, findRangedTarget,
 * targetDirection, projectileCreate); importing the module registers the spear, arrow, bolt and javelin walker updates
 * and exports rangedAttackTick (WalkerRangedAttackLive, the naval volley).
 * Positions use the cross-country pixel grid (15 pixels per tile). A projectile keeps its cross-country setup in
 * walker.crossCountrySetup and its shooter in walker.ownerWalkerId.
 * Gaps: the facing rule of a formation hit uses directionIsSameOrAdjacent (the native spear facing, also used for the
 * arrow facing hook); the flight moves the walker on the tile chain (walkerCrossCountryAdvance) and the victims are found by
 * the native chain walk (RecordQueries.c WalkerFindCombatTargetOnTile and WalkerFindProjectileVictimOnTile); the
 * building bitfield of the path check is read from grids.bitfields when present; the ranking flag of the second target
 * class is hasLegionAboard (a transport carrying a legion ranks 40); spears hit boats by hit points (isSpearBoat); spears draw
 * the hunter sprite (the enemy sprite test in SpearLive.c never holds). Type 59 (arrow) is the enemy arrow kind
 * (enemyArrowTick: hits player walkers, marks the target formation); type 61 (bolt) is the player arrow kind.
 * The tower sentry (native type 41, TowerSentryLive.c) is not a missile shooter; it is in towerSentry.js.
 */
import { WalkerDirection, generalDirection, registerWalkerUpdate } from "../walkers.js";
import { WalkerState } from "../cityState.js";
import { scaleValueToPercent, PERCENTAGE_SCALE_OK } from "../percentage.js";
import { createWalkerRecord } from "../walkerSpawn.js";
import {
  formationContactLoss, directionIsSameOrAdjacent, isDangerousAnimal, isHerdAnimal, CombatType,
} from "./combat.js";
import { FormationLayout } from "./formationIds.js";
import { gridOffsetOf } from "./soldiers.js";
import { attachToTile, detachFromTile, ensureTileChain } from "../tileChain.js";
import { SpearImageGroup } from "../walkerImages.js";
import { walkerCombatSound, walkerKindSound } from "../walkerSoundRequests.js";

/** Projectile walker types (game/walker/WalkerTypeIds.h): arrow, javelin, bolt and spear. */
export const ProjectileType = Object.freeze({ arrow: 59, javelin: 60, bolt: 61, spear: 71 });

/** Walker type ids that the targeting rules name (WalkerTypeIds.h). */
const TypeId = Object.freeze({
  walkerNone: 0, explosion: 6, archer: 11, infantry: 12, charioteer: 13, standardBearer: 14, mapFlag: 36,
  flotsam: 37, indigenousNative: 41, sentry: 42, enemyArcher: 43, kingdomSoldier: 57, fishingBoat: 25, ferryBoat: 76,
  transport: 77, warship: 78, carpenter: 79, ballista: 62,
  crocodile: 82, hyena: 83, hippo: 84, enemyTransport: 92, enemyWarship: 93, bedouinInfantry: 99,
  egyptianWarship: 100, egyptianTransport: 101, asp: 102, lion: 103, scorpion: 104, mummy: 109,
});

/** Action states of a dying walker and of an indigenous native that is alerted (WalkerActionIds.h). */
const DYING_ACTION = 4;
/** Warship action of holding position, and the defence bonus it gives a warship hit by a spear (SpearLive.c). */
const WARSHIP_HOLDING_POSITION = 20;
const WARSHIP_HOLD_BONUS = 2;
const INDIGENOUS_ALERT_ACTION = 11;

/** Ticks after which an arrow or spear expires (ArrowMaxTicks, SpearMaxTicks) and its advance steps per tick. */
const PROJECTILE_MAX_TICKS = 120;
const PROJECTILE_STEPS = 4;
/** Cross-country pixels per tile. */
const TILE_SUBDIVISION = 15;
/** Damage of a missile that is not a bolt, and of a bolt (WalkerProjectileCreate). */
const MISSILE_DAMAGE = 10;
const BOLT_DAMAGE = 60;
/** Defence cap of a missile hit. */
const MAX_DEFENSE = 20;
/** Ticks a formation keeps its missile attack flag after a hit (missileAttackTimeout). */
const MISSILE_ATTACK_TICKS = 6;
/** Divisor of the formation strength bonus of a defender. */
const STRENGTH_DIVISOR = 20;
/** Search limit of the nearest soldier (WalkerFindNearestUnassignedSoldier) and the civilian soldier limit. */
const NEAREST_SEARCH_LIMIT = 10000;
const CIVILIAN_SOLDIER_LIMIT = 4;
/** Path check limits: segments, steps per segment and the grace cells of a start on a wall or gatehouse. */
const PATH_SEGMENTS = 1000;
const PATH_STEPS = 8;
const GATEHOUSE_GRACE = 6;
/** Terrain flags of the path check (TerrainFlags.h): wall or gatehouse, tree or wall or gatehouse, and building. */
const TERRAIN_WALL_GATEHOUSE = 49152;
const TERRAIN_TREE_WALL_GATEHOUSE = 49153;
const TERRAIN_BUILDING = 8;

/** Target class per walker type (ProjectileTargetLive.c targetCase, types 0 to 109): 0 never, 1 rank 50, 2 rank 40 or
 * 20, 3 rank 30, 4 civilian rank 10. */
const TARGET_CASE = Object.freeze([
  0, 4, 4, 4, 4, 4, 0, 4, 4, 4, 4, 1, 1, 1, 0, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 0, 0, 4, 4, 4, 0, 1, 0, 0, 0, 4, 4,
  4, 4, 4, 4, 4, 4, 0, 0, 0, 4, 0, 0, 0, 0, 1, 0,
  4, 0, 4, 0, 0, 4, 0, 0, 4, 4, 4, 4, 4, 2, 3, 4,
  4, 4, 0, 0, 0, 4, 0, 4, 4, 4, 4, 4, 0, 0, 4, 0,
  4, 0, 4, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 0,
]);

/** Constants of the angle conversion (ProjectileAngle.c, exact binary64 values read from the native image). */
const ANGLE_TURN = 6.2858;
const ANGLE_HALF_TURN = 3.1429;
const ANGLE_BIAS = 5.500075;
const ANGLE_SCALE = 5.090839670368132;

/** Formation enemy type whose spears use the enemy sprite (SpearLive.c EnemyTypeFour). */
const ENEMY_SPEAR_FORMATION_TYPE = 4;
/** Facings of a spear sprite (32 steps of the direction; the shooter's orientation turns it by four). */
const SPEAR_DIRECTIONS = 32;

/** Image group of the arrow sprites and the image offset of a player arrow (ArrowLive.c ArrowGroup, PlayerArrow). */
const ARROW_GROUP = 270;
const PLAYER_ARROW_IMAGE_OFFSET = 32;
const ENEMY_ARROW_IMAGE_OFFSET = 16;
/** Image groups of the javelin sprites: the player javelin with its shadow, and the enemy javelin with its shadow. */
const JAVELIN_IMAGE_GROUPS = Object.freeze({ player: 39, playerShadow: 40, enemy: 621, enemyShadow: 620 });
/** Image groups that the projectile sprites read (added to the image group bases by hostConfig.js). */
export const PROJECTILE_IMAGE_GROUPS = Object.freeze([ARROW_GROUP, ...Object.values(JAVELIN_IMAGE_GROUPS)]);
/** Facings of a javelin sprite (32 steps; the shooter's orientation turns it by four). */
const JAVELIN_DIRECTIONS = 32;
/** Javelin damage divisor (ArrowLive.c JavelinHit, the literal 20 that equals MaxDefense). */
const JAVELIN_DIVISOR = 20;
/** Strength cap of a formation credited with a kill (MaxStrength in ArrowLive.c). */
const MAX_STRENGTH = 100;
/** Byte wrap of the reload timer and the combat delay, and the last combat delay of a volley (RangedAttackLive.c). */
const BYTE_COUNT = 256;
const VOLLEY_CYCLE_END = 100;

/**
 * Wraps a number to the signed 16-bit range (native WORD store).
 * @param {number} value any integer
 * @returns {number} value in -32768 to 32767
 */
function word(value) {
  const unsigned = ((value % 65536) + 65536) % 65536;
  return unsigned < 32768 ? unsigned : unsigned - 65536;
}

/**
 * Wraps a number to the signed 8-bit range (native int8 store).
 * @param {number} value any integer
 * @returns {number} value in -128 to 127
 */
function signedByte(value) {
  const unsigned = ((value % 256) + 256) % 256;
  return unsigned < 128 ? unsigned : unsigned - 256;
}

/**
 * Scales a ratio by 100 as ScaleRatioLive does; the native signed divide overflow (INT_MIN by -1) yields INT_MIN.
 * @param {number} value numerator, int32
 * @param {number} denominator denominator, int32
 * @returns {number} value times 100 divided by the denominator
 */
function scaleRatio(value, denominator) {
  const scaled = scaleValueToPercent(value, denominator);
  return scaled.status === PERCENTAGE_SCALE_OK ? scaled.value : -2147483648;
}

/**
 * Sixteen-way direction of a projectile from one tile to another (native ProjectileDirection, 0 to 15).
 * @param {number} x1 origin x
 * @param {number} y1 origin y
 * @param {number} x2 target x
 * @param {number} y2 target y
 * @returns {number} direction 0 to 15
 */
export function projectileDirection(x1, y1, x2, y2) {
  const dx = x2 < x1 ? (x1 - x2) | 0 : (x2 - x1) | 0;
  const dy = y2 < y1 ? (y1 - y2) | 0 : (y2 - y1) | 0;
  let ratio = 100;
  if (dy < dx) ratio = scaleRatio(dx, dy);
  else if (dx < dy) ratio = (0 - scaleRatio(dy, dx)) | 0;
  if (x1 === x2) {
    if (y2 < y1) return 0;
    if (y1 < y2) return 8;
  }
  if (x2 < x1) {
    if (y1 === y2) return 12;
    if (y1 <= y2) {
      if (ratio > 499) return 12;
      if (ratio > 199) return 11;
      if (ratio > -200) return 10;
      return (ratio > -500 ? 1 : 0) + 8;
    }
    if (ratio > 499) return 12;
    if (ratio > 199) return 13;
    if (ratio > -200) return 14;
    return ((ratio < -499 ? 1 : 0) - 1) & 15;
  }
  if (x2 <= x1) return 0;
  if (y1 === y2) return 4;
  if (y2 < y1) {
    if (ratio > 499) return 4;
    if (ratio > 199) return 3;
    if (ratio > -200) return 2;
    return ratio > -500 ? 1 : 0;
  }
  if (ratio > 499) return 4;
  if (ratio > 199) return 5;
  if (ratio > -200) return 6;
  return (ratio < -499 ? 1 : 0) + 7;
}

/**
 * Eight-way facing of a walker towards a tile (native UnitTargetDirection in UnitCommandUi.c).
 * @param {number} x walker x
 * @param {number} y walker y
 * @param {number} targetX target x
 * @param {number} targetY target y
 * @returns {{status: number, direction: number}} status PERCENTAGE_SCALE_OK with the facing, or the overflow status
 */
export function unitTargetDirection(x, y, targetX, targetY) {
  const dx = targetX < x ? (x - targetX) | 0 : (targetX - x) | 0;
  const dy = targetY < y ? (y - targetY) | 0 : (targetY - y) | 0;
  let ratio = 100;
  if (dy < dx || dx < dy) {
    const scaled = dy < dx ? scaleValueToPercent(dx, dy) : scaleValueToPercent(dy, dx);
    if (scaled.status !== PERCENTAGE_SCALE_OK) return { status: scaled.status, direction: 0 };
    ratio = dy < dx ? scaled.value : (0 - scaled.value) | 0;
  }
  /** Builds the successful result with a facing. */
  const ok = (direction) => ({ status: PERCENTAGE_SCALE_OK, direction });
  if (x === targetX) {
    if (targetY < y) return ok(0);
    if (y < targetY) return ok(WalkerDirection.bottom);
  }
  if (targetX < x) {
    if (y === targetY) return ok(WalkerDirection.left);
    if (targetY < y) return ok(ratio > 399 ? WalkerDirection.left : ((ratio < -399 ? 1 : 0) - 1) & 7);
    return ok(ratio > 399 ? WalkerDirection.left : (ratio > -400 ? 1 : 0) + 4);
  }
  if (targetX > x) {
    if (y === targetY) return ok(WalkerDirection.right);
    if (y <= targetY) return ok(ratio > 399 ? WalkerDirection.right : (ratio < -399 ? 1 : 0) + 3);
    return ok(ratio > 399 ? WalkerDirection.right : (ratio > -400 ? 1 : 0));
  }
  return ok(0);
}

/**
 * Angle byte of a projectile towards a tile (native ProjectileAngle, 0 to 255; the sprite uses the low 5 bits).
 * The native code converts an asin result with inherited x87 precision; binary64 is used here.
 * @param {number} x1 origin x
 * @param {number} y1 origin y
 * @param {number} x2 target x
 * @param {number} y2 target y
 * @returns {number} angle byte
 */
export function projectileAngle(x1, y1, x2, y2) {
  const deltaX = (x2 - x1) | 0;
  const deltaY = (y1 - y2) | 0;
  const radius = Math.sqrt(deltaY * deltaY + deltaX * deltaX);
  if (radius === 0) return 0;
  const ratio = Math.min(1, Math.max(-1, deltaY / radius));
  let angle = Math.asin(ratio);
  // The native test reads the x87 status of the horizontal compare: a target left of or straight above/below the
  // origin takes the other half turn.
  if (deltaX <= 0) angle = ANGLE_HALF_TURN - angle;
  angle -= ANGLE_BIAS;
  while (angle < 0) angle += ANGLE_TURN;
  return Math.trunc((ANGLE_TURN - angle) * ANGLE_SCALE) & 255;
}

/**
 * Updates the error term of a cross-country setup before a step (native WalkerCrossCountryUpdateError).
 * @param {Object} setup cross-country setup, updated in place
 * @returns {void}
 */
function updateError(setup) {
  if (setup.axis === 1) {
    let component = setup.deltaY;
    if (setup.error < 0) setup.error = word(setup.error + component * 2);
    else {
      component = word(component - setup.deltaX);
      setup.error = word(setup.error + component * 2);
    }
    setup.deltaX = word(setup.deltaX - 1);
  } else {
    let component = setup.deltaX;
    if (setup.error < 0) setup.error = word(setup.error + component * 2);
    else {
      component = word(component - setup.deltaY);
      setup.error = word(setup.error + component * 2);
    }
    setup.deltaY = word(setup.deltaY - 1);
  }
}

/**
 * Moves one pixel coordinate a single step towards its target (native WalkerCrossCountryStepX and StepY).
 * @param {number} current current pixel coordinate
 * @param {number} target target pixel coordinate
 * @returns {number} the coordinate after one step
 */
function stepPixel(current, target) {
  if (current < target) return word(current + 1);
  if (current > target) return word(current - 1);
  return current;
}

/**
 * Runs one cross-country step of a setup over a pixel pair (the loop body shared by the advance and the path check).
 * @param {Object} setup cross-country setup, updated in place
 * @param {{x: number, y: number}} pixel current pixel, updated in place
 * @returns {void}
 */
function stepSetup(setup, pixel) {
  updateError(setup);
  if (setup.axis === 2) {
    pixel.y = stepPixel(pixel.y, setup.targetY);
    if (setup.error >= 0) {
      setup.deltaX = word(setup.deltaX - 1);
      pixel.x = stepPixel(pixel.x, setup.targetX);
    }
  } else {
    pixel.x = stepPixel(pixel.x, setup.targetX);
    if (setup.error >= 0) {
      setup.deltaY = word(setup.deltaY - 1);
      pixel.y = stepPixel(pixel.y, setup.targetY);
    }
  }
}

/**
 * Sets the cross-country setup of a walker from one pixel to a target pixel (native WalkerCrossCountrySetup): the
 * target, the pixel deltas, the error term and the major axis. The facing comes from the tile rule (projectile false)
 * or from the projectile rule (projectile true).
 * @param {Object} walker walker record, crossCountrySetup and direction updated in place
 * @param {number} fromX start pixel x
 * @param {number} fromY start pixel y
 * @param {number} targetX target pixel x
 * @param {number} targetY target pixel y
 * @param {boolean} projectile true for the projectile facing rule
 * @returns {void}
 */
export function setCrossCountry(walker, fromX, fromY, targetX, targetY, projectile) {
  const setup = { targetX: word(targetX), targetY: word(targetY), deltaX: 0, deltaY: 0, error: 0, axis: 1 };
  setup.deltaX = word(fromX > targetX ? fromX - targetX : targetX - fromX);
  setup.deltaY = word(fromY > targetY ? fromY - targetY : targetY - fromY);
  const ux = setup.deltaX & 65535;
  const uy = setup.deltaY & 65535;
  let error = 0;
  if (setup.deltaX < setup.deltaY) error = ux * 2 - uy;
  else if (setup.deltaX > setup.deltaY) error = uy * 2 - ux;
  setup.error = word(error);
  if (projectile) {
    walker.direction = projectileDirection(fromX, fromY, targetX, targetY);
  } else {
    let direction = generalDirection(fromX, fromY, targetX, targetY);
    if (setup.deltaY > setup.deltaX * 2) {
      if (direction === WalkerDirection.topRight || direction === WalkerDirection.topLeft) direction = WalkerDirection.top;
      else if (direction === WalkerDirection.bottomRight || direction === WalkerDirection.bottomLeft) direction = WalkerDirection.bottom;
    }
    if (setup.deltaX > setup.deltaY * 2) {
      if (direction === WalkerDirection.topRight || direction === WalkerDirection.bottomRight) direction = WalkerDirection.right;
      else if (direction === WalkerDirection.bottomLeft || direction === WalkerDirection.topLeft) direction = WalkerDirection.left;
    }
    walker.direction = direction;
  }
  setup.axis = setup.deltaY > setup.deltaX ? 2 : 1;
  walker.crossCountrySetup = setup;
}

/**
 * Advances a walker along its cross-country setup (native WalkerCrossCountryAdvance without the tile chain): up to the
 * step count, stopping early at the target; the tile position follows the pixel position.
 * @param {Object} walker walker record with crossCountrySetup, updated in place
 * @param {number} steps number of pixel steps
 * @returns {number} 1 when the walker has arrived (or has no setup), else 0
 */
export function crossCountryAdvance(walker, steps) {
  const setup = walker.crossCountrySetup;
  if (!setup) return 1;
  const pixel = { x: walker.crossCountryX, y: walker.crossCountryY };
  let arrived = 0;
  for (let step = 0; step < steps; step += 1) {
    if (setup.deltaY + setup.deltaX <= 0) {
      arrived = 1;
      break;
    }
    stepSetup(setup, pixel);
  }
  walker.crossCountryX = pixel.x;
  walker.crossCountryY = pixel.y;
  walker.x = Math.trunc(pixel.x / TILE_SUBDIVISION);
  walker.y = Math.trunc(pixel.y / TILE_SUBDIVISION);
  return arrived;
}

/** Terrain bit of a building tile and the ticks a cross-country walker keeps the building timer (native Motion.c). */
const TERRAIN_BUILDING_FLAG = 8;
const BUILDING_TIMER_TICKS = 8;

/**
 * Moves a walker along its cross-country setup on the tile chain (native WalkerCrossCountryAdvance): the walker leaves
 * its tile list, each step counts its missile phase down and moves a pixel until the target is reached, then the tile
 * position, grid offset and building timer follow the pixel position and the walker joins the list of its new tile.
 * @param {Object} state city state with grids (terrain and the tile chain), walkers and gridStart
 * @param {Object} walker walker record with crossCountrySetup, updated in place
 * @param {number} steps number of pixel steps
 * @returns {number} 1 when the walker has arrived, else 0
 */
export function walkerCrossCountryAdvance(state, walker, steps) {
  const chain = ensureTileChain(state);
  if (chain) detachFromTile(chain, walker);
  const setup = walker.crossCountrySetup;
  let arrived = 0;
  for (let step = 0; step < steps; step += 1) {
    walker.missileDamage = walker.missileDamage > 0 ? walker.missileDamage - 1 : 0;
    if (!setup || crossCountryAdvance(walker, 1) === 1) {
      arrived = 1;
      break;
    }
  }
  walker.gridOffset = gridOffsetOf(state, walker.x, walker.y);
  const terrain = state.grids?.terrain;
  if (terrain && (terrain[walker.gridOffset] & TERRAIN_BUILDING_FLAG) !== 0) walker.crossCountryTerrainTimer = BUILDING_TIMER_TICKS;
  else if ((walker.crossCountryTerrainTimer ?? 0) > 0) walker.crossCountryTerrainTimer -= 1;
  if (chain) attachToTile(chain, walker);
  return arrived;
}

/**
 * Tells whether a projectile flight from a tile to a target tile crosses no tree, wall, gatehouse or building (native
 * WalkerProjectilePathClear). The flight runs in pixels from the tile centre; the first blocking cell ends it. A flight
 * that starts on a wall or gatehouse skips a few cells first.
 * @param {Object} state city state with grids.terrain and optional grids.bitfields
 * @param {number} x origin tile x
 * @param {number} y origin tile y
 * @param {number} targetX target tile x
 * @param {number} targetY target tile y
 * @returns {number} 1 when the path is clear, else 0
 */
export function projectilePathClear(state, x, y, targetX, targetY) {
  const terrain = state.grids.terrain;
  const bitfields = state.grids.bitfields;
  const scratch = { crossCountrySetup: null, crossCountryX: 0, crossCountryY: 0, x: 0, y: 0, direction: 0 };
  const fromX = x * TILE_SUBDIVISION;
  const fromY = y * TILE_SUBDIVISION;
  let grace = 0;
  if ((terrain[gridOffsetOf(state, x, y)] & TERRAIN_WALL_GATEHOUSE) !== 0) grace = GATEHOUSE_GRACE;
  scratch.crossCountryX = word(fromX);
  scratch.crossCountryY = word(fromY);
  setCrossCountry(scratch, fromX, fromY, targetX * TILE_SUBDIVISION, targetY * TILE_SUBDIVISION, false);
  const setup = scratch.crossCountrySetup;
  const pixel = { x: scratch.crossCountryX, y: scratch.crossCountryY };
  for (let segment = 0; segment < PATH_SEGMENTS; segment += 1) {
    for (let step = 0; step < PATH_STEPS; step += 1) {
      if (setup.deltaX + setup.deltaY <= 0) return 1;
      stepSetup(setup, pixel);
    }
    scratch.x = Math.trunc(pixel.x / TILE_SUBDIVISION);
    scratch.y = Math.trunc(pixel.y / TILE_SUBDIVISION);
    if (grace > 0) {
      grace -= 1;
      continue;
    }
    const cell = gridOffsetOf(state, scratch.x, scratch.y);
    const flags = terrain[cell];
    if ((flags & TERRAIN_TREE_WALL_GATEHOUSE) !== 0) return 0;
    if ((flags & TERRAIN_BUILDING) !== 0 && bitfields && (bitfields[cell] & 15) !== 0) return 0;
  }
  return 0;
}

/**
 * Tells whether a walker type is a soldier of the player (Archer to Charioteer).
 * @param {number} type walker type id
 * @returns {boolean} true for the player soldier types
 */
function isPlayerSoldier(type) {
  return type >= TypeId.archer && type <= TypeId.charioteer;
}

/**
 * Finds the nearest player soldier that no walker targets (native WalkerFindNearestUnassignedSoldier, called with the
 * searching walker's tile). When every soldier is targeted, the first living soldier is returned.
 * @param {Object} state city state with walkers
 * @param {Object} walker the searching walker (its tile is the origin)
 * @returns {number} walker id of the target, or 0 when none is alive
 */
export function findNearestUnassigned(state, walker) {
  let best = NEAREST_SEARCH_LIMIT;
  let result = 0;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const other = state.walkers[id];
    if (other.state !== WalkerState.Alive || other.actionState === DYING_ACTION) continue;
    if ((other.targetedByWalkerId ?? 0) !== 0 || !isPlayerSoldier(other.type)) continue;
    const distance = Math.max(Math.abs(other.x - walker.x), Math.abs(other.y - walker.y));
    if (distance < best) {
      best = distance;
      result = id;
    }
  }
  if (result !== 0) return result;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const other = state.walkers[id];
    if (other.state === WalkerState.Alive && other.actionState !== DYING_ACTION && isPlayerSoldier(other.type)) return id;
  }
  return 0;
}

/**
 * Chooses the target of a ranged volley (native WalkerSelectProjectileTarget): the highest class in range with the
 * nearest distance, reached over a clear path. Civilians count only while the city has few soldiers.
 * @param {Object} state city state with walkers, city.soldiers and grids
 * @param {Object} walker the shooting walker
 * @param {number} maximumDistance the range of the walker type (missileRange)
 * @returns {{x: number, y: number} | null} the target tile, or null when nothing is in range
 */
export function findRangedTarget(state, walker, maximumDistance) {
  const allowCivilian = (state.city?.soldiers ?? 0) < CIVILIAN_SOLDIER_LIMIT;
  let distanceLimit = maximumDistance;
  let best = null;
  let priority = 0;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const other = state.walkers[id];
    if (other.state !== WalkerState.Alive || other.actionState === DYING_ACTION) continue;
    const branch = other.type < TARGET_CASE.length ? TARGET_CASE[other.type] : 4;
    let rank;
    if (branch === 0) continue;
    if (branch === 1) rank = 50;
    else if (branch === 2) rank = other.hasLegionAboard ? 40 : 20;
    else if (branch === 3) rank = 30;
    else {
      if (!allowCivilian) continue;
      rank = 10;
    }
    const dist = Math.max(Math.abs(walker.x - other.x), Math.abs(walker.y - other.y)) + (rank === 10 ? 5 : 0);
    if (rank > priority && dist < distanceLimit &&
        projectilePathClear(state, walker.x, walker.y, other.x, other.y) !== 0) {
      distanceLimit = dist;
      best = other;
      priority = rank;
    }
  }
  return best ? { x: best.x, y: best.y } : null;
}

/**
 * Finds the first living enemy target on the projectile's tile (native WalkerFindCombatTargetOnTile, the arrow victim
 * of a player arrow). The projectile itself is never a candidate.
 * @param {Object} state city state with walkers
 * @param {Object} walker the projectile
 * @returns {number} walker id, or 0 when none
 */
function findCombatTargetOnTile(state, walker) {
  const chain = ensureTileChain(state);
  let id = chain ? chain.gridHeads[walker.gridOffset] ?? 0 : 0;
  while (id > 0) {
    const other = state.walkers[id];
    if (other.actionState !== DYING_ACTION) {
      const type = other.type;
      const enemy = (type >= TypeId.enemyArcher && type <= TypeId.kingdomSoldier) ||
        (type === TypeId.indigenousNative && other.actionState === INDIGENOUS_ALERT_ACTION) ||
        type === TypeId.crocodile || type === TypeId.hyena || type === TypeId.scorpion || type === TypeId.asp ||
        type === TypeId.lion || type === TypeId.hippo || type === TypeId.mummy || type === TypeId.bedouinInfantry ||
        type === TypeId.egyptianWarship || type === TypeId.egyptianTransport || type === TypeId.enemyWarship ||
        type === TypeId.enemyTransport;
      if (enemy) return id;
    }
    id = other.nextWalkerIdOnSameTile ?? 0;
  }
  return 0;
}

/**
 * Finds the first living walker on the projectile's tile that a missile may hit (native
 * WalkerFindProjectileVictimOnTile): not dying, not an empty, explosion, standard bearer, map flag or flotsam record,
 * and not a walker of the indigenous to ferry boat range or of carpenter type or above. The projectile is excluded.
 * @param {Object} state city state with walkers
 * @param {Object} walker the projectile
 * @returns {number} walker id, or 0 when none
 */
function findProjectileVictimOnTile(state, walker) {
  const chain = ensureTileChain(state);
  let id = chain ? chain.gridHeads[walker.gridOffset] ?? 0 : 0;
  while (id > 0) {
    const other = state.walkers[id];
    const type = other.type;
    if (other.actionState !== DYING_ACTION && type !== TypeId.walkerNone && type !== TypeId.explosion &&
        type !== TypeId.standardBearer && type !== TypeId.mapFlag && type !== TypeId.flotsam &&
        (type < TypeId.indigenousNative || type > TypeId.ferryBoat) && type < TypeId.carpenter) return id;
    id = other.nextWalkerIdOnSameTile ?? 0;
  }
  return 0;
}

/**
 * Creates a projectile walker from a shooter tile towards a target tile (native WalkerProjectileCreate).
 * @param {Object} state city state with walkers and currentPlayer
 * @param {number} owner walker id of the shooter
 * @param {number} x launch tile x
 * @param {number} y launch tile y
 * @param {number} targetX target tile x
 * @param {number} targetY target tile y
 * @param {number} kind projectile walker type (ProjectileType)
 * @returns {number} the new walker id, or 0 when the walker table is full
 */
export function createProjectile(state, owner, x, y, targetX, targetY, kind) {
  const id = createWalkerRecord(state, {
    type: kind, x, y, direction: 0, owner: state.currentPlayer ?? 0, maxRoamLength: 0,
  });
  if (id === 0) return 0;
  if (state.walkers[owner]) walkerCombatSound(state, state.walkers[owner]);
  const projectile = state.walkers[id];
  projectile.missileDamage = kind === ProjectileType.bolt ? BOLT_DAMAGE : MISSILE_DAMAGE;
  projectile.ownerWalkerId = owner;
  projectile.destinationX = targetX;
  projectile.destinationY = targetY;
  // The native WalkerCreate puts the cross-country position on the tile corner (x * 15, y * 15).
  projectile.crossCountryX = x * TILE_SUBDIVISION;
  projectile.crossCountryY = y * TILE_SUBDIVISION;
  setCrossCountry(projectile, projectile.crossCountryX, projectile.crossCountryY,
    targetX * TILE_SUBDIVISION, targetY * TILE_SUBDIVISION, true);
  projectile.direction = projectileAngle(x, y, targetX, targetY);
  return id;
}

/**
 * Defence of a walker against a missile: the type defence plus the bonus, capped, then the formation rule (in its
 * place: a facing penalty, a loose-line bonus or a mop-up penalty), then clamped to 0 to the cap.
 * @param {Object} target the hit walker (attackDirection read)
 * @param {Object} formation the target's formation
 * @param {number} base type missile defence plus the defender bonus
 * @returns {number} the defence used by the damage formula
 */
function missileDefense(target, formation, base) {
  let value = Math.min(base, MAX_DEFENSE);
  const facing = directionIsSameOrAdjacent(target.attackDirection, formation.direction);
  if (formation.allMembersInPlace && formation.walkerType >= TypeId.archer) {
    if (formation.walkerType <= TypeId.infantry) {
      if (!facing) value -= 4;
      else if (formation.layout >= FormationLayout.LooseLine && formation.layout <= FormationLayout.LooseLineTurned) value += 4;
      else if (formation.layout === FormationLayout.MopUp) value -= 2;
    } else if (formation.walkerType === TypeId.charioteer) {
      if (!facing) value -= 4;
      else if (formation.layout === FormationLayout.MopUp) value -= 2;
    }
  }
  return Math.min(Math.max(value, 0), MAX_DEFENSE);
}

/**
 * Damage of one missile hit: the attack times the integer share of the defence (the arrow and spear formula).
 * @param {number} attack missile attack of the projectile type
 * @param {number} defense defence from missileDefense
 * @returns {number} the damage, 0 or more
 */
function missileDamageOf(attack, defense) {
  if (!attack) return 0;
  return Math.max(Math.trunc((30 - defense) / 20) * attack, 0);
}

/**
 * Applies an arrow hit (native ArrowHit): the defence, the damage, the death of the target and its formation contact
 * loss. An enemy arrow also ends its own flight and flags the target formation with its shooter's formation.
 * @param {Object} state city state with walkers, formations, walkerTypes, currentPlayer
 * @param {Object} projectile the arrow walker
 * @param {number} targetId walker id of the target
 * @param {boolean} enemy true when an enemy missile hits a player walker
 * @returns {void}
 */
function arrowHit(state, projectile, targetId, enemy) {
  const target = state.walkers[targetId];
  const formation = state.formations[target.formationIndex];
  const bonus = target.owner === (state.currentPlayer ?? 0) ? Math.trunc((formation.strength + 10) / STRENGTH_DIVISOR) : 0;
  const maxDamage = state.walkerTypes[target.type].maximumDamage;
  const attack = state.walkerTypes[projectile.type].missileAttack;
  const defense = missileDefense(target, formation, state.walkerTypes[target.type].missileDefense + bonus);
  const total = target.damage + missileDamageOf(attack, defense);
  if (total > maxDamage) {
    target.damage = maxDamage + 1;
    target.actionState = DYING_ACTION;
    target.waitTicks = 0;
    walkerKindSound(state, target);
    formationContactLoss(state, target.formationIndex);
  } else {
    target.damage = total;
  }
  if (enemy) {
    projectile.state = WalkerState.Dead;
    if (target.formationIndex) {
      formation.missileAttackTimeout = MISSILE_ATTACK_TICKS;
      formation.missileAttackFormationId = state.walkers[projectile.ownerWalkerId]?.formationIndex ?? 0;
    }
  }
}

/**
 * Runs one tick of an arrow (native ArrowAction, player arrow): the expiry, the cross-country flight, the hit on the first
 * enemy on its tile, and the sprite of the flight direction.
 * @param {Object} state city state
 * @param {Object} walker the arrow walker, updated in place
 * @returns {void}
 */
function arrowTick(state, walker) {
  walker.useCrossCountry = 1;
  walker.progressOnTile = signedByte(walker.progressOnTile + 1);
  if (walker.progressOnTile > PROJECTILE_MAX_TICKS) walker.state = WalkerState.Dead;
  const hit = walkerCrossCountryAdvance(state, walker, PROJECTILE_STEPS);
  const targetId = findCombatTargetOnTile(state, walker);
  if (targetId) {
    arrowHit(state, walker, targetId, false);
    walker.state = WalkerState.Dead;
  } else if (hit) {
    walker.state = WalkerState.Dead;
  }
  let direction = walker.direction - (state.orientation ?? 0) * 2;
  if (direction < 0) direction += 16;
  const base = state.imageGroupBases ? state.imageGroupBases[ARROW_GROUP] : undefined;
  if (base !== undefined) walker.imageId = base + direction + PLAYER_ARROW_IMAGE_OFFSET;
}

/**
 * Runs one tick of an enemy arrow (native WalkerEnemyArrowActionLive, type 59): the same flight and expiry as the player
 * arrow, but the victim is the first player walker on its tile (native WalkerFindProjectileVictimOnTile), the hit ends the
 * flight and flags the target formation, and the sprite uses the enemy image offset.
 * @param {Object} state city state
 * @param {Object} walker the enemy arrow walker, updated in place
 * @returns {void}
 */
function enemyArrowTick(state, walker) {
  walker.useCrossCountry = 1;
  walker.progressOnTile = signedByte(walker.progressOnTile + 1);
  if (walker.progressOnTile > PROJECTILE_MAX_TICKS) walker.state = WalkerState.Dead;
  const hit = walkerCrossCountryAdvance(state, walker, PROJECTILE_STEPS);
  const targetId = findProjectileVictimOnTile(state, walker);
  if (targetId) {
    arrowHit(state, walker, targetId, true);
    walker.state = WalkerState.Dead;
  } else if (hit) {
    walker.state = WalkerState.Dead;
  }
  let direction = walker.direction - (state.orientation ?? 0) * 2;
  if (direction < 0) direction += 16;
  const base = state.imageGroupBases ? state.imageGroupBases[ARROW_GROUP] : undefined;
  if (base !== undefined) walker.imageId = base + direction + ENEMY_ARROW_IMAGE_OFFSET;
}

/**
 * Tells whether a walker type is a boat that a spear hits by hit points (native SpearIsBoat: fishing boat, transport,
 * warship).
 * @param {number} type walker type id
 * @returns {boolean} true for a boat
 */
function isSpearBoat(type) {
  return type === TypeId.fishingBoat || type === TypeId.transport || type === TypeId.warship;
}

/**
 * Applies a spear hit to a walker (native SpearHit). A boat takes damage from its hit points and dies at zero, with the
 * attack of the shooter's type, and a dead shooter hits nothing. Other walkers take damage against their maximum damage
 * with the bonus of a player soldier, the defence rule of the formation, a dying victim, and the missile flag of the
 * shooter's formation on the victim formation.
 * @param {Object} state city state with walkers, formations, walkerTypes, currentPlayer
 * @param {Object} projectile the spear walker
 * @param {number} targetId walker id of the victim
 * @param {Object} shooter walker record of the shooter
 * @returns {void}
 */
function spearHit(state, projectile, targetId, shooter) {
  const target = state.walkers[targetId];
  const formation = state.formations[target.formationIndex];
  const ownTarget = target.owner === (state.currentPlayer ?? 0);
  let bonus = 0;
  let maxDamage = state.walkerTypes[target.type].maximumDamage;
  if (ownTarget && isPlayerSoldier(target.type)) {
    bonus = Math.trunc((formation.strength + 10) / STRENGTH_DIVISOR);
  } else if (ownTarget && (target.type === TypeId.warship || target.type === TypeId.transport)) {
    maxDamage = target.maximumHitPoints;
    if (target.type === TypeId.warship && target.actionState === WARSHIP_HOLDING_POSITION) bonus = WARSHIP_HOLD_BONUS;
  }
  if (isSpearBoat(target.type)) {
    if (shooter.state === WalkerState.Dead) return;
    const defense = missileDefense(target, formation, state.walkerTypes[target.type].missileDefense + bonus);
    const damage = missileDamageOf(state.walkerTypes[shooter.type].missileAttack, defense);
    const left = target.hitPoints - damage;
    if (left > 0) {
      target.hitPoints = left;
    } else {
      target.hitPoints = 0;
      target.actionState = DYING_ACTION;
      target.waitTicks = 0;
      walkerKindSound(state, target);
    }
    return;
  }
  const defense = missileDefense(target, formation, state.walkerTypes[target.type].missileDefense + bonus);
  const damage = missileDamageOf(state.walkerTypes[projectile.type].missileAttack, defense);
  const total = target.damage + damage;
  if (total > maxDamage) {
    target.damage = maxDamage + 1;
    target.actionState = DYING_ACTION;
    target.waitTicks = 0;
    walkerKindSound(state, target);
    formationContactLoss(state, targetId);
  } else {
    target.damage = total;
  }
  formation.missileAttackTimeout = MISSILE_ATTACK_TICKS;
  formation.missileAttackFormationId = shooter.formationIndex;
}

/**
 * Sets the sprite of a spear from its flight direction (native WalkerSpearActionLive sprite branch). The enemy sprite
 * is chosen when the walker's own type is an enemy archer and its shooter's formation is enemy type four; as written
 * in SpearLive.c this test reads the spear's own type, so it never holds for a spear and the hunter sprite is used.
 * @param {Object} state city state with walkers, formations, orientation and imageGroupBases
 * @param {Object} walker the spear walker, imageId and cartImageId updated in place
 * @returns {void}
 */
function spearSprite(state, walker) {
  let direction = walker.direction - (state.orientation ?? 0) * 4;
  if (direction < 0) direction += SPEAR_DIRECTIONS;
  state.imageDirection = direction;
  const shooter = state.walkers[walker.ownerWalkerId] ?? state.walkers[0];
  const shooterFormation = state.formations[shooter?.formationIndex ?? 0];
  const enemy = walker.type === TypeId.enemyArcher && shooterFormation?.enemyType === ENEMY_SPEAR_FORMATION_TYPE;
  const image = enemy ? SpearImageGroup.enemySpear : SpearImageGroup.hunterSpear;
  const shadow = enemy ? SpearImageGroup.enemySpearShadow : SpearImageGroup.hunterSpearShadow;
  const bases = state.imageGroupBases ?? {};
  if (bases[image] !== undefined) walker.imageId = bases[image] + direction;
  if (bases[shadow] !== undefined) walker.cartImageId = bases[shadow] + direction;
}

/**
 * Runs one tick of a spear (native WalkerSpearActionLive, non-boat branch): the expiry, the flight, the hit on a victim of
 * its tile, the end of the flight, and the sprite of the flight direction.
 * @param {Object} state city state
 * @param {Object} walker the spear walker, updated in place
 * @returns {void}
 */
function spearTick(state, walker) {
  walker.useCrossCountry = 1;
  walker.progressOnTile = signedByte(walker.progressOnTile + 1);
  if (walker.progressOnTile > PROJECTILE_MAX_TICKS) walker.state = WalkerState.Dead;
  const hit = walkerCrossCountryAdvance(state, walker, PROJECTILE_STEPS);
  const targetId = findProjectileVictimOnTile(state, walker);
  if (targetId) {
    const shooter = state.walkers[walker.ownerWalkerId] ?? state.walkers[0];
    spearHit(state, walker, targetId, shooter);
    walker.state = WalkerState.Dead;
  } else if (hit) {
    walker.state = WalkerState.Dead;
  }
  spearSprite(state, walker);
}

/**
 * Tells whether a walker type has hit points instead of damage (native HasHitPoints: the enemy and Egyptian warships
 * and transports).
 * @param {number} type walker type id
 * @returns {boolean} true for the four ship types
 */
function hasHitPoints(type) {
  return type === TypeId.enemyWarship || type === TypeId.enemyTransport ||
    type === TypeId.egyptianWarship || type === TypeId.egyptianTransport;
}

/**
 * Marks a walker dying after a fatal javelin hit (the native die and contact loss pair of JavelinHit).
 * @param {Object} state city state with formations
 * @param {Object} target the walker that dies
 * @returns {void}
 */
function javelinKill(state, target) {
  target.actionState = DYING_ACTION;
  target.waitTicks = 0;
  walkerKindSound(state, target);
  formationContactLoss(state, target.formationIndex);
}

/**
 * Applies a javelin hit (native JavelinHit, ArrowLive.c): the attacker is a ballista, a warship or the shooter's formation
 * type; ships lose hit points, other walkers take damage. A fatal hit on a walker that is not an animal, herd animal or
 * criminal adds one strength point to the shooter's formation (capped) when the shooter is the player's. The target
 * formation is then flagged with the missile attack.
 * @param {Object} state city state with walkers, formations, walkerTypes and currentPlayer
 * @param {number} targetId walker id of the victim
 * @param {Object} shooter the javelin's shooter walker
 * @param {number} shooterFormation formation index of the shooter
 * @returns {void}
 */
function javelinHit(state, targetId, shooter, shooterFormation) {
  const target = state.walkers[targetId];
  const targetFormation = target.formationIndex;
  const type = target.type;
  const attacker = shooter.type === TypeId.ballista ? TypeId.ballista
    : shooter.type === TypeId.warship ? TypeId.warship : state.formations[shooterFormation].walkerType;
  const types = state.walkerTypes;
  const maxDamage = hasHitPoints(type) ? (target.maximumHitPoints ?? 0) : types[type].maximumDamage;
  const attack = types[attacker].missileAttack;
  const defense = Math.min(types[type].missileDefense, MAX_DEFENSE);
  const damage = attack > 0 ? Math.max(Math.trunc((MAX_DEFENSE - defense) * attack / JAVELIN_DIVISOR), 0) : 0;
  if (hasHitPoints(type)) {
    const left = (target.hitPoints ?? 0) - damage;
    if (left > 0) {
      target.hitPoints = left;
    } else {
      target.hitPoints = 0;
      javelinKill(state, target);
    }
  } else {
    const total = target.damage + damage;
    if (total > maxDamage) {
      target.damage = maxDamage + 1;
      javelinKill(state, target);
      if (!isDangerousAnimal(type) && !isHerdAnimal(type) && type !== CombatType.criminal &&
          shooter.owner === (state.currentPlayer ?? 0)) {
        const formation = state.formations[shooterFormation];
        formation.strength = Math.min(formation.strength + 1, MAX_STRENGTH);
      }
    } else {
      target.damage = total;
    }
  }
  if (targetFormation) {
    const formation = state.formations[targetFormation];
    formation.missileAttackTimeout = MISSILE_ATTACK_TICKS;
    formation.missileAttackFormationId = shooterFormation;
  }
}

/**
 * Runs one tick of a javelin or bolt (native WalkerJavelinActionLive): the expiry, the flight, the hit on the first
 * enemy on its tile (a warship that has sunk does not hit), and the sprite of the flight direction. A javelin shot by a
 * sentry or a ballista uses the enemy javelin sprite.
 * @param {Object} state city state
 * @param {Object} walker the javelin walker, updated in place
 * @returns {void}
 */
function javelinTick(state, walker) {
  walker.useCrossCountry = 1;
  walker.progressOnTile = signedByte(walker.progressOnTile + 1);
  if (walker.progressOnTile > PROJECTILE_MAX_TICKS) walker.state = WalkerState.Dead;
  const hit = walkerCrossCountryAdvance(state, walker, PROJECTILE_STEPS);
  const targetId = findCombatTargetOnTile(state, walker);
  const shooter = state.walkers[walker.ownerWalkerId] ?? state.walkers[0] ?? {};
  const shooterFormation = shooter.formationIndex ?? 0;
  if (targetId) {
    if (!(shooter.type === TypeId.warship && shooter.state === WalkerState.Dead)) {
      javelinHit(state, targetId, shooter, shooterFormation);
    }
    walker.state = WalkerState.Dead;
  } else if (hit) {
    walker.state = WalkerState.Dead;
  }
  let direction = walker.direction - (state.orientation ?? 0) * 4;
  if (direction < 0) direction += JAVELIN_DIRECTIONS;
  state.imageDirection = direction;
  const enemy = shooter.type === TypeId.sentry || shooter.type === TypeId.ballista;
  const image = enemy ? JAVELIN_IMAGE_GROUPS.enemy : JAVELIN_IMAGE_GROUPS.player;
  const shadow = enemy ? JAVELIN_IMAGE_GROUPS.enemyShadow : JAVELIN_IMAGE_GROUPS.playerShadow;
  const bases = state.imageGroupBases ?? {};
  if (bases[image] !== undefined) walker.imageId = bases[image] + direction;
  if (bases[shadow] !== undefined) walker.cartImageId = bases[shadow] + direction;
}

/**
 * Runs one tick of a naval ranged volley (native WalkerRangedAttackLive, RangedAttackLive.c): the reload timer, the
 * target search after the reload, the aim at the target, and a spear launched on the first step of the combat delay,
 * which then cycles to zero after VOLLEY_CYCLE_END. A failed aim keeps the combat delay and launches nothing, as in the
 * native code.
 * @param {Object} state city state with walkers, walkerTypes and grids
 * @param {Object} walker the shooting walker (id, x, y, type), updated in place
 * @returns {void}
 */
export function rangedAttackTick(state, walker) {
  const properties = state.walkerTypes?.[walker.type] ?? {};
  let target = null;
  walker.attackTimer = ((walker.attackTimer ?? 0) + 1) % BYTE_COUNT;
  if (walker.attackTimer > (properties.missileDelay ?? 0)) {
    walker.attackTimer = 0;
    target = findRangedTarget(state, walker, properties.missileRange ?? 0);
    if (target) {
      walker.combatDelay = 1;
      const aim = unitTargetDirection(walker.x, walker.y, target.x, target.y);
      if (aim.status !== PERCENTAGE_SCALE_OK) return;
      walker.direction = aim.direction;
    } else {
      walker.combatDelay = 0;
    }
  }
  if (!walker.combatDelay) return;
  if (walker.combatDelay === 1 && target) {
    createProjectile(state, walker.id, walker.x, walker.y, target.x, target.y, ProjectileType.spear);
  }
  walker.combatDelay = (walker.combatDelay + 1) % BYTE_COUNT;
  if (walker.combatDelay > VOLLEY_CYCLE_END) walker.combatDelay = 0;
}

/**
 * Creates the four soldier hooks that soldierTick.js reads, for state.soldierHooks (hostConfig.js). The projectile hook
 * launches a spear (the kind of the ranged volley, RangedAttackLive.c).
 * @returns {{findNearestUnassigned: Function, findRangedTarget: Function, targetDirection: Function, projectileCreate: Function}} the hooks
 */
export function createProjectileHooks() {
  return {
    findNearestUnassigned,
    findRangedTarget,
    /** Facing of a walker towards a tile, or undefined when the scale overflows (soldierTick falls back). */
    targetDirection(state, walker, x, y) {
      const result = unitTargetDirection(walker.x, walker.y, x, y);
      return result.status === PERCENTAGE_SCALE_OK ? result.direction : undefined;
    },
    /** Launches a spear from a walker's tile towards a target tile; returns the walker id or 0. */
    projectileCreate(state, walker, x, y, targetX, targetY) {
      const owner = walker.id ?? state.walkers.indexOf(walker);
      return createProjectile(state, owner, x, y, targetX, targetY, ProjectileType.spear);
    },
  };
}

registerWalkerUpdate(ProjectileType.spear, spearTick);
registerWalkerUpdate(ProjectileType.arrow, enemyArrowTick);
registerWalkerUpdate(ProjectileType.bolt, arrowTick);
registerWalkerUpdate(ProjectileType.javelin, javelinTick);
