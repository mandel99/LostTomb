/**
 * Player warships and transport ships (native WalkerWarshipActionLive, WalkerTransportShipActionLive, WarshipPatrolLive,
 * WarshipHelpersLive, TransportUnloadLive, NavalWalkersLive.c). Both kinds sail the water grid through shipRouting.js and
 * are registered with registerWalkerUpdate for type 78 (warship) and type 77 (transport ship).
 * Warships claim their shipwright's wharf after the wait, patrol or hunt enemy ships in range, and fire javelins in
 * volleys (createProjectile, the naval volley of RangedAttackLive.c). Transport ships wait at their building, sail to a
 * dock and unload their passengers on the road beside a building (unloadTransportPassengers).
 * Gaps (not ported, see the report of the change): the slot and route links (WalkerDetachSlotLink, routes), the dock
 * queue and the order rank of WarshipReturnToDockLive, the legion boarding and landing of transports, the flood check,
 * the swept sprite groups, the boat speed table and the sink timing of the native sink hook (approximated here).
 * Native image groups for the warship are ImageGroupWarshipSail/Sink/Idle (walkerImages.js ShipImageGroup).
 */
import { WalkerDirection, generalDirection, registerWalkerUpdate } from "./walkers.js";
import { WalkerState, BuildingState } from "./cityState.js";
import { scaleValueToPercent, PERCENTAGE_SCALE_OK } from "./percentage.js";
import { stepShipOnWater, createShipHooks, dockWaterPoint } from "./shipRouting.js";
import { waterTileNextTo, roadAccessTile } from "./ferryLanding.js";
import { createProjectile, ProjectileType } from "./military/projectiles.js";
import { ShipImageGroup } from "./walkerImages.js";
import { gridIndex } from "../render/cityGeometry.js";

/** Walker type ids of the player ships (WalkerTypeIds.h). */
export const WARSHIP_TYPE = 78;
export const TRANSPORT_SHIP_TYPE = 77;

/** Enemy and Egyptian ship and soldier types that a warship may shoot at (WarshipFindEnemyAt). */
const EnemyType = Object.freeze({
  enemyInfantry: 44, enemyChariot: 45, egyptianInfantry: 54, egyptianArcher: 55, egyptianChariot: 56,
  bedouinInfantry: 99, enemyTransport: 92, egyptianTransport: 101, enemyWarship: 93, egyptianWarship: 100,
});

/** Action states of a warship (WalkerMotionIds.h WarshipAction); the sink state is WalkerActionDying (4). */
export const WarshipAction = Object.freeze({
  dying: 4, waitingAtWharf: 8, movingToAttack: 9, hunting: 10, sailing: 11, evading: 12, returningToDock: 13,
  docked: 15, leaving: 17, left: 18, returning: 19, holdingPosition: 20, patrolling: 23, attackingShip: 24,
});

/** Action states of a transport ship (WalkerMotionIds.h TransportShipAction). */
export const TransportShipAction = Object.freeze({
  dying: 4, waitingAtBuilding: 8, moving: 9, evading: 10, sailingToDock: 11, sailingToLegion: 12,
  sailingToLanding: 13, landing: 14, docked: 15, leaving: 17, left: 18, relanding: 19, holdingPosition: 20,
});

/** Action state of a passenger that rides on a ship (the on-ship state of the ferry passengers, WalkerActionIds.h). */
const ONBOARD_ACTION = 6;

/** Secondary patrol modes of a warship (the shipOrder field of WarshipPatrolLive). */
const PatrolOrder = Object.freeze({ attack: 9, seek: 16, intercept: 21, patrol: 22 });

/** Timing constants: the wharf wait, the damage share that sends a warship to dock, the frames of the sink and wreck. */
const WHARF_WAIT_TICKS = 50;
const DAMAGED_PERCENT = 15;
const SHIP_FRAMES = 12;
const SINK_FRAMES = 33;
const WRECK_FRAMES = 22;
const VOLLEY_TICKS = 100;
const FACE_TICKS = 20;
const PATROL_RADIUS = 10;
const HUNT_SEARCH_RANGE = 228;
const PATROL_RANGE_BONUS = 10;
const ANIMATION_STEPS = 3;
const DIRECTION_COUNT = 8;
const MISSILE_IMAGE_LIMIT = 100;
const DOCKED_MOVEMENT_PHASE = 2;
const TILE_SUBDIVISION = 15;

