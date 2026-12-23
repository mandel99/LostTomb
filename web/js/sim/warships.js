/**
 * Player warships and transport ships (native WalkerWarshipActionLive, WalkerTransportShipActionLive, WarshipPatrolLive,
 * WarshipHelpersLive, TransportUnloadLive, NavalWalkersLive.c, the host bindings in WindowsSimulation.c BindShips). Both
 * kinds sail the water grid through shipRouting.js at the native boat cadence (boatSpeed.js, WalkerUpdateBoatSpeed, and
 * the speed schedule of walkers.js) and are registered for type 78 (warship) and type 77 (transport ship).
 * Warships claim their wharf after the wait, patrol or hunt enemy ships in range, and fire javelins in volleys. Transport
 * ships wait at their building, sail to a dock and unload their passengers on the road beside a building.
 * Image groups: the warship draws the carpenter walk, corpse and work groups, as the native host binds them; the transport
 * ship draws its own groups and the swept groups where a sweep has passed (shipHooks.swept).
 * The legion boarding, landing and drowning of the transports live in shipLegion.js. A damaged ship sails to the best
 * shipyard (shipFindBestDock of shipyardQueue.js, native TransportAssignDock) and joins its queue (enqueueShip); nothing
 * serves that queue in shipyardRepair.js (BuildingQueuePop of the shipwright repair). The ram of WarshipMoveToAttack
 * (WarshipFindRamTarget, RamTarget with its divisor table), WarshipEvade, WarshipAttackShip and the followers of an
 * unloaded passenger (caravan donkeys, delivery boys, sleds) follow NavalBehavior.c, RecordQueries.c and
 * TransportUnloadLive.c. The ram sound and the dust of the hit are requests on state.shipHooks (sound(state, id) and
 * dust(state, x, y)); the city state has no sound or dust effect of its own yet, so without the hook they are skipped.
 * The transport ship uses the boat
 * dock and evade functions (boatMoveToDock, boatEvade, exported at the end) as native WalkerTransportShipActionLive does;
 * the warship evades with its own WarshipEvade, and trade ships and fishing boats call no boat function natively.
 * The shipyard queue is in shipyardQueue.js.
 */
import { shipSwept } from "./walkerTypes/tradeShips.js";
import { WalkerDirection, DIRECTION_COUNT, PROGRESS_PER_TILE, PROGRESS_MOVE_TILE, generalDirection,
  registerWalkerUpdate, speedScheduleStep } from "./walkers.js";
import { WalkerState, BuildingState } from "./cityState.js";
import { scaleValueToPercent, PERCENTAGE_SCALE_OK, adjustByPercentage } from "./percentage.js";
import { attachToTile, ensureTileChain } from "./tileChain.js";
import { peekShipStep, enterShipCell, detachShipRoute } from "./shipRouting.js";
import { waterTileNextTo, roadAccessTile } from "./ferryLanding.js";
import { dockOrderRank, shipFindBestDock, enqueueShip } from "./shipyardQueue.js";
import { createProjectile, ProjectileType, unitTargetDirection, projectilePathClear } from "./military/projectiles.js";
import { ShipImageGroup } from "./walkerImages.js";
import { boatSpeedTick } from "./boatSpeed.js";
import { gridIndex } from "../render/cityGeometry.js";
import { legionReady, boardLegion, landLegion, drownLegion } from "./shipLegion.js";
import { waterFarthestOnLine, waterFindFreeTile } from "./shipWaterLine.js";
import { floodMoveWalkerToDryTile } from "./floodWalkers.js";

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
const PatrolOrder = Object.freeze({ attack: 9, sailing: 11, seek: 16, intercept: 21, patrol: 22 });

/** Ticks before a rammed ship may ram again (native RamCooldownTicks). */
const RAM_COOLDOWN_TICKS = 15;
/** Ticks an evading warship waits before it picks an escape point (native EvadeTicks) and the search range of the escape. */
const EVADE_TICKS = 75;
const EVADE_RANGE = 18;
/** Ticks between two target rechecks of an attacking ship (native TargetRecheckTicks) and its search range (the grid stride). */
const TARGET_RECHECK_TICKS = 10;
const SHIP_GRID_STRIDE = 228;
/** First ram sound id minus one: the sound of divisor 1 to 5 is this plus the divisor (native RamSoundFirst 11). */
const RAM_SOUND_BASE = 10;
const RAM_DIVISOR_MAXIMUM = 5;
/** Ram divisors by [facing of the target][direction of the ship] (native navalRamDivisors, read from the pinned EXE). */
const RAM_DIVISORS = Object.freeze([
  5, 3, 1, 2, 4, 2, 1, 3, 3, 5, 3, 1, 2, 4, 2, 1, 1, 3, 5, 3, 1, 2, 4, 2,
  2, 1, 3, 5, 3, 1, 2, 4, 4, 2, 1, 3, 5, 3, 1, 2, 2, 4, 2, 1, 3, 5, 3, 1,
  1, 2, 4, 2, 1, 3, 4, 3, 3, 1, 2, 4, 3, 1, 3, 5,
]);
/** Grid steps of the tile ahead of a ship by direction (native directionDeltas of WarshipFindRamTarget, grid stride 228). */
const RAM_TILE_AHEAD = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Ship types a warship may ram (native WarshipFindTargetAt): enemy transport and warship, Egyptian warship and transport. */
const RAM_TARGET_TYPES = Object.freeze([92, 93, 100, 101]);
/** Percentage of the attack that a ram deals from a short run (native combatAttackBonus, 20 percent more). */
const ATTACK_BONUS_PERCENT = 20;
/** Longest direction index of a ship (native ClampDirection 7). */
const LAST_DIRECTION = 7;
/** Walker slots searched for the followers of an unloaded passenger (native loop 1 to 1999). */
const FOLLOWER_SLOTS = 2000;
/** Walker type ids of the followers (WalkerTypeIds.h). */
const FollowerType = Object.freeze({ tradeCaravan: 19, caravanDonkey: 21, bazaarBuyer: 39, deliveryBoy: 66, laborer: 85, sled: 86, sledPuller: 96 });
/** Links followed up a chain of followers (native WalkerFindLaborerInChain 8). */
const CHAIN_LINKS = 8;

/** Timing constants: the wharf wait, the damage share that sends a warship to dock, the frames of the sink and wreck. */
const WHARF_WAIT_TICKS = 50;
const DAMAGED_PERCENT = 15;
const SHIP_FRAMES = 12;
const SINK_FRAMES = 33;
const WRECK_FRAMES = 22;
const VOLLEY_TICKS = 100;
const FACE_TICKS = 20;
/** Ticks a docked transport waits between two turns to its enemy (native TransportFaceEnemyWait). */
const TRANSPORT_FACE_TICKS = 20;
const PATROL_RADIUS = 10;
const PATROL_RANGE_BONUS = 10;
const HUNT_SEARCH_RANGE = 228;
const FACE_ENEMY_RANGE = 5;
const ANIMATION_STEPS = 3;
const MISSILE_IMAGE_LIMIT = 100;
const DOCKED_MOVEMENT_PHASE = 2;
const TILE_SUBDIVISION = 15;
const BYTE_MASK = 255;
/** Speed mode used for a ship whose type row is missing: the fastest pace of the speed schedule. */
const FALLBACK_SPEED_MODE = 18;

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
    if (!other || other.state !== WalkerState.Alive || other.actionState === WarshipAction.dying) continue;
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
 * Finds the nearest enemy warship a missile could reach (native WalkerFindNearestEnemyWarshipInRange through
 * WalkerFindNearestEnemyWarshipFromWalker): living enemy warships that are not dying, nearer than the range by the larger
 * axis distance, with a clear projectile path; the first of equally near ships wins.
 * @param {Object} state city state with walkers
 * @param {Object} walker the searching ship
 * @param {number} range distance the ship must be nearer than
 * @returns {number} the walker id of the enemy warship, or 0
 */
