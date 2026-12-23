/**
 * Player soldiers (infantry, archers, charioteers) and the standard bearer of a legion. The soldier action moves each
 * soldier to its spot in the legion layout, marches it to the ordered tile, charges, returns it to its rest spot at the
 * standard, dismisses it to the fort or lets it retreat. The standard bearer carries the legion flag and follows the
 * legion or its ship. WALKER_UPDATES maps the walker type ids to their updates.
 *
 * Original owners: game/walker/SoldierLive.c (WalkerSoldierActionLive: the spot choice, the rest, return, dismiss,
 * march and charge states, and the walk image), game/walker/StandardBearerLive.c (WalkerStandardBearerActionLive),
 * game/walker/WalkerMotionIds.h (SoldierAction); the enemy tick (game/walker/SoldierTickLive.c) is soldierTick.js.
 *
 * Melee and corpse ticks are delegated to state.soldierHooks (combat.js); the ferry drown defaults to removeSoldier
 * (native SoldierRemove). The tile attach and detach and the slot release are hooks of state.soldierHooks (hostConfig.js);
 * the combat states (charge engaging, deployed, mopping up, attack, academy, ferry) run through hooks.otherAction
 * (playerSoldierCombat.js), which returns true when a charging ranged soldier has its target in range. The move step
 * uses hooks.move when supplied, otherwise routeTick.
 */
import { WalkerState } from "../cityState.js";
import { moveAtTypeSpeed, RouteKind, WalkerDirection } from "../walkers.js";
import { FormationLayout } from "./formationIds.js";
import { SOLDIER_FORMATION_SPOTS, SOLDIER_TURN_OFFSETS, SOLDIER_CORPSE_FRAMES } from "./soldierTables.js";
import { SoldierImageGroup, StandardBearerImageGroup, chariotChargeOffset } from "../walkerImages.js";

/** Walker type ids of the soldiers and the standard bearer (game/walker/WalkerTypeIds.h). */
export const SOLDIER_TYPES = Object.freeze({ archer: 11, infantry: 12, charioteer: 13 });
export const STANDARD_BEARER_TYPE = 14;

/** Walker terrain usage (TerrainUsageIds.h): the legion route and the any-terrain usage of the standard bearer. */
const TERRAIN_USAGE_ANY = 0;
const TERRAIN_USAGE_LEGION = 9;
/** Terrain flags that drown a walker on a ferry tile: bit 2 and bit 16 of the terrain word. */
const TERRAIN_FERRY_MASK = 65540;
/** Formation state of a company in use (BuildingStateInUse). */
const FORMATION_IN_USE = 1;
/** Walker action states shared with other walker types (WalkerMotionIds.h). */
const WALKER_ACTION_DYING = 4;
const WALKER_ACTION_FIGHTING = 5;

/** Soldier action states (game/walker/WalkerMotionIds.h SoldierAction). */
export const SoldierAction = Object.freeze({
  retreating: 3,
  moppingUp: 14,
  atRest: 8,
  returningToRest: 9,
  goingToAcademy: 13,
  joiningLegion: 22,
  dismissed: 10,
  marching: 11,
  deployed: 12,
  onShip: 18,
  charging: 19,
  chargeEngaging: 20,
  attacking: 21,
  leavingForKingdom: 15,
  returningFromKingdom: 16,
  awayInKingdom: 17,
});

/** Native image groups of the archer (ImageGroupArcherWalk, Corpse, Attack and their alternates). */
const ARCHER_GROUPS = Object.freeze({
  walk: 100, corpse: 101, attack: 102, walkAlternate: 253, corpseAlternate: 254, attackAlternate: 255,
});
/** Native image groups of the infantry (ImageGroupInfantryWalk, Corpse, Attack and their alternates). */
const INFANTRY_GROUPS = Object.freeze({
  walk: 103, corpse: 104, attack: 105, walkAlternate: 257, corpseAlternate: 258, attackAlternate: 259,
});
/** Native image groups of the charioteer and its cart (the infantry formation group). */
const CHARIOT_GROUPS = Object.freeze({
  walk: 106, corpse: 107, attack: 108, walkAlternate: 266, corpseAlternate: 267, attackAlternate: 268, cart: 152,
});
/** Cart offset [x, y] of a charioteer by image direction (native chariotCartOffsets). */
const CHARIOT_CART_OFFSETS = Object.freeze([
  [22, -18], [27, -3], [23, 17], [0, 11], [-21, 17], [-25, -1], [-23, -17], [0, -12],
]);
/** Attack steps below this value are the throw images (native Infantry, type 12); the fight images start at it. */
const INFANTRY_TYPE = 12;
/** Image offset of the idle shot of an archer within its attack group (88, the stance without a throw). */
const ARCHER_IDLE_SHOT_IMAGE = 88;

