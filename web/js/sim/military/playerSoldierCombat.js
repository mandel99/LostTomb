/**
 * Combat states of the player soldiers (native WalkerSoldierActionLive, game/walker/SoldierLive.c): the charge that
 * engages an enemy, the deployed line, the mop-up, the attack on a target formation, the walk to the academy, the join
 * of a legion and the ferry waits. soldiers.js runs every other state and calls these through hooks.otherAction.
 * The hooks nearestEnemy, combatTarget, fire, scanContacts and queuedForFerry are the callbacks that
 * the native context binds (WindowsSimulation.c BindPlayerSoldiers): PlayerSoldierNearestEnemy, BallistaTarget
 * (WalkerCombatTargetLive), PlayerSoldierFire (a javelin), PlayerSoldierScan and
 * PlayerSoldierFerry.
 * Original owners: game/walker/SoldierLive.c, game/walker/CombatTargetLive.c (WalkerCombatTargetLive),
 * game/walker/NavigationLive2.c (WalkerFindNearestEnemyCandidate), game/walker/RecordQueries.c (WalkerIsQueuedForFerry).
 * Inputs (state): walkers, formations, walkerTypes (missileRange, missileDelay), figureSpeeds, grids, gridStart, ferryQueues.
 */
import { WalkerState } from "../cityState.js";
import { WalkerDirection } from "../walkers.js";
import { FormationLayout } from "./formationIds.js";
import {
  SOLDIER_TYPES, SoldierAction, spotOf, spotRow, turnOffsetOf, gridOffsetOf, hookOf, moveStep,
} from "./soldiers.js";
import { WalkerAction, CombatType, isDangerousAnimal } from "./combat.js";
import { createProjectile, projectilePathClear, unitTargetDirection, ProjectileType } from "./projectiles.js";
import { scanNeighborContacts } from "./contact.js";

/** Walker terrain usage of a soldier outside a legion route (TerrainUsageIds.h TerrainUsageSoldier). */
const TERRAIN_USAGE_SOLDIER = 10;
/** Soldier action of a recruit that joins its legion from the academy (SoldierActionJoiningFromAcademy). */
const JOINING_FROM_ACADEMY = 23;
/** Walker action of a walker that is on a ferry and of one that waits for it (WalkerMotionIds.h). */
const ON_FERRY = 6;
const WAITING_FOR_FERRY = 7;
/** Search radii of the soldier actions (tiles): the engaged charge, the mop-up and the attack, and the ranged margins. */
const ENGAGE_RADIUS = 6;
const MOP_UP_RADIUS = 20;
const ATTACK_RADIUS = 100;
const ENGAGE_RANGE_MARGIN = 6;
const MOP_UP_RANGE_MARGIN = 20;
/** Attack image offset at which a ranged soldier throws its javelin, and the offset after which it wraps to zero. */
const THROW_IMAGE_OFFSET = 7;
const ATTACK_IMAGE_LAST = 100;
/** Ticks a formation keeps the missile fired flag after a throw. */
const MISSILE_FIRED_TICKS = 6;
/** Wait ticks after which a soldier that waits for a ferry asks whether it is still queued. */
const FERRY_WAIT_LIMIT = 100;
/** Alternative point index limit of the lost walk, the byte wrap and the walker direction values. */
const BYTE_COUNT = 256;
/** Search start distance of the nearest enemy (the native best distance seed). */
const NEAREST_SEED = 10000;
/** Highest walker id of the enemy and target scans (the native loops run to 1999). */
const SCAN_LIMIT = 2000;
/** First and last walker type of the enemy soldiers that the nearest enemy search accepts (EnemyArcher to KingdomSoldier). */
const ENEMY_TYPE_FIRST = 43;
const ENEMY_TYPE_LAST = 57;
/** Walker type ids of the target scans (WalkerTypeIds.h). */
const Type = Object.freeze({
  enemyArcher: 43, enemyInfantry: 44, enemyChariot: 45, egyptianInfantry: 54, egyptianArcher: 55, egyptianChariot: 56,
  indigenousNative: 41, bedouinInfantry: 99, mummy: 109,
  enemyTransport: 92, enemyWarship: 93, egyptianWarship: 100, egyptianTransport: 101,
});
/** Target priorities of the combat target scan. */
const PRIORITY_SOLDIER = 50;
const PRIORITY_ANIMAL = 10;
const PRIORITY_LOADED_TRANSPORT = 40;
const PRIORITY_TRANSPORT = 20;
const PRIORITY_WARSHIP = 30;
/** Action of an indigenous native that goes to alert its tribe (WalkerActionIds.h). */
const NATIVE_GOING_TO_ALERT = 11;
/** The empty walker record 0 that a missing target reads. */
const EMPTY_WALKER = Object.freeze({
  state: 0, actionState: 0, type: 0, x: 0, y: 0, formationIndex: 0, createdSequence: 0, targetedByWalkerId: 0,
});

