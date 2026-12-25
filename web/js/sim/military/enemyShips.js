/**
 * Ships of a sea invasion: the enemy and Egyptian transports that carry the invaders to the landing point and unload them,
 * and the enemy and Egyptian warships that patrol between the river entry and the landing water, ram the player's ships
 * and shoot at them. Each update runs one tick of one ship; WALKER_UPDATES maps the walker type id to it.
 *
 * Original owners: game/military/NavalBehavior.c (EnemyTransportAction, EgyptianTransportAction, EnemyWarshipAction,
 * EgyptianWarshipAction and their states), game/military/EnemyShipQueries.c (ram target, closest ship, reroute, landing
 * water), game/walker/RecordQueries.c (EnemyTransportWait, EnemyWarshipWait, EnemyWarshipMove, EnemyWarshipLeave,
 * EnemyShipSink), game/walker/FollowAndAttackLive.c (EnemyWarshipAttackLive), game/walker/CombatTargetScanLive.c
 * (WalkerCombatTargetAt) and the naval bindings of game/platform/WindowsSimulation.c.
 *
 * The ships follow the web ship routes of shipRouting.js (warships.js moveShip and moveAtTypeSpeed); a dropped route is
 * detachShipRoute, as for the player ships. The native also stores the image facing of a transport in the global walker
 * direction of the drawing pass; the web drawing reads the facing from the walker, so that store is not kept.
 */
import { WalkerState } from "../cityState.js";
import { WalkerDirection, DIRECTION_COUNT, generalDirection } from "../walkers.js";
import { setImage } from "../walkerTypes/common.js";
import { scaleValueToPercent, adjustByPercentage } from "../percentage.js";
import { crtRandom } from "../gods.js";
import { ensureTileChain } from "../tileChain.js";
import { detachShipRoute, cellOf, waterRoutingValue, findWaterRoute } from "../shipRouting.js";
import { moveShip, moveAtTypeSpeed, ramTarget, pickEscapePoint } from "../warships.js";
import { waterFarthestOnLine, waterFindFreeTile } from "../shipWaterLine.js";
import { nearestFreeLand } from "../shipLanding.js";
import { createProjectile, ProjectileType, projectilePathClear, rangedAttackTick } from "./projectiles.js";
import { createInvader, allocateInvasionFormation, postLandingWarning, InvasionNation, LaunchTerrain } from "./invasionLaunch.js";
import { FormationLayout } from "./formationIds.js";
import { setWalkerName, WALKER_NAME_COUNTER_COUNT } from "../walkerNames.js";
import { spawnedRecord } from "../walkerSpawn.js";

/** Walker type ids of the invasion ships (WalkerTypeIds.h). */
export const EnemyShipType = Object.freeze({ enemyTransport: 92, enemyWarship: 93, egyptianWarship: 100, egyptianTransport: 101 });

/** Action states of an invasion transport (WalkerMotionIds.h InvaderTransportAction*). */
export const InvaderTransportAction = Object.freeze({ waiting: 8, moving: 9, evading: 10, idle: 12, landing: 13, leaving: 17 });
/** Action states of an invasion warship (WalkerMotionIds.h InvaderWarshipAction*). */
export const InvaderWarshipAction = Object.freeze({
  waiting: 8, ramming: 9, attacking: 10, moving: 11, evading: 12, patrolling: 17, leaving: 18,
});
/** Action of a dying walker (WalkerActionDying) and of a regrouping invader (EnemyActionRegrouping). */
const DYING_ACTION = 4;
const REGROUPING_ACTION = 9;
/** Ship orders (NavalBehavior.c ShipMode*): sailing transport or attack, sailing warship, waiting, player patrol. */
const ShipOrder = Object.freeze({ sailing: 9, warshipSailing: 11, waiting: 16 });
/** Player walker types (WalkerTypeIds.h): soldiers, trade ship, fishing boat, transport ship, warship. */
const PlayerType = Object.freeze({ archer: 11, infantry: 12, charioteer: 13, tradeShip: 20, fishingBoat: 25, transport: 77, warship: 78 });
/** Player warship action that holds its position at the wharf (WarshipActionHoldingPosition). */
const WARSHIP_HOLDING_POSITION = 20;
/** Invader soldier types by formation group (native foreignInvaderTypes and egyptianInvaderTypes), and the Bedouin. */
const FOREIGN_INVADERS = Object.freeze([44, 43, 45]);
const EGYPTIAN_INVADERS = Object.freeze([54, 55, 56]);
const BEDOUIN_INVADER = 99;
/** Timings and limits of NavalBehavior.c. */
const RAM_COOLDOWN_TICKS = 15;
const DOCKED_RAM_REDUCTION = 20;
const EVADE_TICKS = 75;
const EVADE_RANGE = 18;
const DAMAGED_PERCENT = 15;
const TRANSPORT_EVADE_WAIT = 100;
const LANDING_BLOCKED_WAIT = 50;
const PATROL_BASE_TICKS = 75;
const PATROL_RANDOM_TICKS = 30;
const ANIMATION_FRAMES = 12;
const ANIMATION_STEPS = 3;
const SINKING_FRAMES = 33;
const SINKING_IMAGE_LAST = 22;
const MONTHS_PER_YEAR = 12;
const WARSHIP_STAY_MONTHS = 4;
const INVASION_SEQUENCE_MAXIMUM = 32000;
const FORMATION_SOLDIERS = 16;
const SOLDIER_WAIT_SLOTS = 20;
const SOLDIER_WAIT_STEP = 10;
const ANCHORED_MOVEMENT_PHASE = 2;
const SHIP_REROUTE_TICKS = 100;
const SINK_WAIT_LIMIT = 127;
/** Target search range of an attacking warship, the cycle end of its missile image and the stay of an attack. */
const ATTACK_SEARCH_RANGE = 228;
const MISSILE_IMAGE_WRAP = 100;
const ATTACK_STAY_TICKS = 50;
/** Grid row stride of the city grids. */
const GRID_STRIDE = 228;
/** Probe steps of the three escape lines away from each threat direction (native escapeSteps). */
const ESCAPE_STEPS = Object.freeze([
  [0, -10, 10, -10, -10, -10], [0, -10, 10, -10, 10, 0], [10, -10, 10, 0, 10, 10], [10, 0, 10, 10, 0, 10],
  [10, 10, 0, 10, -10, 10], [0, 10, -10, 0, -10, 10], [-10, 0, -10, 10, -10, -10], [-10, 0, -10, -10, 0, -10],
]);
/** Grid step to the tile ahead of a ship facing each direction (native ramTileAhead). */
const RAM_TILE_AHEAD = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Image groups (ImageGroups.h): sail, sink and idle of each ship kind, and the sinking wreck. */
const ShipGroups = Object.freeze({
  enemyTransport: { moving: 260, corpse: 261, idle: 262 },
  enemyWarship: { moving: 263, corpse: 264, idle: 265 },
  egyptianWarship: { moving: 642, corpse: 643, idle: 644 },
  egyptianTransport: { moving: 646, corpse: 647, idle: 648 },
});
const SINKING_SHIP_GROUP = 588;
/** Terrain flags of the landing check (TerrainFlags.h). */
const LANDING_BLOCKED = LaunchTerrain.tree | LaunchTerrain.rock | LaunchTerrain.elevation;
const LANDING_COLLAPSE = LaunchTerrain.building | LaunchTerrain.canal | LaunchTerrain.wall | LaunchTerrain.gatehouse;

