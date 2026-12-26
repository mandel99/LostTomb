/**
 * Guild builders on a pyramid: the walker state machines of the stone mason, the bricklayer and the carpenter, their job
 * finders and the block work step they share.
 * Original owners: game/walker/CarpenterLive.c (WalkerCarpenterActionLive, WalkerBricklayerActionLive,
 * WalkerStonemasonActionLive and their steps), game/monuments/PyramidBlockWorkLive.c (PyramidBlockWorkTickLive),
 * game/monuments/PyramidAssignWorker.c (PyramidAssignWorker), game/monuments/LaborerJobFinders.c
 * (LaborerFindPyramidRampJob), game/building/TypeQueries.c (LaborerPyramidSetLayoutTarget),
 * game/monuments/PyramidWorkers.c (PyramidCarpenterWorkTick), game/walker/RecordQueries.c (MonumentWorkerResetTravel) and
 * game/walker/TargetExtensions.c (LaborerFindPriorityJob).
 *
 * Ported for the pyramid, mastaba, mausoleum and sun temple (sunTempleWorkers.js); the job finders also reach the sphinx,
 * obelisk, library, caesareum, lighthouse, royal tombs and Abu Simbel through their own work modules. A builder that
 * reaches a tile of another monument kind goes home. The builder walks with the web route step (routeTick) and holds no
 * route slot, so the native removal of a route (removeRoute, WalkerDetachSlot of walkerRouteSlots.js) has no slot to free
 * here and the route is recomputed each tick. The complex temple branch is in pyramidTempleWork.js, the
 * walker images in builderImages.js; the melee and the corpse wait are the walker combat steps of military/combat.js.
 *
 * Interim, not native: the block step is gated on the stone the laborers brought to the site
 * (the native game hands each load to the waiting mason; see pyramidStoneSleds.js).
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { mausoleumFindWork, mausoleumWork } from "./mausoleumWorkers.js";
import { sphinxFindWork, sphinxWalkerWorkTick } from "./sphinxWork.js";
import { obeliskFindWork, obeliskWalkerWorkTick } from "./obeliskWork.js";
import { sunTempleFindWork, sunTempleWork } from "./sunTempleWorkers.js";
import { royalTombFindWork, royalTombWork } from "./royalTombWorkers.js";
import { isRoyalTombType } from "./royalTombProgress.js";
import { libraryFindWork, caesareumFindWork, lighthouseFindWork } from "./monumentMaterialChecks.js";
import { libraryWork, caesareumWork, lighthouseWork } from "./monumentStageWork.js";
import { abuSimbelFindWork, abuSimbelWork } from "./abuSimbelWorkers.js";
import { BuildingType } from "./buildMenu.js";
import { moveAtTypeSpeed, removeHeldRoute, roamTick, WalkerDirection } from "./walkers.js";
import { TerrainUsage } from "./routeSearch.js";
import { findRoadWithin } from "./walkerTypes/common.js";
import { PyramidStyle, pyramidPartCount } from "./pyramidPlacement.js";
import { partHasPendingWork, isHalfLayer } from "./pyramidProgress.js";
import { advancePyramidBlock } from "./pyramidWork.js";
import { pyramidReleaseEntryTile } from "./demolitionParts.js";
import { refreshPyramidStrip, updatePyramidPart } from "./pyramidImages.js";
import { pyramidAvailableWorkerSlot, buildPyramidRamp } from "./pyramidCrew.js";
import { pyramidRampEntries } from "./pyramidRampTable.js";
import { PYRAMID_ENTRY_ENTRIES, MASTABA_ENTRY_ENTRIES } from "./pyramidEntranceTables.js";
import { meleeTick, corpseWaitTick } from "./military/combat.js";
import { refreshBuilderImage, BuilderKind } from "./builderImages.js";
import { claimMissingTemplePiece, pyramidTempleWork } from "./pyramidTempleWork.js";
import { beginMonumentTravel, advanceMonumentTravel, snapMonumentWalkerToTarget, MonumentWalkMode, tileChainSteps } from "./monumentTravel.js";
import {
  WorkerType, CarpenterAction, BricklayerAction, StonemasonAction,
  collectWorkPieces, nextWorkPiece, pyramidWorkerClaimActive, selectPyramidPiece, walkOnPyramidRamp, stonemasonArriveAtPiece,
} from "./pyramidWorkerSelection.js";
import { buildingIdsOf, typeGroup } from "./recordIndex.js";

/** Parts of the pyramids. */
const PYRAMID_PARTS = typeGroup((type) => type === BuildingType.Pyramid);

/** Walker actions shared by all builders (walker/WalkerActionIds.h). */
const Motion = Object.freeze({ dying: 4, fighting: 5, onFerry: 6, waitingForFerry: 7 });
/** Grid terrain flag of a monument site (native terrain bit of the pyramid ground). */
const MONUMENT_SITE_TERRAIN = 1 << 28;
/** Ticks of the animation frame cycle of the builders. */
const FRAME_COUNT = 12;
/** Ticks a carpenter waits after a mausoleum step before it looks for work again (native MausoleumRest). */
const MAUSOLEUM_REST_TICKS = 10;
/** Largest roam of a builder before it goes home. */
const MAX_ROAM = 512;
/** Radius of the road search around the home when the roam ends. */
const HOME_ROAD_RADIUS = 2;
/** Ticks of a ghost carpenter before it shows, and of a ferry wait before the queue is asked. */
const GHOST_TICKS = 10;
const FERRY_WAIT_TICKS = 100;
/** Job wait: base ticks plus a random spread (native TaskWaitBase and TaskWaitSpread). */
const TASK_WAIT_BASE = 30;
const TASK_WAIT_SPREAD = 30;
/** Ticks a carpenter works on a ramp before it is built (native RampTicks). */
const RAMP_TICKS = 30;
/** Delays of the block work (native guildBuildDelays): laying a block takes the first two, taking one down the third. */
const BUILD_DELAY_FIRST = 41;
const BUILD_DELAY_SECOND = 69;
const REMOVE_DELAY = 40;
/** Pyramid status of a part being taken down (pyramidWorkPhase). */
const PHASE_REMOVING = 1;
/** Action states of the builders per walker type for the block work step: failed, ready and travelling. */
const BLOCK_ACTIONS = Object.freeze({
  [WorkerType.stoneMason]: Object.freeze({ failed: StonemasonAction.goingHome, ready: StonemasonAction.arrivingAtPiece, travelling: StonemasonAction.travelling }),
  [WorkerType.bricklayer]: Object.freeze({ failed: BricklayerAction.goingHome, ready: BricklayerAction.goingHome, travelling: BricklayerAction.travelling }),
});
/** Carpenter walk-on-ramp mode, and the ramp modes of the other builders (native BuilderRamp mode argument). */
const RAMP_MODE_CARPENTER = 1;
const RAMP_MODE_MASON = 0;