/**
 * Reads a walker record; id 0 and unknown ids read the empty record (native walkers[0]).
 * @param {{walkers: Object[]}} state city state
 * @param {number} id walker id
 * @returns {Object} the record
 */
function walkerAt(state, id) {
  return state.walkers[id] ?? EMPTY_WALKER;
}

/**
 * Larger of the two axis distances between two tiles.
 * @param {number} ax tile x
 * @param {number} ay tile y
 * @param {number} bx tile x
 * @param {number} by tile y
 * @returns {number} the tile distance
 */
function tileDistance(ax, ay, bx, by) {
  return Math.max(Math.abs(ax - bx), Math.abs(ay - by));
}

/**
 * Model row of a walker type (missile range and delay).
 * @param {Object} state city state with walkerTypes
 * @param {number} type walker type id
 * @returns {{missileRange: number, missileDelay: number}} the columns, zeros when absent
 */
function modelOf(state, type) {
  return (state.walkerTypes && state.walkerTypes[type]) || { missileRange: 0, missileDelay: 0 };
}

/**
 * Facing from one tile to another (native SoldierTargetDirection: UnitTargetDirection, its direction field only).
 * @param {number} x walker x
 * @param {number} y walker y
 * @param {number} targetX target x
 * @param {number} targetY target y
 * @returns {number} the facing
 */
export function soldierTargetDirection(x, y, targetX, targetY) {
  return unitTargetDirection(x, y, targetX, targetY).direction;
}

/**
 * Finds the nearest living enemy within a radius (native WalkerFindNearestEnemyCandidate): the enemy soldiers, the
 * bedouin infantry, the dangerous animals and an alerted native. A formation that has a target formation only accepts
 * that formation; a walker that another soldier already targets counts twice as far.
 * @param {Object} state city state with walkers and formations
 * @param {number} x search origin x
 * @param {number} y search origin y
 * @param {number} radius largest tile distance
 * @param {number} id searching walker id
 * @returns {number} walker id, or 0 when none
 */
export function findNearestEnemy(state, x, y, radius, id) {
  const group = state.walkers[id].formationIndex;
  const target = state.formations[group].targetFormationId;
  let bestDistance = NEAREST_SEED;
  let best = 0;
  const limit = Math.min(SCAN_LIMIT, state.walkers.length);
  for (let index = 1; index < limit; index += 1) {
    const other = state.walkers[index];
    if (!other || other.state !== WalkerState.Alive || other.actionState === WalkerAction.dying) continue;
    const type = other.type;
    const enemy = (type >= ENEMY_TYPE_FIRST && type <= ENEMY_TYPE_LAST) || type === Type.bedouinInfantry ||
      isDangerousAnimal(type);
    const alertedNative = type === Type.indigenousNative && other.actionState === NATIVE_GOING_TO_ALERT;
    if (!enemy && !alertedNative) continue;
    let distance = tileDistance(x, y, other.x, other.y);
    if (target > 0 && other.formationIndex !== target) continue;
    if (distance > radius) continue;
    if ((other.targetedByWalkerId ?? 0) !== 0) distance *= 2;
    if (distance < bestDistance) {
      bestDistance = distance;
      best = index;
    }
  }
  return best;
}

/**
 * Priority of a walker type in the combat target scan (the jump table of native WalkerCombatTargetLive), 0 for a type
 * that is never a target.
 * @param {Object} walker candidate walker record
 * @returns {number} the priority
 */