/**
 * Facing of a ship: its direction, or its previous direction while the direction is a route result (native Facing).
 * @param {Object} walker ship walker record
 * @returns {number} the facing 0 to 7
 */
function facing(walker) {
  return walker.direction >= DIRECTION_COUNT ? walker.previousDirection : walker.direction;
}

/**
 * Grid index of a map tile in the city grids (origin plus row and column).
 * @param {Object} state city state with mapOrigin or gridStart
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} the grid index
 */
function gridOf(state, x, y) {
  return (state.mapOrigin ?? state.gridStart ?? 0) + y * GRID_STRIDE + x;
}

/**
 * River entry and exit tiles of the scenario (native riverEntry and riverExit cells, 16-bit).
 * @param {Object} state city state with city.riverEntryX/Y and city.riverExitX/Y
 * @returns {{entryX: number, entryY: number, exitX: number, exitY: number}} the two tiles
 */
function riverPoints(state) {
  const city = state.city ?? {};
  return {
    entryX: (city.riverEntryX ?? -1) << 16 >> 16, entryY: (city.riverEntryY ?? -1) << 16 >> 16,
    exitX: (city.riverExitX ?? -1) << 16 >> 16, exitY: (city.riverExitY ?? -1) << 16 >> 16,
  };
}

/**
 * Finds a player ship on a tile, except the searching ship (native EnemyShipFindShipAt): a transport ship, warship or
 * fishing boat in the tile's walker chain.
 * @param {Object} state city state with walkers and the walker tile chain
 * @param {number} gridOffset grid index of the tile
 * @param {number} excluded walker id to skip
 * @returns {number} the ship's walker id, or 0
 */
function findPlayerShipAt(state, gridOffset, excluded) {
  const chain = ensureTileChain(state);
  if (!chain || gridOffset < 0 || gridOffset >= chain.gridHeads.length) return 0;
  let id = chain.gridHeads[gridOffset];
  while (id !== 0) {
    const other = state.walkers[id];
    if (!other) return 0;
    if (id !== excluded && (other.type === PlayerType.transport || other.type === PlayerType.warship
      || other.type === PlayerType.fishingBoat)) return id;
    id = other.nextWalkerIdOnSameTile ?? 0;
  }
  return 0;
}

/**
 * Finds the player ship that an invasion warship rams (native EnemyShipFindRamTarget): on its own tile, else on the tile
 * ahead; a ship without a facing rams nothing.
 * @param {Object} state city state
 * @param {Object} walker the ramming warship
 * @returns {number} the target walker id, or 0
 */
function findRamTarget(state, walker) {
  const direction = walker.direction << 24 >> 24;
  if (direction < 0 || direction > 7) return 0;
  const grid = gridOf(state, walker.x, walker.y);
  const here = findPlayerShipAt(state, grid, walker.id);
  return here !== 0 ? here : findPlayerShipAt(state, grid + RAM_TILE_AHEAD[direction], walker.id);
}

/**
 * Finds the closest player ship in a square around a ship (native ShipFindClosest with the any flag): the smallest
 * squared distance wins.
 * @param {Object} state city state
 * @param {Object} walker the searching ship
 * @param {number} size side of the square in tiles
 * @returns {Object|null} the closest ship, or null
 */