/** Layout rows of the charioteer in the two moving layouts (SoldierChariotLayoutWide and Deep). */
const CHARIOT_LAYOUT_WIDE = 13;
const CHARIOT_LAYOUT_DEEP = 14;
/** Spots per layout row and the first turn-offset index of an alternative point (SoldierAlternativePointBase). */
const SPOTS_PER_LAYOUT = 16;
const ALTERNATIVE_POINT_BASE = 3;
/** Alternative point index at which the charge gives up (the byte index passes 168). */
const CHARGE_LAST_POINT = 168;
/** Alternative point index at which the march gives up (the byte index passes 168, the native check is below 169). */
const MARCH_LAST_POINT = 168;
/** Walk frames of a soldier before it wraps to frame 0 (the native check is above 11). */
const SOLDIER_FRAME_LAST = 11;
/** Facings of a walking figure (eight per frame) and the map row stride of the city grid (228 cells). */
const DIRECTION_COUNT = 8;
const MAP_ROW_STRIDE = 228;
/** Tiles marched before the charge doubles the speed and the count from which it stops doubling. */
const CHARGE_BOOST_FROM = 5;
const CHARGE_BOOST_TO = 20;
/** Order ticks after which a move order clears (the native check is above 2000). */
const MOVE_ORDER_LIMIT = 2000;
/** Frames of the standard flag animation before the wrap (FlagFrames). */
const FLAG_FRAMES = 16;
/** Tile subdivision and centre used to place a walker in cross-country coordinates. */
const TILE_SUBDIVISION = 15;
const TILE_CENTRE = 7;
/** Pole image offsets of the standard by walker type (infantry 0, charioteers 18, others 9; all in place adds 8). */
const POLE_OFFSET_INFANTRY = 0;
const POLE_OFFSET_CHARIOTS = 18;
const POLE_OFFSET_OTHER = 9;
const POLE_OFFSET_IN_PLACE = 8;
/** Standard flag image: the flag image minus morale / 5 plus this base. */
const FLAG_IMAGE_BASE = 20;

/**
 * Returns the spot row of a formation layout for a walker type: a charioteer uses its own rows for the wide and deep
 * layouts, every other type uses the layout as row.
 * @param {number} type walker type id
 * @param {number} layout formation layout number
 * @returns {number} row index of the spot table
 */
export function spotRow(type, layout) {
  if (type === SOLDIER_TYPES.charioteer) {
    if (layout === FormationLayout.TightLine) return CHARIOT_LAYOUT_WIDE;
    if (layout === FormationLayout.TightLineTurned) return CHARIOT_LAYOUT_DEEP;
  }
  return layout;
}

/**
 * Reads the spot of a soldier in a layout row (native spots[row * 16 + index]). Indexes past the table read as [0, 0].
 * @param {number} row spot row
 * @param {number} index index of the soldier in its formation
 * @returns {[number, number]} spot [x, y] relative to the formation origin
 */
export function spotOf(row, index) {
  return SOLDIER_FORMATION_SPOTS[row * SPOTS_PER_LAYOUT + index] ?? [0, 0];
}

/**
 * Reads the turn offset of an alternative destination point (native turns[index + 3]).
 * @param {number} alternative alternative point index (byte) of the walker
 * @returns {[number, number]} offset [x, y] in tiles
 */
export function turnOffsetOf(alternative) {
  return SOLDIER_TURN_OFFSETS[alternative + ALTERNATIVE_POINT_BASE] ?? [0, 0];
}

/**
 * Grid offset of a tile of the city grid (native gridStart + x + y * 228).
 * @param {{gridStart?: number}} state city state; gridStart defaults to 0
 * @param {number} x tile x
 * @param {number} y tile y
 * @returns {number} grid offset
 */