function targetPriority(walker) {
  switch (walker.type) {
    case Type.enemyArcher: case Type.enemyInfantry: case Type.enemyChariot: case Type.egyptianInfantry:
    case Type.egyptianArcher: case Type.egyptianChariot: case Type.bedouinInfantry:
      return PRIORITY_SOLDIER;
    case CombatType.crocodile: case CombatType.hyena: case CombatType.hippo: case CombatType.asp:
    case CombatType.lion: case CombatType.scorpion: case Type.mummy:
      return PRIORITY_ANIMAL;
    case Type.enemyTransport: case Type.egyptianTransport:
      return walker.hasLegionAboard ? PRIORITY_LOADED_TRANSPORT : PRIORITY_TRANSPORT;
    case Type.enemyWarship: case Type.egyptianWarship:
      return PRIORITY_WARSHIP;
    default:
      return 0;
  }
}

/**
 * Finds the best target of a soldier within a distance (native WalkerCombatTargetLive): the highest priority wins, and
 * among equal or lower priorities the closest one; the target must be reachable by a clear projectile path unless the
 * soldier is attacking. A formation with a target formation only accepts that formation, except for the ships.
 * @param {Object} state city state with walkers, formations and grids
 * @param {Object} walker searching soldier record
 * @param {number} limit largest tile distance (exclusive for a better target)
 * @returns {number} walker id, or 0 when none
 */
export function findCombatTarget(state, walker, limit) {
  const x = walker.x;
  const y = walker.y;
  const target = state.formations[walker.formationIndex].targetFormationId;
  let distanceLimit = limit;
  let best = 0;
  let priority = 0;
  const scanLimit = Math.min(SCAN_LIMIT, state.walkers.length);
  for (let index = 1; index < scanLimit; index += 1) {
    const other = state.walkers[index];
    if (!other || other.state !== WalkerState.Alive || other.actionState === WalkerAction.dying) continue;
    const ship = other.type === Type.enemyTransport || other.type === Type.egyptianTransport ||
      other.type === Type.enemyWarship || other.type === Type.egyptianWarship;
    if (!ship && target > 0 && other.formationIndex !== target) continue;
    const rank = targetPriority(other);
    if (rank === 0) continue;
    const distance = tileDistance(x, y, other.x, other.y);
    if (rank > priority && distance < distanceLimit &&
        (walker.actionState === SoldierAction.attacking || projectilePathClear(state, x, y, other.x, other.y) !== 0)) {
      best = index;
      priority = rank;
      distanceLimit = distance;
    }
  }
  return best;
}

/**
 * Tells whether a walker is still queued for a ferry (native WalkerIsQueuedForFerry): a walker that does not wait for a
 * ferry counts as queued, a waiting walker must be listed in a ferry queue.
 * @param {Object} state city state with ferryQueues
 * @param {Object} walker walker record
 * @returns {boolean} true when the walker is queued
 */
export function isQueuedForFerry(state, walker) {
  if (walker.actionState !== WAITING_FOR_FERRY) return true;
  const id = walker.id ?? state.walkers.indexOf(walker);
  return (state.ferryQueues ?? []).some((queue) => queue.passengers?.includes(id));
}

/**
 * Creates the soldier hooks of the combat states, for state.soldierHooks (hostConfig.js).
 * @returns {Object} the hooks: otherAction, nearestEnemy, combatTarget, fire, scanContacts, queuedForFerry
 */
export function createPlayerSoldierHooks() {
  return {
    otherAction: playerSoldierCombatTick,
    nearestEnemy: findNearestEnemy,
    combatTarget: findCombatTarget,
    /** Throws a javelin from a soldier tile to a target tile (native PlayerSoldierFire). */
    fire(state, walker, x, y, targetX, targetY) {
      return createProjectile(state, walker.id ?? state.walkers.indexOf(walker), x, y, targetX, targetY, ProjectileType.javelin);
    },
    scanContacts: scanNeighborContacts,
    queuedForFerry: isQueuedForFerry,
  };
}

/**
 * Sets the destination of a soldier at its spot of the ordered tile (the Deployed destination): a charioteer in the wide
 * or deep line uses its own spot rows, then the alternative point offset is added.
 * @param {Object} walker soldier record, updated in place
 * @param {Object} formation formation record of the soldier
 * @returns {void}
 */
