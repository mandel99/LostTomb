/**
 * Stone sled teams of the monument laborers: a laborer that has taken a load from a storage yard leads five sled pullers
 * and one sled, which follow it closely (walkerFollow.js) to the monument and disappear when the laborer stops hauling.
 * The sled team carries no stone itself: the laborer carries the load (carriedAmount) and hands it over on arrival.
 *
 * Original owners: game/walker/LaborerLive.c (SpawnTeam: five pullers behind the laborer, alternating sides, then
 * SpawnSled behind the last puller), game/walker/SledLive.c (WalkerSledActionLive, SledLeaderKeepsSled, SledImageGroup),
 * game/walker/SledPullerLive.c (WalkerSledPullerActionLive, SledLeaderKeepsPuller), game/walker/RecordQueries.c
 * (WalkerFindLaborerInChain: the laborer of a chain and the depth of a walker in it) and game/commerce/StorageSource.c
 * (StorageFindSource: the yard a laborer fetches stone from).
 *
 * Chain walkers keep these record fields: leadingWalkerId (the walker in front), actionState (SledAction.following while
 * attached), resourceId (the sled's cargo, or the puller's side: 1 hauls, 0 walks), imageGroup and imageOffset.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { STORAGE_POLICY_GET } from "./storage.js";
import { ResourceId } from "./buildMenu.js";
import { mapDistanceWithPenalty, yardPartTotal } from "./warehouseSearch.js";
import { createWalkerRecord } from "./walkerSpawn.js";
import { registerWalkerUpdate } from "./walkers.js";
import { followClosely } from "./walkerFollow.js";
import { leaderKeepsPuller, leaderKeepsSled, pullerFollowGap, SledAction, SledWalkerType, sledFacing,
  sledFollowGap, sledImageGroup } from "./sledWalkers.js";
import { SledPullerImageGroup, WALKER_DIRECTION_COUNT } from "./walkerImages.js";

/** Stone one laborer load brings from the yards (native LoadAmount of game/walker/LaborerLive.c). */
export const SLED_LOAD_AMOUNT = 400;
/** Pullers in one team (native TeamSize of game/walker/LaborerLive.c). */
export const SLED_TEAM_SIZE = 5;
/** Start distance of the source search (native Far of StorageSource.c). */
const FAR_DISTANCE = 10000;
/** Links the native chain search follows before it gives up (WalkerFindLaborerInChain). */
const CHAIN_SEARCH_LINKS = 8;
/** Walker type id of the laborer (walker/WalkerTypeIds.h: Laborer). */
const LABORER_TYPE = SledWalkerType.laborer;
/** Progress on a tile of a new walker (native WalkerCreate: 15, the end of a tile). */
const NEW_WALKER_PROGRESS = 15;
/** Sub-tile steps per map tile (native cross-country coordinates). */
const CROSS_COUNTRY_STEPS = 15;
/** Stand-in for the zeroed walker record 0 that the native chain search returns when it finds no laborer. */
const EMPTY_RECORD = Object.freeze({ actionState: 0, waitTicks: 0, type: 0, leadingWalkerId: 0 });

/**
 * Reads a walker record the way the native table does: a deleted walker (state unused) is a zeroed record, so it has no
 * type, action or leader. A dead walker that is not deleted yet keeps its fields.
 * @param {Array<Object>} walkers walker table
 * @param {number} id walker id
 * @returns {Object} the record, or the empty record for a deleted or missing walker
 */
function recordOf(walkers, id) {
  const record = walkers[id];
  return record && record.state !== WalkerState.Unused ? record : EMPTY_RECORD;
}

/**
 * Finds the laborer at the head of a chain and the depth of a walker in it (native WalkerFindLaborerInChain): the
 * search follows leadingWalkerId for up to eight links. A walker one link behind the laborer has depth 2.
 * @param {Array<Object>} walkers walker table
 * @param {number} walkerId walker whose leaders are followed
 * @returns {{laborerId: number, position: number}} the laborer's id (0 when none is found) and the depth reached
 */
export function findLaborerInChain(walkers, walkerId) {
  let links = 0;
  let linked = walkers[walkerId].leadingWalkerId ?? 0;
  let position = 1;
  do {
    if (recordOf(walkers, linked).type === LABORER_TYPE) return { laborerId: linked, position };
    links += 1;
    position += 1;
    linked = recordOf(walkers, linked).leadingWalkerId ?? 0;
  } while (links < CHAIN_SEARCH_LINKS);
  return { laborerId: 0, position };
}