export function gridOffsetOf(state, x, y) {
  return (state.gridStart ?? 0) + x + y * MAP_ROW_STRIDE;
}

/**
 * Returns the hook of the soldier actions: the caller's override when present, else the default. Keeps the update free of
 * missing-function checks at each call site.
 * @param {{soldierHooks?: Object}} state city state
 * @param {string} name hook name
 * @param {Function} fallback default used when the hook is absent
 * @returns {Function} the hook to call
 */
export function hookOf(state, name, fallback) {
  const hook = state.soldierHooks ? state.soldierHooks[name] : undefined;
  return typeof hook === "function" ? hook : fallback;
}

/**
 * Removes a soldier from the city (native SoldierRemove): its walker record becomes dead. Used for the ferry drown.
 * @param {Object} _state city state (unused)
 * @param {Object} walker soldier walker record, updated in place
 */
function removeSoldier(_state, walker) {
  walker.state = WalkerState.Dead;
}

/**
 * Moves a walker one tick toward its destination tile (native GathererMove): the caller's hooks.move, else the route ticks
 * of the speed schedule.
 * @param {Object} state city state with grids and soldierHooks
 * @param {Object} walker walker record, updated in place
 * @param {number} speed figure speed of the walker type (the speed mode)
 * @returns {void}
 */
export function moveStep(state, walker, speed) {
  const move = hookOf(state, "move", null);
  if (move) move(state, walker, speed);
  else {
    walker.destinationGridOffset = gridOffsetOf(state, walker.destinationX, walker.destinationY);
    moveAtTypeSpeed(state, walker, RouteKind.citizen, speed);
  }
}

/**
 * Advances a walker's frame counter: the soldier wraps after its 12th frame, the standard bearer after 16 frames.
 * @param {number} frame current frame (byte)
 * @param {number} last last frame before the wrap
 * @returns {number} next frame
 */
function nextFrame(frame, last) {
  const next = (frame + 1) & 255;
  return next > last ? 0 : next;
}

/**
 * Writes a walker to a tile (native PlaceAtTile of the standard bearer): position, grid offset and cross-country centre.
 * @param {{gridStart?: number}} state city state
 * @param {Object} walker walker record, updated in place
 * @param {number} x tile x
 * @param {number} y tile y
 * @returns {void}
 */
function placeAtTile(state, walker, x, y) {
  walker.x = x;
  walker.y = y;
  walker.gridOffset = gridOffsetOf(state, x, y);
  walker.crossCountryX = x * TILE_SUBDIVISION + TILE_CENTRE;
  walker.crossCountryY = y * TILE_SUBDIVISION + TILE_CENTRE;
}

/**
 * Returns the base image id of a native image group (runtime image ids are supplied by the caller), 0 when absent.
 * @param {{imageGroupBases?: Object<number, number>}} state city state
 * @param {number} group native image group number
 * @returns {number} first runtime image id of the group
 */
function groupBase(state, group) {
  const base = state.imageGroupBases ? state.imageGroupBases[group] : undefined;
  return base === undefined ? 0 : base;
}

/**
 * Image of a soldier (the UpdateImage tail of native WalkerSoldierActionLive). The facing follows the action: the
 * attack direction while fighting, the formation direction of a deployed line, else the walker direction (the previous
 * direction when it is a turn code), made relative to the city orientation. An archer takes its attack images from the
 * facing rotated two steps; a charioteer also draws its cart (group of the infantry formation) with the cart offsets.
 * Walk, corpse (corpse frame by wait tick / 2), fight, charge and idle-shot images follow the action and the attack
 * step; a walker on a ship draws nothing.
 * @param {{imageGroupBases?: Object<number, number>, orientation?: number, alternateImages?: boolean, formations: Array<Object>,
 *   walkers: Array<Object>, soldierHooks?: Object}} state city state
 * @param {Object} walker walker record, updated in place
 * @param {boolean} [inRange] whether the target was in missile range during the charge engaging step (native bVar6)
 * @returns {void}
 */
