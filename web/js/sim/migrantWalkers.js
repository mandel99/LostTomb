/**
 * Walker actions of immigrants, emigrants and the homeless: the state machines of walker types 1 (immigrant),
 * 2 (emigrant) and 3 (homeless), run by the city tick instead of the generic route tick.
 * Original owners: game/walker/MigrantActionsLive.c (WalkerImmigrantAction, WalkerEmigrantAction,
 * WalkerHomelessAction) and game/walker/WalkerMotionIds.h (directions) and WalkerActionIds.h (actions).
 *
 * Movement is the walker speed schedule of the type into the route tick (WalkerSpeedScheduleLive, moveWalker). The
 * walk from the road into the house is the cross-country advance (advanceCrossCountry). A fighting walker runs the
 * melee tick and a dying walker its wait tick (combat.js). A rerouted or redirected walker gives up its route slot
 * (WalkerDetachSlotLink, walkerRouteSlots.js).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { DIRECTION_COUNT, PROGRESS_PER_TILE, WalkerDirection } from "./walkers.js";
import { moveWalker, rawImageFacing, setImage } from "./walkerTypes/common.js";
import { meleeTick, corpseWaitTick } from "./military/combat.js";
import { TerrainUsage } from "./routeSearch.js";
import { advanceCrossCountry } from "./pyramidLevelling.js";
import { setCrossCountry } from "./military/projectiles.js";
import { detachRouteSlot } from "./walkerRouteSlots.js";
import { sweepHasPassed, sweepOfState } from "./mapSweep.js";
import { MIGRANT_CORPSE_OFFSETS, CART_OFFSETS } from "./walkerImages.js";
import {
  MigrantAction, addDisplacedToCensus, changeCityPopulation, gridOffsetOf, houseCapacity, isHouseType,
  isPlagued, joinHouse, limitWalkerGroup, num, roadNear,
} from "./migration.js";

/** Animation frames of a migrant walker (the frame wraps at this count). */
const ANIMATION_FRAMES = 12;
/** Ticks an emigrant waits at home before it leaves (MigrantActionStart of WalkerEmigrantAction). */
const EMIGRANT_WAIT_TICKS = 5;
/** Ticks a homeless walker waits before it looks for a house. */
const HOMELESS_WAIT_TICKS = 51;
/** Ticks a homeless walker that leaves the city waits before it looks for a house again. */
const HOMELESS_RETRY_TICKS = 30;
/** Road search distance of a house (the house footprint plus two tiles). */
const HOUSE_ROAD_DISTANCE = 2;
/** Road search distance of a walker at home. */
const HOME_ROAD_DISTANCE = 5;
/** Cells per grid row (native 228). */
const GRID_ROW = 228;
/** Walk and corpse image groups of each migrant, the swimming and drowning groups (also behind the river of blood) and the wreck. */
const MigrantImages = Object.freeze({
  immigrant: Object.freeze({ walk: 53, corpse: 54 }),
  emigrant: Object.freeze({ walk: 41, corpse: 42 }),
  homeless: Object.freeze({ walk: 51, corpse: 52 }),
});
const WaterImages = Object.freeze({ swim: 177, drown: 178, swimSwept: 705, drownSwept: 706, sunk: 588 });
/** Frames of the drowning before the last picture sequence, and the pictures of that sequence. */
const DROWN_TICKS = 33;
const SUNK_FRAMES = 23;
/** Water flag of the terrain grid (native TerrainFlagWater). */
const TERRAIN_WATER = 4;
/** Walker actions that the migrant state machines do not run (WalkerActionIds.h). */
const WalkerAction = Object.freeze({ dying: 4, fighting: 5 });

/**
 * Sets the walker up to cross open ground to its destination tile (native CrossCountryToDestination): the pixel line
 * starts where the walker stands and ends at the destination tile origin.
 * @param {Object} walker walker record with destinationX and destinationY (the cross-country setup is updated)
 * @returns {void}
 */
function crossCountryToDestination(walker) {
  setCrossCountry(walker, num(walker.crossCountryX), num(walker.crossCountryY),
    walker.destinationX * PROGRESS_PER_TILE, walker.destinationY * PROGRESS_PER_TILE, false);
}

/**
 * Sets the cross-country walk of a walker to a house: the destination is the house origin tile (native
 * destinationX and destinationY from the house x and y).
 * @param {Object} state city state with the map origin
 * @param {Object} walker walker record (destination and cross-country setup are updated)
 * @param {Object} house house building record
 * @returns {void}
 */
