/**
 * Royal tomb work for the native walker machines: the worker claim test, the job finders of the stone mason and the tomb
 * artisan, the work step on the spot tables of the chamber kinds, the stage advance of a part, and the tomb artisan walker with
 * its guild spawn. There is no web-only walker or tick: the stone masons of their guilds (monumentBuilders.js) call
 * royalTombFindWork and royalTombWork where the native walkers call their tomb hooks, the laborers fetch the tomb goods
 * (laborerWalkers.js) and the artisans of the artisans' guild paint and light the chambers.
 * Original owners: game/monuments/MonumentLaborerChecks.c (RoyalTombCheckWorkForWalker, TombArtisanFindPaintTask,
 * TombArtisanFindLampTask), game/monuments/TombWorkSearch.c (TombFindWork*), game/monuments/LaborerJobs.c
 * (RoyalTombPartFindSpot), game/monuments/BaseProgress.c (RoyalTombWorkerActive), game/monuments/Stages.c
 * (RoyalTombWorkTableTick, RoyalTombPartCheckStageDone, RoyalTombPartAdvanceStage), game/monuments/GuildSpawners.c
 * (GuildSpawnArtisan) and game/walker/TombArtisanLive.c (WalkerTombArtisanActionLive).
 *
 * Flow: a part of a chamber kind has a table of three work spots (state.monumentAnimation.royalTomb, one table per kind,
 * shared by every tomb of the city): each spot is bound to a stage and a walker type. A part takes workers once it may
 * (tombCanTakeWorkers), a worker pays the spot cost from the tomb's stock (filled by the laborers' goods), works the spot
 * until the remaining work of the stage is used up, and the stage then advances through the neighbour offsets of the part.
 *
 * A stage advance redraws the parts it changed (royalTombUpdateMap). The spots of a saved city, with the animation script
 * of each, come from the save (loadSavedWorkSpots); the stage and walker type of a spot are fixed in the scene table. The
 * route slot that the native frees by WalkerDetachSlot is the walker's held route here (removeHeldRoute).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { ROYAL_TOMB_SPOT_TABLE } from "./monumentSceneData.js";
import { monumentSpotStart } from "./monumentAnimation.js";
import { createCrtRandom } from "./random.js";
import { advanceRoyalTombPart, isRoyalTombType, TOMB_SPOT_COST, ROYAL_TOMB_PART_COUNTS } from "./royalTombProgress.js";
import { royalTombPercent } from "./monumentCompletion.js";
import { royalTombUpdateMap } from "./royalTombImages.js";
import { METADATA_DELIVERED, METADATA_REQUIRED, metadataValue } from "./exportKeep.js";
import { registerWalkerUpdate, moveAtTypeSpeed, removeHeldRoute, roamTick, WalkerDirection } from "./walkers.js";
import { findRoadWithin } from "./walkerTypes/common.js";
import { meleeTick, corpseWaitTick } from "./military/combat.js";
import { BuilderImageGroup, WALKER_DIRECTION_COUNT, setImage } from "./walkerImages.js";
import { corpseFrame } from "./corpseFrames.js";
import { buildingIdsOf, typeGroup } from "./recordIndex.js";

/** Walker type ids (walker/WalkerTypeIds.h): the stone mason, the laborer and the tomb artisan. */
export const TombWorkerType = Object.freeze({ stoneMason: 81, laborer: 85, artisan: 108 });

/** Action states of a tomb artisan (walker/WalkerActionIds.h TombArtisanAction). */
export const TombArtisanAction = Object.freeze({ roaming: 8, goingToTomb: 9, working: 12, returning: 13 });

/** Action states of a stone mason that the claim test reads (StonemasonAction). */
const MasonAction = Object.freeze({ goingToSite: 9, working: 11, goingHome: 12 });
/** Shared action states of every walker (dying, on a ferry, waiting for a ferry, fighting). */
const Motion = Object.freeze({ dying: 4, fighting: 5, onFerry: 6, waitingForFerry: 7 });

