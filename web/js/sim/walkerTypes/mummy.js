/**
 * The mummy walker of the mummies event and its spawn (the spawn effect of the god effects). A mummy roams from a
 * temple, mortuary or tomb; when it fights and its opponent is gone, it raises another mummy at the opponent's tile,
 * up to the mummy limit; it dies when its roam length is used up and no road is near.
 *
 * Original owners: game/walker/MummyLive.c (WalkerMummyActionLive, MummyAttack), game/religion/EffectSpawnLive.c
 * (EffectSpawnLive), game/building/SpecialAccess.c (BuildingSpecialRoadNearby), game/platform/WindowsSimulation.c
 * (CheatSpawnEffect, image groups).
 *
 * The corpse wait and the melee are the shared combat steps (GathererWait, WalkerMelee) unless state.walkerHooks
 * supplies others; a roaming mummy takes a service roam step on every second animation frame (RoamUpdate), and the
 * mummy raised by an attack starts at a patrol target (MiscPatrol).
 */
import { WalkerState } from "../cityState.js";
import { BuildingType } from "../buildMenu.js";
import { roamTick } from "../walkers.js";
import { corpseWaitTick, meleeTick } from "../military/combat.js";
import { createWalkerRecord, findRoadWithin as findRoadRings, patrolSetTarget } from "../walkerSpawn.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { setDead, setImage, advanceAnimation, findRoadWithin } from "./common.js";

/** Walker type id of the mummy (game/walker/WalkerTypeIds.h). */
export const MUMMY_TYPE = 109;
/** Mummy action: roaming (game/walker/WalkerActionIds.h MummyActionRoaming); dying and fighting are shared states. */
export const MummyAction = Object.freeze({ roaming: 9 });
/** Image groups of the mummy (game/assets/ImageGroups.h). */
export const MUMMY_IMAGES = Object.freeze({ walk: 699, corpse: 700, attack: 701 });
/** Shared motion states (WalkerMotionIds.h dying 4, fighting 5) and the alive state of the walker table. */
const DYING = 4;
const FIGHTING = 5;
/** Walk frames of the mummy (MummyFrames) and the open-terrain use (TerrainUsageOpenTerrain). */
const MUMMY_FRAMES = 24;
const TERRAIN_USAGE_OPEN = 6;
/** Frames of the death image per tick pair and its cap (the native frame is waitTicks / 2, at most 7). */
const DEATH_FRAME_CAP = 7;
const DEATH_TICKS_CAP = 16;
/** Directions of an image row (eight facings). */
const FACINGS = 8;
/** Road search radius of a roaming mummy that used its roam length, and of the spawn (rings 1 to 6). */
const ROAD_RADIUS = 6;
/** Wait ticks of a raised mummy: random modulo span plus base. */
const RAISE_WAIT_SPAN = 50;
const RAISE_WAIT_BASE = 25;
/** Walker direction toward the top of the map (WalkerMotionIds.h WalkerDirectionTop). */
const DIRECTION_TOP = 0;
/** First building type of the special range that ends at the Bast temple (the temples and their kin). */
const SPECIAL_FIRST_TYPE = 60;

/**
 * Finds the road tile within six tiles of the road access of a building (native MapRoadExistsWithinDistance, rings 1 to 6).
 * @param {Object} state city state with grids and the map size
 * @param {{roadAccessX: number, roadAccessY: number}} building building record
 * @returns {{x: number, y: number} | null} the road tile, or null
 */
function roadAround(state, building) {
  const map = { origin: state.mapOrigin ?? 0, width: state.mapWidth ?? MAP_SIDE, height: state.mapHeight ?? MAP_SIDE };
  if (!state.grids?.terrain) return null;
  return findRoadRings(state.grids, { x: building.roadAccessX, y: building.roadAccessY }, map, 1, ROAD_RADIUS);
}

/**
 * Tells whether a building can raise a mummy (native BuildingSpecialRoadNearby): a building of the type range from the
 * first special type to the Bast temple, a mortuary, a pyramid, a mausoleum or a royal tomb, with a road within six
 * tiles of its road access.
 * @param {Object} state city state with grids
 * @param {Object} building building record (buildingType, roadAccessX, roadAccessY)
 * @returns {boolean} true when the building is eligible
 */
export function specialRoadNearby(state, building) {
  const type = building.buildingType;
  const inRange = (type >= SPECIAL_FIRST_TYPE && type <= BuildingType.TempleBast)
    || type === BuildingType.Mortuary || type === BuildingType.Pyramid || type === BuildingType.Mausoleum
    || type === BuildingType.SmallRoyalTomb || type === BuildingType.MediumRoyalTomb
    || type === BuildingType.LargeRoyalTomb || type === BuildingType.GrandRoyalTomb;
  if (!inRange) return false;
  return roadAround(state, building) !== null;
}

/**
 * Raises a mummy at the tile of a fallen opponent while fewer than the mummy limit are alive (native MummyAttack).
 * @param {Object} state city state with walkers, random and the mummy limit
 * @param {Object} walker the fighting mummy
 * @returns {void}
 */