/**
 * Block options for the block arithmetic of a monument (advancePyramidBlock).
 * @param {Object} state city state with pyramidStyle
 * @param {{pyramidSizeVariant: number}} root root record
 * @returns {{style: number, partCount: number, oneLayerFlag: Function}} block options
 */
export function blockArithmetic(state, root) {
  const style = state.pyramidStyle ?? 0;
  return { style, partCount: pyramidPartCount(style, root.pyramidSizeVariant), oneLayerFlag: isHalfLayer };
}

/**
 * Starts the ramp walk of a builder that reached the monument (native MonumentWorkerResetTravel): the walk mode is the ramp
 * wait, and the travel starts and ends at the building on the destination tile.
 * @param {{grids: {buildingIds: ArrayLike<number>}}} state city state
 * @param {Object} walker builder record
 * @returns {void}
 */
export function resetMonumentTravel(state, walker) {
  const buildingId = state.grids.buildingIds[walker.destinationGridOffset];
  walker.monumentWalkMode = MonumentWalkMode.rampWait;
  walker.monumentFromBuilding = buildingId;
  walker.monumentFromPosition = 0;
  walker.monumentToBuilding = buildingId;
  walker.monumentToPosition = 0;
  walker.monumentTravelProgress = 1;
  walker.monumentTravelLength = 15;
}

/**
 * Moves a builder one tick at its type speed along the road toward its destination tile. The destination grid offset names the building tile
 * the builder works on; the road tile it walks to is the destination column and row (native GathererMove).
 * @param {Object} state city state with grids and gridStart
 * @param {Object} walker builder record
 * @returns {number} the direction after the step (arrived, reroute or lost give the route result)
 */
export function moveToDestination(state, walker) {
  if (!state.grids?.terrain) return walker.direction;
  return moveAtTypeSpeed(state, walker);
}

/**
 * Ends a builder. The guild's walker count is counted again from the living walkers every tick (monumentWorkers.js), as in
 * the original (native StonemasonDies, BricklayerDies and LeaveGuild lower the count, and the next count agrees).
 * @param {{buildings: Array<Object>}} state city state
 * @param {Object} walker builder record
 * @returns {void}
 */
function endBuilder(state, walker) {
  walker.state = WalkerState.Dead;
  const guild = state.buildings[walker.buildingId];
  if (guild) guild.assignedWalkerCount = ((guild.assignedWalkerCount ?? 0) - 1) & 255;
}

/**
 * Entry destination of a worker on a pyramid or mastaba: the road tile of the entry part and the part's tile (native
 * PyramidAssignWorker and LaborerPyramidSetLayoutTarget).
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {Object} walker builder record
 * @param {number} rootId root id of the monument
 * @returns {number} the entry part id
 */
function setEntryDestination(state, walker, rootId) {
  const style = state.pyramidStyle ?? 0;
  const variant = state.buildings[rootId].pyramidSizeVariant;
  const mastaba = style === PyramidStyle.mastaba;
  const entry = state.buildings[rootId + (mastaba ? MASTABA_ENTRY_ENTRIES[variant] : PYRAMID_ENTRY_ENTRIES[variant])];
  walker.destinationX = mastaba ? entry.x : entry.roadAccessX;
  walker.destinationY = mastaba ? entry.y + 2 : entry.roadAccessY;
  walker.destinationGridOffset = entry.gridOffset;
  walker.roamLength = 0;
  return rootId + (mastaba ? MASTABA_ENTRY_ENTRIES[variant] : PYRAMID_ENTRY_ENTRIES[variant]);
}

/**
 * The job finder of the bricklayer and the stone mason (native PyramidAssignWorker): the first pyramid with blocks left whose
 * frontier has a piece this worker kind may take. The piece is claimed and the walker's destination is the monument entry.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker builder record
 * @param {number} mode 0 for the bricklayer (the mudbrick style takes pieces with pending work), 1 for the stone mason
 * @returns {number} the claimed part id, or 0 when there is no job
 */
export function assignPyramidWorker(state, walker, mode) {
  const buildings = state.buildings;
  const style = state.pyramidStyle ?? 0;
  /* The search goes on behind the last part of a pyramid it looked at. */
  let nextRoot = 1;
  for (const root of buildingIdsOf(state, PYRAMID_PARTS)) {
    const b = buildings[root];
    if (root < nextRoot || !b || b.state !== BuildingState.InUse || b.buildingType !== BuildingType.Pyramid) continue;
    if (b.monumentRemainingBlocks) {
      for (const part of collectWorkPieces(state, root)) {
        const piece = buildings[part];
        if (pyramidAvailableWorkerSlot(buildings, part, style) !== 0) continue;
        if (piece.pyramidWorkerId) {
          if (!pyramidWorkerClaimActive(state, part)) piece.pyramidWorkerId = 0;
          if (piece.pyramidWorkerId) continue;
        }
        const pending = partHasPendingWork(buildings, part, style);
        if (style < PyramidStyle.bent || style > PyramidStyle.mastaba
          || (style === PyramidStyle.mudbrick && ((mode === 0 && !pending) || (mode !== 0 && pending)))) continue;
        piece.pyramidWorkerId = walker.id;
        setEntryDestination(state, walker, root);
        return part;
      }
    }
    if (mode === 1 && claimMissingTemplePiece(state, walker, root) !== 0) return root;
    nextRoot = root + pyramidPartCount(style, b.pyramidSizeVariant);
  }
  return 0;
}

/**
 * The job finder of the stone mason (native LaborerFindPriorityJob): the pyramid first (mode 1, native
 * PyramidAssignWorkerMode1: no job on a mastaba, which only the bricklayers build).
 * The finders of the other monument kinds belong to the walkers of those monuments in this port.
 * @param {Object} state city state
 * @param {Object} walker stone mason record
 * @returns {number} the claimed part id, or 0
 */
