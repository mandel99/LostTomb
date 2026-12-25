/**
 * Monument workers: the guild spawns of the stone masons, bricklayers and carpenters of a pyramid, and the dispatch of their
 * walker ticks to the native state machines (monumentBuilders.js).
 * Original owners: game/monuments/GuildSpawners.c (GuildSpawnStonemason, GuildSpawnBricklayer, GuildSpawnMonumentWorker and
 * the shared AllowedWalkers and Create rules), game/walker/WalkerTypeIds.h (type ids).
 *
 * The guild's stock word of the original is the guild's farmProgress field (the same record word).
 * The labor seeker of a guild (spawnFloodplainWalker) runs through roadAccessChecked on every spawn check, as the native
 * AllowedWalkers does.
 */
import { BuildingState, WalkerState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { spawnAtRoad, spawnedRecord, laborShare, roadAccessChecked, registerGenerationPrelude, registerBuildingSpawn } from "./walkerSpawn.js";
import { registerWalkerUpdate } from "./walkers.js";
import {
  updateStonemasonWalker, updateBricklayerWalker, updateCarpenterWalker, findCarpenterJob,
} from "./monumentBuilders.js";
import { CarpenterAction } from "./pyramidWorkerSelection.js";
import { TombWorkerType, dispatchTombArtisan } from "./royalTombWorkers.js";

/** Walker type ids of the three builders (walker/WalkerTypeIds.h: Carpenter, Bricklayer, StoneMason). */
export const MasonWalkerType = Object.freeze({ carpenter: 79, bricklayer: 80, stoneMason: 81 });

/** Action state a guild gives a new walker (native GuildSpawners Create): roaming. */
const MASON_SPAWN_ACTION = 8;
/** Laborer share bands of a guild: the percent from which 4, 3, 2 and 1 walkers are allowed (GuildSpawners.c AllowedWalkers). */
const GUILD_WALKER_BANDS = Object.freeze([{ percent: 100, walkers: 4 }, { percent: 75, walkers: 3 }, { percent: 50, walkers: 2 }, { percent: 25, walkers: 1 }]);
/** Problem flag a guild shows when no house is covered (GuildSpawners.c AllowedWalkers). */
const GUILD_NO_HOUSES_PROBLEM = 2;
/** Material a carpenter's guild needs before it sends a carpenter (native 400, the guild stock word). */
const CARPENTER_MATERIAL_NEEDED = 400;
/** Material a dispatched carpenter's guild gives up from its stored amount (native Dispatch counter step of 100). */
const CARPENTER_DISPATCH_COST = 100;
/** Action state of a ghost carpenter that found no job (native MakeGhost: the dying state). */
const GHOST_ACTION = 4;

/** Guild building type to the walker type it spawns. */
const GUILD_WALKERS = new Map([
  [BuildingType.BricklayersGuild, MasonWalkerType.bricklayer],
  [BuildingType.StonemasonsGuild, MasonWalkerType.stoneMason],
  [BuildingType.CarpentersGuild, MasonWalkerType.carpenter],
]);

/** Houses-covered limit under which a guild keeps its labor seeker (native AllowedWalkers 50). */
const GUILD_FLOODPLAIN_LIMIT = 50;

/**
 * Walkers a guild may keep at once from its laborer share (native AllowedWalkers): a guild with no house covered shows the
 * problem flag, and one without road access allows none; a guild with few houses covered keeps its labor seeker
 * (spawnFloodplainWalker). The carpenter's guild keeps the original quirk that a share of one to 24 percent still allows one.
 * @param {Object} state city state with laborConfig
 * @param {Object} guild guild building record
 * @param {boolean} minOne true for the carpenter's guild
 * @returns {number} 0 to 4 walkers
 */
function allowedGuildWalkers(state, guild, minOne) {
  if ((guild.housesCovered ?? 0) < 1) guild.problemFlag = GUILD_NO_HOUSES_PROBLEM;
  if (!roadAccessChecked(state, guild, GUILD_FLOODPLAIN_LIMIT)) return 0;
  const percent = laborShare(state, guild);
  const band = GUILD_WALKER_BANDS.find((entry) => percent >= entry.percent)?.walkers;
  if (band !== undefined) return band;
  return minOne && percent >= 1 ? 1 : 0;
}

/**
 * Count gate of a guild spawn (native MaySpawn): a guild that keeps fewer walkers than it is allowed clears its spawn delay and
 * may spawn.
 * @param {Object} guild guild building record (spawn delay cleared)
 * @param {number} allowed walkers the guild allows
 * @returns {boolean} true when the guild may spawn a walker
 */
function guildMaySpawn(guild, allowed) {
  if (allowed === 0 || (guild.assignedWalkerCount ?? 0) >= allowed) return false;
  guild.walkerSpawnDelay = 0;
  return true;
}

/**
 * Spawns one carpenter of a guild (native GuildSpawnMonumentWorker): it needs the guild's material stock; the carpenter is
 * dispatched when a ramp job exists (the guild's stock is cleared and its stored amount drops by one load), and otherwise it
 * becomes a ghost in the dying state. With a full walker table the native step still counts a walker and looks for a job
 * with the unused record zero (spawnedRecord).
 * @param {Object} state city state
 * @param {Object} guild carpenter's guild record
 * @param {number} allowed walkers the guild allows
 * @returns {boolean} true when the spawn step ran
 */
function spawnCarpenter(state, guild, allowed) {
  if (!guildMaySpawn(guild, allowed) || (guild.farmProgress ?? 0) < CARPENTER_MATERIAL_NEEDED) return false;
  const walkerId = spawnAtRoad(state, guild, MasonWalkerType.carpenter, MASON_SPAWN_ACTION, true);
  const walker = spawnedRecord(state, walkerId);
  walker.waitTicks = 0;
  guild.assignedWalkerCount = (guild.assignedWalkerCount ?? 0) + 1;
  walker.roamLength = 0;
  if (findCarpenterJob(state, walker)) {
    walker.actionState = CarpenterAction.goingToSite;
    guild.farmProgress = 0;
    guild.storedAmount = Math.max(0, (guild.storedAmount ?? 0) - CARPENTER_DISPATCH_COST);
    walker.roamLength = 0;
  } else {
    walker.isGhost = 1;
    walker.actionState = GHOST_ACTION;
  }
  return true;
}

/**
 * Spawns one tomb artisan of an artisans' guild (native GuildSpawnArtisan): the guild keeps fewer artisans than its laborer
 * share allows; the artisan is dispatched to a painting or lamp task of a tomb, or becomes a ghost in the dying state.
 * @param {Object} state city state
 * @param {Object} guild artisans' guild record
 * @param {number} allowed walkers the guild allows
 * @returns {boolean} true when the spawn step ran
 */
function spawnArtisan(state, guild, allowed) {
  if (!guildMaySpawn(guild, allowed)) return false;
  const walkerId = spawnAtRoad(state, guild, TombWorkerType.artisan, MASON_SPAWN_ACTION, true);
  const walker = spawnedRecord(state, walkerId);
  walker.waitTicks = 0;
  walker.roamLength = 0;
  guild.assignedWalkerCount = (guild.assignedWalkerCount ?? 0) + 1;
  guild.farmProgress = 0;
  dispatchTombArtisan(state, guild, walker);
  return true;
}

/** Walker type to the guild building type it belongs to (native Prelude of WalkerGenerationLive). */
const GUILD_OF_WALKER = new Map([
  [MasonWalkerType.carpenter, BuildingType.CarpentersGuild],
  [MasonWalkerType.bricklayer, BuildingType.BricklayersGuild],
  [MasonWalkerType.stoneMason, BuildingType.StonemasonsGuild],
  [TombWorkerType.artisan, BuildingType.ArtisansGuild],
]);
/** Walkers of one guild above which the newest are sent away as ghosts (native Prelude limit of 4). */
const GUILD_WALKER_LIMIT = 4;
/** Dying action state (walker/WalkerActionIds.h). */
const DYING_ACTION = 4;

/**
 * Counts the builders of each guild again (native Prelude of WalkerGenerationLive, before the building pass): every
 * guild's walker count restarts at zero and each living builder counts for its guild; a guild's builders beyond four die
 * as ghosts.
 * @param {Object} state city state with buildings and walkers
 * @returns {void}
 */
function recountGuildWalkers(state) {
  const buildings = state.buildings ?? [];
  for (const guild of buildings) {
    if (guild && [...GUILD_OF_WALKER.values()].includes(guild.buildingType)) guild.assignedWalkerCount = 0;
  }
  for (const walker of state.walkers ?? []) {
    if (!walker || walker.state === WalkerState.Unused || !GUILD_OF_WALKER.has(walker.type) || !(walker.buildingId > 0)) continue;
    const guild = buildings[walker.buildingId];
    if (!guild) continue;
    guild.assignedWalkerCount = (guild.assignedWalkerCount ?? 0) + 1;
    if (guild.buildingType === GUILD_OF_WALKER.get(walker.type) && guild.assignedWalkerCount > GUILD_WALKER_LIMIT) {
      walker.actionState = DYING_ACTION;
      walker.monumentWalkMode = 0;
      walker.isGhost = 1;
    }
  }
}

/**
 * Guild spawn of one in-use guild in the walker generation building pass (native WalkerGenerationLive cases
 * CarpentersGuild, BricklayersGuild, StonemasonsGuild and ArtisansGuild; GuildSpawnBricklayer, GuildSpawnStonemason,
 * GuildSpawnMonumentWorker and GuildSpawnArtisan): the guild spawns a walker at its road access while it keeps fewer walkers
 * than its laborer share allows; the spawn delay and the material stock are cleared, the bricklayer's guild also its stored load.
 * @param {Object} state city state with buildings and grids
 * @param {Object} guild guild building record
 * @returns {void}
 */
function spawnGuildWalker(state, guild) {
  if (guild.buildingType === BuildingType.ArtisansGuild) {
    spawnArtisan(state, guild, allowedGuildWalkers(state, guild, false));
    return;
  }
  const type = GUILD_WALKERS.get(guild.buildingType);
  const allowed = allowedGuildWalkers(state, guild, type === MasonWalkerType.carpenter);
  if (type === MasonWalkerType.carpenter) {
    spawnCarpenter(state, guild, allowed);
    return;
  }
  if (!guildMaySpawn(guild, allowed)) return;
  const walker = spawnedRecord(state, spawnAtRoad(state, guild, type, MASON_SPAWN_ACTION, true));
  walker.waitTicks = 0;
  walker.roamLength = 0;
  guild.assignedWalkerCount = (guild.assignedWalkerCount ?? 0) + 1;
  guild.farmProgress = 0;
  if (type === MasonWalkerType.bricklayer) guild.storedAmount = 0;
}

registerGenerationPrelude(recountGuildWalkers);
for (const guildType of [BuildingType.CarpentersGuild, BuildingType.BricklayersGuild, BuildingType.StonemasonsGuild, BuildingType.ArtisansGuild]) {
  registerBuildingSpawn(guildType, spawnGuildWalker);
}

/**
 * Walker tick of a stone mason or bricklayer: the native state machine of its type.
 * @param {Object} state city state with buildings, walkers, grids and pyramidStyle
 * @param {Object} walker mason or bricklayer record
 * @returns {void}
 */
export function updateMason(state, walker) {
  if (walker.state !== WalkerState.Alive) return;
  if (walker.type === MasonWalkerType.bricklayer) updateBricklayerWalker(state, walker);
  else updateStonemasonWalker(state, walker);
}

/**
 * Walker tick of a carpenter: the native carpenter state machine.
 * @param {Object} state city state
 * @param {Object} walker carpenter record
 * @returns {void}
 */
function updateCarpenter(state, walker) {
  if (walker.state !== WalkerState.Alive) return;
  updateCarpenterWalker(state, walker);
}

registerWalkerUpdate(MasonWalkerType.bricklayer, updateMason);
registerWalkerUpdate(MasonWalkerType.stoneMason, updateMason);
registerWalkerUpdate(MasonWalkerType.carpenter, updateCarpenter);