export function findNearestEnemyWarship(state, walker, range) {
  let best = 0;
  let nearest = range;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const other = state.walkers[id];
    if (!other || other.state !== WalkerState.Alive || other.actionState === WarshipAction.dying) continue;
    if (other.type !== EnemyType.enemyWarship) continue;
    const distance = chebyshev(walker.x, walker.y, other.x, other.y);
    if (distance < nearest && projectilePathClear(state, walker.x, walker.y, other.x, other.y) !== 0) {
      nearest = distance;
      best = id;
    }
  }
  return best;
}

/**
 * Tells whether a ship lies at its berth: its building names it as the docked boat (native ShipIsDocked).
 * @param {Object} state city state with buildings
 * @param {Object} walker the ship
 * @returns {boolean} true when the ship's building has the ship as its boat walker
 */
function shipIsDocked(state, walker) {
  return walker.buildingId !== 0 && state.buildings[walker.buildingId]?.boatWalkerId === walker.id;
}

/**
 * The map exit of the ships. Native BindShips reads the scenario river entry for the ship exit point, so the entry tile
 * of the city is used; a missing entry (-1, -1 or absent) gives no exit.
 * @param {Object} state city state with city.riverEntryX and city.riverEntryY
 * @returns {{x: number, y: number}|null} the exit tile, or null when the map has none
 */
function shipExitPoint(state) {
  const x = state.city?.riverEntryX;
  const y = state.city?.riverEntryY;
  if (x === undefined || y === undefined || (x === -1 && y === -1)) return null;
  return { x, y };
}

/**
 * Advances a ship by progress steps (native WalkerRouteTicksLive). Each step adds one progress unit. At the end of a tile
 * the ship chooses its facing (a route end stops it); at the middle of the tile it enters the next water tile.
 * @param {Object} state city state with the terrain grid and gridStart
 * @param {Object} walker ship walker record, updated in place
 * @param {number} ticks progress steps to take
 * @returns {number} the walker's direction after the steps
 */
function advanceShip(state, walker, ticks) {
  for (let step = 0; step < ticks; step += 1) {
    walker.progressOnTile = (walker.progressOnTile ?? 0) + 1;
    if (walker.progressOnTile >= PROGRESS_PER_TILE) {
      walker.progressOnTile = PROGRESS_PER_TILE;
      const choice = peekShipStep(state, walker);
      walker.direction = choice.facing;
      if (choice.facing >= DIRECTION_COUNT) break;
      walker.previousDirection = choice.facing;
      walker.progressOnTile = 0;
    }
    if (walker.progressOnTile === PROGRESS_MOVE_TILE) {
      const next = peekShipStep(state, walker);
      if (next.cell >= 0) enterShipCell(state, walker, next.cell);
      if (walker.x === walker.destinationX && walker.y === walker.destinationY) walker.direction = WalkerDirection.arrived;
    }
  }
  return walker.direction;
}

/**
 * Moves a ship at the boat cadence (native NavalMoveShip, WalkerUpdateBoatSpeed): the pace of boatSpeed.js gives the
 * speed mode of this tick, and the speed schedule turns the mode into progress steps.
 * @param {Object} state city state with walkerTypes and the terrain grid
 * @param {Object} walker ship walker record, updated in place
 * @param {boolean} timed true for the timed fast run (native cautious move, used for attacks)
 * @returns {number} the walker's direction after the move
 */
export function moveShip(state, walker, timed) {
  if (walker.x === walker.destinationX && walker.y === walker.destinationY && walker.direction === WalkerDirection.arrived) {
    return WalkerDirection.arrived;
  }
  const model = state.walkerTypes?.[walker.type];
  const mode = model ? boatSpeedTick(walker, model, timed) : FALLBACK_SPEED_MODE;
  walker.speedPhase = walker.speedPhase ?? 0;
  speedScheduleStep(walker, mode, (w, ticks) => advanceShip(state, w, ticks));
  return walker.direction;
}

/**
 * Moves a ship at the type's own speed (native moveTicks with the type speed, the sail of a transport, the leave and the
 * return of a warship).
 * @param {Object} state city state with walkerTypes and the terrain grid
 * @param {Object} walker ship walker record, updated in place
 * @returns {number} the walker's direction after the move
 */