export function findStonemasonJob(state, walker) {
  const pyramid = (state.pyramidStyle ?? PyramidStyle.pyramid) === PyramidStyle.mastaba ? 0 : assignPyramidWorker(state, walker, 1);
  if (pyramid !== 0) return pyramid;
  const sphinx = sphinxFindWork(state, walker);
  if (sphinx !== 0) return sphinx;
  const obelisk = obeliskFindWork(state, walker);
  if (obelisk !== 0) return obelisk;
  /* Native LaborerFindPriorityJob order: pyramid, sphinx, obelisk, sun temple, library, Abu Simbel, lighthouse, tombs, caesareum, mausoleum. */
  const sunTemple = sunTempleFindWork(state, walker);
  if (sunTemple !== 0) return sunTemple;
  const library = libraryFindWork(state, walker);
  if (library !== 0) return library;
  const abuSimbel = abuSimbelFindWork(state, walker);
  if (abuSimbel !== 0) return abuSimbel;
  const lighthouse = lighthouseFindWork(state, walker);
  if (lighthouse !== 0) return lighthouse;
  const tomb = royalTombFindWork(state, walker);
  if (tomb !== 0) return tomb;
  const caesareum = caesareumFindWork(state, walker);
  if (caesareum !== 0) return caesareum;
  return mausoleumFindWork(state, walker);
}

/**
 * The job finder of the carpenter (native LaborerFindMonumentJob): the ramp job of a pyramid first, then the mausoleum.
 * @param {Object} state city state
 * @param {Object} walker carpenter record
 * @returns {number} the claimed part id, or 0 when there is no job
 */
export function findCarpenterJob(state, walker) {
  const ramp = findPyramidRampJob(state, walker);
  if (ramp !== 0) return ramp;
  const sphinx = sphinxFindWork(state, walker);
  if (sphinx !== 0) return sphinx;
  const obelisk = obeliskFindWork(state, walker);
  if (obelisk !== 0) return obelisk;
  /* Native LaborerFindMonumentJob order: ramp, sphinx, obelisk, caesareum, lighthouse, sun temple, library, Abu Simbel, mausoleum. */
  const caesareum = caesareumFindWork(state, walker);
  if (caesareum !== 0) return caesareum;
  const lighthouse = lighthouseFindWork(state, walker);
  if (lighthouse !== 0) return lighthouse;
  const sunTemple = sunTempleFindWork(state, walker);
  if (sunTemple !== 0) return sunTemple;
  const library = libraryFindWork(state, walker);
  if (library !== 0) return library;
  const abuSimbel = abuSimbelFindWork(state, walker);
  if (abuSimbel !== 0) return abuSimbel;
  return mausoleumFindWork(state, walker);
}

/**
 * The ramp job finder of the carpenter (native LaborerFindPyramidRampJob and LaborerPyramidSetLayoutTarget): the first part
 * with an open worker slot on a ramp of any pyramid that no active worker holds. The part is claimed and the walker's
 * destination is the monument entry.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker carpenter record
 * @returns {number} the entry part id, or 0 when there is no job
 */
export function findPyramidRampJob(state, walker) {
  const buildings = state.buildings;
  const style = state.pyramidStyle ?? 0;
  if (style === PyramidStyle.mastaba) return 0;
  /* The search goes on behind the last part of a pyramid it looked at. */
  let nextRoot = 1;
  for (const id of buildingIdsOf(state, PYRAMID_PARTS)) {
    const root = buildings[id];
    if (id < nextRoot || !root || root.state !== BuildingState.InUse || root.buildingType !== BuildingType.Pyramid) continue;
    for (const ramp of pyramidRampEntries(root.pyramidSizeVariant)) {
      const part = ramp.part + id;
      if (pyramidAvailableWorkerSlot(buildings, part, style) === 0) continue;
      if (buildings[part].pyramidWorkerId === 0 || !pyramidWorkerClaimActive(state, part)) {
        buildings[part].pyramidWorkerId = walker.id;
        return setEntryDestination(state, walker, id);
      }
      break;
    }
    nextRoot = id + pyramidPartCount(style, root.pyramidSizeVariant);
  }
  return 0;
}

/**
 * Starts a leg to the next piece of the work ring (native Travel of PyramidBlockWorkTickLive).
 * @param {Object} state city state
 * @param {Object} walker builder record
 * @param {number} ready action state to take
 * @param {boolean} select true to choose the walk mode from the piece shape
 * @returns {void}
 */
function travelToNextPiece(state, walker, ready, select) {
  walker.actionState = ready;
  beginMonumentTravel(state, walker, nextWorkPiece(state, walker.monumentToBuilding), walker.monumentToPosition, select);
}

/**
 * One block work step of a stone mason or bricklayer on its part (native PyramidBlockWorkTickLive): the walker counts the
 * block delay, then lays or takes down one block, and chooses the next piece.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {number} partId part the walker works on
 * @param {Object} walker builder record
 * @returns {boolean} true when a block was laid or taken down
 */
export function pyramidBlockWorkTick(state, partId, walker) {
  const buildings = state.buildings;
  const b = buildings[partId];
  const actions = BLOCK_ACTIONS[walker.type] ?? { failed: 0, ready: 0, travelling: 0 };
  const root = partId - b.subtype;
  const main = buildings[root];
  const finish = () => {
    walker.actionState = actions.failed;
    walker.monumentWalkMode = 0;
  };
  if (main.monumentRemainingBlocks < 1) {
    finish();
    return false;
  }
  if (b.pyramidWorkerId !== walker.id && pyramidWorkerClaimActive(state, partId)) {
    if (actions.ready === actions.failed) finish();
    else if (b.pyramidWorkPhase === PHASE_REMOVING) travelToNextPiece(state, walker, actions.ready, false);
    else selectPyramidPiece(state, walker, true, actions.failed, actions.ready, actions.travelling);
    return false;
  }
  const delay = b.pyramidWorkPhase === 0 ? BUILD_DELAY_FIRST + BUILD_DELAY_SECOND : REMOVE_DELAY;
  walker.waitTicks = ((walker.waitTicks + 1) << 16) >> 16;
  if (walker.waitTicks < delay) return false;
  const style = state.pyramidStyle ?? 0;
  b.pyramidWorkerId = 0;
  const advanced = advancePyramidBlock(buildings, partId, blockArithmetic(state, main));
  walker.waitTicks = 0;
  // Native PyramidBlockWorkTickLive redraws the part, releases the entry tile after the last block, and with the ramp
  // shaped style redraws the parts whose ramps were taken away.
  updatePyramidPart(state, partId);
  if (advanced.released) pyramidReleaseEntryTile(state, root);
  for (const piece of advanced.ramped) updatePyramidPart(state, piece);
  if (style === PyramidStyle.stepped && main.monumentRemainingBlocks === 0) return true;
  if (b.pyramidWorkPhase === PHASE_REMOVING && buildings[root].pyramidWorkPhase !== 0) {
    if (actions.ready === 0) finish();
    else travelToNextPiece(state, walker, actions.ready, true);
  } else {
    selectPyramidPiece(state, walker, false, actions.failed, actions.ready, actions.travelling);
  }
  return true;
}