/**
 * Creates a chain walker at a laborer's tile (native c->create followed by the common SpawnTeam and SpawnSled fields).
 * The record is not made when the walker table is full; the native code then writes into walker 0, which is not kept here.
 * @param {Object} state city state with walkers
 * @param {number} type walker type id (sled or sled puller)
 * @param {Object} laborer laborer record the chain stands next to
 * @param {number} player owner of the new walker
 * @param {number} leader walker the new one follows
 * @returns {Object|null} the new record, or null when no slot is free
 */
function createChainWalker(state, type, laborer, player, leader) {
  const id = createWalkerRecord(state, { type, x: laborer.x, y: laborer.y, direction: 0, owner: player, maxRoamLength: 0 });
  if (id === 0) return null;
  const walker = state.walkers[id];
  walker.progressOnTile = NEW_WALKER_PROGRESS;
  walker.crossCountryX = laborer.x * CROSS_COUNTRY_STEPS;
  walker.crossCountryY = laborer.y * CROSS_COUNTRY_STEPS;
  walker.actionState = SledAction.following;
  walker.leadingWalkerId = leader;
  walker.buildingId = 0;
  walker.waitTicks = 0;
  walker.roamLength = 0;
  return walker;
}

/**
 * Spawns the five pullers behind a laborer (native SpawnTeam): each puller follows the one before it, the first follows
 * the laborer, and the sides alternate (the first puller walks, the second hauls, and so on).
 * @param {Object} state city state with walkers
 * @param {Object} laborer laborer record that leads the team
 * @param {number} player owner of the new walkers
 * @returns {number} id of the last puller, the leader of the sled (the laborer's id when no slot was free)
 */
export function spawnLaborerTeam(state, laborer, player) {
  let leader = laborer.id;
  let side = 0;
  for (let left = SLED_TEAM_SIZE; left > 0; left -= 1) {
    const puller = createChainWalker(state, SledWalkerType.sledPuller, laborer, player, leader);
    if (!puller) break;
    puller.resourceId = side;
    side = 1 - side;
    leader = puller.id;
  }
  return leader;
}

/**
 * Spawns the sled behind a team (native SpawnSled): it carries the laborer's stone kind and follows the last puller.
 * @param {Object} state city state with walkers
 * @param {Object} laborer laborer record whose carrierStockIndex is the sled's cargo
 * @param {number} player owner of the new walker
 * @param {number} leader walker the sled follows (the last puller, or the laborer for a tomb sled)
 * @param {boolean} clearSource true to clear the source tile of the sled (the tomb sled)
 * @returns {Object|null} the sled record, or null when no slot is free
 */
export function spawnSled(state, laborer, player, leader, clearSource) {
  const sled = createChainWalker(state, SledWalkerType.sled, laborer, player, leader);
  if (!sled) return null;
  sled.resourceId = laborer.carrierStockIndex ?? 0;
  if (clearSource) {
    sled.sourceX = 0;
    sled.sourceY = 0;
  }
  return sled;
}

/**
 * Finds the storage a monument laborer fetches a load from (native StorageFindSource with requireStock set, for a monument
 * building): the storage slots are walked in slot order and the nearest source by the region distance wins, the first slot on
 * a tie. A yard needs a full load of the resource over the subtype and stored amount of its eight bays (yardPartTotal; with
 * stock required the native accepts any order, also get); a granary needs a full load of a food resource and an order
 * other than get. A stockpiled resource is never fetched. The road network does not matter for a
 * monument, a yard's own orders only decide when the asking building is a storage.
 * @param {Object} state city state with buildings, storages and city.resourceStockpiled
 * @param {number} buildingId root building id of the monument that asks
 * @param {number} resource resource id to fetch
 * @returns {{id: number, x: number, y: number}|null} the source and its road access tile, or null when none qualifies
 */
export function findStoneSource(state, buildingId, resource) {
  const home = state.buildings?.[buildingId];
  if (!home || (state.city?.resourceStockpiled?.[resource] ?? 0) !== 0) return null;
  const granaryResource = resource >= 1 && resource <= ResourceId.GameMeat;
  const storages = state.storages ?? [];
  let best = null;
  let bestDistance = FAR_DISTANCE;
  for (let slot = 1; slot < storages.length; slot += 1) {
    const record = storages[slot];
    const id = record?.buildingId ?? 0;
    if (!record || !record.inUse || id === 0) continue;
    const source = state.buildings[id];
    if (!source || source.state !== BuildingState.InUse || id === buildingId) continue;
    const order = record.resourceState?.[resource] ?? 0;
    let qualifies = false;
    if (source.buildingType === BuildingType.StorageYard) {
      const total = yardPartTotal(state, id, resource);
      qualifies = total >= SLED_LOAD_AMOUNT && total > 0;
    } else if (granaryResource && source.buildingType === BuildingType.Granary) {
      qualifies = (source.granaryResourceStored?.[resource] ?? 0) >= SLED_LOAD_AMOUNT && order !== STORAGE_POLICY_GET;
    }
    if (!qualifies) continue;
    const distance = mapDistanceWithPenalty(source.x, source.y, home.x, home.y, home.distanceFromEntry ?? 0, source.distanceFromEntry ?? 0);
    if (distance < bestDistance) {
      bestDistance = distance;
      best = { id, x: source.roadAccessX, y: source.roadAccessY };
    }
  }
  return best;
}

