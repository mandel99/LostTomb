/**
 * Enemy soldier walker tick (native SoldierTickLive, game/walker/SoldierTickLive.c): the action switch of an invading
 * soldier (holding, regrouping, retreating, standing, marching, attacking, fighting, dying and idle), the formation
 * destination, the ranged volley of archers and skirmishers, and the chase of the nearest free soldier.
 * Original owner: game/walker/SoldierTickLive.c (SoldierTickLive, RangedTick, FormationDestination, Word).
 *
 * Optional hooks, read from state.soldierHooks (a missing hook does nothing or returns the neutral value):
 *   move(state, walker, speed)             one route step (default: routeTick on state.grids, noncitizen routes)
 *   melee(state, walker), corpseTick(state, walker)   the fight and the dying wait (combat.js)
 *   refreshTile(state, walker)             WalkerRefreshTileOrdinal
 *   detachSlot(state, walker)              WalkerDetachSlotLink
 *   findNearestUnassigned(state, walker)   id of the nearest soldier nobody attacks, 0 when none
 *   findRangedTarget(state, walker, range) {x, y} of a target in range, or null
 *   targetDirection(state, walker, x, y)   facing towards a tile
 *   projectileCreate(state, walker, x, y, targetX, targetY)   spear or arrow launch
 * The regroup step of the native calls an empty sound routine (NativeReturnZero), which is left out.
 * Inputs (state): walkers, formations, walkerTypes, figureSpeeds, grids, city (enemiesInCity), soldierHooks.
 */
import { generalDirection, moveAtTypeSpeed, RouteKind, WalkerDirection } from "../walkers.js";
import { WalkerState } from "../cityState.js";
import { WalkerAction } from "./combat.js";
import { spotOf, gridOffsetOf } from "./soldiers.js";
import { InvaderType } from "./invasionLaunch.js";

/** Walker action states of the invading soldiers (game/walker/WalkerActionIds.h, EnemyAction*). */
export const EnemyAction = Object.freeze({
  retreating: 3, regrouping: 9, standing: 10, marching: 11, attacking: 12, idle: 13, holding: 14,
});

/** Terrain usage of an attacking soldier (game/walker/TerrainUsageIds.h, TerrainUsageAttack). */
const TERRAIN_USAGE_ATTACK = 2;
/** Wait ticks between two route decisions of a marching or regrouping soldier. */
const ROUTE_WAIT_TICKS = 50;
/** Combat delay after which a ranged soldier starts its next volley cycle. */
const VOLLEY_CYCLE_END = 100;
/** Formation missile flag set by a volley. */
const MISSILE_FIRED_TICKS = 6;
/** Route direction of two equal tiles (generalDirection 8): the walker is at its destination. */
const SAME_TILE_DIRECTION = 8;
/** Byte wrap of the uint8 counters of the walker record. */
const BYTE_COUNT = 256;
/** Signed 16-bit wrap of the walker coordinates and counters. */
const WORD_COUNT = 65536;
const WORD_SIGN_LIMIT = 32768;

/** Walker types of the invaders that this tick tells apart beside the invasion types (game/walker/WalkerTypeIds.h). */
const EnemyType = Object.freeze({
  skirmisher: 46, heavyArcher: 47, heavyInfantry: 48, barbarianArcher: 51, barbarianHeavyArcher: 52,
});

/** Walker types that fire a volley (native RangedTick switch): enemy and barbarian archers, skirmishers, Egyptian archers. */
const RANGED_TYPES = new Set([
  InvaderType.enemyArcher, EnemyType.skirmisher, EnemyType.barbarianArcher, EnemyType.barbarianHeavyArcher,
  InvaderType.egyptianArcher,
]);

/** Battle sound timer of the city record: the value it restarts from and the first value of its upper half. */
const SOUND_TIMER_RESTART = 200;
const SOUND_TIMER_UPPER_HALF = 128;

/** Record of an empty walker slot: the zeroed native walker record 0 (walker id 0 or an unknown id). */
const EMPTY_WALKER = Object.freeze({ state: 0, actionState: 0, x: 0, y: 0, createdSequence: 0 });

/**
 * Wraps a number to the signed 16-bit range (native Word).
 * @param {number} value any integer
 * @returns {number} value in the range -32768 to 32767
 */