/**
 * One carpenter work step on a ramp part (native PyramidCarpenterWorkTick): after the ramp ticks the ramp is built and the
 * carpenter goes home; a part with no open slot sends it home at once.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {number} partId part the carpenter stands on
 * @param {Object} walker carpenter record
 * @returns {void}
 */
function carpenterWorkTick(state, partId, walker) {
  const buildings = state.buildings;
  const style = state.pyramidStyle ?? 0;
  const b = buildings[partId];
  if (pyramidAvailableWorkerSlot(buildings, partId, style) !== 0
    && (b.pyramidWorkerId === walker.id || !pyramidWorkerClaimActive(state, partId))) {
    walker.waitTicks += 1;
    if (walker.waitTicks >= RAMP_TICKS) {
      buildPyramidRamp(buildings, partId, style, (piece) => updatePyramidPart(state, piece));
      walker.actionState = CarpenterAction.headingHome;
      b.pyramidWorkerId = 0;
      walker.monumentWalkMode = 0;
    }
    return;
  }
  walker.actionState = CarpenterAction.headingHome;
  walker.monumentWalkMode = 0;
}

/**
 * The shared start of a builder tick: the animation frame, the road terrain usage, the roam limit and the checks of the
 * guild. A builder whose guild is gone ends where it stands.
 * @param {Object} state city state with buildings
 * @param {Object} walker builder record
 * @param {number} guildType building type of the builder's guild
 * @returns {Object|null} the guild record, or null when the walker was ended
 */
function startBuilderTick(state, walker, guildType) {
  walker.animationFrame += 1;
  if (walker.animationFrame >= FRAME_COUNT) walker.animationFrame = 0;
  walker.terrainUsage = TerrainUsage.roads;
  walker.useCrossCountry = 0;
  walker.maxRoamLength = MAX_ROAM;
  const home = state.buildings[walker.buildingId];
  if (!home || home.state !== BuildingState.InUse || home.buildingType !== guildType) {
    walker.state = WalkerState.Dead;
    return null;
  }
  return home;
}

/**
 * The ferry wait of a builder: after the wait the queue is asked, and a walker that cannot queue roams again.
 * @param {Object} state city state with the optional laborerHooks.queuedForFerry
 * @param {Object} walker builder record
 * @param {number} roaming the roaming action of the builder
 * @returns {void}
 */
function waitForFerry(state, walker, roaming) {
  walker.animationFrame = 0;
  walker.waitTicks += 1;
  if (walker.waitTicks > FERRY_WAIT_TICKS) {
    walker.waitTicks = 0;
    if (!state.laborerHooks?.queuedForFerry?.(state, walker)) walker.actionState = roaming;
  }
}

/**
 * The job look of a roaming builder (native LookForJob steps): after a random wait it asks its finder, and while it still
 * roams it walks on; at the end of the roam it walks home to a road near its guild, or dies when there is none.
 * @param {Object} state city state with rng, grids and buildings
 * @param {Object} walker builder record
 * @param {Object} home guild record
 * @param {{roaming: number, goingToSite: number, goingHome: number, find: (state: Object, walker: Object) => number}} kind
 *   the builder's action states and job finder
 * @returns {void}
 */
function lookForJob(state, walker, home, kind) {
  walker.waitTicks += 1;
  if (walker.waitTicks > (state.rng.advance().random1_15Bit % TASK_WAIT_SPREAD) + TASK_WAIT_BASE) {
    if (kind.find(state, walker)) {
      walker.actionState = kind.goingToSite;
      removeHeldRoute(walker);
      walker.roamLength = 0;
    }
    walker.waitTicks = 0;
  }
  if (walker.actionState !== kind.roaming) {
    walker.animationFrame = 0;
    return;
  }
  walker.roamLength += 1;
  if (walker.roamLength >= walker.maxRoamLength) {
    const road = findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS);
    if (!road) {
      walker.actionState = Motion.dying;
      if (state.grids) roamTick(walker, state.grids);
      return;
    }
    walker.actionState = kind.goingHome;
    walker.destinationX = road.x;
    walker.destinationY = road.y;
    removeHeldRoute(walker);
    walker.roamLength = 0;
  }
  if (state.grids) roamTick(walker, state.grids);
}

/**
 * Whether the tile a builder works on is a pyramid site: the walker's site building is a pyramid and the tile carries the
 * monument site terrain (native PyramidSite and StonemasonPyramidSite).
 * @param {Object} state city state with grids and buildings
 * @param {Object} walker builder record (entertainmentBuildingId names the site, also called laborerSiteId)
 * @param {number} gridOffset tile
 * @returns {boolean} true for a pyramid site tile
 */
function isPyramidSiteTile(state, walker, gridOffset) {
  return state.buildings[walker.entertainmentBuildingId]?.buildingType === BuildingType.Pyramid
    && (state.grids.terrain[gridOffset] & MONUMENT_SITE_TERRAIN) !== 0;
}

/**
 * Corpse step of a dying builder: the corpse wait runs, and when it ends the walker the guild's walker count is lowered
 * (native StonemasonDies, BricklayerDies and the carpenter's LeaveGuild).
 * @param {Object} state city state
 * @param {Object} walker builder record
 * @returns {void}
 */
function dyingBuilder(state, walker) {
  corpseWaitTick(state, walker);
  if (walker.state !== WalkerState.Dead) return;
  const guild = state.buildings[walker.buildingId];
  if (guild) guild.assignedWalkerCount = ((guild.assignedWalkerCount ?? 0) - 1) & 255;
}

/**
 * One tick of a stone mason (native WalkerStonemasonActionLive) on a pyramid. The monument travel states run through the
 * piece selection, ramp walk and arrival of pyramidWorkerSelection.js.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker stone mason record
 * @returns {void}
 */