function findClosestShip(state, walker, size) {
  let best = null;
  let bestDistance = 500000;
  let row = gridOf(state, walker.x, walker.y) - Math.trunc(size / 2) * (GRID_STRIDE + 1);
  for (let dy = size; dy > 0; dy -= 1, row += GRID_STRIDE) {
    for (let dx = 0; dx < size; dx += 1) {
      const id = findPlayerShipAt(state, row + dx, walker.id);
      if (id === 0) continue;
      const other = state.walkers[id];
      const distance = (other.x - walker.x) ** 2 + (other.y - walker.y) ** 2;
      if (distance < bestDistance) {
        bestDistance = distance;
        best = other;
      }
    }
  }
  return best;
}

/**
 * Flees from the closest player ship (native Escape): the escape point away from it becomes the destination.
 * @param {Object} state city state
 * @param {Object} walker the fleeing ship, updated in place
 * @returns {boolean} true when a ship was near and a destination was set
 */
function escape(state, walker) {
  const enemy = findClosestShip(state, walker, EVADE_RANGE);
  if (!enemy) return false;
  const direction = generalDirection(enemy.x, enemy.y, walker.x, walker.y);
  const point = pickEscapePoint(state, walker, ESCAPE_STEPS[direction > 6 ? 7 : direction]);
  walker.destinationX = point.x << 16 >> 16;
  walker.destinationY = point.y << 16 >> 16;
  detachShipRoute(walker);
  return true;
}

/**
 * Counts the reroute ticks of a ship and drops its route every hundred ticks (native EnemyShipRerouteTick).
 * @param {Object} walker the ship, updated in place
 * @returns {void}
 */
function rerouteTick(walker) {
  walker.shipRerouteTicks = (walker.shipRerouteTicks ?? 0) + 1;
  if (walker.shipRerouteTicks >= SHIP_REROUTE_TICKS) {
    walker.shipRerouteTicks = 0;
    detachShipRoute(walker);
  }
}

/**
 * Counts the sink frames of a dying ship; the ship is removed after 127 ticks (native EnemyShipSink, WalkerWaitTick).
 * @param {Object} walker the ship, updated in place
 * @returns {void}
 */
function sinkTick(walker) {
  if (walker.waitTicks < 0) walker.waitTicks = 0;
  walker.waitTicks += 1;
  if (walker.waitTicks > SINK_WAIT_LIMIT) {
    walker.waitTicks = SINK_WAIT_LIMIT;
    walker.state = WalkerState.Dead;
  }
}

/**
 * The common start of a ship tick (native StartShipAction): an enemy ship counts as an enemy in the city and is a boat;
 * the animation advances, a ship without hit points dies and a badly damaged ship evades.
 * @param {Object} state city state with city.enemiesInCity
 * @param {Object} walker the ship, updated in place
 * @param {boolean} enemy true for an enemy ship, false for an Egyptian one
 * @param {number} evading the evade action of the ship kind
 * @returns {void}
 */
function startShipAction(state, walker, enemy, evading) {
  if (enemy) {
    state.city ??= {};
    state.city.enemiesInCity = (state.city.enemiesInCity ?? 0) + 1;
    walker.isBoat = 1;
  }
  walker.animationFrame += 1;
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
  if (walker.hitPoints <= 0) walker.actionState = DYING_ACTION;
  const percent = scaleValueToPercent(walker.hitPoints, walker.maximumHitPoints).value;
  if (percent <= DAMAGED_PERCENT && percent > 0) {
    walker.actionState = evading;
    walker.shipOrder = ShipOrder.waiting;
    if (evading === InvaderTransportAction.evading) walker.waitTicks = TRANSPORT_EVADE_WAIT;
  }
}

/**
 * Sets the image of a ship after its action (native SetShipImage): the sink frames and the wreck of a dying ship, the
 * sail frames of a moving ship (a warship anchored at the shore shows its idle image), else the idle image.
 * @param {Object} state city state with the orientation
 * @param {Object} walker the ship, updated in place
 * @param {boolean} moving whether the ship moved this tick
 * @param {boolean} checkAnchor true for a warship
 * @param {{moving: number, corpse: number, idle: number}} groups image groups of the ship kind
 * @returns {void}
 */
function setShipImage(state, walker, moving, checkAnchor, groups) {
  let direction = facing(walker) - (state.orientation ?? 0);
  if (direction < 0) direction += DIRECTION_COUNT;
  if (walker.actionState === DYING_ACTION) {
    if (walker.waitTicks < SINKING_FRAMES) {
      setImage(walker, groups.corpse, Math.trunc(walker.waitTicks / ANIMATION_STEPS) + Math.trunc(direction / DIRECTION_COUNT));
    } else {
      setImage(walker, SINKING_SHIP_GROUP, Math.min(walker.waitTicks - SINKING_FRAMES, SINKING_IMAGE_LAST));
    }
  } else if (moving && (!checkAnchor || walker.movementPhase !== ANCHORED_MOVEMENT_PHASE)) {
    setImage(walker, groups.moving, Math.trunc(walker.animationFrame / ANIMATION_STEPS) * DIRECTION_COUNT + direction);
  } else {
    setImage(walker, groups.idle, direction);
  }
}