function updateSoldierImage(state, walker, inRange = false) {
  const alternate = Boolean(state.alternateImages);
  const orientation = state.orientation ?? 0;
  const formation = state.formations[walker.formationIndex];
  const action = walker.actionState;
  const attackStep = walker.attackImageOffset ?? 0;
  let archerSide = 0;
  let rawDirection;
  if (walker.type === SOLDIER_TYPES.archer) {
    if (walker.targetWalkerId !== 0 && action === SoldierAction.deployed) {
      const target = state.walkers[walker.targetWalkerId];
      walker.direction = hookOf(state, "targetDirection", () => walker.direction)(state, walker, target.x, target.y);
    }
    rawDirection = walker.direction > DIRECTION_COUNT - 1 ? walker.previousDirection : walker.direction;
    rawDirection -= orientation;
    archerSide = rawDirection + 2;
    if (archerSide > DIRECTION_COUNT - 1) archerSide = rawDirection - 6;
  } else if (action === WALKER_ACTION_FIGHTING) {
    rawDirection = walker.attackDirection - orientation;
  } else {
    let facing = walker.direction;
    const turning = facing > DIRECTION_COUNT - 1;
    if (formation.missileFired !== 0 && !(turning && walker.previousDirection > DIRECTION_COUNT - 1)) {
      if (turning) facing = walker.previousDirection;
    } else if (action === SoldierAction.deployed && walker.attackImageOffset === 0 && formation.direction < DIRECTION_COUNT) {
      facing = formation.direction;
    } else if (action === SoldierAction.deployed && walker.attackImageOffset === 0 && formation.directionDelay <= DIRECTION_COUNT - 1) {
      facing = formation.directionDelay;
    } else if (turning) {
      facing = walker.previousDirection;
    }
    rawDirection = facing - orientation;
  }
  let imageDirection = rawDirection;
  if (imageDirection < 0) imageDirection += DIRECTION_COUNT;
  if (imageDirection > DIRECTION_COUNT - 1) imageDirection -= DIRECTION_COUNT;
  const pick = (main, alt) => groupBase(state, alternate ? alt : main);
  const corpseFrame = SOLDIER_CORPSE_FRAMES[Math.trunc(walker.waitTicks / 2) & 255];
  const frameImage = (group) => group + walker.animationFrame * DIRECTION_COUNT + imageDirection;
  walker.cartImageId = 0;
  if (walker.type === SOLDIER_TYPES.archer) {
    const attack = pick(ARCHER_GROUPS.attack, ARCHER_GROUPS.attackAlternate);
    if (action === WALKER_ACTION_FIGHTING) {
      walker.imageId = attackStep < INFANTRY_TYPE ? attack + attackStep * DIRECTION_COUNT + archerSide : attack + archerSide;
    } else if (action === SoldierAction.deployed) {
      walker.imageId = attackStep === 0 || attackStep >= INFANTRY_TYPE
        ? attack + ARCHER_IDLE_SHOT_IMAGE + archerSide : attack + attackStep * DIRECTION_COUNT + archerSide;
    } else if (action === SoldierAction.chargeEngaging && inRange) {
      walker.imageId = attackStep !== 0 && attackStep < INFANTRY_TYPE
        ? attack + attackStep * DIRECTION_COUNT + archerSide : attack + ARCHER_IDLE_SHOT_IMAGE + archerSide;
    } else if (action === WALKER_ACTION_DYING) {
      walker.imageId = pick(ARCHER_GROUPS.corpse, ARCHER_GROUPS.corpseAlternate) + corpseFrame;
    } else {
      walker.imageId = frameImage(pick(ARCHER_GROUPS.walk, ARCHER_GROUPS.walkAlternate));
    }
  } else if (walker.type === SOLDIER_TYPES.infantry) {
    const attack = pick(INFANTRY_GROUPS.attack, INFANTRY_GROUPS.attackAlternate);
    if (action === WALKER_ACTION_FIGHTING) {
      walker.imageId = attackStep < INFANTRY_TYPE
        ? attack + imageDirection : attack + Math.trunc((attackStep - INFANTRY_TYPE) / 2) * DIRECTION_COUNT + imageDirection;
    } else if (action === WALKER_ACTION_DYING) {
      walker.imageId = pick(INFANTRY_GROUPS.corpse, INFANTRY_GROUPS.corpseAlternate) + corpseFrame;
    } else {
      walker.imageId = frameImage(pick(INFANTRY_GROUPS.walk, INFANTRY_GROUPS.walkAlternate));
    }
  } else if (walker.type === SOLDIER_TYPES.charioteer) {
    const attack = pick(CHARIOT_GROUPS.attack, CHARIOT_GROUPS.attackAlternate);
    const cart = CHARIOT_CART_OFFSETS[imageDirection];
    walker.cartImageId = groupBase(state, CHARIOT_GROUPS.cart) + walker.animationFrame * DIRECTION_COUNT + imageDirection;
    walker.cartOffsetX = cart[0];
    walker.cartOffsetY = cart[1];
    if (action === WALKER_ACTION_FIGHTING) {
      walker.imageId = attackStep < INFANTRY_TYPE
        ? attack + imageDirection : attack + Math.trunc((attackStep - INFANTRY_TYPE) / 2) * DIRECTION_COUNT + imageDirection;
    } else if (action === SoldierAction.deployed) {
      walker.imageId = pick(CHARIOT_GROUPS.walk, CHARIOT_GROUPS.walkAlternate) + imageDirection;
    } else if (action === SoldierAction.chargeEngaging && attackStep !== 0) {
      walker.imageId = attack + chariotChargeOffset(attackStep, imageDirection);
    } else if (action === WALKER_ACTION_DYING) {
      walker.imageId = pick(CHARIOT_GROUPS.corpse, CHARIOT_GROUPS.corpseAlternate) + corpseFrame;
    } else {
      walker.imageId = frameImage(pick(CHARIOT_GROUPS.walk, CHARIOT_GROUPS.walkAlternate));
    }
  }
  if (action === SoldierAction.onShip) {
    walker.imageId = 0;
    walker.cartImageId = 0;
  }
}