/** Royal tomb building types in the order the finder asks them (small, medium, large, grand). */
const TOMB_TYPES = Object.freeze([
  BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb,
]);
/** The tomb types with the group of their parts. */
const TOMB_KINDS = Object.freeze(TOMB_TYPES.map((tomb) => ({ type: tomb, parts: typeGroup((type) => type === tomb) })));
/** Parts of the royal tombs of every size. */
const TOMB_PARTS = typeGroup((type) => isRoyalTombType(type));
/** Stage at which a part counts as done, and from which the grand tomb finder skips a part (TombDone). */
const TOMB_DONE_STAGE = 4;
/** Stages of the artisans' tasks: painting and lamps. */
const PAINT_STAGE = 2;
const LAMP_STAGE = 3;
/** Work spot rows of each spot table (SpotsPerTable). */
const ROWS_PER_TABLE = 3;
/** Guild stock a dispatched artisan needs (native 99 plus one), and the stock a dispatch uses up. */
const ARTISAN_STOCK_NEEDED = 100;
/** Frames of the artisan animation, its roam length, the ghost ticks and the ferry wait (TombArtisanLive.c). */
const FRAME_COUNT = 12;
const MAX_ROAM = 512;
const GHOST_TICKS = 10;
const FERRY_WAIT_TICKS = 100;
const TASK_WAIT_BASE = 30;
const TASK_WAIT_SPREAD = 30;
const HOME_ROAD_RADIUS = 2;
/** Terrain usage of a walker that walks on roads where it can, and of one that may enter a monument site. */
const TERRAIN_PREFER_ROADS = 3;
const TERRAIN_ROADS_OR_SITE = 7;
/** Walker images of the tomb artisan (game/assets/ImageGroups.h: ImageGroupTombArtisanWalk, Corpse, Work). */
const ARTISAN_IMAGE_GROUP = BuilderImageGroup.tombArtisan ?? Object.freeze({ walk: 694, corpse: 695, work: 697 });
/** Resources that the monument goal test compares: the delivered amount must reach the required one for each. */
const GOAL_RESOURCES = Object.freeze([
  ResourceId.Grain, ResourceId.GameMeat, ResourceId.Weapons, ResourceId.Pottery, ResourceId.Beer, ResourceId.Linen,
  ResourceId.Gems, ResourceId.LuxuryGoods, ResourceId.Wood, ResourceId.Papyrus, ResourceId.PlainStone,
  ResourceId.Limestone, ResourceId.Granite, ResourceId.Chariots, ResourceId.Sandstone,
]);

/**
 * Index of a royal tomb size (0 small, 1 medium, 2 large, 3 grand).
 * @param {number} type BuildingType value
 * @returns {number} the index, or -1 when the type is no royal tomb
 */
export function royalTombSizeIndex(type) {
  return TOMB_TYPES.indexOf(type);
}

/**
 * The three work spot bindings of the part's chamber kind (native tombWorkEntries, three rows per spot table in table order,
 * the rows the draw shows too): none when the kind has no table.
 * @param {Object} state city state with monumentAnimation
 * @param {Object} part royal tomb part record
 * @returns {Array<{spot: Object, tag: number, aux: number}>} the bindings, empty without a table
 */
function partBindings(state, part) {
  const table = ROYAL_TOMB_SPOT_TABLE[part.royalTombChamberKind] ?? -1;
  return table < 0 ? [] : (state.monumentAnimation?.royalTombBindings ?? []).slice(table * ROWS_PER_TABLE, (table + 1) * ROWS_PER_TABLE);
}

/**
 * Tells whether an active walker holds a tomb part (native RoyalTombWorkerActive): a stone mason going to or working at the
 * tomb, or a tomb artisan going to or working in it; a claim of any other walker, or of one that is gone, is cleared.
 * @param {Object} state city state with buildings and walkers
 * @param {number} buildingId tomb part id
 * @returns {boolean} true while an active walker holds the part
 */