function mummyAttack(state, walker) {
  const target = state.walkers[walker.opponentId];
  if (!target || (target.state === WalkerState.Alive && target.actionState !== DYING)) return;
  let alive = 0;
  for (let id = 1; id < state.walkers.length; id += 1) {
    const other = state.walkers[id];
    if (other.state && other.type === MUMMY_TYPE) alive += 1;
  }
  if (alive >= (state.mummyLimit ?? 0)) return;
  const spawned = createWalkerRecord(state, {
    type: MUMMY_TYPE, x: target.x, y: target.y, direction: DIRECTION_TOP, owner: state.currentPlayer ?? 0, maxRoamLength: 0,
  });
  if (!spawned) return;
  const raised = state.walkers[spawned];
  raised.buildingId = walker.buildingId;
  raised.actionState = MummyAction.roaming;
  const values = state.rng.advance();
  raised.waitTicks = (values.random1_15Bit % RAISE_WAIT_SPAN) + RAISE_WAIT_BASE;
  (state.walkerHooks?.initRoaming ?? patrolSetTarget)(state, raised);
  raised.roamLength = 0;
}

/**
 * Updates one mummy for one tick (native WalkerMummyActionLive).
 * @param {Object} state city state with grids, orientation and optional walkerHooks
 * @param {Object} walker mummy walker record
 * @returns {void}
 */
export function updateMummy(state, walker) {
  walker.terrainUsage = TERRAIN_USAGE_OPEN;
  walker.cartImageId = 0;
  advanceAnimation(walker, MUMMY_FRAMES);
  if (walker.actionState === DYING) {
    (state.walkerHooks?.corpseTick ?? corpseWaitTick)(state, walker);
  } else if (walker.actionState === FIGHTING) {
    mummyAttack(state, walker);
    (state.walkerHooks?.melee ?? meleeTick)(state, walker);
  } else if (walker.actionState === MummyAction.roaming) {
    walker.isGhost = 0;
    walker.roamLength += 1;
    if (walker.roamLength >= walker.maxRoamLength && !findRoadWithin(state, walker.x, walker.y, 1, ROAD_RADIUS)) {
      setDead(walker);
    }
    // The native roam step runs on every second frame, also on the tick the walker died.
    if (walker.animationFrame % 2 === 0 && state.grids?.terrain) roamTick(walker, state.grids, false);
  }
  // Native image direction: the raw facing minus the orientation, wrapped once (an arrival facing is not replaced).
  let facing = ((walker.direction << 24) >> 24) - (state.orientation ?? 0);
  if (facing < 0) facing += FACINGS;
  if (walker.actionState === DYING) {
    const frame = walker.waitTicks >= DEATH_TICKS_CAP ? DEATH_FRAME_CAP : Math.floor(walker.waitTicks / 2);
    setImage(walker, MUMMY_IMAGES.corpse, frame * FACINGS + facing);
  } else if (walker.actionState === FIGHTING) {
    // The native attack facing is not wrapped after the orientation is taken off.
    const attackFacing = ((walker.attackDirection << 24) >> 24) - (state.orientation ?? 0);
    setImage(walker, MUMMY_IMAGES.attack, (walker.animationFrame >> 1) * FACINGS + attackFacing);
  } else if (walker.actionState === MummyAction.roaming) {
    setImage(walker, MUMMY_IMAGES.walk, (walker.animationFrame >> 1) * FACINGS + facing);
  }
}

/** Walker updates of this module by walker type id. */
export const WALKER_UPDATES = Object.freeze({ [MUMMY_TYPE]: updateMummy });

/**
 * Spawns one mummy at a random eligible building (native EffectSpawnLive, the mummies event effect): stores the effect
 * selector as the mummy limit, counts the eligible buildings, draws one random number, and creates the mummy at a road
 * within six tiles of the chosen building's road access. Without an eligible building nothing happens (and no random
 * number is drawn).
 * @param {Object} state city state with buildings, walkers, random and grids
 * @param {number} selector the event amount, kept as the mummy limit (native effectSelector)
 * @returns {number} the new walker id, or 0
 */
export function spawnMummyEffect(state, selector) {
  state.mummyLimit = selector;
  const last = state.highestBuildingId ?? state.buildings.length - 1;
  const eligible = [];
  for (let id = 1; id <= last; id += 1) {
    const building = state.buildings[id];
    if (building && specialRoadNearby(state, building)) eligible.push(id);
  }
  if (eligible.length <= 0) return 0;
  const values = state.rng.advance();
  const chosen = eligible[values.random1_15Bit % eligible.length];
  const building = state.buildings[chosen];
  const road = roadAround(state, building);
  const id = createWalkerRecord(state, {
    type: MUMMY_TYPE, x: road.x, y: road.y, direction: DIRECTION_TOP, owner: state.currentPlayer ?? 0, maxRoamLength: 0,
  });
  if (!id) return 0;
  const mummy = state.walkers[id];
  mummy.buildingId = chosen;
  mummy.actionState = MummyAction.roaming;
  mummy.waitTicks = 0;
  patrolSetTarget(state, mummy);
  mummy.roamLength = 0;
  return id;
}
