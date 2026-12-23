/**
 * Citizen route search of a legion and the legion march it starts (native LegionCitizenRouteNoFerry and
 * FormationLegionMoveToNative, game/military/NativeOrders.c; bound to the transport hook legionMoveTo).
 *
 * The search is a first-in first-out distance field over the citizen routing grid (state.grids.citizenRouting, the
 * native landCitizen classes). A tile is entered when no friendly soldier is fighting on it (native MapNoFightingFriendly)
 * and its routing class is passable (native RouteTileAllowed): a class of -3, of -1 on rubble, or of 0, 2, 4 or 6 (the
 * classes 1 and 3 are blocked). The search has no ferry: it stops at the first tile that reaches the target.
 *
 * When quiet is 0, the members march to the new order (native per-soldier loop): an eligible member leaves its action
 * and marches. A charioteer company whose first member is charging gets the charge first (unless the button parameter
 * is 1). A walker that ignores orders (on a ferry, waiting for one, joining a legion) is never sent. The order calls post
 * the low-morale warning (morale at or below 20, when the order marches) and the unreachable warning (no route) as
 * city warnings.
 * Coordinates are map coordinates; the grid index of a tile is y * MAP_SIDE + x.
 */
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { countRouteSearch } from "./routeStatistics.js";
import { postCityWarning } from "./cityWarnings.js";
import { WalkerAction, applyFormationMorale } from "./military/combat.js";
import { SoldierAction, SOLDIER_TYPES } from "./military/soldiers.js";
import { FormationLayout } from "./military/formationIds.js";
import { waterFarthestOnLine } from "./shipWaterLine.js";
import { detachShipRoute } from "./shipRouting.js";

/** Member slots of a formation (native memberIds[16]). */
const MEMBER_SLOTS = 16;
/** Morale change of a member that marches while its formation has low morale (native FormationChangeMoraleNative 10). */
const MARCH_MORALE_CHANGE = 10;
/** Warning when the formation morale is at or below the limit (native f->morale<=20, WarningCompanyMoraleTooLowRespond). */
const MORALE_WARNING_LIMIT = 20;
const WARNING_COMPANY_MORALE_TOO_LOW = 51;
/** Warning when no route reaches the target (native WarningCompanyCannotReachIntendedDestination, WarningIds.h). */
const WARNING_COMPANY_CANNOT_REACH = 211;

/** Terrain flag of rubble (native TerrainFlagRubble). */
const TERRAIN_RUBBLE = 4096;
/** Signed routing classes of the citizen grid that the route search reads (native landCitizen values). */
const CLASS_RUBBLE = -1;
const CLASS_SPECIAL = -3;
const CLASS_BLOCKED_ONE = 1;
const CLASS_BLOCKED_THREE = 3;
const CLASS_PASSABLE_LIMIT = 4;
const CLASS_PASSABLE_SIX = 6;
/** Neighbour order of the native search: north, east, south, west. */
const NEIGHBOURS = Object.freeze([[0, -1], [1, 0], [0, 1], [-1, 0]]);
/** Button parameter that keeps a charging company on its march (native FormationLegionMoveToNative, parameter 1). */
const BUTTON_KEEPS_MARCH = 1;
/** Walker action states that ignore orders (WalkerMotionIds.h: on ferry, waiting for ferry, joining legion, joining from academy). */
const IgnoredOrderAction = Object.freeze({ onFerry: 6, waitingForFerry: 7, joiningLegion: 22, joiningFromAcademy: 23 });

/**
 * Tells whether a citizen routing class lets a legion step onto the tile (native RouteTileAllowed).
 * @param {{citizenRouting: ArrayLike<number>, terrain: ArrayLike<number>}} grids city grids
 * @param {number} index grid index of the tile
 * @returns {boolean} true when the tile is passable for the legion
 */
function routeTileAllowed(grids, index) {
  const kind = grids.citizenRouting[index];
  if (kind < 0 && kind !== CLASS_SPECIAL) {
    if (kind !== CLASS_RUBBLE || (grids.terrain[index] & TERRAIN_RUBBLE) === 0) return false;
  }
  if (kind === CLASS_BLOCKED_THREE || kind === CLASS_BLOCKED_ONE) return false;
  return kind <= CLASS_PASSABLE_LIMIT || kind === CLASS_PASSABLE_SIX;
}

