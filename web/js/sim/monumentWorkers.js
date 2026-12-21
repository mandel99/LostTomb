/**
 * Monument workers: the stone mason and bricklayer walkers that lay the blocks of a pyramid, the guild spawn that
 * creates them, and the per-tick update that runs one block step of a claimed part (native PyramidBlockWorkTickLive).
 * Original owners: game/monuments/GuildSpawners.c (GuildSpawnStonemason, GuildSpawnBricklayer and the shared create
 * rule), game/monuments/PyramidBlockWorkLive.c (PyramidBlockWorkTickLive and the per-type action states),
 * game/walker/WalkerTypeIds.h (type ids).
 *
 * Simplified:
 * - The walker does not travel to its part: a claimed part is worked from where the walker stands.
 * - A guild spawns only while a pyramid still has blocks to lay; the native spawners (GuildSpawners.c) have no such
 *   gate, the walker's own update ends its work, which is not ported.
 * - The labor seeker of a guild (spawnFloodplainWalker) is kept only while the guild loop runs, i.e. while pyramid work remains.
 * - The carpenter (GuildSpawnMonumentWorker) and the tomb artisan are not spawned here.
 * - A mason with no free part waits idle instead of failing, so a guild does not spawn and drop walkers each tick.
 *
 * Record fields: the claimed part is stored in targetBuildingId, the spawning guild in buildingId.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { pyramidPartCount } from "./pyramidPlacement.js";
import { claimPyramidWorkPart, tickPyramidWork, PyramidPartField, PyramidWorkPhase } from "./pyramidCrew.js";
import { spawnAtRoad, laborShare, roadAccessChecked } from "./walkerSpawn.js";
import { registerWalkerUpdate } from "./walkers.js";
import { consumeSiteStone, pyramidSiteOf, stepPyramidStoneSleds, STONE_PER_BLOCK } from "./pyramidStoneSleds.js";
import { stepPyramidPreparation } from "./pyramidPrep.js";
import { isHalfLayer } from "./pyramidProgress.js";
import { stepMausoleumWork, updateMausoleumWalker } from "./mausoleumWorkers.js";
import { stepSeededWork } from "./seededMonumentWork.js";

/** Walker type ids of the two block layers (walker/WalkerTypeIds.h: Bricklayer, StoneMason). */
export const MasonWalkerType = Object.freeze({ bricklayer: 80, stoneMason: 81 });

/** Action state a guild gives a new walker (native GuildSpawners Create). */
const MASON_SPAWN_ACTION = 8;
/** Laborer share bands of a guild: the percent from which 4, 3, 2 and 1 walkers are allowed (GuildSpawners.c AllowedWalkers). */
const GUILD_WALKER_BANDS = Object.freeze([{ percent: 100, walkers: 4 }, { percent: 75, walkers: 3 }, { percent: 50, walkers: 2 }, { percent: 25, walkers: 1 }]);
/** Problem flag a guild shows when no house is covered (GuildSpawners.c AllowedWalkers). */
const GUILD_NO_HOUSES_PROBLEM = 2;
/** Part phase written when a pyramid is placed, before any block is laid (native MonumentPlacement). */
const UNPREPARED_PHASE = 2;

/** Action states per mason type: failed, ready (working on a block) and travelling (native PyramidBlockWorkTickLive). */
const MASON_ACTIONS = Object.freeze({
  [MasonWalkerType.stoneMason]: Object.freeze({ failed: 12, ready: 16, travelling: 15 }),
  [MasonWalkerType.bricklayer]: Object.freeze({ failed: 9, ready: 9, travelling: 15 }),
});

/** Guild building type to the walker type it spawns. The carpenter's guild is not listed (not ported). */
const GUILD_WALKERS = new Map([
  [BuildingType.BricklayersGuild, MasonWalkerType.bricklayer],
  [BuildingType.StonemasonsGuild, MasonWalkerType.stoneMason],
]);

/** Houses-covered limit under which a guild keeps its labor seeker (native AllowedWalkers 50). */
const GUILD_FLOODPLAIN_LIMIT = 50;

/**
 * Walkers a guild may keep at once from its laborer share (native AllowedWalkers, without the minimum-one quirk of the
 * carpenter): a guild with no house covered shows the problem flag, and one without road access allows none; a guild
 * with few houses covered keeps its labor seeker (spawnFloodplainWalker).
 * @param {Object} state city state with laborConfig
 * @param {Object} guild guild building record
 * @returns {number} 0 to 4 walkers
 */
function allowedGuildWalkers(state, guild) {
  if ((guild.housesCovered ?? 0) < 1) guild.problemFlag = GUILD_NO_HOUSES_PROBLEM;
  if (!roadAccessChecked(state, guild, GUILD_FLOODPLAIN_LIMIT)) return 0;
  const percent = laborShare(state, guild);
  return GUILD_WALKER_BANDS.find((band) => percent >= band.percent)?.walkers ?? 0;
}

/**
 * Style and part-count options for claiming a part (claimPyramidWorkPart).
 * @param {{pyramidStyle?: number}} state city state with the monument style
 * @returns {{style: number, partCountOf: (sizeVariant: number) => number}} claim options
 */
function claimOptions(state) {
  const style = state.pyramidStyle ?? 0;
  return { style, partCountOf: (sizeVariant) => pyramidPartCount(style, sizeVariant) };
}