/**
 * Wraps a number into the signed byte range (native int8 direction).
 * @param {number} value integer
 * @returns {number} the value as a signed byte
 */
function toInt8(value) {
  return (value << 24) >> 24;
}

/**
 * Sled tick (native WalkerSledActionLive): the sled follows the walker in front of it (the last puller) with a gap of twelve
 * ticks, or a gap from the laborer's unloading queue position while the laborer rests. It ends when its leader no longer
 * keeps it. It stays put while the laborer waits for a ferry and then is a ghost.
 * @param {Object} state city state with walkers
 * @param {Object} walker sled record
 * @returns {void}
 */
export function updateSledWalker(state, walker) {
  if (walker.state !== WalkerState.Alive) return;
  const { laborerId, position } = findLaborerInChain(state.walkers, walker.id);
  const laborer = recordOf(state.walkers, laborerId);
  if (walker.actionState === SledAction.following) {
    walker.isGhost = 0;
    walker.useCrossCountry = 0;
    const leader = recordOf(state.walkers, walker.leadingWalkerId);
    if (leaderKeepsSled(leader)) {
      if (laborer.actionState !== SledAction.waiting) {
        followClosely(state, walker, leader, 1, sledFollowGap(laborer.actionState, position, laborer.waitTicks ?? 0));
      }
      refreshSledImage(state, walker, laborer);
      return;
    }
  }
  walker.state = WalkerState.Dead;
  refreshSledImage(state, walker, laborer);
}

/**
 * Sets the image of a sled and its ghost flag (native image step of WalkerSledActionLive): the group depends on the
 * cargo and on whether the sled is travelling up a monument; the image is the facing relative to the city orientation.
 * @param {Object} state city state with orientation
 * @param {Object} walker sled record
 * @param {Object} laborer laborer of the chain, or the empty record
 * @returns {void}
 */
function refreshSledImage(state, walker, laborer) {
  if (laborer.actionState === SledAction.waiting) walker.isGhost = 1;
  const moving = Boolean(walker.monumentWalkMode) && walker.monumentFromPosition < walker.monumentToPosition;
  walker.imageGroup = sledImageGroup(walker.resourceId, moving);
  walker.imageOffset = sledFacing(toInt8(walker.direction), state.orientation ?? 0);
}

/**
 * Sled puller tick (native WalkerSledPullerActionLive): the puller follows the walker in front of it with a gap of seven
 * ticks, or a gap from the laborer's unloading queue position while the laborer rests. It ends when its leader no longer
 * keeps it. Its image is the haul group on side one and the walk group on side zero.
 * @param {Object} state city state with walkers
 * @param {Object} walker sled puller record
 * @returns {void}
 */
export function updateSledPuller(state, walker) {
  if (walker.state !== WalkerState.Alive) return;
  const { laborerId, position } = findLaborerInChain(state.walkers, walker.id);
  const laborer = recordOf(state.walkers, laborerId);
  let attached = false;
  if (walker.actionState === SledAction.following) {
    walker.isGhost = 0;
    walker.useCrossCountry = 0;
    const leader = recordOf(state.walkers, walker.leadingWalkerId);
    if (leaderKeepsPuller(leader)) {
      attached = true;
      if (laborer.actionState !== SledAction.waiting) {
        followClosely(state, walker, leader, 1, pullerFollowGap(laborer.actionState, position, laborer.waitTicks ?? 0));
      }
    }
  }
  if (!attached) walker.state = WalkerState.Dead;
  if (laborer.actionState === SledAction.waiting) walker.isGhost = 1;
  walker.imageGroup = walker.resourceId ? SledPullerImageGroup.haul : SledPullerImageGroup.walk;
  walker.imageOffset = (walker.animationFrame ?? 0) * WALKER_DIRECTION_COUNT
    + sledFacing(toInt8(walker.direction), state.orientation ?? 0);
}

registerWalkerUpdate(SledWalkerType.sled, updateSledWalker);
registerWalkerUpdate(SledWalkerType.sledPuller, updateSledPuller);