/**
 * Lists the grid indices where a friendly soldier is fighting (the tiles that native MapNoFightingFriendly refuses).
 * @param {Object} state city state with walkers
 * @returns {Set<number>} the blocked grid indices
 */
function friendlyFightTiles(state) {
  const blocked = new Set();
  const walkers = state.walkers ?? [];
  for (let id = 1; id < walkers.length; id += 1) {
    const walker = walkers[id];
    if (walker && walker.isFriendly === 1 && walker.actionState === WalkerAction.fighting) {
      blocked.add((state.mapOrigin ?? 0) + gridIndex(walker.x, walker.y));
    }
  }
  return blocked;
}

/**
 * Tells whether a legion can walk from one tile to another over the citizen routing grid (native
 * LegionCitizenRouteNoFerry). The start tile is always part of the field; the target is reached when the field gives it
 * a distance.
 * @param {Object} state city state with grids.citizenRouting, grids.terrain and walkers
 * @param {number} fromX start column
 * @param {number} fromY start row
 * @param {number} toX target column
 * @param {number} toY target row
 * @returns {boolean} true when the target can be reached on foot
 */
export function legionCitizenRouteNoFerry(state, fromX, fromY, toX, toY) {
  const grids = state.grids;
  if (!grids?.citizenRouting || !grids.terrain) return false;
  const inside = (x, y) => x >= 0 && y >= 0 && x < MAP_SIDE && y < MAP_SIDE;
  if (!inside(fromX, fromY) || !inside(toX, toY)) return false;
  const blocked = friendlyFightTiles(state);
  const cells = MAP_SIDE * MAP_SIDE;
  const distance = new Int32Array(cells);
  const queue = new Int32Array(cells);
  const origin = state.mapOrigin ?? 0;
  const start = origin + gridIndex(fromX, fromY);
  const target = origin + gridIndex(toX, toY);
  countRouteSearch();
  let head = 0;
  let tail = 0;
  distance[start] = 1;
  queue[tail] = start;
  tail += 1;
  while (head < tail) {
    const tile = queue[head];
    head += 1;
    if (tile === target) break;
    const tx = tile % MAP_SIDE;
    const ty = (tile - tx) / MAP_SIDE;
    for (const [dx, dy] of NEIGHBOURS) {
      const nx = tx + dx;
      const ny = ty + dy;
      if (!inside(nx, ny)) continue;
      const next = gridIndex(nx, ny);
      if (distance[next] !== 0 || blocked.has(next) || !routeTileAllowed(grids, next)) continue;
      distance[next] = distance[tile] + 1;
      queue[tail] = next;
      tail += 1;
    }
  }
  return distance[target] !== 0;
}

/**
 * Starts the march of a formation to a tile (native FormationLegionMoveToNative, the part that sets the order). The march
 * starts from the formation tile when it rides a ship, otherwise from its standard soldier. The order is refused when the
 * target is not reachable on foot, is the formation's own tile, or the formation is cursed by Seth.
 * @param {Object} state city state with formations, walkers and grids
 * @param {number} x target column
 * @param {number} y target row
 * @param {number} formationId formation index in state.formations
 * @param {number} quiet the native quiet flag; 0 also sends the members on the march (marchMembers)
 * @param {{buttonParameter?: number, selectedWalkerId?: number}} [options] the button parameter (1 keeps a charge) and
 *   the selected walker, whose animation frame the charge resets
 * @returns {number} 1 when the order was set, 0 otherwise
 */
export function legionMoveTo(state, x, y, formationId, quiet, options = {}) {
  const formation = state.formations?.[formationId];
  if (!formation) return 0;
  let fromX = formation.x;
  let fromY = formation.y;
  if (formation.shipWalkerId === 0) {
    const leader = state.walkers?.[formation.standardWalkerId];
    if (!leader) return 0;
    fromX = leader.x;
    fromY = leader.y;
  }
  if (!legionCitizenRouteNoFerry(state, fromX, fromY, x, y)) {
    postCityWarning(state, WARNING_COMPANY_CANNOT_REACH);
    return 0;
  }
  if (x === formation.x && y === formation.y) return 0;
  if (formation.cursedBySeth !== 0) return 0;
  formation.orderX = x;
  formation.orderY = y;
  formation.isAtFort = 0;
  if (quiet) return 1;
  if (formation.morale <= MORALE_WARNING_LIMIT) postCityWarning(state, WARNING_COMPANY_MORALE_TOO_LOW);
  const firstMember = state.walkers?.[formation.memberIds?.[0]];
  if (formation.walkerType === SOLDIER_TYPES.charioteer && firstMember?.actionState === SoldierAction.charging &&
      (options.buttonParameter ?? 0) !== BUTTON_KEEPS_MARCH) {
    chargeMembers(state, formation, options.selectedWalkerId ?? 0);
  }
  marchMembers(state, formation);
  return 1;
}