export function updateStonemasonWalker(state, walker) {
  // The stone mason and the bricklayer start their tick without a negative wait; the native carpenter has no such step.
  if (walker.waitTicks < 0) walker.waitTicks = 0;
  walker.isGhost = 0;
  const home = startBuilderTick(state, walker, BuildingType.StonemasonsGuild);
  if (!home) return;
  let started = false;
  if (walker.monumentWalkMode > 0) {
    const monument = state.buildings[walker.monumentToBuilding];
    if (!monument || monument.buildingType !== BuildingType.Pyramid || monument.state === 0) {
      walker.actionState = StonemasonAction.goingHome;
      walker.monumentWalkMode = 0;
    }
  }
  switch (walker.actionState) {
    case Motion.dying: dyingBuilder(state, walker); break;
    case Motion.fighting: meleeTick(state, walker); break;
    case Motion.onFerry: break;
    case Motion.waitingForFerry: waitForFerry(state, walker, StonemasonAction.roaming); break;
    case StonemasonAction.roaming:
      lookForJob(state, walker, home, {
        roaming: StonemasonAction.roaming, goingToSite: StonemasonAction.goingToSite, goingHome: StonemasonAction.goingHome,
        find: findStonemasonJob,
      });
      break;
    case StonemasonAction.goingToSite: stonemasonGoToSite(state, walker); break;
    case StonemasonAction.waiting: stonemasonWait(state, walker); break;
    case StonemasonAction.working: started = stonemasonWork(state, walker, home); break;
    case StonemasonAction.goingHome: stonemasonGoHome(state, walker, home); break;
    case StonemasonAction.onRamp:
      walkOnPyramidRamp(state, walker, RAMP_MODE_MASON, StonemasonAction.goingHome, StonemasonAction.selectingPiece);
      break;
    case StonemasonAction.selectingPiece:
      selectPyramidPiece(state, walker, true, StonemasonAction.goingHome, StonemasonAction.arrivingAtPiece, StonemasonAction.travelling);
      break;
    case StonemasonAction.arrivingAtPiece: stonemasonArriveAtPiece(state, walker); break;
    case StonemasonAction.travelling:
      if (!advanceMonumentTravel(state, walker, 1)) break;
      snapMonumentWalkerToTarget(state, walker, walker);
      walker.actionState = state.buildings[walker.monumentToBuilding].pyramidWorkPhase !== 0
        ? StonemasonAction.working : StonemasonAction.waiting;
      walker.waitTicks = 0;
      break;
    default: break;
  }
  refreshBuilderImage(state, walker, BuilderKind.stonemason, started);
}

/**
 * Tells whether a building type is a sphinx or an obelisk, the sites a carpenter or stone mason reaches in the working state
 * (native StonemasonArrivalState and CarpenterGoToSite work-site types).
 * @param {number} type building type
 * @returns {boolean} true for the sphinx and both obelisks
 */
function isSphinxOrObelisk(type) {
  return type === BuildingType.Sphinx || type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk;
}

/**
 * Tells whether a building type is the library, the Caesareum or the lighthouse, whose stone masons wait for a load.
 * @param {number | undefined} type building type
 * @returns {boolean} true for the three monuments
 */
function isWaitingComplexType(type) {
  return type === BuildingType.AlexandriaLibrary || type === BuildingType.Caesareum || type === BuildingType.Lighthouse;
}

/**
 * The stone mason's walk to the monument (native StonemasonGoToSite). Other monument kinds than the pyramid are not served
 * here, so a mason that reaches one goes home.
 * @param {Object} state city state
 * @param {Object} walker stone mason record
 * @returns {void}
 */
function stonemasonGoToSite(state, walker) {
  const gridOffset = walker.destinationGridOffset;
  const tile = state.grids.buildingIds[gridOffset];
  walker.terrainUsage = TerrainUsage.roadsOrSite;
  moveToDestination(state, walker);
  if (walker.direction === WalkerDirection.arrived) {
    if (tile !== 0) {
      if (state.buildings[tile].buildingType === BuildingType.Pyramid) {
        walker.actionState = StonemasonAction.onRamp;
        resetMonumentTravel(state, walker);
      } else if (state.buildings[tile].buildingType === BuildingType.Mausoleum) {
        walker.actionState = StonemasonAction.waiting;
        walker.waitTicks = 0;
      } else if (state.buildings[tile].buildingType === BuildingType.SunTemple) {
        /* Native StonemasonArrivalState: the main part works at once, every other part waits for the load. */
        walker.actionState = state.buildings[tile].subtype !== 0 ? StonemasonAction.waiting : StonemasonAction.working;
        walker.waitTicks = 0;
      } else if (isSphinxOrObelisk(state.buildings[tile].buildingType) || state.buildings[tile].buildingType === BuildingType.AbuSimbel
        || isRoyalTombType(state.buildings[tile].buildingType)) {
        walker.actionState = StonemasonAction.working;
        walker.waitTicks = 0;
      } else if (isWaitingComplexType(state.buildings[tile].buildingType)) {
        /* Native StonemasonArrivalState: the library, Caesareum and lighthouse masons wait for a load. */
        walker.actionState = StonemasonAction.waiting;
        walker.waitTicks = 0;
      } else {
        walker.actionState = StonemasonAction.goingHome;
      }
    } else if (state.buildings[walker.entertainmentBuildingId]?.buildingType !== BuildingType.Pyramid) {
      walker.actionState = StonemasonAction.goingHome;
    } else if ((state.grids.terrain[gridOffset] & MONUMENT_SITE_TERRAIN) !== 0) {
      walker.actionState = StonemasonAction.working;
      walker.waitTicks = 0;
    } else {
      // The mason stands off the site: the complex temple ground of its pyramid is marked again.
      refreshPyramidStrip(state, walker.entertainmentBuildingId);
      walker.actionState = StonemasonAction.goingHome;
    }
  } else if (walker.direction === WalkerDirection.lost || walker.direction === WalkerDirection.reroute) {
    if (isPyramidSiteTile(state, walker, gridOffset)) {
      const steps = tileChainSteps(state);
      steps.detach(walker);
      walker.x = walker.destinationX;
      walker.y = walker.destinationY;
      walker.gridOffset = walker.destinationGridOffset;
      steps.attach(walker);
      walker.actionState = StonemasonAction.working;
      walker.waitTicks = 0;
      return;
    }
    /* Native StonemasonGoToSite: a lost mason of the library, Abu Simbel, Caesareum or lighthouse keeps its action. */
    removeHeldRoute(walker);
    const siteType = state.buildings[walker.entertainmentBuildingId]?.buildingType;
    if (!isWaitingComplexType(siteType) && siteType !== BuildingType.AbuSimbel) walker.actionState = StonemasonAction.roaming;
    walker.waitTicks = 0;
  }
}