/** Movement phase of a warship that holds its position (WalkerMotionIds.h, WarshipHolding). */
const WARSHIP_HOLDING_PHASE = 2;

/**
 * Chebyshev distance between two tiles (native WalkerChebyshevDistance).
 * @param {number} x1 first column
 * @param {number} y1 first row
 * @param {number} x2 second column
 * @param {number} y2 second row
 * @returns {number} the larger of the column and row differences
 */
export function chebyshev(x1, y1, x2, y2) {
  return Math.max(Math.abs(x1 - x2), Math.abs(y1 - y2));
}

/**
 * Scores an enemy target of a warship (native WarshipFindEnemyAt): soldiers in missile range score 17, transports 25 with
 * a legion aboard and 10 without, warships 15. The best score minus the distance wins; the search starts at the range.
 * @param {Object} state city state with walkers and walkerTypes
 * @param {Object} walker the searching warship
 * @param {number} range search range in tiles
 * @returns {{id: number, x: number, y: number}|null} the chosen enemy, or null when none is in reach
 */
export function findWarshipEnemy(state, walker, range) {
  const missileRange = state.walkerTypes?.[walker.type]?.missileRange ?? 0;
  let bestId = 0;
  let bestScore = 0;
  let bestDistance = range;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const other = state.walkers[id];
    if (other.state !== WalkerState.Alive || other.actionState === WarshipAction.dying) continue;
    const distance = chebyshev(walker.x, walker.y, other.x, other.y);
    let score;
    switch (other.type) {
      case EnemyType.enemyInfantry: case EnemyType.enemyChariot: case EnemyType.egyptianInfantry:
      case EnemyType.egyptianArcher: case EnemyType.egyptianChariot: case EnemyType.bedouinInfantry:
        if (distance > missileRange) continue;
        score = 17;
        break;
      case EnemyType.enemyTransport: case EnemyType.egyptianTransport:
        score = other.hasLegionAboard ? 25 : 10;
        break;
      case EnemyType.enemyWarship: case EnemyType.egyptianWarship:
        score = 15;
        break;
      default:
        continue;
    }
    if (score - distance > bestScore - bestDistance) {
      bestId = id;
      bestScore = score;
      bestDistance = distance;
    }
  }
  return bestId ? { id: bestId, x: state.walkers[bestId].x, y: state.walkers[bestId].y } : null;
}

/**
 * Steps a ship one water tile towards its destination and keeps its last facing (native ShipMoved).
 * @param {Object} state city state with grids
 * @param {Object} walker the ship, updated in place
 * @returns {number} the WalkerDirection of the step: a facing 0 to 7, arrived or lost
 */
function moveShip(state, walker) {
  const direction = stepShipOnWater(state, walker);
  walker.direction = direction;
  if (direction < DIRECTION_COUNT) walker.previousDirection = direction;
  return direction;
}

/**
 * Marks the wharf or dock of a ship with its id when the ship lies on the water tile beside it (native MarkDock and the
 * wharf part of WalkerWarshipActionLive).
 * @param {Object} state city state with buildings and grids
 * @param {Object} walker the ship
 * @returns {void}
 */
function markBerth(state, walker) {
  const building = state.buildings[walker.buildingId];
  if (!building) return;
  const tile = waterTileNextTo(state.grids, building.x, building.y, building.size);
  building.boatWalkerId = tile && tile.x === walker.x && tile.y === walker.y ? walker.id : 0;
}

/**
 * Sinks a ship: the first sink resets the wait used by the sink and wreck frames (native WarshipSink).
 * @param {Object} walker the ship, updated in place
 * @returns {void}
 */
function sinkShip(walker) {
  if (walker.actionState !== WarshipAction.dying) walker.waitTicks = -1;
  walker.actionState = WarshipAction.dying;
}

/**
 * Advances a sinking ship: the walker is removed after the sink and wreck frames.
 * @param {Object} walker the ship, updated in place
 * @returns {void}
 */
function dyingTick(walker) {
  walker.waitTicks = (walker.waitTicks ?? 0) + 1;
  if (walker.waitTicks > SINK_FRAMES + WRECK_FRAMES) walker.state = WalkerState.Dead;
}

