/**
 * Stone sleds for pyramids: the stone that a pyramid's masons lay is carried out of the storage yards by a sled and
 * kept on the site until it is laid. The per-site stock (site.stoneOnSite) feeds the hasStone gate of monumentWorkers.js.
 * Original owners: game/walker/SledLive.c and game/walker/SledPullerLive.c (the sled chain), game/walker/LaborerLive.c
 * (SpawnTeam and SpawnSled: five pullers and one sled per load, LoadAmount 400, TeamSize 5), and
 * game/commerce/StorageWithdraw.c (the withdrawal from the yards).
 *
 * Simplified:
 * - The load is withdrawn from the yard when the sled chain is dispatched, not when a laborer reaches the storage tile.
 * - The chain spawns at the yard's road access and the first puller and the sled both route to the site's road access.
 *   The other pullers hold at the native follow gap (pullerFollowGap) from the puller in front of them, by map tiles
 *   rather than by the native path steps.
 * - The sled holds at its follow gap (sledFollowGap) behind the last puller and deposits its whole load once the lead
 *   puller has reached the site; a lost route or a leader that stops keeping the sled drops the chain.
 * - Sled and puller images are chosen in the updates: the group from walkerImages.js (SLED_IMAGE_GROUPS, SledPullerImageGroup)
 *   and the facing relative to the city orientation.
 * - STONE_PER_BLOCK is the stock one block needs (native MaterialLoadsPerBlock of game/ui/BuildingInfoMonumentsLive.c).
 *
 * Record fields added to the walkers: siteRootId (pyramid root the chain serves), carriedAmount (sled load),
 * pullSide (puller side: 1 hauls, 0 walks, alternating as native SpawnTeam), imageGroup and imageOffset (image choice).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { deliverStone, MonumentKind } from "./monuments.js";
import { withdrawFromYards } from "./storage.js";
import { createWalkerRecord } from "./walkerSpawn.js";
import { registerWalkerUpdate, routeTick, WalkerDirection } from "./walkers.js";
import { leaderKeepsPuller, leaderKeepsSled, pullerFollowGap, SledAction, SledWalkerType, sledFacing,
  sledFollowGap, sledImageGroup } from "./sledWalkers.js";
import { SledPullerImageGroup, WALKER_DIRECTION_COUNT } from "./walkerImages.js";

/** Stone one sled load brings from the yards (native LoadAmount of game/walker/LaborerLive.c). */
export const SLED_LOAD_AMOUNT = 400;
/** Pullers in one chain (native TeamSize of game/walker/LaborerLive.c). */
export const SLED_TEAM_SIZE = 5;
/** Stone one laid block uses from the site stock: the native material stock per block (MaterialLoadsPerBlock), one sled load. */
export const STONE_PER_BLOCK = 400;
/** Row length of the city grid (native map width including the border). */
const GRID_SIZE = 228;
/** Facing of a new chain walker before its first route step: a value past the eight facings, so the route picks one. */
const NO_FACING = 8;

/**
 * Finds the pyramid monument site of a root building.
 * @param {{monumentSites?: Array<Object>}} state city state with monumentSites
 * @param {number} rootId root building id of the pyramid
 * @returns {Object|null} the pyramid site, or null when the building is not a registered pyramid site
 */
export function pyramidSiteOf(state, rootId) {
  return (state.monumentSites ?? []).find((site) => site.kind === MonumentKind.pyramid && site.buildingId === rootId) ?? null;
}

/**
 * Takes stone off a site's stock for laid blocks, never below zero.
 * @param {{stoneOnSite?: number}|null} site pyramid site, or null when there is none
 * @param {number} amount stone used
 * @returns {number} the stone actually taken
 */
export function consumeSiteStone(site, amount = STONE_PER_BLOCK) {
  if (!site) return 0;
  const taken = Math.min(amount, site.stoneOnSite ?? 0);
  site.stoneOnSite = (site.stoneOnSite ?? 0) - taken;
  return taken;
}

/**
 * Grid index of a map tile (native gridOffset: the grid start plus row times row length plus column).
 * @param {{gridStart?: number}} state city state with the grid start
 * @param {number} x map column
 * @param {number} y map row
 * @returns {number} grid index of the tile
 */
function gridOffsetAt(state, x, y) {
  return (state.gridStart ?? 0) + y * GRID_SIZE + x;
}

/**
 * Yard that holds plain stone and has a road access, in building id order (the order withdrawFromYards draws in).
 * @param {{buildings?: Array<Object>}} state city state
 * @returns {Object|null} the yard record, or null when no yard holds stone
 */
function stockedYard(state) {
  return (state.buildings ?? []).find((b) => b && b.state === BuildingState.InUse
    && b.buildingType === BuildingType.StorageYard && b.resourceId === ResourceId.PlainStone
    && (b.storedAmount ?? 0) > 0 && b.roadAccessX !== undefined) ?? null;
}

/**
 * Counts the unused walker slots of the city (native WalkerCreate needs one per walker).
 * @param {{walkers?: Array<Object>}} state city state
 * @returns {number} the number of free slots, slot 0 excluded
 */