export function royalTombWorkerActive(state, buildingId) {
  const part = state.buildings[buildingId];
  if (!part.monumentWorkerId) return false;
  const walker = state.walkers[part.monumentWorkerId];
  if (walker.state === WalkerState.Unused) {
    part.monumentWorkerId = 0;
    return false;
  }
  let action = walker.actionState;
  if (action === Motion.onFerry || action === Motion.waitingForFerry) action = walker.actionStateBeforeWait;
  if (walker.type === TombWorkerType.stoneMason) return action === MasonAction.goingToSite || action === MasonAction.working;
  if (walker.type === TombWorkerType.artisan) return action === TombArtisanAction.goingToTomb || action === TombArtisanAction.working;
  part.monumentWorkerId = 0;
  return false;
}

/**
 * Looks for a free work spot of the part for the walker (native RoyalTombPartFindSpot): the part must take workers, its
 * chamber kind must have a spot table, and one of the three spots must be free, belong to the part's stage and to the walker's
 * type while the stage still has work left.
 * @param {Object} state city state with buildings, walkers and monumentAnimation
 * @param {number} buildingId tomb part id
 * @param {Object} walker walker record
 * @returns {number} the part id when a spot is available, otherwise 0
 */
export function royalTombFindSpot(state, buildingId, walker) {
  const part = state.buildings[buildingId];
  const stage = part.royalTombProgress;
  if (!part.tombCanTakeWorkers) return 0;
  for (const binding of partBindings(state, part)) {
    if (binding.spot.walkerId === 0 && binding.tag === stage && binding.aux === walker.type
      && part.royalTombRemainingWork[stage - 1] > 0) return buildingId;
  }
  return 0;
}

/**
 * Checks whether a stone mason or tomb artisan has work at a part and sends it there (native RoyalTombCheckWorkForWalker,
 * the work spot branch; the laborers' goods fetch is royalTombLaborerCheck in laborerWalkers.js). The part must not be held by an
 * active walker, the tomb's stock must cover the spot cost and a spot must be free. With assign the cost is paid, the part is
 * claimed and the walker is sent to the part's road access.
 * @param {Object} state city state with buildings, walkers and monumentAnimation
 * @param {number} buildingId tomb part id
 * @param {Object} walker stone mason or tomb artisan record
 * @param {boolean} assign true to claim the work and start the walker
 * @returns {boolean} true when the walker has work at the part
 */
export function royalTombCheckWork(state, buildingId, walker, assign) {
  if (royalTombWorkerActive(state, buildingId)) return false;
  const part = state.buildings[buildingId];
  const root = state.buildings[buildingId - part.subtype];
  if ((root.royalTombStock ?? 0) < TOMB_SPOT_COST) return false;
  const spot = royalTombFindSpot(state, buildingId, walker);
  if (spot === 0) return false;
  if (!assign) return true;
  if (walker.type === TombWorkerType.stoneMason || walker.type === TombWorkerType.artisan) walker.actionState = MasonAction.goingToSite;
  root.royalTombStock -= TOMB_SPOT_COST;
  const target = state.buildings[spot];
  target.monumentWorkerId = walker.id;
  walker.destinationX = target.roadAccessX;
  walker.destinationY = target.roadAccessY;
  walker.destinationGridOffset = target.gridOffset;
  walker.roamLength = 0;
  walker.waitTicks = 0;
  return true;
}

/**
 * The tomb job of the stone mason (native TombFindWorkSmall, Medium, Large and Grand in this order): the first in-use part
 * of the tomb type, in building order, at which the walker has work; the grand tomb skips parts that are done.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} walker stone mason record
 * @returns {number} the claimed part id, or 0 when there is no work
 */