function crossCountryToHouse(state, walker, house) {
  setDestinationTile(state, walker, house.x, house.y);
  crossCountryToDestination(walker);
}

/**
 * Sets the destination of a walker to a map tile (native destinationX and destinationY). The grid offset is kept
 * with it for the route tick; no route, direction or progress is touched (native SetRoadDestination does not).
 * @param {Object} state city state with the map origin
 * @param {Object} walker walker record (destinationX, destinationY and destinationGridOffset are updated)
 * @param {number} x map tile x
 * @param {number} y map tile y
 * @returns {void}
 */
function setDestinationTile(state, walker, x, y) {
  walker.destinationX = num(x);
  walker.destinationY = num(y);
  walker.destinationGridOffset = gridOffsetOf(walker.destinationX, walker.destinationY, state.mapOrigin ?? state.gridStart ?? 0);
}

/**
 * Sets the destination of a walker to a road tile found by roadNear (native SetRoadDestination). The road search
 * returns a grid offset, and its map tile is read from the grid start that search uses.
 * @param {Object} state city state with gridStart
 * @param {Object} walker walker record (destination is updated)
 * @param {number} road grid offset of the road tile (roadNear result, not negative)
 * @returns {void}
 */
function setRoadDestination(state, walker, road) {
  const tile = road - num(state.gridStart);
  walker.destinationX = tile % GRID_ROW;
  walker.destinationY = Math.floor(tile / GRID_ROW);
  walker.destinationGridOffset = road;
}

/**
 * Whether a migrant swims: it stands on water without a bridge piece (native InWater).
 * @param {Object} state city state with grids
 * @param {Object} walker walker record
 * @returns {boolean} true in open water
 */
function inWater(state, walker) {
  return ((state.grids?.terrain?.[walker.gridOffset] ?? 0) & TERRAIN_WATER) !== 0
    && (state.grids.tileDirection?.[walker.gridOffset] ?? 0) === 0;
}

/**
 * Image tail of the migrants (native SwimImage, DrownImage, CorpseImage, WalkImage): the facing comes from the direction
 * alone. A drowning or swimming migrant shows no cart.
 * @param {Object} state city state with the orientation and the map sweep
 * @param {Object} walker walker record
 * @param {boolean} water whether the walker stood in open water at the start of the tick
 * @param {{walk: number, corpse: number}} groups image groups of the walker
 * @returns {void}
 */
function migrantImage(state, walker, water, groups) {
  const facing = rawImageFacing(walker, state);
  const waited = num(walker.waitTicks);
  if (walker.actionState === WalkerAction.dying) {
    if (!water) {
      setImage(walker, groups.corpse, MIGRANT_CORPSE_OFFSETS[Math.trunc(waited / 2) & (MIGRANT_CORPSE_OFFSETS.length - 1)]);
    } else {
      if (waited < DROWN_TICKS) {
        setImage(walker, sweepHasPassed(sweepOfState(state), walker.x) ? WaterImages.drownSwept : WaterImages.drown,
          Math.trunc(waited / 3) + Math.trunc(facing / DIRECTION_COUNT));
      } else {
        setImage(walker, WaterImages.sunk, Math.min(waited - DROWN_TICKS, SUNK_FRAMES - 1));
      }
      walker.cartImageId = 0;
    }
  } else if (water) {
    setImage(walker, sweepHasPassed(sweepOfState(state), walker.x) ? WaterImages.swimSwept : WaterImages.swim,
      Math.trunc(walker.animationFrame / 3) * DIRECTION_COUNT + facing);
    walker.cartImageId = 0;
  } else {
    setImage(walker, groups.walk, walker.animationFrame * DIRECTION_COUNT + facing);
  }
}

/**
 * Advances the animation frame of a walker, wrapping at ANIMATION_FRAMES.
 * @param {Object} walker walker record (animationFrame is updated)
 * @returns {void}
 */
function advanceFrame(walker) {
  walker.animationFrame = ((num(walker.animationFrame) + 1) & 255);
  if (walker.animationFrame >= ANIMATION_FRAMES) walker.animationFrame = 0;
}

/**
 * Moves a walker along its route for one tick at its type speed when the city has grids (native
 * WalkerSpeedScheduleLive): the walker heads for its destinationX and destinationY, as the native record keeps them
 * (a saved game of the original holds no other destination for a migrant).
 * @param {Object} state city state with grids and figureSpeeds
 * @param {Object} walker walker record
 * @returns {void}
 */