function setSpotDestination(walker, formation) {
  const [sx, sy] = spotOf(spotRow(walker.type, formation.layout), walker.indexInFormation);
  walker.destinationX = sx + formation.orderX;
  walker.destinationY = sy + formation.orderY;
  if (walker.alternativeLocationIndex !== 0) {
    const [tx, ty] = turnOffsetOf(walker.alternativeLocationIndex);
    walker.destinationX += tx;
    walker.destinationY += ty;
  }
}

/**
 * Records a chosen target on the soldier and on the target (the common block of the target choice): the destination
 * becomes the target tile, the target remembers who targets it, and the creation sequence of the target is copied.
 * @param {Object} state city state with walkers
 * @param {Object} walker soldier record, updated in place
 * @param {number} id soldier walker id
 * @param {number} targetId chosen target walker id
 * @returns {void}
 */
function takeTarget(state, walker, id, targetId) {
  const target = state.walkers[targetId];
  walker.destinationX = target.x;
  walker.destinationY = target.y;
  walker.targetWalkerId = targetId;
  target.targetedByWalkerId = id;
  walker.targetWalkerCreatedSequence = target.createdSequence;
}

/**
 * Advances the attack image of a ranged soldier and detaches the route (labels AdvanceAttackImage, AttackImageCheck and
 * DetachRoute): the offset rises by one and wraps to zero above 100.
 * @param {Object} state city state with soldierHooks
 * @param {Object} walker soldier record, updated in place
 * @returns {void}
 */
function advanceAttackImage(state, walker) {
  walker.attackImageOffset = ((walker.attackImageOffset ?? 0) + 1) % BYTE_COUNT;
  if (walker.attackImageOffset > ATTACK_IMAGE_LAST) walker.attackImageOffset = 0;
  detachSlot(state, walker);
}

/**
 * Detaches the slot link of the soldier (native WalkerDetachSlotLink, label DetachRoute).
 * @param {Object} state city state with soldierHooks
 * @param {Object} walker soldier record
 * @returns {void}
 */
function detachSlot(state, walker) {
  hookOf(state, "detachSlot", () => {})(state, walker);
}

/**
 * Throws a javelin when the attack image reaches the throw offset (native Javelin fire and the missile flag).
 * @param {Object} state city state with soldierHooks
 * @param {Object} walker soldier record
 * @param {Object} formation formation record, missileFired updated
 * @param {Object} target target walker record
 * @returns {void}
 */
function throwIfReady(state, walker, formation, target) {
  if (walker.attackImageOffset !== THROW_IMAGE_OFFSET) return;
  hookOf(state, "fire", () => 0)(state, walker, walker.x, walker.y, target.x, target.y);
  formation.missileFired = MISSILE_FIRED_TICKS;
}

/**
 * Faces the soldier towards a target tile.
 * @param {Object} _state city state (unused)
 * @param {Object} walker soldier record, direction updated
 * @param {Object} target target walker record
 * @returns {void}
 */
function faceTarget(_state, walker, target) {
  walker.direction = soldierTargetDirection(walker.x, walker.y, target.x, target.y);
}

/**
 * Asks the ranged soldier for a target when its attack timer ends (the timer block shared by the engage, deployed and
 * mop-up states): the timer rises, and past the missile delay it resets and searches with the given range.
 * @param {Object} state city state with walkers and soldierHooks
 * @param {Object} walker soldier record, updated in place
 * @param {number} range search distance
 * @returns {{fired: boolean, target: number}} whether the timer ended, and the target found (0 when none)
 */
function rangedSearch(state, walker, range) {
  walker.attackTimer = ((walker.attackTimer ?? 0) + 1) % BYTE_COUNT;
  if (modelOf(state, walker.type).missileDelay >= walker.attackTimer) return { fired: false, target: 0 };
  walker.attackTimer = 0;
  const found = hookOf(state, "combatTarget", () => 0)(state, walker, range);
  if (found === 0) {
    walker.attackImageOffset = 0;
  } else {
    walker.attackImageOffset = 1;
    faceTarget(state, walker, state.walkers[found]);
  }
  return { fired: true, target: found };
}