export function royalTombFindWork(state, walker) {
  const buildings = state.buildings;
  for (const { type, parts } of TOMB_KINDS) {
    for (const id of buildingIdsOf(state, parts)) {
      const part = buildings[id];
      if (!part || part.state !== BuildingState.InUse || part.buildingType !== type) continue;
      if (type === BuildingType.GrandRoyalTomb && part.royalTombProgress >= TOMB_DONE_STAGE) continue;
      if (royalTombCheckWork(state, id, walker, true)) return id;
    }
  }
  return 0;
}

/**
 * The task finder of the tomb artisans (native TombArtisanFindPaintTask and TombArtisanFindLampTask): the first in-use part
 * of any tomb, in building order, that is at the stage and at which the walker has work.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} walker tomb artisan record
 * @param {number} stage stage of the task: 2 painting, 3 lamps
 * @returns {number} the claimed part id, or 0 when there is no task
 */
function findTombTask(state, walker, stage) {
  const buildings = state.buildings;
  for (const id of buildingIdsOf(state, TOMB_PARTS)) {
    const part = buildings[id];
    if (!part || part.state !== BuildingState.InUse || !isRoyalTombType(part.buildingType)) continue;
    if (part.royalTombProgress === stage && royalTombCheckWork(state, id, walker, true)) return id;
  }
  return 0;
}

/**
 * Tells whether the delivered monument goods cover the required goods (native MonumentResourcesComplete, the goal test the
 * stage advance of a tomb makes): every resource of the provision list must have reached its required amount.
 * @param {Object} state city state with scenarioMetadata
 * @returns {boolean} true when the provisions are complete
 */
export function tombGoodsComplete(state) {
  const section = state.scenarioMetadata;
  if (!section) return false;
  return GOAL_RESOURCES.every((resource) =>
    metadataValue(section, METADATA_DELIVERED, resource, true) >= metadataValue(section, METADATA_REQUIRED, resource, true));
}

/**
 * Advances a tomb part by one stage (native RoyalTombPartAdvanceStage through TombAdvanceForType): the neighbours open,
 * and a finished tomb whose provisions are complete reaches the finished stage.
 * @param {Object} state city state with buildings
 * @param {number} buildingId tomb part id
 * @returns {ReturnType<typeof advanceRoyalTombPart>} the advance result
 */
export function royalTombAdvanceStage(state, buildingId) {
  const part = state.buildings[buildingId];
  const result = advanceRoyalTombPart(state.buildings, buildingId, ROYAL_TOMB_PART_COUNTS[part.buildingType], {
    victoryGoalsReached: () => (state.tombGoalsReached ?? tombGoodsComplete)(state),
    progressOf: (main) => royalTombPercent(state.buildings, main, royalTombSizeIndex(state.buildings[main].buildingType)),
  });
  /* The native stage advance redraws every part it changed, the main part last when the tomb completed. */
  for (const id of result.updated) royalTombUpdateMap(state, id);
  return result;
}

/**
 * Advances the part when no spot of its table has work left for its stage (native RoyalTombPartCheckStageDone).
 * @param {Object} state city state with buildings and monumentAnimation
 * @param {number} buildingId tomb part id
 * @returns {boolean} true when the stage advanced
 */
export function royalTombCheckStageDone(state, buildingId) {
  const part = state.buildings[buildingId];
  const stage = part.royalTombProgress;
  for (const binding of partBindings(state, part)) {
    if (binding.tag === stage && part.royalTombRemainingWork[stage - 1] > 0) return false;
  }
  royalTombAdvanceStage(state, buildingId);
  return true;
}