/**
 * Sends a damaged ship to the nearest dock with a water route (native assignDock, through the dock claim of shipRouting).
 * @param {Object} state city state
 * @param {Object} walker the ship
 * @param {number} returnAction the action state the ship takes while it sails back
 * @returns {void}
 */
function assignDock(state, walker, returnAction) {
  const dockId = createShipHooks().claimDock(state, walker);
  if (!dockId) return;
  const point = dockWaterPoint(state, dockId);
  if (!point) return;
  walker.dockId = dockId;
  walker.destinationX = point.x;
  walker.destinationY = point.y;
  walker.actionState = returnAction;
}

/**
 * Claims the wharf of a warship after its wait and sails it to the water tile beside the wharf (native
 * WarshipWaitAtWharfLive).
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {boolean} false while the ship keeps waiting
 */
function waitAtWharf(state, walker) {
  walker.waitTicks = (walker.waitTicks ?? 0) + 1;
  if (walker.waitTicks < WHARF_WAIT_TICKS) return false;
  walker.waitTicks = 0;
  const wharf = state.buildings[walker.buildingId];
  if (!walker.buildingId || !wharf) return false;
  wharf.boatWalkerId = walker.id;
  const tile = waterTileNextTo(state.grids, wharf.x, wharf.y, wharf.size);
  walker.actionState = WarshipAction.sailing;
  walker.sourceX = walker.x;
  walker.sourceY = walker.y;
  if (tile) {
    walker.destinationX = tile.x;
    walker.destinationY = tile.y;
  }
  return true;
}

/**
 * Fires a javelin at a target when the attack image offset asks for one (native FireAndAdvance). Offset 1 launches the
 * projectile; the offset then advances and wraps after the last frame.
 * @param {Object} state city state
 * @param {Object} walker the ship, updated in place
 * @param {{x: number, y: number}} target the target tile
 * @returns {void}
 */
function fireAndAdvance(state, walker, target) {
  if (walker.attackImageOffset === 0) return;
  if (walker.attackImageOffset === 1) {
    createProjectile(state, walker.id, walker.x, walker.y, target.x, target.y, ProjectileType.javelin);
  }
  walker.attackImageOffset = ((walker.attackImageOffset ?? 0) + 1) & 255;
  if (walker.attackImageOffset > MISSILE_IMAGE_LIMIT) walker.attackImageOffset = 0;
}

/**
 * Runs the volley timer of a warship and fires at the nearest enemy in range (native WarshipFireAtEnemyLive): the timer
 * waits for the fire delay, then the first tick of a found enemy launches a javelin and the volley runs out.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {void}
 */
function fireAtEnemy(state, walker) {
  const properties = state.walkerTypes?.[walker.type] ?? {};
  walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & 255;
  if (walker.attackTimer > (properties.missileDelay ?? 0)) {
    walker.attackTimer = 0;
    const enemy = findWarshipEnemy(state, walker, properties.missileRange ?? 0);
    walker.combatDelay = enemy ? 1 : 0;
    if (enemy) createProjectile(state, walker.id, walker.x, walker.y, enemy.x, enemy.y, ProjectileType.javelin);
  }
  if (walker.combatDelay === 0 || walker.combatDelay === undefined) return;
  walker.combatDelay = (walker.combatDelay + 1) & 255;
  if (walker.combatDelay > VOLLEY_TICKS) walker.combatDelay = 0;
}

/**
 * Turns a warship towards the nearest enemy in missile range every few ticks (native WarshipFaceEnemyLive).
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {void}
 */
function faceEnemy(state, walker) {
  walker.waitTicks = (walker.waitTicks ?? 0) + 1;
  if (walker.waitTicks < FACE_TICKS) return;
  walker.waitTicks = 0;
  if (walker.movementPhase === DOCKED_MOVEMENT_PHASE) return;
  const enemy = findWarshipEnemy(state, walker, state.walkerTypes?.[walker.type]?.missileRange ?? 0);
  if (enemy) walker.previousDirection = generalDirection(walker.x, walker.y, enemy.x, enemy.y);
}