export function moveAtTypeSpeed(state, walker) {
  const model = state.walkerTypes?.[walker.type];
  const mode = model?.speed ?? FALLBACK_SPEED_MODE;
  walker.speedPhase = walker.speedPhase ?? 0;
  speedScheduleStep(walker, mode, (w, ticks) => advanceShip(state, w, ticks));
  return walker.direction;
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
 * Sends a ship to the best shipyard (native TransportAssignDock): the shipyard comes from shipFindBestDock. Without one a
 * warship or transport ship waits at its building; otherwise the ship takes the return action, keeps its previous facing
 * as direction, remembers the shipyard (entertainmentBuildingId) and sails to the water tile beside it. The native water
 * search leaves the destination as it was when no water touches the shipyard; the same holds here.
 * @param {Object} state city state
 * @param {Object} walker the ship
 * @param {number} returnAction the action state the ship takes while it sails back
 * @returns {void}
 */
export function assignDock(state, walker, returnAction) {
  const dockId = shipFindBestDock(state, walker);
  if (dockId <= 0) {
    if (walker.type === TRANSPORT_SHIP_TYPE || walker.type === WARSHIP_TYPE) walker.actionState = WarshipAction.waitingAtWharf;
    return;
  }
  walker.actionState = returnAction;
  const building = state.buildings[dockId];
  const water = waterTileNextTo(state.grids, building.x, building.y, building.size);
  walker.sourceX = walker.x;
  walker.sourceY = walker.y;
  walker.direction = walker.previousDirection;
  walker.entertainmentBuildingId = dockId;
  if (water) {
    walker.destinationX = water.x;
    walker.destinationY = water.y;
  }
  detachShipRoute(walker);
}

/**
 * Handles a ship that reached its shipyard (the arrival part of native WarshipReturnToDockLive and TransportSailToDock):
 * a shipyard that holds a rank while another one is better sends the ship on (assignDock); otherwise the ship joins the
 * queue of the shipyard and takes the docked action.
 * @param {Object} state city state
 * @param {Object} walker the ship, updated in place
 * @param {number} sailAction the action state of a ship that is sent on
 * @param {number} dockedAction the docked action state
 * @returns {void}
 */
function arriveAtShipyard(state, walker, sailAction, dockedAction) {
  walker.waitTicks = 0;
  const shipyardId = walker.entertainmentBuildingId;
  if (dockOrderRank(state, shipyardId) >= 1 && shipFindBestDock(state, walker) !== shipyardId) {
    assignDock(state, walker, sailAction);
    return;
  }
  enqueueShip(state, walker, shipyardId);
  walker.actionState = dockedAction;
}

/**
 * Claims the wharf of a warship after its wait and sails it to the water tile beside the wharf (native
 * WarshipWaitAtWharfLive). The route is dropped so that the ship routes to the new destination.
 * @param {Object} state city state
 * @param {Object} walker the ship, updated in place
 * @param {number} [action] action state of the ship on its way: the warship's sailing, or the transport ship's moving
 * @returns {boolean} false while the ship keeps waiting
 */
function waitAtWharf(state, walker, action = WarshipAction.sailing) {
  walker.waitTicks = (walker.waitTicks ?? 0) + 1;
  if (walker.waitTicks < WHARF_WAIT_TICKS) return false;
  walker.waitTicks = 0;
  const wharf = state.buildings[walker.buildingId];
  if (!walker.buildingId || !wharf) return false;
  wharf.boatWalkerId = walker.id;
  const tile = waterTileNextTo(state.grids, wharf.x, wharf.y, wharf.size);
  walker.actionState = action;
  walker.sourceX = walker.x;
  walker.sourceY = walker.y;
  if (tile) {
    walker.destinationX = tile.x;
    walker.destinationY = tile.y;
  }
  detachShipRoute(walker);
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
  walker.attackImageOffset = ((walker.attackImageOffset ?? 0) + 1) & BYTE_MASK;
  if (walker.attackImageOffset > MISSILE_IMAGE_LIMIT) walker.attackImageOffset = 0;
}

/**
 * Runs the volley timer of a warship and fires at the nearest enemy in range (native WarshipFireAtEnemyLive): the timer
 * waits for the fire delay, then a found enemy starts a volley whose first tick launches a javelin.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {void}
 */
function fireAtEnemy(state, walker) {
  const properties = state.walkerTypes?.[walker.type] ?? {};
  walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & BYTE_MASK;
  if (walker.attackTimer > (properties.missileDelay ?? 0)) {
    walker.attackTimer = 0;
    const enemy = findWarshipEnemy(state, walker, properties.missileRange ?? 0);
    walker.combatDelay = enemy ? 1 : 0;
    if (enemy) createProjectile(state, walker.id, walker.x, walker.y, enemy.x, enemy.y, ProjectileType.javelin);
  }
  if (!walker.combatDelay) return;
  walker.combatDelay = (walker.combatDelay + 1) & BYTE_MASK;
  if (walker.combatDelay > VOLLEY_TICKS) walker.combatDelay = 0;
}

/**
 * The enemy warship a waiting ship turns to. Without one in range the native code reads the unused walker record zero, so the
 * ship turns towards the map corner at (0, 0).
 * @param {Object} state city state with walkers
 * @param {Object} walker the waiting ship
 * @returns {{x: number, y: number}} tile to face
 */
function facedEnemy(state, walker) {
  return state.walkers[findNearestEnemyWarship(state, walker, FACE_ENEMY_RANGE)] ?? { x: 0, y: 0 };
}

/**
 * Turns a warship towards the nearest enemy warship nearer than five tiles every twenty ticks, unless it rests (native
 * WarshipFaceEnemyLive with the nearest enemy warship search and the soldier direction). Without an enemy the facing
 * follows the map's first walker, as the native does.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {void}
 */
function faceEnemy(state, walker) {
  walker.waitTicks = (walker.waitTicks ?? 0) + 1;
  if (walker.waitTicks < FACE_TICKS) return;
  walker.waitTicks = 0;
  if (walker.movementPhase === DOCKED_MOVEMENT_PHASE) return;
  const target = facedEnemy(state, walker);
  walker.previousDirection = unitTargetDirection(walker.x, walker.y, target.x, target.y).direction;
}

/**
 * Sails a warship to its destination (native WarshipSailToDestination). On arrival a ship that lies at its berth starts
 * to patrol from that tile; a blocked or lost route is dropped.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {boolean} true while the ship is moving
 */
function sailToDestination(state, walker) {
  if (walker.x === walker.destinationX && walker.y === walker.destinationY) {
    walker.direction = WalkerDirection.arrived;
  } else {
    moveShip(state, walker, false);
  }
  if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
    detachShipRoute(walker);
    return true;
  }
  if (walker.direction !== WalkerDirection.arrived) return true;
  if (walker.actionState !== WarshipAction.holdingPosition && walker.actionState !== WarshipAction.hunting &&
      walker.actionState !== WarshipAction.returningToDock && shipIsDocked(state, walker)) {
    walker.actionState = WarshipAction.patrolling;
    walker.shipOrder = PatrolOrder.patrol;
    walker.savedSourceX = walker.x;
    walker.savedSourceY = walker.y;
  }
  return false;
}

/**
 * Finds the first ship on a tile that a warship may ram (native WarshipFindTargetAt): enemy and Egyptian transports and
 * warships, except the searching ship itself.
 * @param {Object} state city state with walkers and the walker tile chain
 * @param {number} gridOffset grid index of the tile
 * @param {number} excludedId walker id to skip
 * @returns {number} the walker id of the ship, or 0 when the tile holds none
 */
function findRamTargetAt(state, gridOffset, excludedId) {
  const chain = ensureTileChain(state);
  if (!chain || gridOffset < 0 || gridOffset >= chain.gridHeads.length) return 0;
  let id = chain.gridHeads[gridOffset];
  while (id !== 0) {
    const other = state.walkers[id];
    if (!other) return 0;
    if (id !== excludedId && RAM_TARGET_TYPES.includes(other.type)) return id;
    id = other.nextWalkerIdOnSameTile ?? 0;
  }
  return 0;
}

/**
 * Finds the ship that a warship rams (native WarshipFindRamTarget): a target on its own tile, else on the tile ahead.
 * A ship without a facing (direction above the last one) rams nothing.
 * @param {Object} state city state with walkers and the walker tile chain
 * @param {Object} walker the warship
 * @returns {number} the target walker id, or 0 when none
 */
function findRamTarget(state, walker) {
  const direction = walker.direction & BYTE_MASK;
  if (direction > LAST_DIRECTION) return 0;
  const offset = (state.gridStart ?? 0) + gridIndex(walker.x, walker.y);
  const here = findRamTargetAt(state, offset, walker.id);
  return here !== 0 ? here : findRamTargetAt(state, offset + RAM_TILE_AHEAD[direction], walker.id);
}

/**
 * Keeps a direction inside the eight facings (native ClampDirection).
 * @param {number} direction direction value
 * @returns {number} the direction from 0 to 7
 */
function clampDirection(direction) {
  if (direction >= LAST_DIRECTION) return LAST_DIRECTION;
  return direction < 0 ? 0 : direction;
}