/**
 * The wait of a stone mason at its piece (native StonemasonWait for a pyramid): it keeps waiting while it holds the piece.
 * @param {Object} state city state with grids, buildings and rng
 * @param {Object} walker stone mason record
 * @returns {void}
 */
function stonemasonWait(state, walker) {
  const tile = state.grids.buildingIds[walker.destinationGridOffset];
  walker.waitTicks += 1;
  if (walker.waitTicks < 0) walker.waitTicks = 0;
  if (((walker.direction << 24) >> 24) > 7) walker.direction = state.rng.advance().random1_3Bit & 7;
  const site = state.buildings[tile];
  if (site && site.buildingType === BuildingType.Pyramid) {
    if (walker.monumentWalkMode === 0) {
      walker.actionState = StonemasonAction.goingHome;
    } else if (walker.id !== site.pyramidWorkerId) {
      walker.actionState = StonemasonAction.goingHome;
      walker.monumentWalkMode = 0;
    }
    return;
  }
  if (site && (site.buildingType === BuildingType.Mausoleum || site.buildingType === BuildingType.SunTemple
    || isRoyalTombType(site.buildingType))) {
    if (walker.id !== site.monumentWorkerId) walker.actionState = StonemasonAction.goingHome;
    return;
  }
  if (site && isWaitingComplexType(site.buildingType)) {
    if (walker.id !== state.buildings[tile - site.subtype].monumentWorkerId) walker.actionState = StonemasonAction.goingHome;
    return;
  }
  removeHeldRoute(walker);
  walker.actionState = StonemasonAction.roaming;
  walker.waitTicks = 0;
}

/**
 * The stone mason's work step (native StonemasonWork for a pyramid): the block step on the tile's part.
 * @param {Object} state city state
 * @param {Object} walker stone mason record
 * @param {Object} home guild record
 * @returns {boolean} true when the pyramid work phase began in this step (native `started`, read by the image)
 */
function stonemasonWork(state, walker, home) {
  const tile = state.grids.buildingIds[walker.destinationGridOffset];
  if (tile === 0) {
    if (isPyramidSiteTile(state, walker, walker.destinationGridOffset)) {
      pyramidTempleWork(state, walker.entertainmentBuildingId, walker, StonemasonAction.goingHome);
    } else {
      walker.actionState = StonemasonAction.roaming;
      walker.waitTicks = 0;
    }
    return false;
  }
  const site = state.buildings[tile];
  if (site.buildingType === BuildingType.Pyramid) {
    const started = site.pyramidWorkPhase === 0;
    pyramidBlockWorkTick(state, tile, walker);
    return started;
  }
  if (site.buildingType === BuildingType.Sphinx) {
    sphinxWalkerWorkTick(state, walker, StonemasonAction.goingHome);
    return false;
  }
  if (site.buildingType === BuildingType.SmallObelisk || site.buildingType === BuildingType.LargeObelisk) {
    obeliskWalkerWorkTick(state, tile, walker, StonemasonAction.goingHome);
    return false;
  }
  if (site.buildingType === BuildingType.Mausoleum) {
    mausoleumWork(state, tile, walker, StonemasonAction.goingHome);
    return false;
  }
  if (site.buildingType === BuildingType.SunTemple) {
    sunTempleWork(state, tile, walker, StonemasonAction.goingHome);
    return false;
  }
  if (isRoyalTombType(site.buildingType)) {
    royalTombWork(state, tile, walker, StonemasonAction.goingHome);
    return false;
  }
  if (site.buildingType === BuildingType.Caesareum) {
    caesareumWork(state, tile, walker, StonemasonAction.goingHome);
    return false;
  }
  if (site.buildingType === BuildingType.Lighthouse) {
    lighthouseWork(state, tile, walker, StonemasonAction.goingHome);
    return false;
  }
  if (site.buildingType === BuildingType.AlexandriaLibrary) {
    libraryWork(state, tile, walker, StonemasonAction.goingHome);
    return false;
  }
  if (site.buildingType === BuildingType.AbuSimbel) {
    abuSimbelWork(state, tile, walker, StonemasonAction.goingHome);
    return false;
  }
  site.monumentRemainingBlocks -= 1;
  walker.actionState = StonemasonAction.goingHome;
  walker.destinationX = home.roadAccessX;
  walker.destinationY = home.roadAccessY;
  return false;
}

/**
 * The stone mason's walk home (native StonemasonGoHome): at the guild it ends.
 * @param {Object} state city state
 * @param {Object} walker stone mason record
 * @param {Object} home guild record
 * @returns {void}
 */
function stonemasonGoHome(state, walker, home) {
  if (walker.destinationX !== home.roadAccessX || walker.destinationY !== home.roadAccessY) {
    walker.destinationX = home.roadAccessX;
    walker.destinationY = home.roadAccessY;
    removeHeldRoute(walker);
  }
  moveToDestination(state, walker);
  const d = walker.direction;
  if (d === WalkerDirection.arrived || d === WalkerDirection.lost || d === WalkerDirection.reroute) endBuilder(state, walker);
}

/**
 * One tick of a bricklayer (native WalkerBricklayerActionLive) on a pyramid.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker bricklayer record
 * @returns {void}
 */