/**
 * Tells whether a ranged soldier (archer or charioteer) has its target in missile range.
 * @param {Object} state city state with walkerTypes
 * @param {Object} walker soldier record
 * @param {Object} target target walker record
 * @returns {boolean} true when the soldier shoots from where it stands
 */
function inMissileRange(state, walker, target) {
  if (walker.type !== SOLDIER_TYPES.archer && walker.type !== SOLDIER_TYPES.charioteer) return false;
  return tileDistance(walker.x, walker.y, target.x, target.y) <= modelOf(state, walker.type).missileRange;
}

/**
 * Closes a target step (the shared tail of the engage, mop-up and attack states): a ranged soldier in range faces the
 * target, throws and advances its attack image; otherwise it moves, and on a route that is rerouted or lost it returns
 * to deployed, and at its target tile it takes the target tile as destination and detaches.
 * @param {Object} state city state with soldierHooks
 * @param {Object} walker soldier record, updated in place
 * @param {Object} formation formation record
 * @param {number} targetId target walker id (not 0)
 * @param {number} speed figure speed
 * @param {boolean} inRange whether the soldier shoots from where it stands
 * @param {boolean} checkLost whether a rerouted or lost route returns the soldier to deployed (not in the attack state)
 * @returns {void}
 */
function pursueTarget(state, walker, formation, targetId, speed, inRange, checkLost) {
  const target = state.walkers[targetId];
  if (!inRange) moveStep(state, walker, speed);
  const direction = walker.direction;
  if (checkLost && (direction === WalkerDirection.reroute || direction === WalkerDirection.lost)) {
    walker.actionState = SoldierAction.deployed;
    walker.targetWalkerId = 0;
    walker.animationFrame = 0;
    return;
  }
  if (inRange) {
    faceTarget(state, walker, target);
    throwIfReady(state, walker, formation, target);
    advanceAttackImage(state, walker);
    return;
  }
  if (direction === WalkerDirection.arrived) {
    const followed = walkerAt(state, walker.targetWalkerId);
    walker.destinationX = followed.x;
    walker.destinationY = followed.y;
    detachSlot(state, walker);
  }
}

/**
 * Reads the target of a soldier and drops it when it is gone (the first lines of the engage, mop-up and attack states):
 * a target that is not alive, or is dying, is cleared.
 * @param {Object} state city state with walkers
 * @param {Object} walker soldier record, updated in place
 * @returns {number} the target walker id, 0 when none
 */
function currentTarget(state, walker) {
  let target = walker.targetWalkerId;
  if (walkerAt(state, target).state !== WalkerState.Alive) {
    target = 0;
    walker.targetWalkerId = 0;
  }
  if (walkerAt(state, target).actionState === WalkerAction.dying) {
    target = 0;
    walker.targetWalkerId = 0;
  }
  return target;
}

/**
 * Charge engaging (native SoldierActionChargeEngaging): the soldier looks for an enemy within six tiles of its spot of
 * the charge layout, shoots with a ranged type, or runs at the target; with no enemy it stays in its spot or goes back to
 * deployed.
 * @param {Object} state city state
 * @param {Object} walker soldier record, updated in place
 * @param {Object} formation formation record
 * @param {number} speed figure speed
 * @returns {boolean | undefined} whether a ranged soldier had its target in missile range (read by the image), undefined when it returned early
 */