/**
 * Starts the march of a formation back to its fort (native FormationLegionReturnToFortNative). The route is searched from
 * the standard soldier. The members march in the column layout with the charging action and leave their slot chains.
 * @param {Object} state city state with formations, walkers and grids
 * @param {number} x fort column
 * @param {number} y fort row
 * @param {number} formationId formation index in state.formations
 * @returns {number} 1 when the order was set, 0 otherwise
 */
export function legionReturnToFort(state, x, y, formationId) {
  const formation = state.formations?.[formationId];
  const leader = state.walkers?.[formation?.standardWalkerId];
  if (!formation || !leader) return 0;
  if (!legionCitizenRouteNoFerry(state, leader.x, leader.y, x, y)) {
    postCityWarning(state, WARNING_COMPANY_CANNOT_REACH);
    return 0;
  }
  if (x === formation.x && y === formation.y) return 0;
  if (formation.cursedBySeth !== 0) return 0;
  formation.orderX = x;
  formation.orderY = y;
  formation.moveOrderActive = 1;
  formation.moveOrderTicks = 0;
  formation.isAtFort = 0;
  if (formation.morale <= MORALE_WARNING_LIMIT) postCityWarning(state, WARNING_COMPANY_MORALE_TOO_LOW);
  formation.layout = FormationLayout.Column;
  for (let index = 0; index < MEMBER_SLOTS; index += 1) {
    const id = formation.memberIds?.[index];
    if (!id) break;
    const walker = state.walkers?.[id];
    if (!walker || !memberTakesOrder(walker, formation, true)) continue;
    if (formation.monthsLowMorale === 1) applyFormationMorale(formation, MARCH_MORALE_CHANGE);
    walker.alternativeLocationIndex = 0;
    walker.marchTilesMoved = 0;
    walker.marchLastX = walker.x;
    walker.marchLastY = walker.y;
    walker.actionState = SoldierAction.charging;
    state.soldierHooks?.detachSlot?.(state, walker);
  }
  return 1;
}

/** Offsets of the nine tiles that the attack-near order searches, the centre tile first (native delta table, row by row). */
const ATTACK_NEAR_OFFSETS = Object.freeze([[-1, -1], [-1, 0], [-1, 1], [0, -1], [0, 0], [0, 1], [1, -1], [1, 0], [1, 1]]);

/**
 * Starts an attack-near order (native FormationLegionAttackNearNative): the first of the nine tiles around (x, y) that
 * the standard soldier can reach is the target. The formation keeps its old coordinates as the order position, the
 * members of a charioteer company that charges get the charge first (unless the button parameter is 1), then every
 * eligible member attacks and leaves its slot chain. The low-morale and unreachable warnings are posted as city warnings.
 * @param {Object} state city state with formations, walkers and grids
 * @param {number} x target column
 * @param {number} y target row
 * @param {number} formationId formation index in state.formations
 * @param {{task?: number, buttonParameter?: number, selectedWalkerId?: number, commandLocked?: boolean}} [options] the target
 *   formation of the order, the button parameter and the selected walker, whose animation frame the charge resets
 * @returns {number} 1 when the order was set, 0 otherwise
 */
