/**
 * Map selection and targeting of the player's legions and ships (native CitySelectLegion, CitySelectTransportLive and
 * CitySelectWarshipLive of game/ui/CityInputActions.c, UnitWarshipTargetInput and UnitTransportTargetInput of
 * game/ui/UnitCommandUi.c, TransportCursorCanEmbark and TransportCursorCanLand of game/ui/TransportCursor.c and the
 * transport and warship cases of GameFrameUpdateCursor in game/runtime/GameFrameLive.c).
 */
import { ensureTileChain } from "../tileChain.js";
import { MAP_SIDE, mapTileOfGrid } from "../../render/cityGeometry.js";
import { legionIsOnShip } from "../legionRequests.js";
import { legionMoveTo } from "../legionRoute.js";
import { detachRouteSlot } from "../walkerRouteSlots.js";
import { waterFarthestOnLine } from "../shipWaterLine.js";
import { landFarthestOnLine } from "../shipLanding.js";
import { unitTargetDirection } from "./projectiles.js";
import { PERCENTAGE_SCALE_OK } from "../percentage.js";
import { TERRAIN_WATER } from "../animalSearch.js";
import { fighterAtTile } from "./legionTarget.js";
import { commandsLocked } from "./legionOrders.js";
import { TRANSPORT_SHIP_TYPE, WARSHIP_TYPE, WarshipAction, TransportShipAction } from "../warships.js";

/** Command windows a map click can open (native WindowLegionCommand, WindowTransportCommand, WindowWarshipCommand). */
export const UnitWindow = Object.freeze({ legion: 1, transport: 2, warship: 3 });
/** Walker types of the player's soldiers, whose formation a tile names (TransportCursorEligibleWalkerKind 11 to 14). */
const SOLDIER_TYPE_FIRST = 11;
const SOLDIER_TYPE_LAST = 14;
/** Neighbour tile steps the ship selection tries after the clicked tile (native lifecycleNeighbourOffsets). */
const NEIGHBOUR_OFFSETS = Object.freeze([-228, -227, 1, 229, 228, 227, -1, -229]);
/** Ship orders the target input gives (the shipOrder values of WarshipPatrolLive and TransportShipLive). */
const ShipOrder = Object.freeze({ evade: 9, seek: 16, patrol: 22 });

/** Cursor selectors the ship windows pick (CursorSelector of CursorSelection.h, see js/ui/gameCursor.js). */
const Cursor = Object.freeze({
  normal: 0, boat: 3, boatFigureA: 4, boatFigureB: 5, boatDownA: 6, boatDownB: 7, bow: 9,
  boatHorizontal: 16, boatRight: 17, boatBrush: 18,
});
/**
 * Selectors whose cursors the transport input compares with the embark and land cursor handles (WindowsCityKeysUnitTarget:
 * embark is the BoatFigureB cursor of selector 5, land the BoatFigureA cursor of selector 4).
 */
const EMBARK_CURSOR = Cursor.boatFigureB;
const LAND_CURSOR = Cursor.boatFigureA;

/**
 * Grid index of a map tile, as the tile chain and the terrain grid hold it.
 * @param {{x: number, y: number}} tile map tile
 * @returns {number} the grid index
 */
function tileIndex(tile) {
  return tile.y * MAP_SIDE + tile.x;
}

/**
 * Formation of the first soldier on a grid tile (native FormationLegionAtGridOffset).
 * @param {Object} state city state with walkers and the tile chain
 * @param {number} index grid index
 * @returns {number} the formation index, or 0
 */
export function legionAtGridIndex(state, index) {
  const chain = ensureTileChain(state);
  if (!chain) return 0;
  let id = chain.gridHeads[index] ?? 0;
  while (id !== 0) {
    const walker = chain.walkers[id];
    if (!walker) return 0;
    if (walker.type >= SOLDIER_TYPE_FIRST && walker.type <= SOLDIER_TYPE_LAST) return walker.formationIndex ?? 0;
    id = walker.nextWalkerIdOnSameTile;
  }
  return 0;
}

/**
 * First walker of a type on a grid tile (native WalkerFindTransportOnTile and WalkerFindWarshipOnTile).
 * @param {Object} state city state with walkers and the tile chain
 * @param {number} index grid index
 * @param {number} type walker type
 * @returns {number} the walker id, or 0
 */
function shipOnTile(state, index, type) {
  const chain = ensureTileChain(state);
  if (!chain) return 0;
  let id = chain.gridHeads[index] ?? 0;
  while (id !== 0) {
    const walker = chain.walkers[id];
    if (!walker) return 0;
    if (walker.type === type) return id;
    id = walker.nextWalkerIdOnSameTile;
  }
  return 0;
}

/**
 * Selects what a left press on the map names, in the order of the native city input: a legion not on a request or a
 * ship, then a transport on the tile or its neighbours, then a warship (one on a request only on the tile itself, one
 * off duty on a neighbour).
 * @param {Object} state city state with walkers, formations and the tile chain
 * @param {{x: number, y: number}|null} tile pressed map tile, or null off the map
 * @returns {{window: number, id: number}|null} the command window and its legion or ship, or null for none
 */