function chargeEngagingTick(state, walker, formation, speed) {
  const id = walker.id ?? state.walkers.indexOf(walker);
  walker.formationAtRest = 0;
  const [sx, sy] = spotOf(formation.layout, walker.indexInFormation);
  let spotX = formation.orderX + sx;
  let spotY = formation.orderY + sy;
  if (walker.alternativeLocationIndex !== 0) {
    const [tx, ty] = turnOffsetOf(walker.alternativeLocationIndex);
    spotX += tx;
    spotY += ty;
  }
  let target = walker.targetWalkerId;
  if (walkerAt(state, target).state !== WalkerState.Alive) {
    target = 0;
    walker.targetWalkerId = 0;
  }
  if (walkerAt(state, target).actionState === WalkerAction.dying) {
    walker.targetWalkerId = 0;
    target = 0;
  }
  const targetType = walkerAt(state, target).type;
  if (targetType === SOLDIER_TYPES.archer || targetType === SOLDIER_TYPES.infantry || targetType === SOLDIER_TYPES.charioteer) {
    target = 0;
    walker.targetWalkerId = 0;
  }
  if (tileDistance(spotX, spotY, walker.x, walker.y) >= ENGAGE_RADIUS) {
    walker.actionState = SoldierAction.deployed;
    walker.targetWalkerId = 0;
    walker.animationFrame = 0;
    return;
  }
  if (target < 1) {
    if (walker.type === SOLDIER_TYPES.archer || walker.type === SOLDIER_TYPES.charioteer) {
      target = rangedSearch(state, walker, modelOf(state, walker.type).missileRange + ENGAGE_RANGE_MARGIN).target;
    } else {
      target = hookOf(state, "nearestEnemy", () => 0)(state, walker.x, walker.y, ENGAGE_RADIUS, id);
    }
    if (target === 0) {
      if (spotX === walker.x && spotY === walker.y) walker.animationFrame = 0;
      else walker.actionState = SoldierAction.deployed;
    } else {
      takeTarget(state, walker, id, target);
    }
    detachSlot(state, walker);
  }
  // Without a target the native measures the range to walker record 0 (tile 0, 0); only the image reads that flag.
  const inRange = inMissileRange(state, walker, walkerAt(state, target));
  if (target !== 0) pursueTarget(state, walker, formation, target, speed, inRange, true);
  return inRange;
}

/**
 * Ranged part of the deployed state of an archer (native Deployed branch of the archer): the timer search, the
 * remembered target, the throw when in range.
 * @param {Object} state city state
 * @param {Object} walker archer record, updated in place
 * @param {Object} formation formation record
 * @param {number} id soldier walker id
 * @returns {void}
 */
function deployedArcher(state, walker, formation, id) {
  let target = walker.targetWalkerId;
  const search = rangedSearch(state, walker, modelOf(state, walker.type).missileRange);
  if (search.fired) {
    target = search.target;
    if (target === 0) {
      walker.targetWalkerId = 0;
      return;
    }
  }
  if (target === 0) return;
  walker.targetWalkerId = target;
  const other = state.walkers[target];
  other.targetedByWalkerId = id;
  walker.targetWalkerCreatedSequence = other.createdSequence;
  if (tileDistance(walker.x, walker.y, other.x, other.y) <= modelOf(state, walker.type).missileRange) {
    faceTarget(state, walker, other);
    throwIfReady(state, walker, formation, other);
    advanceAttackImage(state, walker);
  }
}

/**
 * Ranged part of the deployed state of a charioteer: the timer search that stores the target, the contact scan while it
 * has none, otherwise the facing, the throw and the attack image advance (wrapping to zero above 100).
 * @param {Object} state city state
 * @param {Object} walker charioteer record, updated in place
 * @param {Object} formation formation record
 * @returns {void}
 */
function deployedChariot(state, walker, formation) {
  const search = rangedSearch(state, walker, modelOf(state, walker.type).missileRange);
  if (search.fired) walker.targetWalkerId = search.target;
  if (walker.attackImageOffset === 0) {
    hookOf(state, "scanContacts", () => {})(state, walker);
    return;
  }
  const target = walker.targetWalkerId;
  if (target !== 0) {
    const other = state.walkers[target];
    faceTarget(state, walker, other);
    throwIfReady(state, walker, formation, other);
  }
  walker.attackImageOffset = (walker.attackImageOffset + 1) % BYTE_COUNT;
  if (walker.attackImageOffset > ATTACK_IMAGE_LAST) walker.attackImageOffset = 0;
}

/**
 * Deployed (native SoldierActionDeployed): the soldier stays in its spot of the line; with the formation quiet it resumes
 * the march, and archers and charioteers shoot at targets in range.
 * @param {Object} state city state
 * @param {Object} walker soldier record, updated in place
 * @param {Object} formation formation record
 * @returns {void}
 */