export function updateBricklayerWalker(state, walker) {
  if (walker.waitTicks < 0) walker.waitTicks = 0;
  const home = startBuilderTick(state, walker, BuildingType.BricklayersGuild);
  if (!home) return;
  let started = false;
  switch (walker.actionState) {
    case Motion.dying: dyingBuilder(state, walker); break;
    case Motion.fighting: meleeTick(state, walker); break;
    case Motion.onFerry: break;
    case Motion.waitingForFerry: waitForFerry(state, walker, BricklayerAction.roaming); break;
    case BricklayerAction.roaming:
      lookForJob(state, walker, home, {
        roaming: BricklayerAction.roaming, goingToSite: BricklayerAction.goingToSite, goingHome: BricklayerAction.goingHome,
        find: (s, w) => assignPyramidWorker(s, w, 0),
      });
      break;
    case BricklayerAction.goingHome: {
      walker.terrainUsage = TerrainUsage.preferRoads;
      moveToDestination(state, walker);
      if (walker.direction === WalkerDirection.arrived || walker.direction === WalkerDirection.lost) endBuilder(state, walker);
      else if (walker.direction === WalkerDirection.reroute) removeHeldRoute(walker);
      break;
    }
    case BricklayerAction.goingToSite: bricklayerGoToSite(state, walker); break;
    case BricklayerAction.waiting:
      if (walker.monumentWalkMode === 0) {
        walker.actionState = BricklayerAction.goingHome;
        break;
      }
      walker.waitTicks += 1;
      if (walker.waitTicks < 0) walker.waitTicks = 0;
      if (walker.id !== state.buildings[walker.monumentToBuilding].pyramidWorkerId) {
        walker.actionState = BricklayerAction.goingHome;
        walker.monumentWalkMode = 0;
      }
      break;
    case BricklayerAction.working: started = bricklayerWork(state, walker, home); break;
    case BricklayerAction.onRamp:
      walkOnPyramidRamp(state, walker, RAMP_MODE_MASON, BricklayerAction.goingHome, BricklayerAction.selectingPiece);
      break;
    case BricklayerAction.selectingPiece:
      selectPyramidPiece(state, walker, true, BricklayerAction.goingHome, BricklayerAction.goingHome, BricklayerAction.travelling);
      break;
    case BricklayerAction.travelling:
      if (!advanceMonumentTravel(state, walker, 1)) break;
      snapMonumentWalkerToTarget(state, walker, walker);
      walker.actionState = state.buildings[walker.monumentToBuilding].pyramidWorkPhase === 0
        ? BricklayerAction.waiting : BricklayerAction.working;
      walker.waitTicks = 0;
      break;
    default: break;
  }
  refreshBuilderImage(state, walker, BuilderKind.bricklayer, started);
}

/**
 * The bricklayer's walk to the monument (native BricklayerGoToSite).
 * @param {Object} state city state
 * @param {Object} walker bricklayer record
 * @returns {void}
 */
function bricklayerGoToSite(state, walker) {
  walker.terrainUsage = TerrainUsage.preferRoads;
  moveToDestination(state, walker);
  if (walker.direction === WalkerDirection.arrived) {
    const tile = state.grids.buildingIds[walker.destinationGridOffset];
    if (tile !== 0) {
      if (state.buildings[tile].buildingType === BuildingType.Pyramid) {
        walker.actionState = BricklayerAction.onRamp;
        resetMonumentTravel(state, walker);
      } else if (state.buildings[tile].buildingType === BuildingType.Sphinx) {
        walker.actionState = BricklayerAction.working;
        walker.waitTicks = 0;
      } else {
        walker.actionState = BricklayerAction.goingHome;
      }
      return;
    }
    if (!isPyramidSiteTile(state, walker, walker.destinationGridOffset)) {
      walker.actionState = BricklayerAction.goingHome;
      return;
    }
    walker.actionState = BricklayerAction.working;
    walker.waitTicks = 0;
  } else if (walker.direction === WalkerDirection.lost) {
    walker.actionState = BricklayerAction.roaming;
    walker.waitTicks = 0;
  } else if (walker.direction === WalkerDirection.reroute) {
    removeHeldRoute(walker);
    walker.actionState = BricklayerAction.roaming;
    walker.waitTicks = 0;
  }
}

/**
 * The bricklayer's work step (native BricklayerWork for a pyramid).
 * @param {Object} state city state
 * @param {Object} walker bricklayer record
 * @param {Object} home guild record
 * @returns {boolean} true when the pyramid work phase began in this step (native `started`, read by the image)
 */
function bricklayerWork(state, walker, home) {
  const tile = state.grids.buildingIds[walker.destinationGridOffset];
  if (tile === 0) {
    if (isPyramidSiteTile(state, walker, walker.destinationGridOffset)) {
      pyramidTempleWork(state, walker.entertainmentBuildingId, walker, BricklayerAction.goingHome);
    } else {
      walker.actionState = BricklayerAction.roaming;
      walker.waitTicks = 0;
    }
    return false;
  }
  if (home.state !== BuildingState.InUse) {
    walker.state = WalkerState.Dead;
    return false;
  }
  const site = state.buildings[tile];
  if (site.buildingType === BuildingType.Pyramid) {
    const started = site.pyramidWorkPhase === 0;
    pyramidBlockWorkTick(state, tile, walker);
    return started;
  }
  if (site.buildingType === BuildingType.Sphinx) {
    sphinxWalkerWorkTick(state, walker, BricklayerAction.goingHome);
    return false;
  }
  site.monumentRemainingBlocks -= 1;
  walker.actionState = BricklayerAction.goingHome;
  walker.destinationX = home.roadAccessX;
  walker.destinationY = home.roadAccessY;
  return false;
}

/**
 * One tick of a carpenter (native WalkerCarpenterActionLive) on a pyramid: it looks for a ramp job, walks to the monument,
 * walks the ramp and builds the ramp of its part.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker carpenter record
 * @returns {void}
 */
export function updateCarpenterWalker(state, walker) {
  const home = startBuilderTick(state, walker, BuildingType.CarpentersGuild);
  if (!home) return;
  switch (walker.actionState) {
    case Motion.dying: dyingBuilder(state, walker); break;
    case Motion.fighting:
      walker.isGhost = 0;
      meleeTick(state, walker);
      break;
    case Motion.onFerry: break;
    case Motion.waitingForFerry: waitForFerry(state, walker, CarpenterAction.roaming); break;
    case CarpenterAction.roaming: carpenterLookForJob(state, walker, home); break;
    case CarpenterAction.goingToSite: carpenterGoToSite(state, walker); break;
    case CarpenterAction.working: carpenterWork(state, walker, home); break;
    case CarpenterAction.headingHome: carpenterWalkBack(state, walker, false); break;
    case CarpenterAction.returningToRoute: carpenterWalkBack(state, walker, true); break;
    case CarpenterAction.onRamp:
      walker.isGhost = 0;
      walkOnPyramidRamp(state, walker, RAMP_MODE_CARPENTER, CarpenterAction.headingHome, CarpenterAction.working);
      break;
    default: break;
  }
  refreshBuilderImage(state, walker, BuilderKind.carpenter, false);
}

/**
 * The carpenter's job look (native CarpenterLookForJob and CarpenterRoam).
 * @param {Object} state city state
 * @param {Object} walker carpenter record
 * @param {Object} home guild record
 * @returns {void}
 */
