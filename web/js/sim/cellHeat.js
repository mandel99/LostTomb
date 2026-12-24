/**
 * The heat grid of the city: an attacking walker heats the tile of a wall, gate or building it fights, and a tile whose heat
 * passes its threshold collapses. Original owners: game/city/CellCollapse.c (CityCellAddHeat, CityCellCollapse, RobberyLosses).
 *
 * A collapse kills the tower sentries at a wall tile without a building (WalkerKillTowerSentriesAt in game/walker/
 * RecordQueries.c) and ends with the three full routing rebuilds (MapRoutingInitializeCitizen, Noncitizen and Walls).
 * A venue part removes the whole venue (undoVenueRemove of venues.js, CityUndoVenueRemove), a collapse repairs the sentries on
 * marked wall tiles (repairSentries of military/towerSentry.js) and refreshes the wall and channel images around the cell
 * (imageRefresh.js). The hooks of state.fireHooks replace each of them when the host supplies one.
 */
import { BuildingType } from "./buildMenu.js";
import { BuildingState, WalkerState } from "./cityState.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting } from "./routingGrids.js";
import { adjustByPercentage } from "./percentage.js";
import { postCityWarning } from "./cityWarnings.js";
import { stepMoneyValues } from "./cityPhases.js";
import { followLink, destroyLinkedParts } from "./fire.js";
import { clearBuildingRect } from "./destruction.js";
import { TERRAIN_WALL } from "./constructionRequirements.js";
import { repairSentries } from "./military/towerSentry.js";
import { refreshWallRegion, refreshChannelRegion } from "./imageRefresh.js";
import { removeVenueOfPart } from "./venues.js";

/** Walker type of the tower sentry (native Sentry) and the dying action state (native WalkerActionDying). */
const WALKER_TYPE_SENTRY = 42;
const ACTION_DYING = 4;
/** Width of the native grid (GridWidth). */
const GRID_WIDTH = 228;
/** Wall region size and channel region reach (tiles) refreshed after a collapse (native 3 and x - 2 to x + 2). */
const COLLAPSE_WALL_SIZE = 3;
const COLLAPSE_CHANNEL_REACH = 2;
/** Collapse count ceiling of the player (native 12). */
const COLLAPSE_COUNT_LIMIT = 12;
/** Percent of the savings or the building money lost to a robbery by difficulty (native rates table). */
const ROBBERY_RATES = Object.freeze([0, 15, 30, 60, 100]);

/** Warning ids of the robbery messages (native literals 199 to 202). */
const WARNING_MANSION_ROBBED = 199;
const WARNING_CITY_PALACE_ROBBED = 200;
const WARNING_VILLAGE_PALACE_ROBBED = 201;
const WARNING_COURTHOUSE_ROBBED = 202;

/** Building types that keep their property when they collapse (native KeepsProperty). */
const KEEPS_PROPERTY = new Set([
  BuildingType.HouseCrudeHut, BuildingType.HouseSturdyHut, BuildingType.FortGround, BuildingType.PoliceStation,
  BuildingType.Fort, BuildingType.MudGatehouse, BuildingType.MudTower, BuildingType.ArchitectPost, BuildingType.Well,
  BuildingType.BrickGatehouse, BuildingType.Gatehouse, BuildingType.BrickTower, BuildingType.Tower,
  BuildingType.MudGatehouseUp, BuildingType.BrickGatehouseUp, BuildingType.GatehouseUp,
]);

/** Monument types that never collapse (native BuildingTypeIsMonument). */
const MONUMENT_TYPES = new Set([
  BuildingType.Pyramid, BuildingType.SmallObelisk, BuildingType.LargeObelisk, BuildingType.Sphinx, BuildingType.SunTemple,
  BuildingType.Mausoleum, BuildingType.AlexandriaLibrary, BuildingType.Caesareum, BuildingType.Lighthouse,
  BuildingType.SmallRoyalTomb, BuildingType.AbuSimbel, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb,
  BuildingType.GrandRoyalTomb,
]);

/** Building types that store the treasury funds (native BuildingStoresTreasuryFunds). */
const TREASURY_TYPES = new Set([
  BuildingType.VillagePalace, BuildingType.TownPalace, BuildingType.TaxCollector, BuildingType.TaxCollectorUp,
  BuildingType.Courthouse, BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace,
]);

/**
 * Tells whether the city has a building in use that stores the treasury funds (native CityBuildingsHasTreasury).
 * @param {{buildings: Array<Object>}} state city state with buildings
 * @returns {boolean} true when a palace, tax collector or courthouse is in use
 */
export function cityHasTreasury(state) {
  return state.buildings.some((b, id) => id > 0 && b?.state === BuildingState.InUse && TREASURY_TYPES.has(b.buildingType));
}

/**
 * Applies the money losses of a collapsed building (native RobberyLosses): a mansion loses a share of the personal
 * savings, a treasury building a share of its money value; other buildings only count the collapse.
 * @param {Object} state city state with city, buildings and difficulty
 * @param {number} id collapsed building id
 * @returns {void}
 */