/**
 * Walk image group of a soldier type, the alternate group when the city uses alternate images.
 * @param {number} type walker type id
 * @param {boolean} alternate whether the city uses the alternate images
 * @returns {number} native image group number
 */
export function soldierWalkGroups(type, alternate) {
  const groups = alternate ? SoldierImageGroup.alternateWalk : SoldierImageGroup.walk;
  if (type === SOLDIER_TYPES.archer) return groups.archer;
  if (type === SOLDIER_TYPES.charioteer) return groups.charioteer;
  return groups.infantry;
}

/**
 * Chooses the spot row and offset of a soldier, the origin and the layout used by the rest and the march, as the
 * native action does before its state switch. Sets the formation position fields of the walker.
 * @param {Object} walker walker record, updated in place
 * @param {Object} formation formation record of the walker
 * @returns {void}
 */
function setFormationPosition(walker, formation) {
  const layout = walker.formationAtRest !== 0 || walker.actionState === SoldierAction.returningToRest
    ? FormationLayout.AtRest
    : formation.layout;
  const [x, y] = spotOf(spotRow(walker.type, layout), walker.indexInFormation);
  walker.formationPositionX = x + formation.homeX;
  walker.formationPositionY = y + formation.homeY;
}

/**
 * Sets the march destination of a soldier at its spot of the ordered tile, plus its alternative point and the grid offset.
 * @param {{gridStart?: number}} state city state
 * @param {Object} walker walker record, updated in place
 * @param {Object} formation formation record (orderX, orderY, layout)
 * @returns {void}
 */
function setMarchDestination(state, walker, formation) {
  const [sx, sy] = spotOf(spotRow(walker.type, formation.layout), walker.indexInFormation);
  walker.destinationX = sx + formation.orderX;
  walker.destinationY = sy + formation.orderY;
  if (walker.alternativeLocationIndex !== 0) {
    const [tx, ty] = turnOffsetOf(walker.alternativeLocationIndex);
    walker.destinationX += tx;
    walker.destinationY += ty;
  }
  walker.destinationGridOffset = gridOffsetOf(state, walker.destinationX, walker.destinationY);
}

/**
 * Returns a soldier to its rest spot at the standard (ReturnToRest and WalkToSpot of the native action): the move, and the
 * arrival at rest or the detach of a lost or rerouted route.
 * @param {Object} state city state
 * @param {Object} walker walker record, updated in place
 * @param {number} speed speed of the move
 * @returns {void}
 */