function moveAlongRoute(state, walker) {
  if (!state.grids) return;
  moveWalker(state, walker, 1);
}

/**
 * Runs the fight or the dying wait of a migrant walker (native WalkerActionFighting and WalkerActionDying cases).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {boolean} true when the walker fights or dies, so the migrant action does not run
 */
function fightOrDie(state, walker) {
  if (walker.actionState === WalkerAction.fighting) meleeTick(state, walker);
  else if (walker.actionState === WalkerAction.dying) corpseWaitTick(state, walker);
  else return false;
  return true;
}

/** Search limit of the nearest-house query (HousePopulationClosestWithRoom starts its best distance here). */
const CLOSEST_HOUSE_LIMIT = 1000;

/**
 * Finds the nearest house that can take a homeless group (HousePopulationClosestWithRoom): in use, with a house
 * size, reachable from the entry (distanceFromEntry above zero), with room and without a walker already on the way.
 * Buildings are read up to the highest building id, as the native loop does. The distance is the larger of the two axis
 * distances; the first house wins ties.
 * @param {Object} state city state
 * @param {number} x point x
 * @param {number} y point y
 * @returns {number} building id of the house, or 0 when no house qualifies
 */
function closestHouseWithRoom(state, x, y) {
  let best = 0;
  let bestDistance = CLOSEST_HOUSE_LIMIT;
  // States without a highest id (tests, partial states) are read to the last building record.
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= highest; id += 1) {
    const house = state.buildings[id];
    if (!isLiveHouse(house) || num(house.distanceFromEntry) <= 0 || num(house.housePopulationRoom) <= 0 ||
        num(house.immigrantWalkerId) !== 0) continue;
    const distance = Math.max(Math.abs(num(house.x) - x), Math.abs(num(house.y) - y));
    if (distance < bestDistance) {
      bestDistance = distance;
      best = id;
    }
  }
  return best;
}

/**
 * Whether a house record is still a valid target of a migrant walker.
 * @param {Object} house building record or undefined
 * @returns {boolean} true when the house is in use and has a house size
 */
function isLiveHouse(house) {
  return Boolean(house) && house.state === BuildingState.InUse && num(house.houseSize) !== 0;
}

/**
 * Sends a homeless walker to a house: the house records the walker and the walker walks to its road.
 * @param {Object} state city state
 * @param {Object} walker homeless walker
 * @param {number} houseId house to go to
 * @returns {boolean} false when the house has no road
 */
function goToHouse(state, walker, houseId) {
  const house = state.buildings[houseId];
  const road = roadNear(state, num(house.x), num(house.y), num(house.size), HOUSE_ROAD_DISTANCE);
  if (road < 0) return false;
  house.immigrantWalkerId = walker.id;
  walker.targetBuildingId = houseId;
  walker.actionState = MigrantAction.walking;
  setRoadDestination(state, walker, road);
  walker.roamLength = 0;
  return true;
}

/**
 * Adds a homeless walker's group to a house (HomelessEnter in MigrantActionsLive.c).
 * @param {Object} state city state
 * @param {Object} walker homeless walker
 * @returns {void}
 */
function homelessEnter(state, walker) {
  const houseId = num(walker.targetBuildingId);
  const house = state.buildings[houseId];
  walker.state = WalkerState.Dead;
  if (houseId === 0 || !house || !isHouseType(house.buildingType) || isPlagued(house)) return;
  const capacity = houseCapacity(state, house);
  limitWalkerGroup(state, walker, houseId, capacity);
  if (num(house.housePopulation) === 0) {
    state.migrationHooks?.changeHouseType?.(state, houseId, BuildingType.HouseCrudeHut);
  }
  addDisplacedToCensus(state, state.currentCity, joinHouse(state, walker, houseId, capacity));
  house.immigrantWalkerId = 0;
}

/**
 * Runs one tick of an immigrant walker: it waits at the map entry, walks to its house and adds its group
 * to the house on arrival (WalkerImmigrantAction). The walker is removed when its house is gone.
 * @param {{buildings: Array<Object>, cities: Array<Object>, currentCity: number, grids?: Object}} state city state
 * @param {Object} walker immigrant walker record (updated in place)
 * @returns {void}
 */