/**
 * Patrols or hunts for a warship (native WarshipPatrolLive): the attack mode fires at its target while it closes in, the
 * intercept mode returns to the patrol point after the strike, and the patrol mode picks up enemies near the patrol point.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {boolean} true when the ship should be moved by the caller (native moveShip at the end)
 */
function patrolWarship(state, walker) {
  const properties = state.walkerTypes?.[walker.type] ?? {};
  const missileRange = properties.missileRange ?? 0;
  const missileDelay = properties.missileDelay ?? 0;
  switch (walker.shipOrder) {
    case PatrolOrder.attack: {
      const targetId = walker.targetWalkerId ?? 0;
      if (walker.actionState !== WarshipAction.hunting) walker.shipOrder = PatrolOrder.patrol;
      const target = state.walkers[targetId];
      let shoot = 0;
      if (chebyshev(walker.x, walker.y, target.x, target.y) < missileRange) {
        walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & 255;
        if (walker.attackTimer > missileDelay) {
          walker.attackTimer = 0;
          shoot = targetId !== 0 ? 1 : 0;
        }
      }
      walker.attackImageOffset = shoot;
      fireAndAdvance(state, walker, target);
      moveShip(state, walker);
      if (walker.direction === WalkerDirection.arrived) walker.shipOrder = PatrolOrder.seek;
      return false;
    }
    case PatrolOrder.seek: {
      if (walker.actionState !== WarshipAction.hunting) walker.shipOrder = PatrolOrder.patrol;
      const enemy = findWarshipEnemy(state, walker, HUNT_SEARCH_RANGE);
      if (enemy) {
        walker.shipOrder = PatrolOrder.attack;
        walker.direction = walker.previousDirection;
        walker.destinationX = enemy.x;
        walker.destinationY = enemy.y;
        walker.targetWalkerId = enemy.id;
        return false;
      }
      break;
    }
    case PatrolOrder.intercept: {
      if (walker.actionState !== WarshipAction.patrolling) walker.shipOrder = PatrolOrder.seek;
      if (chebyshev(walker.x, walker.y, walker.savedSourceX, walker.savedSourceY) < PATROL_RADIUS) {
        const targetId = walker.targetWalkerId ?? 0;
        const target = state.walkers[targetId];
        if (chebyshev(walker.x, walker.y, target.x, target.y) < missileRange) {
          walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & 255;
          if (walker.attackTimer > missileDelay) {
            walker.attackTimer = 0;
            walker.attackImageOffset = targetId !== 0 ? 1 : 0;
          }
          fireAndAdvance(state, walker, target);
          moveShip(state, walker);
          if (walker.direction !== WalkerDirection.arrived) return false;
        }
      }
      resumePatrol(walker);
      return false;
    }
    case PatrolOrder.patrol: {
      const enemy = findWarshipEnemy(state, walker, missileRange + PATROL_RANGE_BONUS);
      if (walker.actionState !== WarshipAction.patrolling) walker.shipOrder = PatrolOrder.seek;
      if (enemy && chebyshev(walker.savedSourceX, walker.savedSourceY, enemy.x, enemy.y) < PATROL_RADIUS) {
        walker.shipOrder = PatrolOrder.intercept;
        walker.targetWalkerId = enemy.id;
        walker.direction = walker.previousDirection;
        walker.destinationX = enemy.x;
        walker.destinationY = enemy.y;
        return false;
      }
      break;
    }
    default:
      return false;
  }
  moveShip(state, walker);
  return true;
}

/**
 * Sends a patrolling warship back to its patrol point (native ResumePatrol).
 * @param {Object} walker the warship, updated in place
 * @returns {void}
 */
function resumePatrol(walker) {
  walker.shipOrder = PatrolOrder.patrol;
  walker.destinationX = walker.savedSourceX;
  walker.destinationY = walker.savedSourceY;
}

/**
 * Sets the image of a warship from its facing, its sink or wreck frames, or its sail and idle sprites (native WarshipImage).
 * @param {Object} state city state with imageGroupBases, orientation and the selected warship
 * @param {Object} walker the warship, updated in place
 * @param {boolean} moving true when the ship moved this tick
 * @returns {void}
 */