/**
 * One work step of a stone mason or tomb artisan on a tomb part (native RoyalTombWorkTableTick and
 * RoyalTombWalkerWorkTick): the walker keeps the spot it holds while its stage stands, otherwise it takes a free spot of its
 * type and the part's stage; a walker with no spot is done. The spot starts its animation when the walker takes it, and every
 * step uses up one unit of the stage's work; the last unit releases the part and may advance the stage.
 * @param {Object} state city state with buildings, walkers, monumentAnimation and crtRandom
 * @param {number} buildingId tomb part id
 * @param {Object} walker walker record (isGhost is set, actionState takes the done action when the work ends)
 * @param {number} doneAction action state the walker takes when it is done
 * @returns {void}
 */
export function royalTombWork(state, buildingId, walker, doneAction) {
  const part = state.buildings[buildingId];
  const bindings = partBindings(state, part);
  if (bindings.length === 0) return;
  const stage = part.royalTombProgress;
  walker.isGhost = 1;
  let entry = bindings.find((binding) => binding.spot.walkerId === walker.id) ?? null;
  if (entry) {
    if (entry.tag !== stage) {
      walker.actionState = doneAction;
      return;
    }
  } else {
    entry = bindings.find((binding) => binding.spot.walkerId === 0 && binding.tag === stage
      && binding.aux === walker.type && part.royalTombRemainingWork[stage - 1] >= 1) ?? null;
    if (!entry) {
      walker.actionState = doneAction;
      return;
    }
  }
  if (entry.spot.walkerId === 0) {
    entry.spot.walkerId = walker.id;
    entry.spot.walkerAction = walker.actionState;
    state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
    monumentSpotStart(entry.spot, 0, state.monumentAnimation?.scripts ?? [], state.crtRandom);
  }
  part.royalTombRemainingWork[stage - 1] -= 1;
  if (part.royalTombRemainingWork[stage - 1] > 0) return;
  part.monumentWorkerId = 0;
  royalTombCheckStageDone(state, buildingId);
  walker.actionState = doneAction;
}

/**
 * Clears the tomb work spots of a city (the spots start free, as the scene table gives them): used when a city is built or
 * loaded without saved tomb spots.
 * @param {Object} state city state with monumentAnimation
 * @returns {void}
 */
export function resetRoyalTombSpots(state) {
  for (const binding of state.monumentAnimation?.royalTombBindings ?? []) binding.spot.walkerId = 0;
}

/**
 * The artisan's roam (native ArtisanRoam): the walker roams until its roam length is used up, then walks back to a road near
 * its guild, or dies when it finds none.
 * @param {Object} state city state with grids and buildings
 * @param {Object} walker tomb artisan record
 * @param {Object} home guild record
 * @returns {void}
 */
function artisanRoam(state, walker, home) {
  walker.roamLength += 1;
  if (walker.roamLength >= walker.maxRoamLength) {
    const road = findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS);
    if (!road) {
      walker.actionState = Motion.dying;
    } else {
      walker.actionState = TombArtisanAction.returning;
      walker.destinationX = road.x;
      walker.destinationY = road.y;
      removeHeldRoute(walker);
      walker.roamLength = 0;
    }
  }
  if (state.grids) roamTick(walker, state.grids);
}

/**
 * The artisan's task look (native ArtisanLookForTask): a ghost waits out its ghost ticks; otherwise after a random wait the
 * painting and then the lamp task are asked, and the walker roams on while it has none.
 * @param {Object} state city state with rng, grids and buildings
 * @param {Object} walker tomb artisan record
 * @param {Object} home guild record
 * @returns {void}
 */
function artisanLookForTask(state, walker, home) {
  if (walker.isGhost) {
    walker.waitTicks += 1;
    if (walker.waitTicks > GHOST_TICKS) walker.isGhost = 0;
    return;
  }
  walker.waitTicks += 1;
  if (walker.waitTicks > (state.rng.advance().random1_15Bit % TASK_WAIT_SPREAD) + TASK_WAIT_BASE) {
    if (findTombTask(state, walker, PAINT_STAGE) !== 0 || findTombTask(state, walker, LAMP_STAGE) !== 0) {
      walker.actionState = TombArtisanAction.goingToTomb;
      removeHeldRoute(walker);
      walker.roamLength = 0;
    }
    walker.waitTicks = 0;
  }
  if (walker.actionState === TombArtisanAction.roaming) artisanRoam(state, walker, home);
  else walker.animationFrame = 0;
}