function word(value) {
  const unsigned = ((value % WORD_COUNT) + WORD_COUNT) % WORD_COUNT;
  return unsigned < WORD_SIGN_LIMIT ? unsigned : unsigned - WORD_COUNT;
}

/**
 * Finds a soldier hook of the city state.
 * @param {Object} state city state with soldierHooks
 * @param {string} name hook name
 * @returns {Function | null} the hook, or null when it is not set
 */
function hookOf(state, name) {
  const hook = state.soldierHooks ? state.soldierHooks[name] : undefined;
  return typeof hook === "function" ? hook : null;
}

/**
 * Reads a walker by id (native walkers[id]); an unknown id reads as an empty slot.
 * @param {Object} state city state with walkers
 * @param {number} id walker id
 * @returns {Object} the walker record, or the zeroed slot record
 */
function walkerAt(state, id) {
  return state.walkers[id] ?? EMPTY_WALKER;
}

/**
 * Id of a walker record in the walker array.
 * @param {Object} state city state with walkers
 * @param {Object} walker walker record
 * @returns {number} its id
 */
function idOf(state, walker) {
  return walker.id ?? state.walkers.indexOf(walker);
}

/**
 * Tells whether a direction is one of the stop directions (arrived, rerouted or lost).
 * @param {number} direction walker direction
 * @returns {boolean} true for arrived, reroute and lost
 */
function isStopDirection(direction) {
  return direction >= WalkerDirection.arrived && direction <= WalkerDirection.lost;
}

/**
 * Moves a walker one tick with the move hook, or the route ticks of the speed schedule (native c->move): the route search
 * is the one of the walker's terrain usage.
 * @param {Object} state city state
 * @param {Object} walker walker record, updated in place
 * @param {number} speed figure speed of the walker type
 * @returns {void}
 */
function moveOne(state, walker, speed) {
  /* The native route reads the destination tile coordinates; the port's route reads the destination grid index. */
  walker.destinationGridOffset = gridOffsetOf(state, walker.destinationX, walker.destinationY);
  const move = hookOf(state, "move");
  if (move) move(state, walker, speed);
  else moveAtTypeSpeed(state, walker, RouteKind.citizen, speed);
}

/**
 * Detaches a walker from its formation slot chain (native Detach).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function detach(state, walker) {
  hookOf(state, "detachSlot")?.(state, walker);
}

/**
 * Refreshes the tile of a walker (native WalkerRefreshTileOrdinal).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function refreshTile(state, walker) {
  hookOf(state, "refreshTile")?.(state, walker);
}

/**
 * Sets the destination of a walker from its formation: the formation destination plus the ship landing offset of the
 * walker (native FormationDestination).
 * @param {Object} walker walker record, destinationX and destinationY updated in place
 * @param {Object} formation formation record
 * @returns {void}
 */
function formationDestination(walker, formation) {
  walker.destinationX = word(formation.destinationX + walker.shipLandingX);
  walker.destinationY = word(formation.destinationY + walker.shipLandingY);
}

/**
 * Route direction from the walker tile to its destination (native RouteDirection); 8 when the tiles are the same.
 * @param {Object} walker walker record
 * @returns {number} direction 0 to 8
 */
function routeDirection(walker) {
  return generalDirection(walker.x, walker.y, walker.destinationX, walker.destinationY);
}

/**
 * Ranged volley of an archer or skirmisher (native RangedTick): the missile timer, the target search, the launch
 * after the combat delay and the cycle end.
 * @param {Object} state city state with walkerTypes
 * @param {Object} walker walker record, updated in place
 * @param {Object} formation formation of the walker, missileFired updated on a launch
 * @returns {void}
 */