export function selectUnitAtTile(state, tile) {
  if (!tile) return null;
  const index = tileIndex(tile);
  const formationId = legionAtGridIndex(state, index);
  const formation = formationId > 0 ? state.formations?.[formationId] : null;
  if (formation && formation.requestEventId < 0 && !legionIsOnShip(state, formation)) return { window: UnitWindow.legion, id: formationId };
  let id = shipOnTile(state, index, TRANSPORT_SHIP_TYPE);
  if (id > 0) return { window: UnitWindow.transport, id };
  for (const step of NEIGHBOUR_OFFSETS) {
    id = shipOnTile(state, index + step, TRANSPORT_SHIP_TYPE);
    if (id > 0) return { window: UnitWindow.transport, id };
  }
  id = shipOnTile(state, index, WARSHIP_TYPE);
  if (id > 0 && state.walkers[id].requestEventId >= 0) return { window: UnitWindow.warship, id };
  for (const step of NEIGHBOUR_OFFSETS) {
    id = shipOnTile(state, index + step, WARSHIP_TYPE);
    if (id > 0 && state.walkers[id].requestEventId < 0) return { window: UnitWindow.warship, id };
  }
  return null;
}

/**
 * Tells whether the transport can take the legion on the pointed tile aboard (native TransportCursorCanEmbark).
 * @param {Object} state city state
 * @param {Object} ship transport walker
 * @param {{x: number, y: number}|null} tile pointed tile, or null off the map
 * @returns {boolean} true over a legion while the ship is empty
 */
function canEmbark(state, ship, tile) {
  if (!tile || ship.hasLegionAboard) return false;
  return legionAtGridIndex(state, tileIndex(tile)) !== 0;
}

/**
 * Tells whether the transport can land its legion on the pointed tile (native TransportCursorCanLand).
 * @param {Object} state city state with grids.terrain
 * @param {Object} ship transport walker
 * @param {{x: number, y: number}|null} tile pointed tile, or null off the map
 * @returns {boolean} true over land while a legion is aboard
 */
function canLand(state, ship, tile) {
  if (!tile || !ship.hasLegionAboard) return false;
  return ((state.grids?.terrain?.[tileIndex(tile)] ?? 0) & TERRAIN_WATER) !== TERRAIN_WATER;
}

/**
 * Cursor of the transport and warship command windows (the native GameFrameUpdateCursor cases). Null keeps the
 * current cursor, as the native returns without selecting one.
 * @param {Object} state city state
 * @param {{window: number, id: number, active: boolean}} command open command window
 * @param {{x: number, y: number}|null} tile pointed tile
 * @returns {number|null} the cursor selector, or null to keep the current one
 */
export function shipCursorSelector(state, command, tile) {
  const ship = state.walkers?.[command.id];
  if (command.window === UnitWindow.transport) {
    if (command.id <= 0 || !ship) return Cursor.normal;
    switch (ship.actionState) {
      case TransportShipAction.moving:
        if (canEmbark(state, ship, tile)) return Cursor.boatFigureB;
        return canLand(state, ship, tile) ? Cursor.boatFigureA : Cursor.boatBrush;
      case TransportShipAction.evading: return Cursor.boatHorizontal;
      case TransportShipAction.sailingToDock:
        if (command.active) return Cursor.boatBrush;
        if (canEmbark(state, ship, tile)) return Cursor.boatFigureB;
        if (canLand(state, ship, tile)) return Cursor.boatFigureA;
        return null;
      case TransportShipAction.sailingToLegion: return canEmbark(state, ship, tile) ? Cursor.boatFigureB : Cursor.boatBrush;
      case TransportShipAction.sailingToLanding: return canLand(state, ship, tile) ? Cursor.boatFigureA : Cursor.boatBrush;
      case TransportShipAction.holdingPosition: return command.active ? Cursor.boatDownA : null;
      default: return Cursor.boat;
    }
  }
  if (tile && fighterAtTile(state, tile.x, tile.y) !== 0) return Cursor.bow;
  if (command.id <= 0 || !ship) return Cursor.normal;
  switch (ship.actionState) {
    case WarshipAction.hunting: return Cursor.boatRight;
    case WarshipAction.holdingPosition: return command.active ? Cursor.boatDownB : null;
    case WarshipAction.patrolling: return Cursor.boat;
    default: return Cursor.normal;
  }
}

/**
 * Gives the selected warship its target from a map press (native UnitWarshipTargetInput): an enemy on the tile is
 * chased, otherwise a sailing, hunting, evading, returning, holding, patrolling or attacking ship sails to the farthest
 * water on the line to the tile. A ship that starts hunting or chasing ends the window's active state. A chase, a hunt
 * and a press that names no water for a ready ship give way to the city window.
 * @param {Object} state city state with walkers and grids
 * @param {{window: number, id: number, active: boolean}} command open warship window; `active` may be cleared
 * @param {{x: number, y: number}|null} tile pressed grid tile, or null off the map; the ship takes its map coordinates
 * @returns {boolean} true when the city window follows, false while the command window stays
 */