/**
 * Splits the soldiers of one group into formations of at most sixteen (native InvasionFormations).
 * @param {number} count soldiers of the group
 * @returns {number[]} the formation sizes
 */
function invasionFormations(count) {
  if (count <= 0) return [];
  if (count <= FORMATION_SOLDIERS) return [count];
  if (count <= 2 * FORMATION_SOLDIERS) {
    const second = Math.trunc(count / 2);
    return [count - second, second];
  }
  const third = Math.trunc(count / 3);
  return [count - 2 * third, third, third];
}

/**
 * Unloads the invaders of a transport at a landing tile (native EnemyTransportUnload): the invasion sequence advances,
 * the soldiers split into infantry, archers and chariots by the invasion percentages of their types (Bedouins all in one
 * mob), each formation of up to sixteen is allocated facing up and its soldiers regroup there after a staggered wait.
 * The transport then waits with its legion gone.
 * @param {Object} state city state with formations, walkers, walkerTypes and invasionCounter
 * @param {Object} ship the transport, updated in place
 * @param {number} x landing tile column
 * @param {number} y landing tile row
 * @returns {void}
 */
export function unloadTransport(state, ship, x, y) {
  const nation = ship.invasionNation;
  const soldiers = ship.invasionSoldiers;
  const sequence = ((state.invasionCounter ?? 0) + 1) << 16 >> 16;
  state.invasionCounter = sequence > INVASION_SEQUENCE_MAXIMUM ? 1 : sequence;
  const types = [];
  const percent = [];
  for (let group = 0; group < 3; group += 1) {
    types[group] = nation === InvasionNation.egyptian ? EGYPTIAN_INVADERS[group]
      : nation === InvasionNation.bedouin ? BEDOUIN_INVADER : FOREIGN_INVADERS[group];
    percent[group] = nation === InvasionNation.bedouin && group > 0 ? 0
      : state.walkerTypes?.[types[group]]?.invasionPercentage ?? 0;
  }
  const layout = nation === InvasionNation.bedouin ? FormationLayout.Mob : FormationLayout.EnemyDoubleLine;
  const counts = [0, adjustByPercentage(soldiers, percent[1]), adjustByPercentage(soldiers, percent[2])];
  counts[0] = soldiers - counts[2] - counts[1];
  let created = 0;
  for (let group = 0; group < 3; group += 1) {
    for (const size of invasionFormations(counts[group])) {
      const formationId = allocateInvasionFormation(state, types[group], layout, WalkerDirection.top, x, y);
      if (formationId <= 0) continue;
      Object.assign(state.formations[formationId], {
        attackType: ship.invasionFormationParam << 16 >> 16, orientation: 0, enemyType: nation & 255,
        invasionEventId: ship.invasionEventId << 16 >> 16, invasionSequence: state.invasionCounter,
      });
      let soldier = 0;
      for (; soldier < size; soldier += 1) {
        const id = createInvader(state, types[group], x, y, WalkerDirection.top);
        const walker = spawnedRecord(state, id);
        walker.isFriendly = 0;
        walker.actionState = REGROUPING_ACTION;
        walker.waitTicks = ((soldier + created * SOLDIER_WAIT_SLOTS + 1) * SOLDIER_WAIT_STEP) << 16 >> 16;
        walker.formationIndex = formationId;
        state.walkerNames ??= new Array(WALKER_NAME_COUNTER_COUNT).fill(0);
        setWalkerName(walker, state.walkerNames, state.formations);
        walker.isGhost = 1;
      }
      created += 1;
      ship.waitTicks = ((soldier + created * SOLDIER_WAIT_SLOTS + 1) * SOLDIER_WAIT_STEP) << 16 >> 16;
    }
  }
  ship.hasLegionAboard = 0;
  ship.actionState = InvaderTransportAction.waiting;
}

/**
 * Waits a transport and then sends it off (native EnemyTransportWait): with its legion aboard it sails to the farthest
 * water on the line to its landing point, else to the river exit.
 * @param {Object} state city state
 * @param {Object} ship the transport, updated in place
 * @returns {boolean} the moving flag (false)
 */
function transportWait(state, ship) {
  ship.isGhost = 0;
  ship.waitTicks = (ship.waitTicks - 1) << 16 >> 16;
  if (ship.waitTicks > 0) return false;
  ship.waitTicks = 0;
  ship.sourceX = ship.x;
  ship.sourceY = ship.y;
  if (ship.hasLegionAboard) {
    const point = waterFarthestOnLine(state, ship.x, ship.y, ship.shipLandingX, ship.shipLandingY);
    ship.destinationX = point.x << 16 >> 16;
    ship.destinationY = point.y << 16 >> 16;
    ship.actionState = InvaderTransportAction.landing;
    detachShipRoute(ship);
    return false;
  }
  const river = riverPoints(state);
  ship.destinationX = river.exitX;
  ship.destinationY = river.exitY;
  ship.actionState = InvaderTransportAction.leaving;
  return false;
}

/**
 * Sails a transport at its type speed (native TransportEnemyMove): a lost route sinks it, arrival stops it.
 * @param {Object} state city state
 * @param {Object} ship the transport, updated in place
 * @param {boolean} moving the moving flag before the step
 * @returns {boolean} the moving flag after the step
 */