export function legionAttackNear(state, x, y, formationId, options = {}) {
  const formation = state.formations?.[formationId];
  const leader = state.walkers?.[formation?.standardWalkerId];
  if (!formation || !leader || options.commandLocked) return 0;
  let target = null;
  for (const [dx, dy] of ATTACK_NEAR_OFFSETS) {
    const tx = x + dx;
    const ty = y + dy;
    if (legionCitizenRouteNoFerry(state, leader.x, leader.y, tx, ty)) {
      target = { x: tx, y: ty };
      break;
    }
  }
  if (!target) {
    postCityWarning(state, WARNING_COMPANY_CANNOT_REACH);
    return 0;
  }
  if (target.x === formation.x && target.y === formation.y) return 0;
  if (formation.cursedBySeth !== 0) return 0;
  formation.orderX = formation.x;
  formation.orderY = formation.y;
  formation.isAtFort = 0;
  formation.targetFormationId = options.task ?? 0;
  if (formation.morale <= MORALE_WARNING_LIMIT) postCityWarning(state, WARNING_COMPANY_MORALE_TOO_LOW);
  if (formation.walkerType === SOLDIER_TYPES.charioteer && firstMemberCharging(state, formation) &&
      (options.buttonParameter ?? 0) !== BUTTON_KEEPS_MARCH) {
    chargeMembers(state, formation, options.selectedWalkerId ?? 0, true);
  }
  for (let index = 0; index < MEMBER_SLOTS; index += 1) {
    const id = formation.memberIds?.[index];
    if (!id) break;
    const walker = state.walkers?.[id];
    if (!walker || !memberTakesOrder(walker, formation, true)) continue;
    if (formation.monthsLowMorale === 1) applyFormationMorale(formation, MARCH_MORALE_CHANGE);
    walker.alternativeLocationIndex = 0;
    walker.actionState = SoldierAction.attacking;
    walker.targetWalkerId = 0;
    state.soldierHooks?.detachSlot?.(state, walker);
  }
  return 1;
}

/**
 * Whether the first member of a formation is charging (the charge test of the button orders).
 * @param {Object} state city state with walkers
 * @param {Object} formation formation record with memberIds
 * @returns {boolean} true when the first member's action is the charge
 */
function firstMemberCharging(state, formation) {
  const first = state.walkers?.[formation.memberIds?.[0]];
  return first?.actionState === SoldierAction.charging;
}

/**
 * Sends a land company back to its standard (native FormationLegionToStandardNative for a company that walks): the
 * route runs from the standard soldier to the home tile; when it is reachable the formation is at the fort and each
 * eligible member returns to its rest spot and leaves its slot chain. A company on a ship keeps its
 * orders and its ship is sent to land it.
 * @param {Object} state city state with formations, walkers and grids
 * @param {number} formationId formation index in state.formations
 * @param {number} [command] action state for the ship of a company aboard; 0 sends the company by land anyway
 * @returns {number} 1 when the order was set, 0 otherwise
 */
export function legionToStandard(state, formationId, command = SHIP_LANDING_COMMAND) {
  const formation = state.formations?.[formationId];
  const leader = state.walkers?.[formation?.standardWalkerId];
  if (!formation) return 0;
  const ship = command !== 0 && formation.shipWalkerId ? state.walkers[formation.shipWalkerId] : null;
  if (ship) {
    sendShipToLand(state, formation, ship, command);
    return 1;
  }
  if (!leader) return 0;
  const x = formation.homeX;
  const y = formation.homeY;
  if (!legionCitizenRouteNoFerry(state, leader.x, leader.y, x, y)) {
    postCityWarning(state, WARNING_COMPANY_CANNOT_REACH);
    return 0;
  }
  if (formation.cursedBySeth !== 0) return 0;
  formation.isAtFort = 1;
  for (let index = 0; index < MEMBER_SLOTS; index += 1) {
    const id = formation.memberIds?.[index];
    if (!id) break;
    const walker = state.walkers?.[id];
    if (!walker || !memberTakesOrder(walker, formation, true)) continue;
    if (formation.monthsLowMorale === 1) applyFormationMorale(formation, MARCH_MORALE_CHANGE);
    walker.actionState = SoldierAction.returningToRest;
    state.soldierHooks?.detachSlot?.(state, walker);
  }
  return 1;
}

/**
 * Tells whether a walker is one that ignores orders (native WalkerIgnoresOrders in game/walker/RecordQueries.c): a passenger
 * on or waiting for a ferry, or a recruit that joins a legion.
 * @param {Object} walker walker record
 * @returns {boolean} true when orders do not reach the walker
 */
export function walkerIgnoresOrders(walker) {
  const action = walker.actionState;
  return action === IgnoredOrderAction.onFerry || action === IgnoredOrderAction.waitingForFerry ||
    action === IgnoredOrderAction.joiningLegion || action === IgnoredOrderAction.joiningFromAcademy;
}