function deployedTick(state, walker, formation) {
  const id = walker.id ?? state.walkers.indexOf(walker);
  walker.formationAtRest = 0;
  walker.animationFrame = 0;
  setSpotDestination(walker, formation);
  if (walker.x === walker.destinationX && walker.y === walker.destinationY) {
    if (formation.layout === FormationLayout.Charge) {
      walker.actionState = SoldierAction.marching;
      walker.alternativeLocationIndex = 0;
    }
  } else if (formation.missileFired < 1 && formation.recentFight < 1 && formation.missileAttackTimeout < 1) {
    walker.actionState = SoldierAction.marching;
    walker.alternativeLocationIndex = 0;
  }
  if (walker.type === SOLDIER_TYPES.archer && walker.actionState !== SoldierAction.marching) {
    deployedArcher(state, walker, formation, id);
  } else if (walker.type === SOLDIER_TYPES.charioteer && walker.actionState !== SoldierAction.marching) {
    deployedChariot(state, walker, formation);
  }
}

/**
 * Mop-up (native SoldierActionMoppingUp): the soldier looks for an enemy within twenty tiles (a ranged type within its
 * range plus twenty), goes to deployed when none is left, and otherwise shoots or walks at the target.
 * @param {Object} state city state
 * @param {Object} walker soldier record, updated in place
 * @param {Object} formation formation record
 * @param {number} speed figure speed
 * @returns {void}
 */
function moppingUpTick(state, walker, formation, speed) {
  const id = walker.id ?? state.walkers.indexOf(walker);
  walker.formationAtRest = 0;
  let target = walker.targetWalkerId;
  if (walkerAt(state, target).state !== WalkerState.Alive) {
    target = 0;
    walker.targetWalkerId = 0;
  }
  let search = false;
  if (walkerAt(state, target).actionState === WalkerAction.dying) {
    walker.targetWalkerId = 0;
    target = 0;
    search = true;
  } else if (target < 1) {
    search = true;
  }
  if (search) {
    if (walker.type === SOLDIER_TYPES.archer || walker.type === SOLDIER_TYPES.charioteer) {
      const found = rangedSearch(state, walker, modelOf(state, walker.type).missileRange + MOP_UP_RANGE_MARGIN);
      if (found.fired) target = found.target;
    } else {
      target = hookOf(state, "nearestEnemy", () => 0)(state, walker.x, walker.y, MOP_UP_RADIUS, id);
    }
    if (target === 0) {
      walker.actionState = SoldierAction.deployed;
      walker.animationFrame = 0;
    } else {
      takeTarget(state, walker, id, target);
    }
    detachSlot(state, walker);
  }
  if (target === 0) return;
  pursueTarget(state, walker, formation, target, speed, inMissileRange(state, walker, state.walkers[target]), true);
}

/**
 * Attack (native SoldierActionAttacking): the soldier hunts the target formation of its legion within a hundred tiles,
 * shoots when it is a ranged type in range, otherwise walks at the target; with no target formation or no target left
 * the formation target is cleared and the soldier resumes the march.
 * @param {Object} state city state
 * @param {Object} walker soldier record, updated in place
 * @param {Object} formation formation record, targetFormationId may be cleared
 * @param {number} speed figure speed
 * @returns {void}
 */
function attackingTick(state, walker, formation, speed) {
  const id = walker.id ?? state.walkers.indexOf(walker);
  walker.formationAtRest = 0;
  let target = currentTarget(state, walker);
  let targetFormation = formation.targetFormationId;
  let find = false;
  if (walkerAt(state, target).formationIndex === targetFormation) {
    if (target < 1) find = true;
  } else {
    walker.targetWalkerId = 0;
    find = true;
  }
  if (find) {
    target = walker.type === SOLDIER_TYPES.infantry
      ? hookOf(state, "nearestEnemy", () => 0)(state, walker.x, walker.y, ATTACK_RADIUS, id)
      : hookOf(state, "combatTarget", () => 0)(state, walker, ATTACK_RADIUS);
    targetFormation = formation.targetFormationId;
    if (targetFormation === -1) target = 0;
    else if (target !== 0) takeTarget(state, walker, id, target);
  }
  if (targetFormation !== -1 && target !== 0) {
    const inRange = inMissileRange(state, walker, state.walkers[target]);
    if (inRange) walker.animationFrame = 0;
    pursueTarget(state, walker, formation, target, speed, inRange, false);
    return;
  }
  formation.targetFormationId = -1;
  walker.actionState = SoldierAction.marching;
  walker.animationFrame = 0;
}