function transportMove(state, ship, moving) {
  moveAtTypeSpeed(state, ship);
  if (ship.direction === WalkerDirection.reroute) detachShipRoute(ship);
  else if (ship.direction === WalkerDirection.lost) ship.actionState = DYING_ACTION;
  else if (ship.direction === WalkerDirection.arrived) return false;
  return moving;
}

/**
 * Evades with a damaged transport (native EnemyTransportEvade): a sailing transport moves to its escape point and waits
 * there; a waiting one flees again every 75 ticks.
 * @param {Object} state city state
 * @param {Object} ship the transport, updated in place
 * @param {boolean} moving the moving flag before the tick
 * @returns {boolean} the moving flag after the tick
 */
function transportEvade(state, ship, moving) {
  if (ship.shipOrder === ShipOrder.sailing) {
    let stillMoving = transportMove(state, ship, moving);
    if (ship.direction === WalkerDirection.arrived) {
      ship.shipOrder = ShipOrder.waiting;
      stillMoving = false;
    }
    return stillMoving;
  }
  if (ship.shipOrder !== ShipOrder.waiting) return moving;
  ship.waitTicks += 1;
  if (ship.waitTicks < EVADE_TICKS) return false;
  ship.waitTicks = 0;
  if (escape(state, ship)) ship.shipOrder = ShipOrder.sailing;
  return false;
}

/**
 * Sails a transport to its landing (native EnemyTransportGoToLanding): at the landing point the nearest free land tile is
 * taken; a blocked tile or water without a ford makes the transport wait 50 ticks, a building there collapses, and the
 * invaders are unloaded and announced. A lost route sinks the transport.
 * @param {Object} state city state
 * @param {Object} ship the transport, updated in place
 * @param {boolean} moving the moving flag before the step
 * @returns {boolean} the moving flag after the step
 */
function transportToLanding(state, ship, moving) {
  moveAtTypeSpeed(state, ship);
  if (ship.direction === WalkerDirection.arrived) {
    const land = nearestFreeLand(state, ship.shipLandingX, ship.shipLandingY);
    const grid = gridOf(state, land.x, land.y);
    const terrain = state.grids.terrain[grid] ?? 0;
    if ((terrain & LANDING_BLOCKED) !== 0) {
      ship.waitTicks = LANDING_BLOCKED_WAIT;
      ship.hasLegionAboard = 0;
      ship.actionState = InvaderTransportAction.waiting;
    }
    if ((terrain & LaunchTerrain.water) !== 0) {
      if ((terrain & LaunchTerrain.road) === 0) {
        ship.waitTicks = LANDING_BLOCKED_WAIT;
        ship.hasLegionAboard = 0;
        ship.actionState = InvaderTransportAction.waiting;
      }
    } else if ((terrain & LANDING_COLLAPSE) !== 0) {
      state.invasionHooks?.collapseCell?.(state, land.x, land.y, grid);
    }
    unloadTransport(state, ship, land.x, land.y);
    postLandingWarning(state, ship.invasionEventId << 16 >> 16, ship.gridOffset);
    return false;
  }
  if (ship.direction === WalkerDirection.reroute) detachShipRoute(ship);
  else if (ship.direction === WalkerDirection.lost) ship.actionState = DYING_ACTION;
  return moving;
}

/**
 * Sails a transport away (native EnemyTransportGoAway): from the river entry it goes on to the exit; at the exit an
 * empty transport leaves the map and one with its legion waits; elsewhere it returns to the entry.
 * @param {Object} state city state
 * @param {Object} ship the transport, updated in place
 * @returns {void}
 */
function transportGoAway(state, ship) {
  moveAtTypeSpeed(state, ship);
  if (ship.direction === WalkerDirection.reroute) {
    detachShipRoute(ship);
    return;
  }
  if (ship.direction === WalkerDirection.lost) {
    ship.actionState = DYING_ACTION;
    return;
  }
  if (ship.direction !== WalkerDirection.arrived) return;
  const river = riverPoints(state);
  if (ship.x === river.entryX && ship.y === river.entryY) {
    ship.destinationX = river.exitX;
    ship.destinationY = river.exitY;
    ship.actionState = InvaderTransportAction.leaving;
    detachShipRoute(ship);
  } else if (ship.x === river.exitX && ship.y === river.exitY) {
    if (!ship.hasLegionAboard) {
      ship.actionState = DYING_ACTION;
      return;
    }
    detachShipRoute(ship);
    ship.actionState = InvaderTransportAction.waiting;
  } else {
    ship.destinationX = river.entryX;
    ship.destinationY = river.entryY;
    ship.actionState = InvaderTransportAction.leaving;
    detachShipRoute(ship);
  }
}

/**
 * One tick of an invasion transport (native TransportAction, EnemyTransportAction and EgyptianTransportAction).
 * @param {Object} state city state
 * @param {Object} ship the transport, updated in place
 * @param {boolean} enemy true for the enemy transport, false for the Egyptian one
 * @returns {void}
 */
function transportAction(state, ship, enemy) {
  let moving = true;
  startShipAction(state, ship, enemy, InvaderTransportAction.evading);
  rerouteTick(ship);
  switch (ship.actionState) {
    case DYING_ACTION: sinkTick(ship); break;
    case InvaderTransportAction.waiting: moving = transportWait(state, ship); break;
    case InvaderTransportAction.moving: moving = transportMove(state, ship, moving); break;
    case InvaderTransportAction.evading: moving = transportEvade(state, ship, moving); break;
    case InvaderTransportAction.idle: break;
    case InvaderTransportAction.landing: moving = transportToLanding(state, ship, moving); break;
    case InvaderTransportAction.leaving: transportGoAway(state, ship); break;
    default: ship.actionState = InvaderTransportAction.leaving; break;
  }
  setShipImage(state, ship, moving, false, enemy ? ShipGroups.enemyTransport : ShipGroups.egyptianTransport);
}