function freeWalkerSlots(state) {
  return (state.walkers ?? []).slice(1).filter((w) => w && w.state === WalkerState.Unused).length;
}

/**
 * Tells whether a live sled chain already serves a pyramid root.
 * @param {{walkers?: Array<Object>}} state city state
 * @param {number} rootId pyramid root building id
 * @returns {boolean} true while a sled of that root is alive
 */
function sledActiveFor(state, rootId) {
  return (state.walkers ?? []).some((w) => w && w.state === WalkerState.Alive && w.type === SledWalkerType.sled
    && w.siteRootId === rootId);
}

/**
 * Creates one walker record at a map tile with the given fields (the native WalkerCreate then the team fields).
 * @param {Object} state city state with walkers and the grid start
 * @param {number} type walker type id
 * @param {{x: number, y: number}} tile map tile where the walker stands
 * @param {Object} fields extra record fields
 * @returns {Object|null} the created record, or null when no slot is free
 */
function createChainWalker(state, type, tile, fields) {
  const id = createWalkerRecord(state, { type, x: tile.x, y: tile.y, direction: 0, owner: 0, maxRoamLength: 0 });
  if (id === 0) return null;
  const walker = state.walkers[id];
  walker.gridOffset = gridOffsetAt(state, tile.x, tile.y);
  walker.direction = NO_FACING;
  return Object.assign(walker, fields);
}

/**
 * Dispatches one sled chain for a pyramid: withdraws one load from the first stocked yard, then creates five pullers
 * (each following the one before it) and the sled behind them, all at the yard's road access. The lead puller and the
 * sled route to the pyramid's road access. Nothing is dispatched when no yard stone or no free slots exist.
 * @param {Object} state city state with buildings, walkers and grids
 * @param {{buildingId: number}} site pyramid site of the root
 * @param {{id: number, roadAccessX: number, roadAccessY: number}} root pyramid root record
 * @returns {boolean} true when a sled chain was dispatched
 */
function dispatchSledChain(state, site, root) {
  const yard = stockedYard(state);
  if (!yard || root.roadAccessX === undefined) return false;
  if (freeWalkerSlots(state) < SLED_TEAM_SIZE + 1) return false;
  const loaded = withdrawFromYards(state, ResourceId.PlainStone, SLED_LOAD_AMOUNT);
  if (loaded <= 0) return false;
  const yardTile = { x: yard.roadAccessX, y: yard.roadAccessY };
  const siteOffset = gridOffsetAt(state, root.roadAccessX, root.roadAccessY);
  let leader = 0;
  for (let k = 0; k < SLED_TEAM_SIZE; k++) {
    const puller = createChainWalker(state, SledWalkerType.sledPuller, yardTile, {
      actionState: SledAction.following, leadingWalkerId: leader, destinationGridOffset: siteOffset,
      siteRootId: root.id, pullSide: k % 2, waitTicks: 0,
    });
    leader = puller.id;
  }
  createChainWalker(state, SledWalkerType.sled, yardTile, {
    actionState: SledAction.following, leadingWalkerId: leader, destinationGridOffset: siteOffset,
    siteRootId: root.id, carriedAmount: loaded, resourceId: ResourceId.PlainStone, waitTicks: 0,
  });
  return true;
}

/**
 * Stops every puller of a chain that a sled leads (the sled's leader, then each leader in turn).
 * @param {{walkers: Array<Object>}} state city state
 * @param {{leadingWalkerId: number}} sled the sled whose chain ends
 * @returns {void}
 */
function endSledChain(state, sled) {
  let id = sled.leadingWalkerId;
  for (let k = 0; k < SLED_TEAM_SIZE && id; k++) {
    const puller = state.walkers[id];
    if (!puller || puller.type !== SledWalkerType.sledPuller) break;
    puller.state = WalkerState.Dead;
    id = puller.leadingWalkerId;
  }
}

/**
 * Sled tick (native WalkerSledActionLive, simplified): the sled routes to the pyramid's road access. On arrival its
 * load goes to the monument's delivered stone and to the site stock, and the chain ends. A lost route ends the chain too.
 * @param {Object} state city state with grids, monumentSites and walkers
 * @param {Object} walker sled walker record
 * @returns {void}
 */
export function updateSledWalker(state, walker) {
  if (walker.state !== WalkerState.Alive) return;
  const leader = state.walkers[walker.leadingWalkerId];
  if (!leader || leader.state !== WalkerState.Alive || !leaderKeepsSled(leader)) {
    walker.state = WalkerState.Dead;
    endSledChain(state, walker);
    return;
  }
  const gap = sledFollowGap(SledAction.following, 0, 0);
  const lead = chainLeadOf(state, walker);
  if (lead && lead.direction === WalkerDirection.arrived && tileDistance(walker, leader) <= gap) {
    depositSled(state, walker);
    return;
  }
  if (tileDistance(walker, leader) > gap) {
    walker.destinationGridOffset = leader.gridOffset;
    routeTick(walker, state.grids);
    if (walker.state !== WalkerState.Alive) {
      endSledChain(state, walker);
      return;
    }
  }
  walker.imageGroup = sledImageGroup(walker.resourceId, (walker.carriedAmount ?? 0) > 0);
  walker.imageOffset = sledFacing(walkerImageFacing(walker), state.orientation ?? 0);
}