export function updateImmigrant(state, walker) {
  walker.terrainUsage = TerrainUsage.any;
  walker.cartImageId = 0;
  const water = inWater(state, walker);
  const house = state.buildings[num(walker.targetBuildingId)];
  if (!isLiveHouse(house) || num(house.immigrantWalkerId) !== walker.id) {
    walker.state = WalkerState.Dead;
    return;
  }
  actImmigrant(state, walker);
  migrantImage(state, walker, water, MigrantImages.immigrant);
}

/**
 * The action step of an immigrant (the action switch of the native routine).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function actImmigrant(state, walker) {
  const house = state.buildings[num(walker.targetBuildingId)];
  advanceFrame(walker);
  const action = walker.actionState;
  if (fightOrDie(state, walker)) return;
  if (action === MigrantAction.start) {
    walker.isGhost = 1;
    walker.animationFrame = 0;
    walker.waitTicks = num(walker.waitTicks) - 1;
    if (walker.waitTicks > 0) return;
    const road = roadNear(state, num(house.x), num(house.y), num(house.size), HOUSE_ROAD_DISTANCE);
    if (road < 0) {
      walker.state = WalkerState.Dead;
      return;
    }
    walker.actionState = MigrantAction.walking;
    setRoadDestination(state, walker, road);
    walker.roamLength = 0;
    return;
  }
  if (action === MigrantAction.walking) {
    walker.isGhost = 0;
    moveAlongRoute(state, walker);
    if (walker.direction === WalkerDirection.reroute) {
      walker.actionState = MigrantAction.start;
      walker.waitTicks = 1;
      detachRouteSlot(state, walker);
    } else if (walker.direction === WalkerDirection.lost) {
      house.immigrantWalkerId = 0;
      house.distanceFromEntry = 0;
      walker.state = WalkerState.Dead;
    } else if (walker.direction === WalkerDirection.arrived) {
      walker.actionState = MigrantAction.entering;
      crossCountryToHouse(state, walker, house);
      walker.roamLength = 0;
    }
    return;
  }
  if (action === MigrantAction.entering) {
    const houseId = num(walker.targetBuildingId);
    walker.useCrossCountry = 1;
    walker.isGhost = 1;
    if (advanceCrossCountry(state, walker) === 1) {
      const capacity = houseCapacity(state, house);
      walker.state = WalkerState.Dead;
      limitWalkerGroup(state, walker, houseId, capacity);
      if (num(house.housePopulation) === 0 && !state.housesFrozen) {
        state.migrationHooks?.changeHouseType?.(state, houseId, BuildingType.HouseCrudeHut);
      }
      if (!isPlagued(house)) {
        changeCityPopulation(state, state.currentCity, joinHouse(state, walker, houseId, capacity));
      }
      house.immigrantWalkerId = 0;
    }
    walker.isGhost = num(walker.crossCountryTerrainTimer) !== 0 ? 1 : 0;
    return;
  }
  walker.actionState = MigrantAction.start;
}

/**
 * Runs one tick of an emigrant walker: it waits at home, walks to a road, then leaves by the kingdom entry
 * (WalkerEmigrantAction). Without a road within reach the walker dies.
 * @param {{grids?: Object, cities: Array<Object>, currentCity: number}} state city state
 * @param {Object} walker emigrant walker record (updated in place)
 * @returns {void}
 */
export function updateEmigrant(state, walker) {
  const water = inWater(state, walker);
  actEmigrant(state, walker);
  migrantImage(state, walker, water, MigrantImages.emigrant);
  if (walker.actionState === MigrantAction.entering) {
    // On its way to the kingdom entry the native emigrant keeps the cart offsets of the far side of its facing.
    let far = rawImageFacing(walker, state) + DIRECTION_COUNT / 2;
    if (far >= DIRECTION_COUNT) far -= DIRECTION_COUNT;
    [walker.cartOffsetX, walker.cartOffsetY] = CART_OFFSETS[far];
  }
}