/**
 * Rams with an invasion warship on its timed run (native EnemyWarshipRam): the ram rests for its cooldown, else a player
 * ship on the tile or ahead is rammed, with less damage to a warship holding its wharf. Arrival turns to the attack.
 * @param {Object} state city state
 * @param {Object} ship the warship, updated in place
 * @returns {boolean} the moving flag (true)
 */
function warshipRam(state, ship) {
  moveShip(state, ship, true);
  if (ship.ramCooldownTicks) {
    ship.ramCooldownTicks = Math.min(Math.max(ship.ramCooldownTicks - 1, 0), RAM_COOLDOWN_TICKS);
  } else {
    const targetId = findRamTarget(state, ship);
    if (targetId !== 0) {
      const target = state.walkers[targetId];
      const reduction = target.type === PlayerType.warship && target.actionState === WARSHIP_HOLDING_POSITION
        ? DOCKED_RAM_REDUCTION : 0;
      ramTarget(state, ship, target, reduction);
    }
  }
  if (ship.direction === WalkerDirection.arrived) {
    ship.actionState = InvaderWarshipAction.attacking;
    ship.shipOrder = ShipOrder.waiting;
  } else if (ship.direction === WalkerDirection.reroute) {
    detachShipRoute(ship);
  } else if (ship.direction === WalkerDirection.lost) {
    ship.actionState = DYING_ACTION;
    detachShipRoute(ship);
  }
  return true;
}

/**
 * Moves an invasion warship on its route (native EnemyWarshipMove): a blocked or lost route is dropped.
 * @param {Object} state city state
 * @param {Object} ship the warship, updated in place
 * @returns {boolean} the moving flag (true)
 */
function warshipMove(state, ship) {
  moveShip(state, ship, false);
  ship.isGhost = 0;
  if (ship.direction === WalkerDirection.reroute || ship.direction === WalkerDirection.lost) detachShipRoute(ship);
  return true;
}

/**
 * Evades with a damaged invasion warship (native EnemyWarshipEvade): a sailing ship moves to its escape point; a waiting
 * one flees every 75 ticks, or patrols again when no player ship is near.
 * @param {Object} state city state
 * @param {Object} ship the warship, updated in place
 * @param {boolean} moving the moving flag before the tick
 * @returns {boolean} the moving flag after the tick
 */
function warshipEvade(state, ship, moving) {
  if (ship.shipOrder === ShipOrder.warshipSailing) {
    const stillMoving = warshipMove(state, ship);
    if (ship.direction === WalkerDirection.arrived) ship.shipOrder = ShipOrder.waiting;
    return stillMoving;
  }
  if (ship.shipOrder !== ShipOrder.waiting) return moving;
  ship.waitTicks += 1;
  if (ship.waitTicks < EVADE_TICKS) return moving;
  ship.waitTicks = 0;
  if (escape(state, ship)) ship.shipOrder = ShipOrder.warshipSailing;
  else ship.actionState = InvaderWarshipAction.patrolling;
  return moving;
}

/**
 * The landing water tile of the invasion warships (native EnemyShipLandingWaterTile): the first valid sea landing point,
 * moved to the nearest free water.
 * @param {Object} state city state with seaPoints
 * @returns {{x: number, y: number}|null} the tile, or null without a landing point
 */
function landingWaterTile(state) {
  const points = state.seaPoints ?? [];
  for (let index = 0; index < 3; index += 1) {
    const point = points[index];
    if (point && point.x !== -1 && point.y !== -1) return waterFindFreeTile(state, point.x, point.y);
  }
  return null;
}

/**
 * Patrols with an invasion warship (native EnemyWarshipPatrol): after 75 to 104 ticks it turns to the attack; on arrival
 * it sails between the river entry, the landing water and the river exit.
 * @param {Object} state city state
 * @param {Object} ship the warship, updated in place
 * @returns {boolean} the moving flag (true)
 */
function warshipPatrol(state, ship) {
  moveShip(state, ship, false);
  ship.waitTicks += 1;
  const limit = (crtRandom(state) % PATROL_RANDOM_TICKS) + PATROL_BASE_TICKS;
  if (ship.waitTicks >= limit) {
    ship.waitTicks = 0;
    ship.actionState = InvaderWarshipAction.attacking;
    ship.shipOrder = ShipOrder.waiting;
  }
  if (ship.direction === WalkerDirection.reroute || ship.direction === WalkerDirection.lost) {
    detachShipRoute(ship);
    return true;
  }
  if (ship.direction !== WalkerDirection.arrived) return true;
  const tile = landingWaterTile(state);
  const river = riverPoints(state);
  if (ship.x === river.entryX && ship.y === river.entryY) {
    ship.destinationX = tile ? tile.x : river.exitX;
    ship.destinationY = tile ? tile.y : river.exitY;
  } else if (tile && ship.x === tile.x && ship.y === tile.y) {
    ship.destinationX = river.exitX;
    ship.destinationY = river.exitY;
  } else {
    ship.destinationX = river.entryX;
    ship.destinationY = river.entryY;
  }
  ship.actionState = InvaderWarshipAction.patrolling;
  detachShipRoute(ship);
  return true;
}