/**
 * Rams a ship (native RamTarget): the damage is the attack of the ship (the bonus attack until the fast run limit) less
 * the reduction, divided by the divisor of the two facings; the target loses the hit points, both ships turn by the
 * random one step in opposite ways, the ram rests and the ship hunts again (action 10, the invaders' attack action).
 * @param {Object} state city state with walkers, walkerTypes, rng and the optional shipHooks (sound, dust)
 * @param {Object} walker the ramming warship, updated in place
 * @param {Object} target the rammed ship, updated in place
 * @param {number} reduction damage taken off the ram
 * @returns {void}
 */
export function ramTarget(state, walker, target, reduction) {
  const facing = (target.direction & BYTE_MASK) >= DIRECTION_COUNT ? target.previousDirection : target.direction;
  const divisor = RAM_DIVISORS[facing * DIRECTION_COUNT + walker.direction];
  const model = state.walkerTypes?.[walker.type] ?? {};
  const attack = walker.combatAttack ?? model.attack ?? 0;
  const bonus = walker.combatAttackBonus ?? adjustByPercentage(model.attack ?? 0, ATTACK_BONUS_PERCENT);
  const base = (walker.marchTilesMoved ?? 0) >= (model.fastRunTileLimit ?? 0) ? attack : bonus;
  target.hitPoints -= Math.trunc((base - reduction) / divisor);
  if (divisor >= 1 && divisor <= RAM_DIVISOR_MAXIMUM) state.shipHooks?.sound?.(state, RAM_SOUND_BASE + divisor);
  detachShipRoute(walker);
  const turn = (state.rng.values.random1_7Bit & 2) - 1;
  walker.direction = clampDirection(walker.direction + turn);
  target.direction = clampDirection(target.direction - turn);
  walker.ramCooldownTicks = RAM_COOLDOWN_TICKS;
  /* Native RamTarget stores action 10 for every rammer: hunting for a player warship, attacking for an invader. */
  walker.actionState = WarshipAction.hunting;
  walker.targetWalkerId = 0;
  state.shipHooks?.dust?.(state, target.x, target.y);
}

/**
 * Moves a warship to attack at the timed boat cadence and rams (native WarshipMoveToAttack): the ram rests for its
 * cooldown, else a ship on the tile or ahead is rammed. A route that is blocked or lost is dropped.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @param {boolean} [moving=true] the moving flag before the step
 * @returns {boolean} true while the ship is moving
 */
function moveToAttack(state, walker, moving = true) {
  moveShip(state, walker, true);
  if (walker.ramCooldownTicks) {
    walker.ramCooldownTicks = Math.min(Math.max(walker.ramCooldownTicks - 1, 0), RAM_COOLDOWN_TICKS);
  } else {
    const targetId = findRamTarget(state, walker);
    if (targetId !== 0) ramTarget(state, walker, state.walkers[targetId], 0);
  }
  if (walker.direction === WalkerDirection.arrived) return false;
  if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) detachShipRoute(walker);
  return moving;
}

/**
 * Finds the closest ship that a warship flees from (native ShipFindClosest without the any flag): the tiles of a square of
 * the given size around the ship are searched for rammable enemy ships and the smallest squared distance wins.
 * @param {Object} state city state with walkers and the walker tile chain
 * @param {Object} walker the fleeing warship
 * @param {number} size side of the searched square in tiles
 * @returns {Object|null} the closest ship's walker record, or null
 */