function returnToRest(state, walker, speed) {
  walker.waitTicks = 0;
  walker.formationAtRest = 1;
  walker.destinationX = walker.formationPositionX;
  walker.destinationY = walker.formationPositionY;
  walker.destinationGridOffset = gridOffsetOf(state, walker.destinationX, walker.destinationY);
  moveStep(state, walker, speed);
  if (walker.direction === WalkerDirection.arrived) {
    walker.actionState = SoldierAction.atRest;
    return;
  }
  detachIfRerouted(state, walker);
}

/**
 * Detaches a walker whose route is rerouted (direction 9, the native DetachRoute), or marks it dead when lost (10).
 * @param {Object} state city state with soldierHooks
 * @param {Object} walker walker record, updated in place
 * @returns {void}
 */
function detachIfRerouted(state, walker) {
  if (walker.direction === WalkerDirection.reroute) {
    hookOf(state, "detachSlot", () => {})(state, walker);
  } else if (walker.direction === WalkerDirection.lost) {
    walker.state = WalkerState.Dead;
  }
}

/**
 * Runs the soldier action of a walker that is marching to its ordered tile (native SoldierActionMarching).
 * @param {Object} state city state with grids, figureSpeeds and soldierHooks
 * @param {Object} walker walker record, updated in place
 * @param {Object} formation formation record of the walker
 * @param {number} speed figure speed of the walker type
 * @returns {void}
 */
function marchTick(state, walker, formation, speed) {
  walker.formationAtRest = 0;
  setMarchDestination(state, walker, formation);
  moveStep(state, walker, speed);
  if (walker.direction === WalkerDirection.arrived) {
    walker.actionState = formation.layout === FormationLayout.Charge ? SoldierAction.chargeEngaging : SoldierAction.deployed;
    walker.animationFrame = 0;
    return;
  }
  if (walker.direction === WalkerDirection.reroute) {
    hookOf(state, "detachSlot", () => {})(state, walker);
    return;
  }
  if (walker.direction === WalkerDirection.lost) {
    const previous = walker.alternativeLocationIndex;
    walker.alternativeLocationIndex = (previous + 1) & 255;
    if (((previous + 1) & 255) > MARCH_LAST_POINT) walker.state = WalkerState.Dead;
    walker.animationFrame = 0;
  }
}

/**
 * Runs the soldier action of a charging walker (native SoldierActionCharging): the march at double speed after five
 * tiles, the arrival at the charge engagement and the fall back to the column layout.
 * @param {Object} state city state with grids, figureSpeeds and soldierHooks
 * @param {Object} walker walker record, updated in place
 * @param {Object} formation formation record of the walker
 * @param {number} speed figure speed of the walker type
 * @returns {void}
 */
function chargeTick(state, walker, formation, speed) {
  walker.formationAtRest = 0;
  setMarchDestination(state, walker, formation);
  if (walker.x !== (walker.marchLastX | 0) || walker.y !== (walker.marchLastY | 0)) {
    walker.marchLastX = walker.x;
    walker.marchLastY = walker.y;
    walker.marchTilesMoved = (walker.marchTilesMoved | 0) + 1;
  }
  let step = speed;
  if (walker.marchTilesMoved > CHARGE_BOOST_FROM && walker.marchTilesMoved < CHARGE_BOOST_TO) step *= 2;
  moveStep(state, walker, step);
  if (walker.direction === WalkerDirection.arrived) {
    walker.actionState = SoldierAction.chargeEngaging;
    walker.animationFrame = 0;
    formation.layout = FormationLayout.Charge;
    walker.marchTilesMoved = 0;
    return;
  }
  if (walker.direction === WalkerDirection.reroute) {
    hookOf(state, "detachSlot", () => {})(state, walker);
    return;
  }
  if (walker.direction !== WalkerDirection.lost) {
    formation.layout = FormationLayout.Column;
    return;
  }
  const previous = walker.alternativeLocationIndex;
  walker.alternativeLocationIndex = (previous + 1) & 255;
  if (((previous + 1) & 255) > CHARGE_LAST_POINT) walker.state = WalkerState.Dead;
  walker.animationFrame = 0;
}