export function warshipTargetInput(state, command, tile) {
  const id = command.id;
  const ship = state.walkers[id];
  if (id <= 0 || !ship || ship.requestEventId >= 0 || ship.actionState === WarshipAction.waitingAtWharf || !tile) return true;
  const target = fighterAtTile(state, tile.x, tile.y);
  if (target !== 0) {
    ship.actionStateBeforeWait = ship.actionState;
    ship.actionState = WarshipAction.attackingShip;
    ship.shipOrder = ShipOrder.seek;
    ship.targetWalkerId = target;
    command.active = false;
    return true;
  }
  const action = ship.actionState;
  switch (action) {
    case WarshipAction.hunting: case WarshipAction.sailing: case WarshipAction.evading: case WarshipAction.returningToDock:
    case WarshipAction.holdingPosition: case WarshipAction.patrolling: case WarshipAction.movingToAttack: {
      const aim = mapTileOfGrid(tile.x, tile.y, state.gridStart ?? 0);
      const water = waterFarthestOnLine(state, ship.x, ship.y, aim.x, aim.y);
      ship.destinationX = water.x;
      ship.destinationY = water.y;
      if (action !== WarshipAction.movingToAttack) {
        ship.savedSourceX = ship.destinationX;
        ship.savedSourceY = ship.destinationY;
      }
      detachRouteSlot(state, ship);
      if (action === WarshipAction.movingToAttack) return false;
      if (ship.actionState === WarshipAction.patrolling) ship.shipOrder = ShipOrder.patrol;
      if (ship.actionState !== WarshipAction.hunting) return false;
      ship.shipOrder = ShipOrder.seek;
      command.active = false;
      return true;
    }
    default:
      return false;
  }
}

/**
 * Gives the selected transport its target from a map press (native UnitTransportTargetInput): it sails to the farthest
 * water on the line to the tile, flees that way while evading, sails to a legion to take it aboard or to a landing
 * point to put its legion ashore. Embarking, landing and evading orders end the window's active state and give way to the
 * city window.
 * @param {Object} state city state with walkers, formations and grids
 * @param {{window: number, id: number, active: boolean}} command open transport window; `active` may be cleared
 * @param {{x: number, y: number}|null} tile pressed grid tile, or null off the map; the ship takes its map coordinates
 * @param {number} cursor cursor selector shown at the press
 * @returns {boolean} true when the city window follows, false while the command window stays
 */
export function transportTargetInput(state, command, tile, cursor) {
  if (commandsLocked(state)) return false;
  const id = command.id;
  const ship = state.walkers[id];
  if (id <= 0 || !ship || ship.actionState === TransportShipAction.waitingAtBuilding || !tile) return true;
  if (command.active) {
    if (cursor === EMBARK_CURSOR) ship.actionState = TransportShipAction.sailingToLegion;
    if (cursor === LAND_CURSOR) ship.actionState = TransportShipAction.sailingToLanding;
  }
  const aim = mapTileOfGrid(tile.x, tile.y, state.gridStart ?? 0);
  const water = () => waterFarthestOnLine(state, ship.x, ship.y, aim.x, aim.y);
  switch (ship.actionState) {
    case TransportShipAction.moving: case TransportShipAction.sailingToDock: case TransportShipAction.holdingPosition: {
      const point = water();
      ship.destinationX = point.x;
      ship.destinationY = point.y;
      detachRouteSlot(state, ship);
      return false;
    }
    case TransportShipAction.evading: {
      const point = water();
      ship.destinationX = point.x;
      ship.destinationY = point.y;
      const facing = unitTargetDirection(ship.x, ship.y, point.x, point.y);
      if (facing.status !== PERCENTAGE_SCALE_OK) return false;
      ship.direction = facing.direction;
      ship.shipOrder = ShipOrder.evade;
      detachRouteSlot(state, ship);
      command.active = false;
      return true;
    }
    case TransportShipAction.sailingToLegion: {
      const point = water();
      const group = legionAtGridIndex(state, tileIndex(tile));
      if (group === 0) {
        ship.destinationX = point.x;
        ship.destinationY = point.y;
      } else {
        const land = landFarthestOnLine(state, aim.x, aim.y, point.x, point.y);
        if (legionMoveTo(state, land.x, land.y, group, false)) {
          ship.shipFormationId = group;
          ship.destinationX = point.x;
          ship.destinationY = point.y;
          detachRouteSlot(state, ship);
        }
      }
      command.active = false;
      return true;
    }
    case TransportShipAction.sailingToLanding:
      if (!ship.hasLegionAboard) return false;
      if (((state.grids?.terrain?.[tileIndex(tile)] ?? 0) & TERRAIN_WATER) === 0) {
        const point = water();
        ship.destinationX = point.x;
        ship.destinationY = point.y;
        ship.shipLandingX = aim.x;
        ship.shipLandingY = aim.y;
        detachRouteSlot(state, ship);
      }
      command.active = false;
      return true;
    default:
      return false;
  }
}