function shipImage(state, walker, moving) {
  const groups = state.imageGroupBases ?? {};
  let direction = walker.direction >= DIRECTION_COUNT ? walker.previousDirection : walker.direction;
  direction -= state.orientation ?? 0;
  if (direction < 0) direction += DIRECTION_COUNT;
  if (walker.actionState === WarshipAction.dying) {
    if (walker.waitTicks < SINK_FRAMES) {
      walker.imageId = groups[ShipImageGroup.warshipSink] + Math.trunc(walker.waitTicks / ANIMATION_STEPS) + Math.trunc(direction / DIRECTION_COUNT);
    } else {
      const frame = Math.min(walker.waitTicks - SINK_FRAMES, WRECK_FRAMES);
      walker.imageId = groups[ShipImageGroup.sinkingShip] + frame;
    }
  } else if (moving && walker.movementPhase !== WARSHIP_HOLDING_PHASE) {
    walker.imageId = groups[ShipImageGroup.warshipSail] + Math.trunc(walker.animationFrame / ANIMATION_STEPS) * DIRECTION_COUNT + direction;
  } else {
    walker.imageId = groups[ShipImageGroup.warshipIdle] + direction;
  }
  if (state.selectedWarship === walker.id && state.selectedWarshipActive) {
    walker.cartImageId = groups[ShipImageGroup.shipMarker] + Math.trunc((walker.animationFrame * DIRECTION_COUNT) / SHIP_FRAMES);
  }
}

/**
 * Runs one tick of a player warship (native WalkerWarshipActionLive). A kingdom request sends the ship away; otherwise
 * the ship marks its wharf, sinks when damaged past zero or when its wharf is gone, and dispatches on its action state.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {void}
 */
export function updateWarship(state, walker) {
  let moving = true;
  walker.isBoat = 1;
  walker.cartImageId = 0;
  if (walker.requestEventId >= 0) {
    if (walker.actionState === WarshipAction.left) {
      walker.isGhost = 1;
      return;
    }
    if (walker.actionState !== WarshipAction.leaving) {
      walker.roamLength = 0;
      walker.progressOnTile = 0;
      walker.actionState = WarshipAction.leaving;
    }
  }
  if (walker.buildingId) markBerth(state, walker);
  walker.isGhost = 0;
  walker.animationFrame = ((walker.animationFrame ?? 0) + 1) % SHIP_FRAMES;
  if (!walker.buildingId || state.buildings[walker.buildingId]?.state !== BuildingState.InUse) sinkShip(walker);
  if (walker.hitPoints <= 0) sinkShip(walker);
  const percent = scaleValueToPercent(walker.hitPoints, walker.maximumHitPoints);
  const value = percent.status === PERCENTAGE_SCALE_OK ? percent.value : 0;
  if (walker.actionState !== WarshipAction.returningToDock && walker.actionState !== WarshipAction.docked &&
      walker.actionState !== WarshipAction.dying && value <= DAMAGED_PERCENT && value > 0) {
    assignDock(state, walker, WarshipAction.returningToDock);
  }
  switch (walker.actionState) {
    case WarshipAction.dying:
      dyingTick(walker);
      moving = false;
      break;
    case WarshipAction.waitingAtWharf:
      waitAtWharf(state, walker);
      moving = false;
      fireAtEnemy(state, walker);
      break;
    case WarshipAction.movingToAttack:
    case WarshipAction.attackingShip:
      moving = moveShip(state, walker) !== WalkerDirection.arrived;
      fireAtEnemy(state, walker);
      break;
    case WarshipAction.hunting:
    case WarshipAction.patrolling:
      moving = patrolWarship(state, walker);
      break;
    case WarshipAction.sailing:
    case WarshipAction.evading:
    case WarshipAction.holdingPosition:
      sailTowards(state, walker);
      fireAtEnemy(state, walker);
      if (walker.actionState === WarshipAction.holdingPosition) faceEnemy(state, walker);
      break;
    case WarshipAction.returningToDock:
      moving = returnToDock(state, walker);
      break;
    case WarshipAction.docked:
      moving = false;
      break;
    case WarshipAction.leaving:
      moving = leaveMap(state, walker);
      break;
    case WarshipAction.left:
      walker.isGhost = 1;
      moving = false;
      break;
    case WarshipAction.returning:
      walker.isGhost = 0;
      walker.waitTicks = 0;
      if (moveShip(state, walker) === WalkerDirection.arrived) walker.actionState = WarshipAction.waitingAtWharf;
      break;
    default:
      sinkShip(walker);
      break;
  }
  shipImage(state, walker, moving);
}