/**
 * Moves a walker one tick at its type speed along its route to its destination (native GathererMove through the route search).
 * @param {Object} state city state with grids and gridStart
 * @param {Object} walker walker record
 * @returns {void}
 */
function moveToTomb(state, walker) {
  if (!state.grids?.terrain) return;
  moveAtTypeSpeed(state, walker);
}

/**
 * The artisan's walk to the tomb (native ArtisanGoToTomb): on arrival at a tomb tile the walker works, otherwise it returns;
 * a lost walker roams again.
 * @param {Object} state city state with grids and buildings
 * @param {Object} walker tomb artisan record
 * @returns {void}
 */
function artisanGoToTomb(state, walker) {
  const tile = state.grids.buildingIds[walker.destinationGridOffset];
  const tomb = tile !== 0 && isRoyalTombType(state.buildings[tile].buildingType);
  walker.isGhost = 0;
  walker.terrainUsage = tomb ? TERRAIN_ROADS_OR_SITE : TERRAIN_PREFER_ROADS;
  moveToTomb(state, walker);
  if (walker.direction === WalkerDirection.arrived) {
    if (tomb) {
      walker.actionState = TombArtisanAction.working;
      walker.waitTicks = 0;
    } else {
      walker.actionState = TombArtisanAction.returning;
    }
  } else if (walker.direction === WalkerDirection.lost) {
    walker.actionState = TombArtisanAction.roaming;
    walker.waitTicks = 0;
  } else if (walker.direction === WalkerDirection.reroute) {
    removeHeldRoute(walker);
  }
}

/**
 * The artisan's work (native ArtisanWork): the tomb the walker stands at gets one work step; a missing tomb sends it roaming
 * and a lost guild ends it.
 * @param {Object} state city state with grids and buildings
 * @param {Object} walker tomb artisan record
 * @param {Object} home guild record
 * @returns {void}
 */
function artisanWork(state, walker, home) {
  const tile = state.grids.buildingIds[walker.destinationGridOffset];
  walker.isGhost = 0;
  if (tile === 0) {
    walker.actionState = TombArtisanAction.roaming;
    walker.waitTicks = 0;
    return;
  }
  if (home.state !== BuildingState.InUse) {
    walker.state = WalkerState.Dead;
    return;
  }
  if (isRoyalTombType(state.buildings[tile].buildingType)) {
    royalTombWork(state, tile, walker, TombArtisanAction.returning);
  } else {
    walker.actionState = TombArtisanAction.returning;
    walker.destinationX = home.roadAccessX;
    walker.destinationY = home.roadAccessY;
  }
}

/**
 * Sets the image of a tomb artisan at the end of its tick (native image selection of WalkerTombArtisanActionLive).
 * @param {Object} state city state with orientation
 * @param {Object} walker tomb artisan record
 * @returns {void}
 */
function artisanImage(state, walker) {
  let direction = ((walker.direction << 24) >> 24) - (state.orientation ?? 0);
  if (direction < 0) direction += WALKER_DIRECTION_COUNT;
  walker.imageDirection = direction;
  if (walker.actionState === Motion.dying) {
    setImage(walker, ARTISAN_IMAGE_GROUP.corpse, corpseFrame(walker.waitTicks));
  } else if (walker.actionState === TombArtisanAction.working) {
    setImage(walker, ARTISAN_IMAGE_GROUP.work, (walker.animationFrame >> 1) * WALKER_DIRECTION_COUNT + direction);
  } else {
    setImage(walker, ARTISAN_IMAGE_GROUP.walk, walker.animationFrame * WALKER_DIRECTION_COUNT + direction);
  }
}