/**
 * Walk of a recruit to the academy (native SoldierActionGoingToAcademy): the formation gets military training; on
 * arrival the recruit joins from the academy.
 * @param {Object} state city state
 * @param {Object} walker soldier record, updated in place
 * @param {Object} formation formation record, hasMilitaryTraining set
 * @param {number} speed figure speed
 * @returns {void}
 */
function goingToAcademyTick(state, walker, formation, speed) {
  walker.terrainUsage = TERRAIN_USAGE_SOLDIER;
  formation.hasMilitaryTraining = 1;
  walker.formationAtRest = 1;
  moveStep(state, walker, speed);
  if (walker.direction === WalkerDirection.arrived) walker.actionState = JOINING_FROM_ACADEMY;
  else finishWalk(state, walker);
}

/**
 * Ends a walk step the native way (labels CheckLostRoute and CheckRemoved): a rerouted walker detaches, a lost one dies.
 * @param {Object} state city state with soldierHooks
 * @param {Object} walker walker record, updated in place
 * @returns {void}
 */
function finishWalk(state, walker) {
  if (walker.direction === WalkerDirection.reroute) detachSlot(state, walker);
  else if (walker.direction === WalkerDirection.lost) walker.state = WalkerState.Dead;
}

/**
 * Walk of a soldier that joins its legion (native SoldierActionJoiningLegion and JoiningFromAcademy): the soldier walks
 * to its rest spot and is at rest on arrival.
 * @param {Object} state city state
 * @param {Object} walker soldier record, updated in place
 * @param {number} speed figure speed
 * @returns {void}
 */
function joiningTick(state, walker, speed) {
  walker.terrainUsage = TERRAIN_USAGE_SOLDIER;
  walker.waitTicks = 0;
  walker.formationAtRest = 1;
  walker.destinationX = walker.formationPositionX;
  walker.destinationY = walker.formationPositionY;
  // The native join walk stores the grid offset of the rest spot with the tile pair.
  walker.destinationGridOffset = gridOffsetOf(state, walker.destinationX, walker.destinationY);
  moveStep(state, walker, speed);
  if (walker.direction === WalkerDirection.arrived) walker.actionState = SoldierAction.atRest;
  else finishWalk(state, walker);
}

/**
 * Runs the soldier actions that soldiers.js leaves to the hook otherAction: the charge engaging, deployed, mop-up,
 * attack, academy and join walks, and the ferry waits; any other action returns the soldier to rest.
 * @param {Object} state city state: walkers, formations, walkerTypes, figureSpeeds, soldierHooks
 * @param {Object} walker soldier walker record, updated in place
 * @returns {boolean | undefined} the charge engaging range flag (see chargeEngagingTick), undefined for the other actions
 */
export function playerSoldierCombatTick(state, walker) {
  const formation = state.formations[walker.formationIndex];
  const speed = (state.figureSpeeds && state.figureSpeeds[walker.type]) || 0;
  switch (walker.actionState) {
    case SoldierAction.chargeEngaging: return chargeEngagingTick(state, walker, formation, speed);
    case SoldierAction.deployed: deployedTick(state, walker, formation); break;
    case SoldierAction.moppingUp: moppingUpTick(state, walker, formation, speed); break;
    case SoldierAction.attacking: attackingTick(state, walker, formation, speed); break;
    case SoldierAction.goingToAcademy: goingToAcademyTick(state, walker, formation, speed); break;
    case SoldierAction.joiningLegion: case JOINING_FROM_ACADEMY: joiningTick(state, walker, speed); break;
    case ON_FERRY:
      walker.terrainUsage = TERRAIN_USAGE_SOLDIER;
      walker.imageId = 0;
      walker.cartImageId = 0;
      break;
    case WAITING_FOR_FERRY:
      walker.terrainUsage = TERRAIN_USAGE_SOLDIER;
      walker.animationFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > FERRY_WAIT_LIMIT) {
        walker.waitTicks = 0;
        if (!hookOf(state, "queuedForFerry", () => true)(state, walker)) walker.state = WalkerState.Dead;
      }
      break;
    default:
      walker.actionState = SoldierAction.atRest;
  }
}