/**
 * Sails a ship one step towards its destination and records the arrival (the sail action of the native warship).
 * @param {Object} state city state
 * @param {Object} walker the ship, updated in place
 * @returns {void}
 */
function sailTowards(state, walker) {
  const direction = moveShip(state, walker);
  if (direction === WalkerDirection.arrived && walker.actionState === WarshipAction.sailing) {
    walker.actionState = WarshipAction.waitingAtWharf;
  }
}

/**
 * Sails a warship back to its dock; the ship docks on arrival, and a blocked or lost route ends the trip.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {boolean} true while the ship is moving
 */
function returnToDock(state, walker) {
  const direction = moveShip(state, walker);
  if (direction === WalkerDirection.arrived) {
    walker.waitTicks = 0;
    walker.actionState = WarshipAction.docked;
    return false;
  }
  if (direction === WalkerDirection.lost) sinkShip(walker);
  return true;
}

/**
 * Sails a leaving ship to the map exit and turns it into a ghost there (native Leaving branch). A map without an exit
 * point leaves the ship where it is.
 * @param {Object} state city state with an optional exitPoint
 * @param {Object} walker the ship, updated in place
 * @returns {boolean} true while the ship is moving
 */
function leaveMap(state, walker) {
  const exit = state.exitPoint;
  if (exit) {
    walker.destinationX = exit.x;
    walker.destinationY = exit.y;
  }
  const direction = moveShip(state, walker);
  if (direction === WalkerDirection.arrived) walker.actionState = WarshipAction.left;
  else if (direction === WalkerDirection.lost) sinkShip(walker);
  return direction !== WalkerDirection.arrived;
}

/**
 * Sends a transport ship out of the map, or sinks it when its route is lost (native ShipToExit).
 * @param {Object} state city state with an optional exitPoint
 * @param {Object} walker the transport ship, updated in place
 * @returns {void}
 */
function shipToExit(state, walker) {
  const exit = state.exitPoint;
  if (exit) {
    walker.destinationX = exit.x;
    walker.destinationY = exit.y;
  }
  const direction = moveShip(state, walker);
  if (direction === WalkerDirection.arrived) walker.actionState = TransportShipAction.left;
  else if (direction === WalkerDirection.lost) walker.actionState = TransportShipAction.dying;
}

/**
 * Sets the image of a transport ship from its facing and sprite groups (native ShipImage, unswept sprites).
 * @param {Object} state city state with imageGroupBases and orientation
 * @param {Object} walker the transport ship, updated in place
 * @param {boolean} moving true when the ship moved this tick
 * @returns {void}
 */
function transportImage(state, walker, moving) {
  const groups = state.imageGroupBases ?? {};
  let direction = walker.direction >= DIRECTION_COUNT ? walker.previousDirection : walker.direction;
  direction -= state.orientation ?? 0;
  if (direction < 0) direction += DIRECTION_COUNT;
  if (walker.actionState === TransportShipAction.dying) {
    if (walker.waitTicks < SINK_FRAMES) {
      walker.imageId = groups[ShipImageGroup.transportSink] + Math.trunc(walker.waitTicks / ANIMATION_STEPS) + Math.trunc(direction / DIRECTION_COUNT);
    } else {
      walker.imageId = groups[ShipImageGroup.sinkingShip] + Math.min(walker.waitTicks - SINK_FRAMES, WRECK_FRAMES);
    }
  } else if (moving) {
    walker.imageId = groups[ShipImageGroup.transportSail] + Math.trunc(walker.animationFrame / ANIMATION_STEPS) * DIRECTION_COUNT + direction;
  } else {
    walker.imageId = groups[ShipImageGroup.transportIdle] + direction;
  }
  if (state.selectedTransport === walker.id && state.selectedTransportActive) {
    walker.cartImageId = groups[ShipImageGroup.shipMarker] + Math.trunc((walker.animationFrame * DIRECTION_COUNT) / SHIP_FRAMES);
  }
}