/**
 * Runs the soldier action of a walker dismissed to its fort (native SoldierActionDismissed): it walks to the source tile
 * and is removed on arrival.
 * @param {Object} state city state with grids, figureSpeeds and soldierHooks
 * @param {Object} walker walker record, updated in place
 * @param {number} speed figure speed of the walker type
 * @returns {void}
 */
function dismissTick(state, walker, speed) {
  walker.formationAtRest = 1;
  walker.destinationX = walker.sourceX;
  walker.destinationY = walker.sourceY;
  walker.destinationGridOffset = gridOffsetOf(state, walker.destinationX, walker.destinationY);
  moveStep(state, walker, speed);
  if (walker.direction === WalkerDirection.arrived) {
    walker.state = WalkerState.Dead;
    return;
  }
  detachIfRerouted(state, walker);
}

/**
 * Runs the walk of a soldier that leaves the city for a distant request (native SoldierActionLeavingForKingdom): it
 * walks to the kingdom exit; on arrival, or when rerouted or lost, it turns away, leaves its slot and its tile.
 * @param {Object} state city state with city kingdomExitX and kingdomExitY, grids and soldierHooks
 * @param {Object} walker soldier walker record, updated in place
 * @param {number} speed figure speed of the walker type
 * @returns {void}
 */
function leaveForKingdomTick(state, walker, speed) {
  walker.formationAtRest = 0;
  walker.destinationX = state.city?.kingdomExitX ?? walker.destinationX;
  walker.destinationY = state.city?.kingdomExitY ?? walker.destinationY;
  walker.destinationGridOffset = gridOffsetOf(state, walker.destinationX, walker.destinationY);
  moveStep(state, walker, speed);
  if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.reroute ||
      walker.direction === WalkerDirection.lost) {
    walker.actionState = SoldierAction.awayInKingdom;
    hookOf(state, "detachSlot", () => {})(state, walker);
    hookOf(state, "leaveTile", () => {})(state, walker);
  }
}

/**
 * Runs one soldier update: the frame and the figure speed, the move order timer, the spot of the walker, then the state
 * switch of the native action (fighting and dying, on ship, at rest, returning, retreating, dismissed, marching and
 * charging) and the walk image. Other states go to hooks.otherAction.
 * Original owner: game/walker/SoldierLive.c (WalkerSoldierActionLive).
 * @param {Object} state city state: walkers, formations, city (soldiers), grids, figureSpeeds, orientation
 * @param {Object} walker soldier walker record (type 11, 12 or 13), updated in place
 * @returns {void}
 */
export function updateSoldier(state, walker) {
  const hooks = state.soldierHooks || {};
  const terrain = state.grids && state.grids.terrain;
  if (terrain && (terrain[walker.gridOffset] & TERRAIN_FERRY_MASK) === TERRAIN_FERRY_MASK) {
    hookOf(state, "ferryDrown", removeSoldier)(state, walker);
    return;
  }
  walker.terrainUsage = TERRAIN_USAGE_LEGION;
  state.city.soldiers += 1;
  walker.animationFrame = nextFrame(walker.animationFrame, SOLDIER_FRAME_LAST);
  walker.cartImageId = 0;
  const formation = state.formations[walker.formationIndex];
  if (formation.state !== FORMATION_IN_USE) walker.actionState = WALKER_ACTION_DYING;
  const speed = (state.figureSpeeds && state.figureSpeeds[walker.type]) || 0;
  if (formation.moveOrderActive !== 0) {
    const ticks = formation.moveOrderTicks;
    formation.moveOrderTicks = ticks + 1;
    if (ticks > MOVE_ORDER_LIMIT) formation.moveOrderActive = 0;
  }
  setFormationPosition(walker, formation);
  const action = walker.actionState;
  let inRange = false;
  if (action === WALKER_ACTION_FIGHTING) {
    hookOf(state, "melee", () => {})(state, walker);
  } else if (action === WALKER_ACTION_DYING) {
    hookOf(state, "corpseTick", () => {})(state, walker);
  } else if (action === SoldierAction.onShip) {
    walker.waitTicks = 0;
    walker.formationAtRest = 0;
  } else if (action === SoldierAction.atRest) {
    hookOf(state, "refreshTile", () => {})(state, walker);
    walker.waitTicks = 0;
    walker.formationAtRest = 1;
    walker.animationFrame = 0;
    if (walker.x !== walker.formationPositionX || walker.y !== walker.formationPositionY) {
      walker.actionState = SoldierAction.returningToRest;
    }
  } else if (action === SoldierAction.returningToRest) {
    returnToRest(state, walker, speed);
  } else if (action === SoldierAction.retreating) {
    if (formation.shipWalkerId === 0) returnToRest(state, walker, speed);
  } else if (action === SoldierAction.dismissed) {
    dismissTick(state, walker, speed);
  } else if (action === SoldierAction.marching) {
    marchTick(state, walker, formation, speed);
  } else if (action === SoldierAction.charging) {
    chargeTick(state, walker, formation, speed);
  } else if (action === SoldierAction.leavingForKingdom) {
    leaveForKingdomTick(state, walker, speed);
  } else if (action === SoldierAction.awayInKingdom) {
    walker.isGhost = 1;
    walker.formationAtRest = 1;
  } else if (action === SoldierAction.returningFromKingdom) {
    walker.isGhost = 0;
    returnToRest(state, walker, speed);
  } else {
    inRange = hookOf(state, "otherAction", () => false)(state, walker) === true;
  }
  updateSoldierImage(state, walker, inRange);
}