/**
 * One tick of a tomb artisan (native WalkerTombArtisanActionLive): roaming for a task, walking to the tomb, working in it, and
 * returning to the guild, where the walker is removed.
 * @param {Object} state city state with buildings, walkers, grids and rng
 * @param {Object} walker tomb artisan record
 * @returns {void}
 */
export function updateTombArtisan(state, walker) {
  if (walker.state !== WalkerState.Alive) return;
  walker.animationFrame += 1;
  if (walker.animationFrame >= FRAME_COUNT) walker.animationFrame = 0;
  walker.terrainUsage = 1;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = MAX_ROAM;
  const home = state.buildings[walker.buildingId];
  if (!home || home.state !== BuildingState.InUse || home.buildingType !== BuildingType.ArtisansGuild) {
    walker.state = WalkerState.Dead;
    return;
  }
  switch (walker.actionState) {
    case Motion.dying:
      corpseWaitTick(state, walker);
      if (walker.state === WalkerState.Dead) {
        home.assignedWalkerCount = ((home.assignedWalkerCount ?? 0) - 1) & 255;
        home.monumentWorkerId = 0;
      }
      break;
    case Motion.fighting:
      walker.isGhost = 0;
      meleeTick(state, walker);
      break;
    case Motion.onFerry: break;
    case Motion.waitingForFerry:
      walker.animationFrame = 0;
      walker.waitTicks += 1;
      if (walker.waitTicks > FERRY_WAIT_TICKS) {
        walker.waitTicks = 0;
        if (!state.laborerHooks?.queuedForFerry?.(state, walker)) walker.actionState = TombArtisanAction.roaming;
      }
      break;
    case TombArtisanAction.roaming: artisanLookForTask(state, walker, home); break;
    case TombArtisanAction.goingToTomb: artisanGoToTomb(state, walker); break;
    case TombArtisanAction.working: artisanWork(state, walker, home); break;
    case TombArtisanAction.returning:
      walker.isGhost = 0;
      walker.terrainUsage = TERRAIN_ROADS_OR_SITE;
      moveToTomb(state, walker);
      if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.lost
        || walker.direction === WalkerDirection.reroute) {
        if (walker.direction === WalkerDirection.reroute) removeHeldRoute(walker);
        walker.state = WalkerState.Dead;
        home.assignedWalkerCount = ((home.assignedWalkerCount ?? 0) - 1) & 255;
      }
      break;
    default: break;
  }
  artisanImage(state, walker);
}

/**
 * Dispatches a new tomb artisan from its guild (native GuildSpawnArtisan after the walker was created): the painting task is
 * asked when the guild holds paint, then the lamp task when it holds lamps; the artisan that finds a task is sent, the guild
 * gives up one load, and one that finds none becomes a ghost in the dying state.
 * @param {Object} state city state with buildings and walkers
 * @param {Object} guild artisans' guild record
 * @param {Object} walker new tomb artisan record
 * @returns {void}
 */
export function dispatchTombArtisan(state, guild, walker) {
  const dispatch = (field) => {
    walker.actionState = TombArtisanAction.goingToTomb;
    walker.roamLength = 0;
    guild[field] = Math.max(0, (guild[field] ?? 0) - ARTISAN_STOCK_NEEDED);
  };
  if ((guild.secondaryInputStock ?? 0) >= ARTISAN_STOCK_NEEDED && findTombTask(state, walker, PAINT_STAGE) !== 0) {
    dispatch("secondaryInputStock");
    return;
  }
  if ((guild.storedAmount ?? 0) >= ARTISAN_STOCK_NEEDED && findTombTask(state, walker, LAMP_STAGE) !== 0) {
    dispatch("storedAmount");
    return;
  }
  walker.isGhost = 1;
  walker.actionState = Motion.dying;
}

registerWalkerUpdate(TombWorkerType.artisan, updateTombArtisan);