function rangedTick(state, walker, formation) {
  if (!RANGED_TYPES.has(walker.type)) return;
  const properties = state.walkerTypes?.[walker.type] ?? {};
  walker.attackTimer = ((walker.attackTimer ?? 0) + 1) % BYTE_COUNT;
  if (walker.attackTimer > (properties.missileDelay ?? 0)) {
    walker.attackTimer = 0;
    const target = hookOf(state, "findRangedTarget")?.(state, walker, properties.missileRange ?? 0) ?? null;
    if (target) {
      walker.combatDelay = 1;
      state.rangedTarget = target;
      walker.direction = hookOf(state, "targetDirection")?.(state, walker, target.x, target.y)
        ?? generalDirection(walker.x, walker.y, target.x, target.y);
    } else {
      walker.combatDelay = 0;
    }
  }
  if (!walker.combatDelay) return;
  if (walker.combatDelay === 1) {
    const target = state.rangedTarget ?? { x: walker.x, y: walker.y };
    hookOf(state, "projectileCreate")?.(state, walker, walker.x, walker.y, target.x, target.y);
    formation.missileFired = MISSILE_FIRED_TICKS;
  }
  walker.combatDelay = (walker.combatDelay + 1) % BYTE_COUNT;
  if (walker.combatDelay > VOLLEY_CYCLE_END) walker.combatDelay = 0;
}

/**
 * Runs the regrouping action (native EnemyActionRegrouping): the tile refresh, the detach, the wait, then the attack
 * when the formation fights, or the march when the formation has a route.
 * @param {Object} state city state
 * @param {Object} walker walker record, updated in place
 * @param {Object} formation formation of the walker
 * @returns {void}
 */
function regroupTick(state, walker, formation) {
  refreshTile(state, walker);
  walker.animationFrame = 0;
  detach(state, walker);
  walker.waitTicks = word(walker.waitTicks - 1);
  if (walker.waitTicks <= 0) {
    walker.waitTicks = ROUTE_WAIT_TICKS;
    walker.isGhost = 0;
    if (formation.recentFight) {
      walker.actionState = EnemyAction.attacking;
    } else {
      formationDestination(walker, formation);
      if (routeDirection(walker) < SAME_TILE_DIRECTION) walker.actionState = EnemyAction.marching;
    }
  }
  rangedTick(state, walker, formation);
}

/**
 * Runs the marching action (native EnemyActionMarching): a new formation destination every wait, the route step and
 * the regroup on a stop direction.
 * @param {Object} state city state
 * @param {Object} walker walker record, updated in place
 * @param {Object} formation formation of the walker
 * @param {number} speed figure speed of the walker type
 * @returns {void}
 */
function marchTick(state, walker, formation, speed) {
  walker.waitTicks = word(walker.waitTicks - 1);
  if (walker.waitTicks <= 0) {
    walker.waitTicks = ROUTE_WAIT_TICKS;
    const landingX = formation.destinationX + walker.shipLandingX;
    const landingY = formation.destinationY + walker.shipLandingY;
    if (walker.destinationX !== landingX || walker.destinationY !== landingY) {
      formationDestination(walker, formation);
      if (routeDirection(walker) === SAME_TILE_DIRECTION) {
        walker.actionState = EnemyAction.regrouping;
        return;
      }
      walker.entertainmentBuildingId = formation.destinationBuildingId;
      detach(state, walker);
    }
  }
  moveOne(state, walker, speed);
  if (isStopDirection(walker.direction)) walker.actionState = EnemyAction.regrouping;
}

/**
 * Runs the retreating action (native EnemyActionRetreating): the walk back to the source tile; the walker is removed
 * when it arrives there (its direction reaches a stop value).
 * @param {Object} state city state
 * @param {Object} walker walker record, updated in place
 * @param {number} speed figure speed of the walker type
 * @returns {void}
 */
function retreatTick(state, walker, speed) {
  walker.destinationX = walker.sourceX ?? walker.x;
  walker.destinationY = walker.sourceY ?? walker.y;
  moveOne(state, walker, speed);
  if (isStopDirection(walker.direction)) walker.state = WalkerState.Dead;
}

/**
 * Counts the battle sound timer of an attacking invader down (native EnemyActionAttacking): the heavy infantry and the
 * barbarian heavy archers use the second timer of the city record, the skirmishers and the heavy archers none. A timer
 * that reaches zero or its upper half restarts; the sound it once started is an empty call in the original.
 * @param {Object} state city state with the city record
 * @param {Object} walker attacking walker record
 * @returns {void}
 */