/**
 * Runs one tick of a transport ship (native WalkerTransportShipActionLive, without the flood and legion parts). Waiting,
 * evading and holding ships keep their berth; a ship that sails to a dock is docked on arrival.
 * @param {Object} state city state
 * @param {Object} walker the transport ship, updated in place
 * @returns {void}
 */
export function updateTransportShip(state, walker) {
  let moving = true;
  walker.isBoat = 1;
  walker.cartImageId = 0;
  if (walker.buildingId) markBerth(state, walker);
  walker.isGhost = 0;
  walker.animationFrame = ((walker.animationFrame ?? 0) + 1) % SHIP_FRAMES;
  if (!walker.buildingId || state.buildings[walker.buildingId]?.state !== BuildingState.InUse) walker.actionState = TransportShipAction.dying;
  if (walker.hitPoints <= 0) walker.actionState = TransportShipAction.dying;
  const percent = scaleValueToPercent(walker.hitPoints, walker.maximumHitPoints);
  const value = percent.status === PERCENTAGE_SCALE_OK ? percent.value : 0;
  if (walker.actionState !== TransportShipAction.sailingToDock && walker.actionState !== TransportShipAction.docked &&
      walker.actionState !== TransportShipAction.dying && value <= DAMAGED_PERCENT && value > 0) {
    assignDock(state, walker, TransportShipAction.sailingToDock);
  }
  switch (walker.actionState) {
    case TransportShipAction.dying:
      dyingTick(walker);
      moving = false;
      break;
    case TransportShipAction.waitingAtBuilding:
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks >= WHARF_WAIT_TICKS) {
        walker.waitTicks = 0;
        waitAtWharf(state, walker);
      }
      moving = false;
      break;
    case TransportShipAction.moving:
    case TransportShipAction.holdingPosition:
      moving = moveShip(state, walker) !== WalkerDirection.arrived;
      break;
    case TransportShipAction.sailingToDock:
    case TransportShipAction.sailingToLegion:
    case TransportShipAction.sailingToLanding:
    case TransportShipAction.landing:
    case TransportShipAction.relanding:
      if (moveShip(state, walker) === WalkerDirection.arrived) {
        walker.actionState = TransportShipAction.docked;
        moving = false;
      }
      break;
    case TransportShipAction.docked:
      moving = false;
      break;
    case TransportShipAction.leaving:
      shipToExit(state, walker);
      moving = walker.actionState === TransportShipAction.leaving;
      break;
    case TransportShipAction.left:
      walker.isGhost = 1;
      moving = false;
      break;
    default:
      walker.actionState = TransportShipAction.dying;
      break;
  }
  transportImage(state, walker, moving);
}

/**
 * Unloads the passengers of a transport ship onto the road beside a building (native TransportUnloadLive, passengers
 * only). Each passenger in the ship's group takes the road access tile and resumes its action before the wait.
 * @param {Object} state city state with walkers, buildings, grids, gridStart and transportPassengers (group arrays)
 * @param {number} shipId walker id of the transport ship
 * @param {number} buildingId building that receives the passengers
 * @returns {void}
 */
export function unloadTransportPassengers(state, shipId, buildingId) {
  const group = state.walkers[shipId]?.formationId ?? 0;
  const list = state.transportPassengers?.[group];
  const building = state.buildings[buildingId];
  if (!list || !building) return;
  const access = roadAccessTile(state.grids, state, building.x, building.y, 2);
  for (let i = 0; i < list.length; i += 1) {
    const id = list[i];
    list[i] = 0;
    const passenger = state.walkers[id];
    if (!id || !passenger || passenger.state !== WalkerState.Alive || passenger.actionState !== ONBOARD_ACTION) continue;
    if (access) {
      passenger.x = access.x;
      passenger.y = access.y;
      passenger.previousX = access.x;
      passenger.previousY = access.y;
      passenger.gridOffset = (state.gridStart ?? 0) + gridIndex(access.x, access.y);
      passenger.crossCountryX = access.x * TILE_SUBDIVISION;
      passenger.crossCountryY = access.y * TILE_SUBDIVISION;
    }
    passenger.actionState = passenger.actionStateBeforeWait;
    passenger.progressOnTile = TILE_SUBDIVISION;
  }
}

registerWalkerUpdate(WARSHIP_TYPE, updateWarship);
registerWalkerUpdate(TRANSPORT_SHIP_TYPE, updateTransportShip);