/**
 * Puts a sled's load on its pyramid's stock and the monument's delivered stone, then ends the sled and its chain.
 * @param {Object} state city state with monumentSites and walkers
 * @param {Object} walker sled walker record at the site
 * @returns {void}
 */
function depositSled(state, walker) {
  const site = pyramidSiteOf(state, walker.siteRootId);
  if (site) {
    deliverStone(site, walker.carriedAmount ?? 0);
    site.stoneOnSite = (site.stoneOnSite ?? 0) + (walker.carriedAmount ?? 0);
  }
  walker.carriedAmount = 0;
  walker.state = WalkerState.Dead;
  endSledChain(state, walker);
}

/**
 * Map tile distance between two walkers (sum of the column and row differences), used for the follow gaps.
 * @param {{x: number, y: number}} a first walker
 * @param {{x: number, y: number}} b second walker
 * @returns {number} tiles between them
 */
function tileDistance(a, b) {
  return Math.abs(a.x - b.x) + Math.abs(a.y - b.y);
}

/**
 * Lead puller of a sled chain: the puller without a leader, found by following the chain from the sled.
 * @param {{walkers: Array<Object>}} state city state
 * @param {{leadingWalkerId: number}} sled sled whose chain is searched
 * @returns {Object|null} the lead puller, or null when the chain has none
 */
function chainLeadOf(state, sled) {
  let lead = null;
  let id = sled.leadingWalkerId;
  for (let k = 0; k < SLED_TEAM_SIZE && id; k++) {
    const puller = state.walkers[id];
    if (!puller || puller.type !== SledWalkerType.sledPuller) break;
    lead = puller;
    id = puller.leadingWalkerId;
  }
  return lead;
}

/**
 * Facing of a chain walker's image: its direction, or its previous direction while it has none (native image step).
 * @param {{direction: number, previousDirection?: number}} walker walker record
 * @returns {number} facing 0 to 7 before the orientation is applied
 */
function walkerImageFacing(walker) {
  const facing = walker.direction < NO_FACING ? walker.direction : (walker.previousDirection ?? 0);
  return facing;
}

/**
 * Sled puller tick (native WalkerSledPullerActionLive, simplified): the lead puller (no leader) routes to the pyramid's
 * road access; every other puller routes to the tile of the puller in front of it. A puller whose leader is gone stops.
 * @param {Object} state city state with grids and walkers
 * @param {Object} walker sled puller record
 * @returns {void}
 */
export function updateSledPuller(state, walker) {
  if (walker.state !== WalkerState.Alive) return;
  if (walker.leadingWalkerId !== 0) {
    const leader = state.walkers[walker.leadingWalkerId];
    if (!leader || leader.state !== WalkerState.Alive || !leaderKeepsPuller(leader)) {
      walker.state = WalkerState.Dead;
      return;
    }
    if (tileDistance(walker, leader) > pullerFollowGap(SledAction.following, 0, 0)) {
      walker.destinationGridOffset = leader.gridOffset;
      routeTick(walker, state.grids);
    }
  } else {
    routeTick(walker, state.grids);
  }
  if (walker.state !== WalkerState.Alive) return;
  const facing = sledFacing(walkerImageFacing(walker), state.orientation ?? 0);
  walker.imageGroup = walker.pullSide ? SledPullerImageGroup.haul : SledPullerImageGroup.walk;
  walker.imageOffset = (walker.animationFrame ?? 0) * WALKER_DIRECTION_COUNT + facing;
}

/**
 * Sled tick of the pyramids: a pyramid that still has blocks to lay and holds less than one load starts a sled chain
 * when no chain of that pyramid is out. The chain carries its load to the site stock (see updateSledWalker).
 * @param {Object} state city state with buildings, monumentSites, walkers and storage yards
 * @returns {number} the number of sled chains dispatched this tick
 */
export function stepPyramidStoneSleds(state) {
  if (!state.walkers) return 0;
  let dispatched = 0;
  for (const site of state.monumentSites ?? []) {
    if (site.kind !== MonumentKind.pyramid) continue;
    const root = state.buildings?.[site.buildingId];
    if (!root || root.state !== BuildingState.InUse || (root.monumentRemainingBlocks ?? 0) < 1) continue;
    site.stoneOnSite ??= 0;
    if (site.stoneOnSite >= SLED_LOAD_AMOUNT || sledActiveFor(state, root.id)) continue;
    if (dispatchSledChain(state, site, root)) dispatched += 1;
  }
  return dispatched;
}

registerWalkerUpdate(SledWalkerType.sled, updateSledWalker);
registerWalkerUpdate(SledWalkerType.sledPuller, updateSledPuller);