function countBattleSoundTimer(state, walker) {
  const city = state.city;
  const type = walker.type;
  if (!city || type === EnemyType.skirmisher || type === EnemyType.heavyArcher) return;
  const timer = type === EnemyType.barbarianHeavyArcher || type === EnemyType.heavyInfantry ? "soundTimerB" : "soundTimerA";
  const next = ((city[timer] ?? 0) - 1 + BYTE_COUNT) % BYTE_COUNT;
  city[timer] = next === 0 || next >= SOUND_TIMER_UPPER_HALF ? SOUND_TIMER_RESTART : next;
}

/**
 * Runs the attacking action (native EnemyActionAttacking): keeps the target of the chase, takes the nearest free
 * soldier when the target dies, walks to it, and regroups when its route breaks.
 * @param {Object} state city state
 * @param {Object} walker walker record, updated in place
 * @param {Object} formation formation of the walker
 * @param {number} speed figure speed of the walker type
 * @returns {void}
 */
function attackTick(state, walker, formation, speed) {
  if (!formation.recentFight) walker.actionState = EnemyAction.regrouping;
  countBattleSoundTimer(state, walker);
  let target = walker.targetWalkerId ?? 0;
  if (walkerAt(state, target).state !== WalkerState.Alive) {
    walker.targetWalkerId = 0;
    target = 0;
  }
  if (walkerAt(state, target).actionState === WalkerAction.dying || target <= 0) {
    if (walkerAt(state, target).actionState === WalkerAction.dying) walker.targetWalkerId = 0;
    target = hookOf(state, "findNearestUnassigned")?.(state, walker) ?? 0;
    if (target !== 0) {
      const victim = walkerAt(state, target);
      walker.destinationX = victim.x;
      walker.destinationY = victim.y;
      walker.targetWalkerId = word(target);
      victim.targetedByWalkerId = word(idOf(state, walker));
      walker.targetWalkerCreatedSequence = victim.createdSequence;
      detach(state, walker);
    }
    if (target <= 0) {
      walker.actionState = EnemyAction.regrouping;
      walker.waitTicks = ROUTE_WAIT_TICKS;
      return;
    }
  }
  moveOne(state, walker, speed);
  if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
    walker.actionState = EnemyAction.regrouping;
    walker.targetWalkerId = 0;
  } else if (walker.direction === WalkerDirection.arrived) {
    const victim = walkerAt(state, walker.targetWalkerId);
    walker.destinationX = victim.x;
    walker.destinationY = victim.y;
    detach(state, walker);
  }
}

/**
 * Runs one tick of an enemy soldier (native SoldierTickLive): counts it in the city, sets its formation landing spot,
 * then runs the action state. Installed as state.enemySoldierTick, which the enemy soldier actions call.
 * @param {Object} state city state with walkers, formations, walkerTypes, figureSpeeds and soldierHooks
 * @param {Object} walker enemy soldier record, updated in place
 * @returns {void}
 */
export function enemySoldierTick(state, walker) {
  walker.terrainUsage = TERRAIN_USAGE_ATTACK;
  if (state.city) state.city.enemiesInCity = (state.city.enemiesInCity ?? 0) + 1;
  const formation = state.formations[walker.formationIndex];
  const speed = (state.figureSpeeds && state.figureSpeeds[walker.type]) || 0;
  const [landingX, landingY] = spotOf(formation.layout, walker.indexInFormation);
  walker.shipLandingX = word(landingX);
  walker.shipLandingY = word(landingY);

  switch (walker.actionState) {
    case WalkerAction.fighting:
      hookOf(state, "melee")?.(state, walker);
      return;
    case WalkerAction.dying:
      hookOf(state, "corpseTick")?.(state, walker);
      return;
    case EnemyAction.holding:
      walker.waitTicks = 0;
      return;
    case EnemyAction.regrouping:
      regroupTick(state, walker, formation);
      return;
    case EnemyAction.retreating:
      retreatTick(state, walker, speed);
      return;
    case EnemyAction.standing:
      refreshTile(state, walker);
      return;
    case EnemyAction.marching:
      marchTick(state, walker, formation, speed);
      return;
    case EnemyAction.attacking:
      attackTick(state, walker, formation, speed);
      return;
    case EnemyAction.idle:
      return;
    default:
      walker.actionState = EnemyAction.regrouping;
  }
}
