/**
 * Legion boarding and landing of the transport ships (native TransportBoats.c: TransportLegionReady,
 * TransportLegionBoard, TransportLegionLand, the legion part of TransportSink, and the legion sails of
 * TransportSailToLegion and TransportSailToLanding).
 *
 * A transport carries one legion (formation) whose soldiers are walkers with the action OnShip while aboard. The ship
 * boards the legion once every living member has arrived at the water tile beside the ship. The landing point and the
 * march that follows the landing are supplied by the optional shipHooks of the city state (landFarthestOnLine,
 * nearestFreeLand, legionMoveTo), which the native fills from the naval orders; without them a landing stays pending.
 *
 * A soldier that boards gives up its route (native removeRoute).
 */
import { WalkerDirection, removeHeldRoute } from "./walkers.js";
import { WalkerState } from "./cityState.js";
import { SoldierAction, gridOffsetOf } from "./military/soldiers.js";
import { WalkerAction } from "./military/combat.js";
import { detachShipRoute } from "./shipRouting.js";
import { attachToTile, detachFromTile, ensureTileChain } from "./tileChain.js";

/** Soldier slots of a legion formation (native FormationMaximumWalkers). */
export const LEGION_WALKER_SLOTS = 16;
/** Ticks after the sink start at which a transport drowns its legion (native TransportDrownTick). */
export const TRANSPORT_DROWN_TICK = 2;
/** Cross-country units per tile for a landed soldier (native CrossCountryScale). */
const CROSS_COUNTRY_SCALE = 15;

/**
 * Lists the soldiers of a legion in slot order, stopping at the first empty slot (native loop over memberIds).
 * @param {Object} state city state with walkers
 * @param {Object} formation legion record with memberIds
 * @returns {Object[]} the soldier walkers of the formation in slot order (dead slots are included; callers filter)
 */
function legionSoldiers(state, formation) {
  const soldiers = [];
  for (let i = 0; i < LEGION_WALKER_SLOTS; i += 1) {
    const id = formation.memberIds[i];
    if (id === 0 || id === undefined) break;
    soldiers.push(state.walkers[id]);
  }
  return soldiers;
}

/**
 * Tells whether a legion is ready to board: every member of the ship's legion has arrived and is not dying (native
 * TransportLegionReady).
 * @param {Object} state city state with formations and walkers
 * @param {Object} ship transport walker with shipFormationId
 * @returns {number} the formation id when the legion is ready, otherwise 0
 */
export function legionReady(state, ship) {
  const formationId = ship.shipFormationId;
  const formation = formationId > 0 ? state.formations?.[formationId] : null;
  if (!formation) return 0;
  const count = formation.memberCount;
  let ready = 0;
  for (let i = 0; i < count && formation.memberIds[i] !== 0; i += 1) {
    const soldier = state.walkers[formation.memberIds[i]];
    if (soldier && soldier.actionState !== WalkerAction.dying && soldier.direction === WalkerDirection.arrived) ready += 1;
  }
  return ready === count ? formationId : 0;
}

/**
 * Boards a legion: each living soldier keeps its action for the landing and takes the OnShip action (native
 * TransportLegionBoard); the soldier leaves its tile chain.
 * @param {Object} state city state with formations and walkers
 * @param {number} formationId legion to board
 * @returns {void}
 */
export function boardLegion(state, formationId) {
  const formation = state.formations[formationId];
  formation.isAtFort = 0;
  const chain = ensureTileChain(state);
  for (const soldier of legionSoldiers(state, formation)) {
    if (soldier.actionState === WalkerAction.dying) continue;
    soldier.alternativeLocationIndex = 0;
    soldier.actionStateBeforeWait = soldier.actionState;
    soldier.actionState = SoldierAction.onShip;
    removeHeldRoute(soldier);
    detachShipRoute(soldier);
    if (chain) detachFromTile(chain, soldier);
  }
}

/**
 * Lands a legion on a tile: each living soldier stands there and resumes the action it had before boarding (native
 * TransportLegionLand); the soldier joins the tile chain of the landing tile. The original does not
 * take a soldier off his old tile first. A soldier who had left the ship on a mop-up order was still linked there, so the
 * walker lists of two tiles ran into each other and could form a ring, which the drawing of the map followed without end.
 * @param {Object} state city state with formations, walkers, gridStart
 * @param {number} formationId legion to land
 * @param {number} x landing column
 * @param {number} y landing row
 * @returns {void}
 */
export function landLegion(state, formationId, x, y) {
  const formation = state.formations[formationId];
  const chain = ensureTileChain(state);
  for (const soldier of legionSoldiers(state, formation)) {
    if (soldier.actionState === WalkerAction.dying) continue;
    if (chain) detachFromTile(chain, soldier);
    soldier.gridOffset = gridOffsetOf(state, x, y);
    soldier.previousX = x;
    soldier.x = x;
    soldier.previousY = y;
    soldier.y = y;
    soldier.actionState = soldier.actionStateBeforeWait;
    soldier.crossCountryX = x * CROSS_COUNTRY_SCALE;
    soldier.crossCountryY = y * CROSS_COUNTRY_SCALE;
    if (chain) attachToTile(chain, soldier);
  }
}

/**
 * Drowns the legion of a sinking transport at the drown tick: the ship lets go of the legion and its soldiers die, then
 * the formations are counted again (state.recruitHooks.recountFigures), with or without a legion (native TransportSink).
 * @param {Object} state city state with formations and walkers
 * @param {Object} ship sinking transport walker, updated in place
 * @returns {void}
 */
export function drownLegion(state, ship) {
  if (ship.waitTicks !== TRANSPORT_DROWN_TICK) return;
  const formation = ship.hasLegionAboard ? state.formations[ship.shipFormationId] : null;
  if (formation) {
    formation.shipWalkerId = 0;
    for (const soldier of legionSoldiers(state, formation)) soldier.state = WalkerState.Dead;
  }
  state.recruitHooks?.recountFigures?.();
}