/**
 * Waits an invasion warship and then sends it to the river entry to patrol (native EnemyWarshipWait).
 * @param {Object} state city state
 * @param {Object} ship the warship, updated in place
 * @returns {void}
 */
function warshipWait(state, ship) {
  ship.waitTicks = (ship.waitTicks - 1) << 16 >> 16;
  if (ship.waitTicks > 0) return;
  const river = riverPoints(state);
  ship.waitTicks = 0;
  ship.isGhost = 0;
  ship.sourceX = ship.x;
  ship.sourceY = ship.y;
  ship.destinationX = river.entryX;
  ship.destinationY = river.entryY;
  ship.actionState = InvaderWarshipAction.patrolling;
  detachShipRoute(ship);
}

/**
 * Sails an invasion warship off the map (native EnemyWarshipLeave): arrival or a lost route removes it.
 * @param {Object} state city state
 * @param {Object} ship the warship, updated in place
 * @returns {boolean} the moving flag (true)
 */
function warshipLeave(state, ship) {
  moveShip(state, ship, false);
  if (ship.direction === WalkerDirection.reroute) {
    detachShipRoute(ship);
    return true;
  }
  if (ship.direction === WalkerDirection.lost || ship.direction === WalkerDirection.arrived) ship.state = WalkerState.Dead;
  return true;
}

/**
 * Whether a walker belongs to a group on a kingdom request (native WalkerGroupStatusNonnegative): a soldier by its
 * formation, a transport ship or warship by itself.
 * @param {Object} state city state with formations
 * @param {Object} walker walker record
 * @returns {boolean} true for a walker away on a request
 */
function onRequest(state, walker) {
  switch (walker.type) {
    case PlayerType.archer:
    case PlayerType.infantry:
    case PlayerType.charioteer:
      return (state.formations?.[walker.formationIndex]?.requestEventId ?? -1) >= 0;
    case PlayerType.transport:
    case PlayerType.warship:
      return (walker.requestEventId ?? -1) >= 0;
    default:
      return false;
  }
}

/**
 * Finds the best target of an invasion warship (native WalkerCombatTargetAt from the ship's tile): player soldiers in
 * missile range (17), loaded transport ships (25) or empty ones (10), warships (15), trade ships and fishing boats (5);
 * the priority less the distance decides, and the projectile path must be clear.
 * @param {Object} state city state
 * @param {Object} ship the searching warship
 * @param {number} initialDistance starting best distance
 * @returns {number} the target walker id, or 0
 */
function combatTarget(state, ship, initialDistance) {
  const range = state.walkerTypes?.[ship.type]?.missileRange ?? 0;
  let best = 0;
  let bestPriority = 0;
  let bestDistance = initialDistance;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const other = state.walkers[id];
    if (!other || other.state !== WalkerState.Alive || onRequest(state, other) || other.actionState === DYING_ACTION) continue;
    let priority;
    switch (other.type) {
      case PlayerType.archer: case PlayerType.infantry: case PlayerType.charioteer: priority = 17; break;
      case PlayerType.tradeShip: case PlayerType.fishingBoat: priority = 5; break;
      case PlayerType.transport: priority = other.hasLegionAboard ? 25 : 10; break;
      case PlayerType.warship: priority = 15; break;
      default: continue;
    }
    const distance = Math.max(Math.abs(ship.x - other.x), Math.abs(ship.y - other.y));
    if (other.type >= PlayerType.archer && other.type <= PlayerType.charioteer && distance > range) continue;
    if (priority - distance > bestPriority - bestDistance
      && projectilePathClear(state, ship.x, ship.y, other.x, other.y) !== 0) {
      bestDistance = distance;
      best = id;
      bestPriority = priority;
    }
  }
  return best;
}

/**
 * Whether a walker type is a player soldier (native GroundTroop: types 11 to 13).
 * @param {number} type walker type
 * @returns {boolean} true for an archer, infantry or charioteer
 */
function groundTroop(type) {
  return type >= PlayerType.archer && type <= PlayerType.charioteer;
}

/**
 * Attacks with an invasion warship (native EnemyWarshipAttackLive): a waiting ship picks its target (none sends it back to
 * patrol), may stay a month longer, and sails to it (soldiers are shot from where it is; a ship on blocked water is
 * approached from the near corner when a water route exists). A sailing ship shoots spears in range, rams ships, and
 * picks again after 50 ticks or on arrival.
 * @param {Object} state city state
 * @param {Object} ship the warship, updated in place
 * @param {boolean} moving the moving flag before the tick
 * @returns {boolean} the moving flag after the tick
 */