/**
 * Block options for one part of a monument (advancePyramidBlock and tickPyramidWork). A monument with a registered
 * site lays a block only while the site holds stone from the sleds; a monument without a site is not gated.
 * @param {{pyramidStyle?: number, monumentSites?: Array<Object>}} state city state with the monument style and sites
 * @param {{pyramidSizeVariant: number}} root root record of the monument
 * @param {number} rootId building id of the root record
 * @returns {{style: number, partCount: number, oneLayerFlag: (kind: number, row: number) => boolean, hasStone?: () => boolean}} block options
 */
function blockOptions(state, root, rootId) {
  const style = state.pyramidStyle ?? 0;
  const options = { style, partCount: pyramidPartCount(style, root.pyramidSizeVariant), oneLayerFlag: isHalfLayer };
  const site = pyramidSiteOf(state, rootId);
  if (site) options.hasStone = () => (site.stoneOnSite ?? 0) >= STONE_PER_BLOCK;
  return options;
}

/**
 * Tells whether any in-use pyramid still has blocks to lay.
 * @param {{buildings: Array<Object>}} state city state with buildings
 * @returns {boolean} true when a pyramid root has blocks remaining
 */
export function hasPyramidWork(state) {
  return (state.buildings ?? []).some((b) => b && b.state === BuildingState.InUse
    && b.buildingType === BuildingType.Pyramid && (b.monumentRemainingBlocks ?? 0) > 0);
}

/**
 * Guild tick: each in-use bricklayer's or stonemason's guild spawns a walker at its road access while it keeps fewer
 * walkers than its laborer share allows and pyramid blocks remain (native GuildSpawnBricklayer and
 * GuildSpawnStonemason: the spawn delay and the material stock are cleared, the bricklayer's guild also its stored load).
 * Nothing spawns without road grids, since the walker needs a road tile.
 * @param {Object} state city state with buildings and grids
 * @returns {number} the number of walkers spawned this tick
 */
export function stepMonumentWork(state) {
  stepPyramidStoneSleds(state);
  stepPyramidPreparation(state);
  stepMausoleumWork(state);
  stepSeededWork(state);
  if (!state.grids?.terrain || !hasPyramidWork(state)) return 0;
  let spawned = 0;
  const buildings = state.buildings ?? [];
  for (let id = 1; id < buildings.length; id++) {
    const guild = buildings[id];
    if (!guild || guild.state !== BuildingState.InUse) continue;
    const type = GUILD_WALKERS.get(guild.buildingType);
    if (type === undefined) continue;
    const allowed = allowedGuildWalkers(state, guild);
    if (allowed === 0 || (guild.assignedWalkerCount ?? 0) >= allowed) continue;
    const walkerId = spawnAtRoad(state, guild, type, MASON_SPAWN_ACTION);
    if (walkerId === 0) continue;
    guild.assignedWalkerCount = (guild.assignedWalkerCount ?? 0) + 1;
    guild.guildMaterialStock = 0;
    if (type === MasonWalkerType.bricklayer) guild.storedAmount = 0;
    spawned += 1;
  }
  return spawned;
}

/**
 * Gives up a mason's place at its guild (the guild's walker count drops by one) and marks the walker dead.
 * @param {{buildings: Array<Object>}} state city state
 * @param {{buildingId: number, state: number, targetBuildingId: number}} walker mason record
 * @returns {void}
 */
function endMason(state, walker) {
  const guild = state.buildings[walker.buildingId];
  if (guild) guild.assignedWalkerCount = Math.max(0, (guild.assignedWalkerCount ?? 0) - 1);
  walker.targetBuildingId = 0;
  walker.state = WalkerState.Dead;
}

/**
 * Walker tick of a mason or bricklayer (native PyramidBlockWorkTickLive on the walker's claimed part). A mason without
 * a part claims the first free part of a pyramid; a claimed part is ticked until its root has no blocks left, at which
 * point the mason ends. A part that another worker took is given up and claimed again on the next tick.
 * @param {Object} state city state with buildings and pyramidStyle
 * @param {Object} walker mason or bricklayer record
 * @returns {void}
 */
export function updateMason(state, walker) {
  if (walker.state !== WalkerState.Alive || walker.seededRoot) return;
  if (walker.mausoleumRoot) {
    updateMausoleumWalker(state, walker);
    return;
  }
  const guild = state.buildings[walker.buildingId];
  if (!guild || guild.state !== BuildingState.InUse) {
    walker.state = WalkerState.Dead;
    return;
  }
  const buildings = state.buildings;
  const actions = MASON_ACTIONS[walker.type];
  if (walker.targetBuildingId === 0) {
    const partId = claimPyramidWorkPart(buildings, walker.id, claimOptions(state));
    if (partId === 0) return;
    walker.targetBuildingId = partId;
    walker.actionState = actions.ready;
    const part = buildings[partId];
    if (part[PyramidPartField.workPhase] === UNPREPARED_PHASE) part[PyramidPartField.workPhase] = PyramidWorkPhase.laying;
    return;
  }
  const part = buildings[walker.targetBuildingId];
  const rootId = walker.targetBuildingId - part.subtype;
  const root = buildings[rootId];
  const result = tickPyramidWork(buildings, walker.targetBuildingId, walker, blockOptions(state, root, rootId));
  if (result.status === "placed") consumeSiteStone(pyramidSiteOf(state, rootId), STONE_PER_BLOCK);
  if (result.status === "done") {
    endMason(state, walker);
  } else if (result.status === "blocked") {
    walker.targetBuildingId = 0;
    walker.actionState = actions.failed;
  }
}

registerWalkerUpdate(MasonWalkerType.bricklayer, updateMason);
registerWalkerUpdate(MasonWalkerType.stoneMason, updateMason);