function findClosestShip(state, walker, size) {
  let best = null;
  let bestDistance = 500000;
  let row = (state.gridStart ?? 0) + gridIndex(walker.x, walker.y) - Math.trunc(size / 2) * (SHIP_GRID_STRIDE + 1);
  for (let dy = size; dy > 0; dy -= 1, row += SHIP_GRID_STRIDE) {
    for (let dx = 0; dx < size; dx += 1) {
      const id = findRamTargetAt(state, row + dx, walker.id);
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
 * Picks the escape point away from the closest ship and sends the warship there (native Escape).
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {boolean} true when an enemy ship was near and a destination was set
 */
function escapeFromShip(state, walker) {
  const enemy = findClosestShip(state, walker, EVADE_RANGE);
  if (!enemy) return false;
  const direction = generalDirection(enemy.x, enemy.y, walker.x, walker.y);
  const point = pickEscapePoint(state, walker, ESCAPE_OFFSETS[direction > 6 ? LAST_DIRECTION : direction]);
  walker.destinationX = point.x << 16 >> 16;
  walker.destinationY = point.y << 16 >> 16;
  detachShipRoute(walker);
  return true;
}

/**
 * Runs the evade state of a warship (native WarshipEvade): a sailing ship steps on and waits at its escape point; a
 * waiting ship counts its ticks and then flees from the closest ship.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @param {boolean} [moving=true] the moving flag before the tick
 * @returns {boolean} true while the ship is moving
 */
function evadeWarship(state, walker, moving = true) {
  if (walker.shipOrder === PatrolOrder.sailing) {
    const stillMoving = sailToDestination(state, walker);
    if (walker.direction === WalkerDirection.arrived) {
      walker.shipOrder = PatrolOrder.seek;
      return false;
    }
    return stillMoving;
  }
  if (walker.shipOrder !== PatrolOrder.seek) return moving;
  walker.waitTicks = ((walker.waitTicks ?? 0) + 1) << 16 >> 16;
  if (walker.waitTicks < EVADE_TICKS) return false;
  walker.waitTicks = 0;
  if (escapeFromShip(state, walker)) walker.shipOrder = PatrolOrder.sailing;
  return false;
}

/**
 * Runs the attacking-ship state of a warship (native WarshipAttackShip): a lost or sunk target is searched again; a
 * ship that follows its target fires javelins in range, rams it and checks the target every ten ticks; a waiting ship
 * with a target follows it, and one without returns to the state it had before.
 * @param {Object} state city state with walkers and walkerTypes
 * @param {Object} walker the warship, updated in place
 * @param {boolean} [moving=true] the moving flag before the tick
 * @returns {boolean} true while the ship is moving
 */
function attackShip(state, walker, moving = true) {
  let targetId = walker.targetWalkerId ?? 0;
  const noWalker = { x: 0, y: 0, state: 0, actionState: 0 };
  const walkerAt = (id) => state.walkers[id] ?? noWalker;
  if (targetId === 0 || walkerAt(targetId).state !== WalkerState.Alive || walkerAt(targetId).actionState === WarshipAction.dying) {
    targetId = findWarshipEnemy(state, walker, SHIP_GRID_STRIDE)?.id ?? 0;
    walker.targetWalkerId = targetId;
    walker.shipOrder = PatrolOrder.seek;
  }
  const target = walkerAt(targetId);
  if (walker.shipOrder === PatrolOrder.attack) {
    const properties = state.walkerTypes?.[walker.type] ?? {};
    const dx = Math.abs(walker.x - target.x);
    const dy = Math.abs(walker.y - target.y);
    walker.attackImageOffset = 0;
    if (Math.max(dx, dy) < (properties.missileRange ?? 0)) {
      walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & BYTE_MASK;
      if (walker.attackTimer > (properties.missileDelay ?? 0)) {
        walker.attackTimer = 0;
        if (targetId !== 0) walker.attackImageOffset = 1;
      }
    }
    fireAndAdvance(state, walker, target);
    const stillMoving = moveToAttack(state, walker, moving);
    if (walker.direction !== WalkerDirection.arrived) {
      walker.waitTicks = (walker.waitTicks ?? 0) + 1;
      if (walker.waitTicks <= TARGET_RECHECK_TICKS) return stillMoving;
      walker.waitTicks = 0;
      if (walker.destinationX === target.x || walker.destinationY === target.y) return stillMoving;
    }
    walker.shipOrder = PatrolOrder.seek;
    detachShipRoute(walker);
    return stillMoving;
  }
  if (walker.shipOrder !== PatrolOrder.seek) return moving;
  if (targetId !== 0) {
    walker.shipOrder = PatrolOrder.attack;
    walker.direction = walker.previousDirection;
    walker.destinationX = target.x;
    walker.destinationY = target.y;
    walker.targetWalkerId = targetId;
    detachShipRoute(walker);
    return moving;
  }
  walker.actionState = walker.actionStateBeforeWait;
  walker.destinationX = walker.x;
  walker.destinationY = walker.y;
  walker.savedSourceX = walker.x;
  walker.savedSourceY = walker.y;
  if (walker.actionState === WarshipAction.patrolling) walker.shipOrder = PatrolOrder.patrol;
  else if (walker.actionState === WarshipAction.hunting) walker.shipOrder = PatrolOrder.seek;
  walker.targetWalkerId = 0;
  detachShipRoute(walker);
  return moving;
}

/**
 * Returns the target walker of a patrol order: the walker with the target id, or the ship itself when it has none.
 * @param {Object} state city state with walkers
 * @param {Object} walker the warship
 * @returns {Object} the target walker record
 */
function targetOf(state, walker) {
  return state.walkers[walker.targetWalkerId ?? 0] ?? walker;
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
  detachShipRoute(walker);
}

/**
 * Patrols or hunts for a warship (native WarshipPatrolLive): the attack mode fires at its target while it closes in, the
 * intercept mode strikes and returns to the patrol point, and the patrol mode picks up enemies near the patrol point.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {boolean} true while the ship is moving
 */
function patrolWarship(state, walker) {
  const properties = state.walkerTypes?.[walker.type] ?? {};
  const missileRange = properties.missileRange ?? 0;
  const missileDelay = properties.missileDelay ?? 0;
  switch (walker.shipOrder) {
    case PatrolOrder.attack: {
      if (walker.actionState !== WarshipAction.hunting) walker.shipOrder = PatrolOrder.patrol;
      const target = targetOf(state, walker);
      let shoot = 0;
      if (chebyshev(walker.x, walker.y, target.x, target.y) < missileRange) {
        walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & BYTE_MASK;
        if (walker.attackTimer > missileDelay) {
          walker.attackTimer = 0;
          shoot = (walker.targetWalkerId ?? 0) !== 0 ? 1 : 0;
        }
      }
      walker.attackImageOffset = shoot;
      fireAndAdvance(state, walker, target);
      const moving = moveToAttack(state, walker);
      if (walker.direction === WalkerDirection.arrived) {
        walker.shipOrder = PatrolOrder.seek;
        detachShipRoute(walker);
      }
      return moving;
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
        detachShipRoute(walker);
        return true;
      }
      break;
    }
    case PatrolOrder.intercept: {
      if (walker.actionState !== WarshipAction.patrolling) walker.shipOrder = PatrolOrder.seek;
      if (chebyshev(walker.x, walker.y, walker.savedSourceX, walker.savedSourceY) < PATROL_RADIUS) {
        const target = targetOf(state, walker);
        let moving = true;
        if (chebyshev(walker.x, walker.y, target.x, target.y) < missileRange) {
          walker.attackTimer = ((walker.attackTimer ?? 0) + 1) & BYTE_MASK;
          if (walker.attackTimer > missileDelay) {
            walker.attackTimer = 0;
            walker.attackImageOffset = (walker.targetWalkerId ?? 0) !== 0 ? 1 : 0;
          }
          fireAndAdvance(state, walker, target);
          moving = moveToAttack(state, walker);
          if (walker.direction !== WalkerDirection.arrived) return moving;
        }
        resumePatrol(walker);
        return moving;
      }
      resumePatrol(walker);
      return true;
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
        detachShipRoute(walker);
        return true;
      }
      break;
    }
    default:
      return true;
  }
  moveShip(state, walker, false);
  return walker.direction !== WalkerDirection.arrived;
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
  } else if (moving && walker.movementPhase !== DOCKED_MOVEMENT_PHASE) {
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
  if (walker.requestEventId >= 0) {
    if (walker.actionState === WarshipAction.left) {
      walker.isGhost = 1;
      return;
    }
    if (walker.actionState !== WarshipAction.leaving) {
      detachShipRoute(walker);
      walker.roamLength = 0;
      walker.progressOnTile = 0;
      walker.actionState = WarshipAction.leaving;
    }
  }
  if (state.city) state.city.soldiers = (state.city.soldiers ?? 0) + 1;
  if (walker.buildingId) markBerth(state, walker);
  walker.isBoat = 1;
  walker.isGhost = 0;
  walker.cartImageId = 0;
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
      moving = moveToAttack(state, walker, moving);
      break;
    case WarshipAction.attackingShip:
      moving = attackShip(state, walker, moving);
      break;
    case WarshipAction.hunting:
    case WarshipAction.patrolling:
      moving = patrolWarship(state, walker);
      break;
    case WarshipAction.sailing:
      moving = sailToDestination(state, walker);
      fireAtEnemy(state, walker);
      break;
    case WarshipAction.evading:
      moving = evadeWarship(state, walker, moving);
      fireAtEnemy(state, walker);
      break;
    case WarshipAction.holdingPosition:
      moving = sailToDestination(state, walker);
      fireAtEnemy(state, walker);
      faceEnemy(state, walker);
      break;
    case WarshipAction.returningToDock:
      moving = returnToDock(state, walker);
      break;
    case WarshipAction.docked:
      moving = false;
      break;
    case WarshipAction.leaving:
      leaveMap(state, walker);
      break;
    case WarshipAction.left:
      walker.isGhost = 1;
      break;
    case WarshipAction.returning:
      walker.isGhost = 0;
      walker.waitTicks = 0;
      if (moveAtTypeSpeed(state, walker) !== WalkerDirection.arrived) break;
      if (moveAtTypeSpeed(state, walker) === WalkerDirection.arrived) walker.actionState = WarshipAction.waitingAtWharf;
      else routeEnd(walker);
      break;
    default:
      sinkShip(walker);
      break;
  }
  shipImage(state, walker, moving);
}

/**
 * Drops the route of a ship that is blocked, or sinks it when its route is lost (native WarshipRouteEnd).
 * @param {Object} walker the ship, updated in place
 * @returns {void}
 */
function routeEnd(walker) {
  if (walker.direction === WalkerDirection.reroute) detachShipRoute(walker);
  else if (walker.direction === WalkerDirection.lost) sinkShip(walker);
}