function warshipAttack(state, ship, moving) {
  if (ship.shipOrder !== ShipOrder.sailing) {
    if (ship.shipOrder !== ShipOrder.waiting) return moving;
    const targetId = combatTarget(state, ship, ATTACK_SEARCH_RANGE);
    if (!targetId) {
      ship.actionState = InvaderWarshipAction.patrolling;
      return moving;
    }
    const target = state.walkers[targetId];
    const blocked = waterRoutingValue(state.grids, cellOf(state.grids, target.x, target.y)) === -1;
    if ((groundTroop(target.type) || target.type === PlayerType.transport || target.type === PlayerType.warship)
      && (crtRandom(state) & 1) !== 0) ship.waitTicksNextTarget = ((state.month ?? 0) + 1) % MONTHS_PER_YEAR;
    let stillMoving = moving;
    if (groundTroop(target.type)) {
      ship.destinationX = ship.x;
      ship.destinationY = ship.y;
    } else if (blocked) {
      const tx = target.x - (ship.x < target.x ? 1 : 0);
      const ty = target.y - (ship.y < target.y ? 1 : 0);
      if (findWaterRoute(state.grids, ship.x, ship.y, tx, ty) !== null) {
        ship.destinationX = tx;
        ship.destinationY = ty;
      } else {
        ship.destinationX = ship.x;
        ship.destinationY = ship.y;
      }
    } else {
      ship.destinationX = target.x;
      ship.destinationY = target.y;
      stillMoving = true;
    }
    ship.shipOrder = ShipOrder.sailing;
    ship.direction = ship.previousDirection;
    ship.targetWalkerId = targetId;
    detachShipRoute(ship);
    return stillMoving;
  }
  let stillMoving = moving;
  const target = state.walkers[ship.targetWalkerId ?? 0] ?? ship;
  const properties = state.walkerTypes?.[ship.type] ?? {};
  const inRange = Math.max(Math.abs(ship.x - target.x), Math.abs(ship.y - target.y)) < (properties.missileRange ?? 0);
  let attack = 0;
  if (inRange) {
    ship.attackTimer = ((ship.attackTimer ?? 0) + 1) & 255;
    if (ship.attackTimer > (properties.missileDelay ?? 0)) {
      ship.attackTimer = 0;
      attack = ship.targetWalkerId ? 1 : 0;
    }
  }
  ship.attackImageOffset = attack;
  if (ship.attackImageOffset) {
    if (ship.attackImageOffset === 1) createProjectile(state, ship.id, ship.x, ship.y, target.x, target.y, ProjectileType.spear);
    ship.attackImageOffset += 1;
    if (ship.attackImageOffset > MISSILE_IMAGE_WRAP) ship.attackImageOffset = 0;
  }
  if (groundTroop(target.type)) {
    if (inRange) stillMoving = false;
  } else {
    stillMoving = warshipRam(state, ship);
  }
  ship.waitTicks = (ship.waitTicks + 1) << 16 >> 16;
  if (ship.direction === WalkerDirection.arrived || ship.waitTicks >= ATTACK_STAY_TICKS) {
    ship.waitTicks = 0;
    ship.shipOrder = ShipOrder.waiting;
    detachShipRoute(ship);
  }
  return stillMoving;
}

/**
 * One tick of an invasion warship (native LocalWarshipAction, EnemyWarshipAction and EgyptianWarshipAction): four months
 * after its arrival month it leaves by the river exit; the enemy warship also shoots in every sailing state.
 * @param {Object} state city state
 * @param {Object} ship the warship, updated in place
 * @param {boolean} enemy true for the enemy warship, false for the Egyptian one
 * @returns {void}
 */
function warshipAction(state, ship, enemy) {
  let moving = false;
  startShipAction(state, ship, enemy, InvaderWarshipAction.evading);
  if (((ship.waitTicksNextTarget ?? 0) + WARSHIP_STAY_MONTHS) % MONTHS_PER_YEAR === (state.month ?? 0)) {
    const river = riverPoints(state);
    ship.actionState = InvaderWarshipAction.leaving;
    ship.destinationX = river.exitX;
    ship.destinationY = river.exitY;
  }
  rerouteTick(ship);
  switch (ship.actionState) {
    case DYING_ACTION: sinkTick(ship); break;
    case InvaderWarshipAction.waiting:
      warshipWait(state, ship);
      if (enemy) rangedAttackTick(state, ship);
      break;
    case InvaderWarshipAction.ramming:
      moving = warshipRam(state, ship);
      if (enemy) rangedAttackTick(state, ship);
      break;
    case InvaderWarshipAction.attacking: moving = warshipAttack(state, ship, moving); break;
    case InvaderWarshipAction.moving:
      moving = warshipMove(state, ship);
      if (enemy) rangedAttackTick(state, ship);
      break;
    case InvaderWarshipAction.evading:
      moving = warshipEvade(state, ship, moving);
      if (enemy) rangedAttackTick(state, ship);
      break;
    case InvaderWarshipAction.patrolling:
      moving = warshipPatrol(state, ship);
      if (enemy) rangedAttackTick(state, ship);
      break;
    case InvaderWarshipAction.leaving: moving = warshipLeave(state, ship); break;
    default: ship.actionState = InvaderWarshipAction.patrolling; break;
  }
  setShipImage(state, ship, moving, true, enemy ? ShipGroups.enemyWarship : ShipGroups.egyptianWarship);
}

/**
 * Update function per invasion ship type id.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [EnemyShipType.enemyTransport]: (state, walker) => transportAction(state, walker, true),
  [EnemyShipType.egyptianTransport]: (state, walker) => transportAction(state, walker, false),
  [EnemyShipType.enemyWarship]: (state, walker) => warshipAction(state, walker, true),
  [EnemyShipType.egyptianWarship]: (state, walker) => warshipAction(state, walker, false),
});