/**
 * Tells whether a member of a formation takes an order (native OrderEligible): a dying walker, one that ignores orders
 * and, when skipFighting is set, a fighting walker do not. Any member is refused while the formation has very low morale
 * or more than one month of low morale.
 * @param {Object} walker member walker record
 * @param {Object} formation formation record
 * @param {boolean} skipFighting whether a fighting walker is left out
 * @returns {boolean} true when the member takes the order
 */
function memberTakesOrder(walker, formation, skipFighting = true) {
  if (walker.actionState === WalkerAction.dying) return false;
  if (skipFighting && walker.actionState === WalkerAction.fighting) return false;
  if (formation.monthsVeryLowMorale !== 0 || formation.monthsLowMorale > 1) return false;
  return !walkerIgnoresOrders(walker);
}

/**
 * Starts the charge of a charioteer company (native FormationLegionMoveToNative charge loop): each member that takes the
 * order resets its march, enters the charge engagement and the charge layout; the selected walker's frame restarts.
 * @param {Object} state city state with walkers
 * @param {Object} formation formation record with memberIds, morale and monthsLowMorale
 * @param {number} selectedWalkerId id of the selected walker, whose animation frame restarts
 * @param {boolean} [attack] an attack order: the members attack and the layout stays
 * @returns {void}
 */
function chargeMembers(state, formation, selectedWalkerId, attack = false) {
  for (let index = 0; index < MEMBER_SLOTS; index += 1) {
    const id = formation.memberIds?.[index];
    if (!id) break;
    const walker = state.walkers?.[id];
    if (!walker || !memberTakesOrder(walker, formation, false)) continue;
    if (formation.monthsLowMorale === 1) applyFormationMorale(formation, MARCH_MORALE_CHANGE);
    walker.alternativeLocationIndex = 0;
    walker.marchTilesMoved = 0;
    if (!attack) formation.layout = FormationLayout.Charge;
    walker.marchLastX = walker.x;
    walker.marchLastY = walker.y;
    walker.actionState = attack ? SoldierAction.attacking : SoldierAction.chargeEngaging;
    if (attack) walker.targetWalkerId = 0;
    const selected = state.walkers?.[selectedWalkerId];
    if (selected) selected.animationFrame = 0;
  }
}

/**
 * Sends the members of a formation on the march after a move order (native FormationLegionMoveToNative member loop):
 * each eligible member loses its alternative location, enters the marching action and leaves its slot chain. While the
 * formation has low morale for one month, each marching member changes the morale by MARCH_MORALE_CHANGE.
 * @param {Object} state city state with walkers and soldierHooks (detachSlot, optional)
 * @param {Object} formation formation record with memberIds, morale and monthsLowMorale
 * @returns {void}
 */
function marchMembers(state, formation) {
  for (let index = 0; index < MEMBER_SLOTS; index += 1) {
    const id = formation.memberIds?.[index];
    if (!id) break;
    const walker = state.walkers?.[id];
    if (!walker || !memberTakesOrder(walker, formation)) continue;
    if (formation.monthsLowMorale === 1) applyFormationMorale(formation, MARCH_MORALE_CHANGE);
    walker.alternativeLocationIndex = 0;
    walker.actionState = SoldierAction.marching;
    state.soldierHooks?.detachSlot?.(state, walker);
  }
}

/** Command of legionToStandard that lands a legion on a ship beside its fort (the landing action state of the ship). */
const SHIP_LANDING_COMMAND = 14;
/** Command that lands the legion where it stands instead of at its fort. */
const SHIP_LANDS_HERE = -1;

/**
 * Sends the transport ship of a legion to land it at its fort (the ship branch of FormationLegionToStandardNative): the
 * command becomes the action state of the ship, which sails to the farthest water tile on the line to the landing point.
 * @param {Object} state city state with grids
 * @param {Object} formation legion record aboard the ship
 * @param {Object} ship transport ship walker, updated in place
 * @param {number} command action state for the ship
 */
function sendShipToLand(state, formation, ship, command) {
  ship.actionState = command & 255;
  const here = command === SHIP_LANDS_HERE;
  const x = here ? formation.x : formation.homeX;
  const y = here ? formation.y : formation.homeY;
  const water = waterFarthestOnLine(state, ship.x, ship.y, x, y);
  ship.destinationX = water.x;
  ship.destinationY = water.y;
  ship.shipLandingX = x;
  ship.shipLandingY = y;
  detachShipRoute(ship);
}