/**
 * Sails a warship back to its shipyard (native WarshipReturnToDockLive). On arrival it joins the shipyard queue or is sent
 * to a better shipyard; a blocked route is dropped and a lost route turns the ship into a corpse.
 * @param {Object} state city state
 * @param {Object} walker the warship, updated in place
 * @returns {boolean} true while the ship is moving
 */
function returnToDock(state, walker) {
  moveShip(state, walker, false);
  if (walker.direction === WalkerDirection.arrived) {
    arriveAtShipyard(state, walker, WarshipAction.returningToDock, WarshipAction.docked);
    return false;
  }
  if (walker.direction === WalkerDirection.reroute) detachShipRoute(walker);
  else if (walker.direction === WalkerDirection.lost) walker.actionState = WarshipAction.dying;
  return true;
}

/**
 * Sails a leaving warship to the map exit and turns it into a ghost there (native WarshipActionLeaving). A map without an
 * exit point leaves the ship where it is.
 * @param {Object} state city state with the ship exit
 * @param {Object} walker the ship, updated in place
 * @returns {void}
 */
function leaveMap(state, walker) {
  const exit = shipExitPoint(state);
  if (exit) {
    walker.destinationX = exit.x;
    walker.destinationY = exit.y;
  }
  if (moveAtTypeSpeed(state, walker) === WalkerDirection.arrived) {
    walker.actionState = WarshipAction.left;
    detachShipRoute(walker);
  } else {
    routeEnd(walker);
  }
}

/**
 * Sends a transport ship out of the map, or sinks it when its route is lost (native ShipToExit).
 * @param {Object} state city state with the ship exit
 * @param {Object} walker the transport ship, updated in place
 * @returns {void}
 */
function shipToExit(state, walker) {
  const exit = shipExitPoint(state);
  if (exit) {
    walker.destinationX = exit.x;
    walker.destinationY = exit.y;
  }
  const direction = moveAtTypeSpeed(state, walker);
  if (direction === WalkerDirection.arrived) {
    walker.actionState = TransportShipAction.left;
    detachShipRoute(walker);
  } else if (direction === WalkerDirection.reroute) {
    detachShipRoute(walker);
  } else if (direction === WalkerDirection.lost) {
    walker.actionState = TransportShipAction.dying;
  }
}

/**
 * Sets the image of a transport ship from its facing and sprite groups (native ShipImage), with the swept groups when a
 * sweep has passed the ship.
 * @param {Object} state city state with imageGroupBases, orientation and shipHooks
 * @param {Object} walker the transport ship, updated in place
 * @param {boolean} moving true when the ship moved this tick
 * @returns {void}
 */
function transportImage(state, walker, moving) {
  const groups = state.imageGroupBases ?? {};
  const swept = shipSwept(state, walker);
  let direction = walker.direction >= DIRECTION_COUNT ? walker.previousDirection : walker.direction;
  direction -= state.orientation ?? 0;
  if (direction < 0) direction += DIRECTION_COUNT;
  if (walker.actionState === TransportShipAction.dying) {
    if (walker.waitTicks < SINK_FRAMES) {
      const sink = swept ? ShipImageGroup.transportSinkSwept : ShipImageGroup.transportSink;
      walker.imageId = groups[sink] + Math.trunc(walker.waitTicks / ANIMATION_STEPS) + Math.trunc(direction / DIRECTION_COUNT);
    } else {
      walker.imageId = groups[ShipImageGroup.sinkingShip] + Math.min(walker.waitTicks - SINK_FRAMES, WRECK_FRAMES);
    }
  } else if (moving) {
    const sail = swept ? ShipImageGroup.transportSailSwept : ShipImageGroup.transportSail;
    walker.imageId = groups[sail] + Math.trunc(walker.animationFrame / ANIMATION_STEPS) * DIRECTION_COUNT + direction;
  } else {
    const idle = swept ? ShipImageGroup.transportIdleSwept : ShipImageGroup.transportIdle;
    walker.imageId = groups[idle] + direction;
  }
  if (state.selectedTransport === walker.id && state.selectedTransportActive) {
    walker.cartImageId = groups[ShipImageGroup.shipMarker] + Math.trunc((walker.animationFrame * DIRECTION_COUNT) / SHIP_FRAMES);
  }
}

/**
 * Turns a docked transport ship towards the nearest enemy every twenty ticks (native TransportDocked, TransportFaceEnemyWait).
 * The search is the nearest enemy warship nearer than five tiles (findNearestEnemyWarship); without an enemy the facing
 * follows the map's first walker, as the native does. The facing uses the soldier direction (UnitTargetDirection), not
 * the warship one.
 * @param {Object} state city state
 * @param {Object} walker the docked transport ship, updated in place
 * @returns {void}
 */
function transportDocked(state, walker) {
  walker.waitTicks = (walker.waitTicks ?? 0) + 1;
  if (walker.waitTicks < TRANSPORT_FACE_TICKS) return;
  walker.waitTicks = 0;
  const target = facedEnemy(state, walker);
  walker.previousDirection = unitTargetDirection(walker.x, walker.y, target.x, target.y).direction;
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
  floodMoveWalkerToDryTile(state, walker.id);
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
      drownLegion(state, walker);
      moving = false;
      break;
    case TransportShipAction.waitingAtBuilding:
      /* The shared boat wait (FishingWaitAtBuilding) keeps the sailing picture and restarts it when the ship leaves. */
      waitAtWharf(state, walker, TransportShipAction.moving);
      if (walker.waitTicks === 0) walker.animationFrame = 0;
      break;
    case TransportShipAction.moving:
      moving = boatMoveToDock(state, walker, moving);
      break;
    case TransportShipAction.holdingPosition:
      moving = boatMoveToDock(state, walker, moving);
      transportDocked(state, walker);
      break;
    case TransportShipAction.evading:
      moving = boatEvade(state, walker, moving);
      break;
    case TransportShipAction.sailingToDock:
      if (landingSail(state, walker)) moving = false;
      break;
    case TransportShipAction.sailingToLegion:
      if (sailToLegion(state, walker)) moving = false;
      break;
    case TransportShipAction.sailingToLanding:
      if (sailToLanding(state, walker)) moving = false;
      break;
    case TransportShipAction.landing:
    case TransportShipAction.relanding:
      walker.waitTicks = 0;
      if (sailToLanding(state, walker)) moving = false;
      break;
    case TransportShipAction.docked:
      moving = false;
      break;
    case TransportShipAction.leaving:
      shipToExit(state, walker);
      moving = true;
      break;
    case TransportShipAction.left:
      walker.isGhost = 1;
      break;
    default:
      walker.actionState = TransportShipAction.dying;
      break;
  }
  transportImage(state, walker, moving);
}

/**
 * Sails a transport ship at its type speed to its shipyard (native TransportSailToDock). On arrival it joins the shipyard
 * queue or is sent to a better shipyard; a blocked or lost route is dropped.
 * @param {Object} state city state
 * @param {Object} walker the transport ship, updated in place
 * @returns {boolean} true when the ship arrived
 */