/**
 * Runs the standard bearer of a legion (native WalkerStandardBearerActionLive): the flag frame, the place of the bearer
 * (the fort, the walker the legion follows, or the ordered tile), the flag image and the pole image.
 * Original owner: game/walker/StandardBearerLive.c.
 * @param {Object} state city state: walkers, formations, imageGroupBases, detachTile and attachTile hooks
 * @param {Object} walker standard bearer walker record, updated in place
 * @returns {void}
 */
export function updateStandardBearer(state, walker) {
  walker.terrainUsage = TERRAIN_USAGE_ANY;
  walker.animationFrame = nextFrame(walker.animationFrame, FLAG_FRAMES - 1);
  hookOf(state, "detachTile", () => {})(state, walker);
  const formation = state.formations[walker.formationIndex];
  const followed = formation.shipWalkerId;
  if (formation.isAtFort !== 0) {
    placeAtTile(state, walker, formation.homeX, formation.homeY);
  } else if (followed !== 0) {
    const leader = state.walkers[followed];
    walker.x = leader.x;
    walker.y = leader.y;
    walker.gridOffset = gridOffsetOf(state, walker.x, walker.y);
    walker.crossCountryX = leader.crossCountryX;
    walker.crossCountryY = leader.crossCountryY;
    walker.progressOnTile = leader.progressOnTile;
    walker.direction = leader.direction;
  } else {
    placeAtTile(state, walker, formation.orderX, formation.orderY);
  }
  hookOf(state, "attachTile", () => {})(state, walker);
  walker.imageId = groupBase(state, StandardBearerImageGroup.flag) - Math.trunc(formation.morale / 5) + FLAG_IMAGE_BASE;
  let pole = POLE_OFFSET_OTHER;
  if (formation.walkerType === SOLDIER_TYPES.infantry) pole = POLE_OFFSET_INFANTRY;
  else if (formation.walkerType === SOLDIER_TYPES.charioteer) pole = POLE_OFFSET_CHARIOTS;
  const poleBase = groupBase(state, StandardBearerImageGroup.pole) + pole;
  walker.cartImageId = formation.allMembersInPlace === 0
    ? poleBase + (walker.animationFrame >> 1)
    : poleBase + POLE_OFFSET_IN_PLACE;
}

/**
 * Walker updates of the soldiers and the standard bearer, keyed by walker type id; the walker tick uses them instead of
 * the generic route step.
 * @type {Readonly<Record<number, (state: Object, walker: Object) => void>>}
 */
export const WALKER_UPDATES = Object.freeze({
  [SOLDIER_TYPES.archer]: updateSoldier,
  [SOLDIER_TYPES.infantry]: updateSoldier,
  [SOLDIER_TYPES.charioteer]: updateSoldier,
  [STANDARD_BEARER_TYPE]: updateStandardBearer,
});