function robberyLosses(state, id) {
  const city = state.city;
  const b = state.buildings[id];
  const rate = ROBBERY_RATES[state.difficulty ?? 0];
  const warn = state.fireHooks?.postWarning ?? ((st, message) => postCityWarning(st, message));
  city.collapseCount = (city.collapseCount ?? 0) + 1;
  if (b.buildingType >= BuildingType.PersonalMansion && b.buildingType <= BuildingType.DynastyMansion) {
    const amount = adjustByPercentage(city.personalSavings, rate);
    if (amount !== 0) {
      city.personalSavings -= amount;
      city.savingsLost = (city.savingsLost ?? 0) + amount;
      warn?.(state, WARNING_MANSION_ROBBED);
    }
    return;
  }
  if (!TREASURY_TYPES.has(b.buildingType)) return;
  const amount = adjustByPercentage(b.moneyValue | 0, rate);
  if (amount === 0) return;
  (state.fireHooks?.refreshMoneyValues ?? stepMoneyValues)(state);
  state.eventPopup = 1;
  city.robberyCount = ((city.robberyCount ?? 0) + 1) << 16 >> 16;
  city.stolenAmountTotal = (city.stolenAmountTotal ?? 0) + amount;
  city.criminals = (city.criminals ?? 0) + amount; /* native union: stolenAmountCurrentYear shares the criminals field */
  city.treasury -= amount;
  switch (b.buildingType) {
    case BuildingType.VillagePalace: case BuildingType.TownPalace: case BuildingType.TaxCollector: case BuildingType.TaxCollectorUp:
      warn?.(state, WARNING_VILLAGE_PALACE_ROBBED);
      break;
    case BuildingType.Courthouse:
      warn?.(state, WARNING_COURTHOUSE_ROBBED);
      break;
    default:
      warn?.(state, WARNING_CITY_PALACE_ROBBED);
  }
}

/**
 * Kills the tower sentries within one tile of a position (native WalkerKillTowerSentriesAt): every living sentry that is not
 * dying and whose largest axis distance to the tile is at most one is marked dead.
 * @param {Object} state city state with walkers
 * @param {number} x map column
 * @param {number} y map row
 * @returns {void}
 */
function killTowerSentriesAt(state, x, y) {
  for (const walker of state.walkers ?? []) {
    if (!walker || walker.state !== WalkerState.Alive || walker.type !== WALKER_TYPE_SENTRY || walker.actionState === ACTION_DYING) continue;
    if (Math.max(Math.abs(walker.x - x), Math.abs(walker.y - y)) <= 1) walker.state = WalkerState.Dead;
  }
}

/**
 * Collapses one grid cell (native CityCellCollapse): an empty wall tile is cleared, a building loses its footprint, turns
 * into rubble, may cost money and clears its linked parts. Monuments are left alone.
 * @param {Object} state city state with grids, buildings and fireHooks
 * @param {number} x map column
 * @param {number} y map row
 * @param {number} cell grid index of the cell
 * @returns {void}
 */
export function collapseCell(state, x, y, cell) {
  const hooks = state.fireHooks || {};
  const grids = state.grids;
  if (grids.buildingIds[cell] < 1) {
    if (grids.terrain[cell] & TERRAIN_WALL) (hooks.killSentriesAt ?? killTowerSentriesAt)(state, x, y);
    clearBuildingRect(state, 0, x, y, 1, 1);
  } else {
    const id = followLink(state.buildings, grids.buildingIds[cell]);
    const b = state.buildings[id];
    if (MONUMENT_TYPES.has(b.buildingType)) return;
    if (b.buildingType === BuildingType.GatehouseUp) {
      hooks.clearComplexParts?.(state, id);
    } else if (b.buildingType === BuildingType.Booth || b.buildingType === BuildingType.Bandstand
      || b.buildingType === BuildingType.Pavilion || b.buildingType === BuildingType.FestivalSquare) {
      (hooks.undoVenueRemove ?? removeVenueOfPart)(state, id);
    } else {
      clearBuildingRect(state, id, b.x, b.y, b.size, b.size);
    }
    if (b.state === BuildingState.InUse) {
      if (!KEEPS_PROPERTY.has(b.buildingType)) robberyLosses(state, id);
      if ((state.city.collapseCount ?? 0) >= COLLAPSE_COUNT_LIMIT) state.city.collapseCount = COLLAPSE_COUNT_LIMIT;
      b.state = BuildingState.Rubble;
      hooks.dust?.(state, b.x, b.y, b.size, true);
      destroyLinkedParts(state, id, 0);
    }
  }
  (hooks.repairSentries ?? repairSentries)(state);
  (hooks.refreshWallRegion ?? refreshWallRegion)(state, x, y, COLLAPSE_WALL_SIZE);
  (hooks.refreshChannelRegion ?? refreshChannelRegion)(state, x - COLLAPSE_CHANNEL_REACH, y - COLLAPSE_CHANNEL_REACH, x + COLLAPSE_CHANNEL_REACH, y + COLLAPSE_CHANNEL_REACH);
  if (grids.citizenRouting) buildCitizenRouting(state);
  if (grids.noncitizenRouting) buildNoncitizenRouting(state);
  if (grids.wallRouting) buildWallRouting(state);
}

/**
 * Raises the heat of a grid cell by one and collapses the cell above the threshold (native CityCellAddHeat, a WORD
 * grid). The heat grid is created on first use and is saved as the heat chunk.
 * @param {Object} state city state with grids and gridStart
 * @param {number} cell grid index of the cell
 * @param {number} threshold heat above which the cell collapses
 * @returns {void}
 */
export function addHeat(state, cell, threshold) {
  const grids = state.grids;
  grids.heat ??= new Int16Array(grids.terrain.length);
  grids.heat[cell] += 1;
  if (threshold < grids.heat[cell]) {
    const offset = cell - (state.gridStart ?? 0);
    collapseCell(state, offset % GRID_WIDTH, Math.floor(offset / GRID_WIDTH), cell);
  }
}