function landingSail(state, walker) {
  const direction = moveAtTypeSpeed(state, walker);
  if (direction === WalkerDirection.arrived) {
    arriveAtShipyard(state, walker, TransportShipAction.sailingToDock, TransportShipAction.docked);
    return true;
  }
  if (direction === WalkerDirection.reroute || direction === WalkerDirection.lost) detachShipRoute(walker);
  return false;
}

/**
 * Sails a transport ship to its legion and boards the legion once it is ready (native TransportSailToLegion). A legion
 * that is ready at the ship takes the ship; a ship whose legion is taken by another ship sails on as sailingToLegion.
 * @param {Object} state city state with formations and walkers
 * @param {Object} walker the transport ship, updated in place
 * @returns {boolean} true when the ship stops (arrived), false while it sails
 */
function sailToLegion(state, walker) {
  const direction = moveAtTypeSpeed(state, walker);
  if (direction === WalkerDirection.arrived) {
    const formationId = legionReady(state, walker);
    if (formationId !== 0 && formationId === walker.shipFormationId) {
      const legion = state.formations[formationId];
      if (legion.shipWalkerId === 0) {
        walker.hasLegionAboard = 1;
        legion.orderX = walker.x;
        legion.orderY = walker.y;
        boardLegion(state, formationId);
        walker.actionState = TransportShipAction.moving;
        legion.shipWalkerId = walker.id;
        walker.waitTicks = 0;
        return true;
      }
      walker.actionState = TransportShipAction.sailingToLegion;
      walker.shipFormationId = 0;
    }
    walker.waitTicks = 0;
    return true;
  }
  if (direction === WalkerDirection.reroute) {
    detachShipRoute(walker);
  } else if (direction === WalkerDirection.lost) {
    detachShipRoute(walker);
    walker.actionState = TransportShipAction.evading;
  }
  return false;
}

/**
 * Sails a transport ship with a legion aboard to its landing point and lands the legion there (native
 * TransportSailToLanding). The landing tile is the farthest land on the line from the landing order to the ship, then
 * the nearest free land tile; both come from the optional shipHooks landFarthestOnLine(state, fromX, fromY, toX, toY)
 * and nearestFreeLand(state, x, y), each returning {x, y}. Without the hooks the ship waits at the landing order.
 * @param {Object} state city state with formations, walkers and shipHooks
 * @param {Object} walker the transport ship, updated in place
 * @returns {boolean} true when the ship stops (arrived), false while it sails
 */
function sailToLanding(state, walker) {
  const direction = moveAtTypeSpeed(state, walker);
  if (direction === WalkerDirection.arrived) {
    const hooks = state.shipHooks ?? {};
    if (walker.shipLandingX === 0 && walker.shipLandingY === 0) return true;
    if (!hooks.landFarthestOnLine || !hooks.nearestFreeLand) return true;
    const formationId = walker.shipFormationId;
    const far = hooks.landFarthestOnLine(state, walker.shipLandingX, walker.shipLandingY, walker.x, walker.y);
    const point = hooks.nearestFreeLand(state, far.x, far.y);
    const legion = state.formations[formationId];
    legion.orderX = point.x;
    legion.orderY = point.y;
    legion.x = point.x;
    legion.y = point.y;
    legion.shipWalkerId = 0;
    landLegion(state, formationId, point.x, point.y);
    walker.hasLegionAboard = 0;
    walker.shipFormationId = 0;
    hooks.legionMoveTo?.(state, walker.shipLandingX, walker.shipLandingY, formationId, 0);
    walker.actionState = TransportShipAction.moving;
    walker.shipLandingX = 0;
    walker.shipLandingY = 0;
    return true;
  }
  if (direction === WalkerDirection.reroute) {
    detachShipRoute(walker);
  } else if (direction === WalkerDirection.lost) {
    detachShipRoute(walker);
    walker.actionState = TransportShipAction.evading;
  }
  return false;
}

/**
 * Finds the laborer at the head of a follower chain (native WalkerFindLaborerInChain): up to eight links up the
 * leading walkers are searched.
 * @param {Object} state city state with walkers
 * @param {number} walkerId the follower
 * @returns {number} the laborer's walker id, or 0 when the chain holds none
 */
function trainLeader(state, walkerId) {
  let linked = state.walkers[walkerId].leadingWalkerId ?? 0;
  for (let links = 0; links < CHAIN_LINKS; links += 1) {
    if (state.walkers[linked]?.type === FollowerType.laborer) return linked;
    linked = state.walkers[linked]?.leadingWalkerId ?? 0;
  }
  return 0;
}

/**
 * Finds the bazaar buyer that a delivery boy follows (native DeliveryBoyFindBuyer): up to eight links up the chain.
 * @param {Object} state city state with walkers
 * @param {number} walkerId the delivery boy
 * @returns {number} the buyer's walker id, or 0
 */
function boyBuyer(state, walkerId) {
  let current = state.walkers[walkerId].leadingWalkerId ?? 0;
  for (let depth = 0; depth < CHAIN_LINKS; depth += 1) {
    if (state.walkers[current]?.type === FollowerType.bazaarBuyer) return current;
    current = state.walkers[current]?.leadingWalkerId ?? 0;
  }
  return 0;
}

/**
 * Finds the caravan leader of a donkey (native CaravanLeaderOfDonkey): the caravan ahead, or the leader of the donkey
 * ahead.
 * @param {Object} state city state with walkers
 * @param {number} walkerId the donkey
 * @returns {number} the leader's walker id, or 0
 */
export function donkeyLeader(state, walkerId) {
  const leaderId = state.walkers[walkerId].leadingWalkerId ?? 0;
  const leader = state.walkers[leaderId];
  if (leader?.type === FollowerType.tradeCaravan) return leaderId;
  if (leader?.type === FollowerType.caravanDonkey) return leader.leadingWalkerId ?? 0;
  return 0;
}

/**
 * Puts a walker on a tile as the native unload does (native Position): the previous and current tile, the grid index and
 * the cross-country position.
 * @param {Object} state city state with gridStart
 * @param {Object} walker walker record, updated in place
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {void}
 */
function positionOnTile(state, walker, x, y) {
  walker.x = x;
  walker.y = y;
  walker.previousX = x;
  walker.previousY = y;
  walker.gridOffset = (state.gridStart ?? 0) + gridIndex(x, y);
  walker.crossCountryX = x * TILE_SUBDIVISION;
  walker.crossCountryY = y * TILE_SUBDIVISION;
}

/**
 * Moves the followers of an unloaded passenger to its tile (native TransportUnloadLive loop): caravan donkeys, delivery
 * boys and sleds whose leader is the passenger stand on the passenger's tile and join it.
 * @param {Object} state city state with walkers and the walker tile chain
 * @param {Object} passenger the unloaded passenger
 * @returns {void}
 */
function moveFollowers(state, passenger) {
  const chain = ensureTileChain(state);
  for (let id = 1; id < FOLLOWER_SLOTS && id < state.walkers.length; id += 1) {
    const follower = state.walkers[id];
    if (!follower) continue;
    let leader;
    switch (follower.type) {
      case FollowerType.caravanDonkey: leader = donkeyLeader(state, id); break;
      case FollowerType.deliveryBoy: leader = boyBuyer(state, id); break;
      case FollowerType.sled: case FollowerType.sledPuller: leader = trainLeader(state, id); break;
      default: continue;
    }
    if (leader !== passenger.id) continue;
    positionOnTile(state, follower, passenger.x, passenger.y);
    passenger.progressOnTile = TILE_SUBDIVISION;
    follower.id ??= id;
    if (chain) attachToTile(chain, follower);
  }
}