/**
 * The action step of an emigrant (the action switch of the native routine).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function actEmigrant(state, walker) {
  walker.terrainUsage = TerrainUsage.any;
  walker.cartImageId = 0;
  advanceFrame(walker);
  const action = walker.actionState;
  if (fightOrDie(state, walker)) return;
  if (action === MigrantAction.start) {
    walker.isGhost = 1;
    walker.animationFrame = 0;
    walker.waitTicks = num(walker.waitTicks) + 1;
    if (walker.waitTicks < EMIGRANT_WAIT_TICKS) return;
    const road = roadNear(state, num(walker.x), num(walker.y), 1, HOME_ROAD_DISTANCE);
    walker.actionState = MigrantAction.walking;
    // Without a road the native walker dies; its stale road result is not kept, as the dead walker is removed.
    if (road < 0) {
      walker.state = WalkerState.Dead;
      return;
    }
    setRoadDestination(state, walker, road);
    crossCountryToDestination(walker);
    walker.roamLength = 0;
    return;
  }
  if (action === MigrantAction.walking) {
    walker.useCrossCountry = 1;
    walker.isGhost = 1;
    if (advanceCrossCountry(state, walker) === 1) {
      const city = state.cities[state.currentCity];
      walker.actionState = MigrantAction.entering;
      setDestinationTile(state, walker, city.kingdomEntryX, city.kingdomEntryY);
      walker.roamLength = 0;
      walker.progressOnTile = PROGRESS_PER_TILE;
    }
    walker.isGhost = num(walker.crossCountryTerrainTimer) !== 0 ? 1 : 0;
    return;
  }
  if (action === MigrantAction.entering) {
    walker.useCrossCountry = 0;
    walker.isGhost = 0;
    moveAlongRoute(state, walker);
    if (walker.direction === WalkerDirection.arrived ||
        walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
      walker.state = WalkerState.Dead;
    }
    return;
  }
  walker.actionState = MigrantAction.start;
}

/**
 * Runs one tick of a homeless walker: it waits, looks for a house with room, walks there and joins it; without
 * one it leaves the city and tries again from the kingdom exit (WalkerHomelessAction).
 * @param {{buildings: Array<Object>, cities: Array<Object>, currentCity: number, grids?: Object}} state city state
 * @param {Object} walker homeless walker record (updated in place)
 * @returns {void}
 */
export function updateHomeless(state, walker) {
  const water = inWater(state, walker);
  actHomeless(state, walker);
  migrantImage(state, walker, water, MigrantImages.homeless);
}

/**
 * The action step of a homeless walker (the action switch of the native routine).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @returns {void}
 */
function actHomeless(state, walker) {
  advanceFrame(walker);
  walker.terrainUsage = TerrainUsage.preferRoads;
  const action = walker.actionState;
  if (fightOrDie(state, walker)) return;
  if (action === MigrantAction.start) {
    walker.animationFrame = 0;
    walker.waitTicks = num(walker.waitTicks) + 1;
    if (walker.waitTicks <= HOMELESS_WAIT_TICKS) return;
    const houseId = closestHouseWithRoom(state, num(walker.x), num(walker.y));
    if (houseId === 0) {
      const city = state.cities[state.currentCity];
      walker.actionState = MigrantAction.leaving;
      setDestinationTile(state, walker, city.kingdomExitX, city.kingdomExitY);
      walker.roamLength = 0;
      walker.waitTicks = 0;
    } else if (!goToHouse(state, walker, houseId)) {
      walker.state = WalkerState.Dead;
    }
    return;
  }
  if (action === MigrantAction.walking) {
    walker.isGhost = 0;
    moveAlongRoute(state, walker);
    const house = state.buildings[num(walker.targetBuildingId)];
    if (walker.direction === WalkerDirection.reroute || walker.direction === WalkerDirection.lost) {
      walker.state = WalkerState.Dead;
      if (house) house.immigrantWalkerId = 0;
    } else if (walker.direction === WalkerDirection.arrived) {
      walker.actionState = MigrantAction.entering;
      if (house) crossCountryToHouse(state, walker, house);
      walker.roamLength = 0;
    }
    return;
  }
  if (action === MigrantAction.leaving) {
    moveAlongRoute(state, walker);
    if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.lost) {
      walker.state = WalkerState.Dead;
    } else if (walker.direction === WalkerDirection.reroute) {
      detachRouteSlot(state, walker);
    }
    walker.waitTicks = num(walker.waitTicks) + 1;
    if (walker.waitTicks > HOMELESS_RETRY_TICKS) {
      walker.waitTicks = 0;
      const houseId = closestHouseWithRoom(state, num(walker.x), num(walker.y));
      if (houseId > 0 && goToHouse(state, walker, houseId)) detachRouteSlot(state, walker);
    }
    return;
  }
  if (action === MigrantAction.entering) {
    walker.useCrossCountry = 1;
    walker.isGhost = 1;
    if (advanceCrossCountry(state, walker) === 1) homelessEnter(state, walker);
    return;
  }
  walker.actionState = MigrantAction.start;
}