function carpenterLookForJob(state, walker, home) {
  if (walker.isGhost) {
    walker.waitTicks += 1;
    if (walker.waitTicks > GHOST_TICKS) walker.isGhost = 0;
    return;
  }
  walker.waitTicks += 1;
  if (walker.waitTicks > (state.rng.advance().random1_15Bit % TASK_WAIT_SPREAD) + TASK_WAIT_BASE) {
    if (findCarpenterJob(state, walker)) {
      walker.actionState = CarpenterAction.goingToSite;
      removeHeldRoute(walker);
      walker.roamLength = 0;
    }
    walker.waitTicks = 0;
  }
  if (walker.actionState !== CarpenterAction.roaming) {
    walker.animationFrame = 0;
    return;
  }
  walker.roamLength += 1;
  if (walker.roamLength < walker.maxRoamLength) {
    if (state.grids) roamTick(walker, state.grids);
    return;
  }
  const road = findRoadWithin(state, home.x, home.y, home.size, HOME_ROAD_RADIUS);
  if (!road) {
    walker.actionState = Motion.dying;
    if (state.grids) roamTick(walker, state.grids);
    return;
  }
  walker.actionState = CarpenterAction.returningToRoute;
  walker.destinationX = road.x;
  walker.destinationY = road.y;
  removeHeldRoute(walker);
  walker.roamLength = 0;
  if (state.grids) roamTick(walker, state.grids);
}

/** Searches for more Abu Simbel work a carpenter makes before it goes home (native AbuSimbelRetries). */
const ABU_SIMBEL_RETRIES = 4;

/**
 * The carpenter's walk to the monument (native CarpenterGoToSite). A tile that is not a pyramid sends it home.
 * @param {Object} state city state
 * @param {Object} walker carpenter record
 * @returns {void}
 */
function carpenterGoToSite(state, walker) {
  const tile = state.grids.buildingIds[walker.destinationGridOffset];
  walker.isGhost = 0;
  const walkSite = tile !== 0 && (state.buildings[tile].buildingType === BuildingType.Mausoleum
    || state.buildings[tile].buildingType === BuildingType.SunTemple || isWaitingComplexType(state.buildings[tile].buildingType));
  walker.terrainUsage = walkSite ? TerrainUsage.roadsOrSite : TerrainUsage.preferRoads;
  moveToDestination(state, walker);
  if (walker.direction === WalkerDirection.arrived) {
    if (tile && state.buildings[tile].buildingType === BuildingType.Pyramid) {
      walker.actionState = CarpenterAction.onRamp;
      resetMonumentTravel(state, walker);
    } else if (tile && (state.buildings[tile].buildingType === BuildingType.Mausoleum
      || state.buildings[tile].buildingType === BuildingType.SunTemple || isWaitingComplexType(state.buildings[tile].buildingType)
      || state.buildings[tile].buildingType === BuildingType.AbuSimbel)) {
      walker.actionState = CarpenterAction.working;
      walker.waitTicks = 0;
    } else if (tile && isSphinxOrObelisk(state.buildings[tile].buildingType)) {
      walker.actionState = CarpenterAction.working;
      walker.waitTicks = 0;
    } else {
      walker.actionState = CarpenterAction.headingHome;
    }
  } else if (walker.direction === WalkerDirection.lost) {
    walker.actionState = CarpenterAction.roaming;
    walker.waitTicks = 0;
  } else if (walker.direction === WalkerDirection.reroute) {
    removeHeldRoute(walker);
  }
}

/**
 * The carpenter's work step (native CarpenterWork for a pyramid).
 * @param {Object} state city state
 * @param {Object} walker carpenter record
 * @param {Object} home guild record
 * @returns {void}
 */
function carpenterWork(state, walker, home) {
  const tile = state.grids.buildingIds[walker.destinationGridOffset];
  walker.isGhost = 0;
  if (tile === 0) {
    walker.actionState = CarpenterAction.roaming;
    walker.waitTicks = 0;
    return;
  }
  if (home.state !== BuildingState.InUse) {
    walker.state = WalkerState.Dead;
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.Pyramid) {
    carpenterWorkTick(state, tile, walker);
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.Mausoleum) {
    mausoleumWork(state, tile, walker, CarpenterAction.roaming);
    if (walker.actionState === CarpenterAction.roaming) walker.waitTicks = MAUSOLEUM_REST_TICKS;
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.SunTemple) {
    sunTempleWork(state, tile, walker, CarpenterAction.headingHome);
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.Caesareum) {
    caesareumWork(state, tile, walker, CarpenterAction.headingHome);
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.Lighthouse) {
    lighthouseWork(state, tile, walker, CarpenterAction.headingHome);
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.AlexandriaLibrary) {
    libraryWork(state, tile, walker, CarpenterAction.headingHome);
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.AbuSimbel) {
    abuSimbelWork(state, tile, walker, CarpenterAction.headingHome);
    if (walker.actionState !== CarpenterAction.headingHome) return;
    walker.retryCount = (walker.retryCount ?? 0) + 1;
    if (walker.retryCount >= ABU_SIMBEL_RETRIES) {
      walker.retryCount = 0;
      return;
    }
    abuSimbelFindWork(state, walker, 1);
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.Sphinx) {
    sphinxWalkerWorkTick(state, walker, CarpenterAction.headingHome);
    return;
  }
  if (state.buildings[tile].buildingType === BuildingType.SmallObelisk || state.buildings[tile].buildingType === BuildingType.LargeObelisk) {
    obeliskWalkerWorkTick(state, tile, walker, CarpenterAction.headingHome);
    return;
  }
  walker.actionState = CarpenterAction.headingHome;
  walker.destinationX = home.roadAccessX;
  walker.destinationY = home.roadAccessY;
}

/**
 * The carpenter's walk back (native CarpenterWalkBack): at the end of the walk it leaves its guild, or when it rejoined the
 * route it roams again as a ghost.
 * @param {Object} state city state
 * @param {Object} walker carpenter record
 * @param {boolean} rejoin true for the walk back to the roaming route
 * @returns {void}
 */
function carpenterWalkBack(state, walker, rejoin) {
  walker.isGhost = 0;
  walker.terrainUsage = TerrainUsage.roadsOrSite;
  moveToDestination(state, walker);
  if (rejoin && walker.direction === WalkerDirection.arrived) {
    walker.actionState = CarpenterAction.roaming;
    walker.waitTicks = 0;
    walker.isGhost = 1;
    return;
  }
  const d = walker.direction;
  if (d !== WalkerDirection.arrived && d !== WalkerDirection.lost && d !== WalkerDirection.reroute) return;
  endBuilder(state, walker);
}