/**
 * Unloads the passengers of a transport ship onto the road beside a building (native TransportUnloadLive). Each passenger
 * in the ship's group takes the road access tile, resumes its action before the wait, joins the tile list and brings its
 * followers (moveFollowers); the group's slots are cleared to -1 as the native does.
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
    list[i] = -1;
    const passenger = state.walkers[id];
    if (!id || id < 0 || !passenger || passenger.state !== WalkerState.Alive || passenger.actionState !== ONBOARD_ACTION) continue;
    if (access) positionOnTile(state, passenger, access.x, access.y);
    passenger.actionState = passenger.actionStateBeforeWait;
    passenger.progressOnTile = TILE_SUBDIVISION;
    passenger.id ??= id;
    const chain = ensureTileChain(state);
    if (chain) attachToTile(chain, passenger);
    moveFollowers(state, passenger);
  }
}

registerWalkerUpdate(WARSHIP_TYPE, updateWarship);
registerWalkerUpdate(TRANSPORT_SHIP_TYPE, updateTransportShip);

/** Ship order codes of the boat dock states (native shipOrder: 9 sails to the dock, 16 waits for the evade). */
export const BoatOrder = Object.freeze({ sailToDock: 9, evadeWait: 16 });
/** Ticks a boat waits at its berth before it looks for an enemy to evade (native BoatEvade wait limit). */
const EVADE_WAIT_TICKS = 75;
/** Range of the enemy search of an evading boat (native findClosest range). */
const EVADE_SEARCH_RANGE = 18;
/** Escape offsets by the direction of the enemy: dx0, dy0, dx1, dy1, dx2, dy2 (native escape table of BoatEvade). */
const ESCAPE_OFFSETS = Object.freeze([
  Object.freeze([0, -10, 10, -10, -10, -10]),
  Object.freeze([0, -10, 10, -10, 10, 0]),
  Object.freeze([10, -10, 10, 0, 10, 10]),
  Object.freeze([10, 0, 10, 10, 0, 10]),
  Object.freeze([10, 10, 0, 10, -10, 10]),
  Object.freeze([0, 10, -10, 0, -10, 10]),
  Object.freeze([-10, 0, -10, 10, -10, -10]),
  Object.freeze([-10, 0, -10, -10, 0, -10]),
]);

/**
 * Chooses the escape point of a boat (native EnemyShipPickEscapePoint): the farthest water on the first and the second
 * escape line (the second wins ties), the third line moves the point only when it ties the best, and the nearest free
 * water tile is taken at the end.
 * @param {Object} state city state with grids and walkers
 * @param {Object} walker the boat (x, y)
 * @param {number[]} offsets the six escape offsets dx0, dy0, dx1, dy1, dx2, dy2 (ESCAPE_OFFSETS)
 * @returns {{x: number, y: number}} the escape tile
 */
export function pickEscapePoint(state, walker, offsets) {
  const [dx0, dy0, dx1, dy1, dx2, dy2] = offsets;
  const first = waterFarthestOnLine(state, walker.x, walker.y, walker.x + dx0, walker.y + dy0);
  let x = first.x;
  let y = first.y;
  let best = first.distance;
  const second = waterFarthestOnLine(state, walker.x, walker.y, walker.x + dx1, walker.y + dy1);
  if (second.distance >= best) {
    x = second.x;
    y = second.y;
    best = second.distance;
  }
  const third = waterFarthestOnLine(state, walker.x, walker.y, walker.x + dx2, walker.y + dy2);
  if (third.distance >= best) {
    x = third.x;
    y = third.y;
  }
  return waterFindFreeTile(state, x, y);
}

/**
 * Sails a boat to its dock and tells whether it is still moving (native BoatMoveToDock). On arrival a boat that is neither
 * holding its position nor sailing to a dock, and that lies at its berth, starts to evade. The dock records the boat when
 * the boat stands on the water tile beside the dock.
 * @param {Object} state city state with buildings, walkers, grids and walkerTypes
 * @param {Object} walker the boat (buildingId is its dock)
 * @param {boolean} moving whether the boat was moving
 * @returns {boolean} the moving flag after the step
 */
export function boatMoveToDock(state, walker, moving) {
  const buildingId = walker.buildingId;
  let stillMoving = moving;
  if (walker.x === walker.destinationX && walker.y === walker.destinationY) {
    walker.direction = WalkerDirection.arrived;
  } else {
    moveAtTypeSpeed(state, walker);
  }
  if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
    detachShipRoute(walker);
  } else if (walker.direction === WalkerDirection.arrived) {
    stillMoving = false;
    if (walker.actionState !== TransportShipAction.holdingPosition
      && walker.actionState !== TransportShipAction.sailingToDock && shipIsDocked(state, walker)) {
      walker.actionState = TransportShipAction.evading;
      walker.shipOrder = BoatOrder.evadeWait;
    }
  }
  const dock = buildingId ? state.buildings[buildingId] : null;
  if (dock) {
    const point = waterTileNextTo(state.grids, dock.x, dock.y, dock.size);
    dock.boatWalkerId = point && point.x === walker.x && point.y === walker.y ? walker.id : 0;
  }
  return stillMoving;
}

/**
 * Runs one tick of the evade state of a boat (native BoatEvade). A boat that sails to its dock steps on; a boat that waits
 * counts its ticks and, after the wait, takes an escape point away from the nearest enemy and sails there.
 * @param {Object} state city state with buildings, walkers, grids and walkerTypes
 * @param {Object} walker the boat
 * @param {boolean} moving whether the boat was moving
 * @returns {boolean} the moving flag after the tick
 */
export function boatEvade(state, walker, moving) {
  if (walker.shipOrder === BoatOrder.sailToDock) {
    const stillMoving = boatMoveToDock(state, walker, moving);
    if (walker.direction === WalkerDirection.arrived) {
      walker.shipOrder = BoatOrder.evadeWait;
      return false;
    }
    return stillMoving;
  }
  if (walker.shipOrder !== BoatOrder.evadeWait) return moving;
  walker.waitTicks = ((walker.waitTicks ?? 0) + 1) << 16 >> 16;
  if (walker.waitTicks < EVADE_WAIT_TICKS) return false;
  walker.waitTicks = 0;
  const enemy = findClosestShip(state, walker, EVADE_SEARCH_RANGE);
  if (!enemy) return false;
  let direction = generalDirection(enemy.x, enemy.y, walker.x, walker.y);
  if (direction > WalkerDirection.left) direction = WalkerDirection.topLeft;
  const point = pickEscapePoint(state, walker, ESCAPE_OFFSETS[direction]);
  walker.destinationX = point.x;
  walker.destinationY = point.y;
  detachShipRoute(walker);
  walker.shipOrder = BoatOrder.sailToDock;
  walker.animationFrame = 0;
  return false;
}
