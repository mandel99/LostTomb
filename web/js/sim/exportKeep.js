/**
 * Export keep table (native EmpireUpdateExportKeep, TickStepExportKeep): the stock of each resource that the city keeps
 * back from trade. The keep is the base for the resource plus the cost of the pending requests and of the provisions a
 * monument still needs, capped by the resource limit. The base is the population band row of the trade recommendations
 * (trade_recommends.txt) for the six advisor categories, 200 per workshop that uses the resource plus 200 for the raw
 * materials of a workshop, and the stone a monument still needs plus 500 for the building stones.
 * Original owners: game/commerce/ExportKeep.c (EmpireUpdateExportKeep, MonumentResourcesNeeded,
 * BuildingCountWorkshopsUsingResource, CityResourceCapAmount, PlannedCost), game/scenario/MissionSceneProgram.c (the six
 * categories) and game/events/EventQueries.c (pending requests).
 * Inputs (state): scenarioEvents, buildings, highestBuildingId, city (population, monumentBuildingIds), pyramidStyle,
 * tradeRecommendations (four population rows of six limits), scenarioMetadata (the scenario metadata section, which holds
 * the provisions a monument needs and the provisions delivered, the native 784DE8 and 784E78 tables, and the three
 * planned monument kinds). The result is written to state.exportKeep (36 values, resource 0 stays 0).
 * Native names: the C context calls the two provision tables produced and consumed; their addresses are the monument
 * required and delivered tables of the scenario metadata, which is what the port reads.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType, ResourceId } from "./buildMenu.js";
import { WorkshopInput } from "./workshopInputIds.js";
import { isPendingRequest } from "./requests.js";
import { EventType } from "./events.js";
import { mausoleumProgress } from "./mausoleumProgress.js";
import { sunTempleProgress } from "./sunTempleProgress.js";
import { pyramidBuildProgressReport } from "./pyramidProgress.js";
import { PyramidStyle } from "./pyramidPlacement.js";

/** Resources the keep covers: Grain to the first id past the storable goods (ResourceStorableEnd). */
const RESOURCE_COUNT = 36;
/** Base keep of a resource without a rule, the cost factor of a unit of goods, and the stock units per load. */
const DEFAULT_BASE = 1000;
const UNITS_PER_LOAD = 100;
/** Population band limits (below 1000, 2500 and 5000 people) of the recommendation rows. */
const BAND_LIMITS = Object.freeze([1000, 2500, 5000]);
/** Advisor categories of the keep (MissionSceneProgram.c exportCategories): food, pottery, beer, linen, papyrus, luxury. */
const KEEP_CATEGORIES = Object.freeze([
  ResourceId.Grain, ResourceId.Pottery, ResourceId.Beer, ResourceId.Linen, ResourceId.Papyrus, ResourceId.LuxuryGoods,
]);
/** The category value that stands for all the foods (Grain to Game Meat). */
const CATEGORY_FOODS = 1;
/** Keep per workshop that uses a raw material, and the keep a monument stone adds on top of the monument need. */
const WORKSHOP_KEEP = 200;
const MONUMENT_STONE_KEEP = 500;
/** Cost of one pyramid block row and the cost factor of the monument report. */
const PYRAMID_BLOCK_COST = 400;
/** Monument slots of the player. */
const MONUMENT_SLOTS = 3;
/** Resource limits (CityResourceCapAmount): weapons and chariots, building stones, everything else. */
const CAP_ARMS = 10000;
const CAP_STONES = 30000;
const CAP_DEFAULT = 15000;
/** Byte offsets of the scenario metadata tables (ScenarioMetadata): planned monument kinds, required and delivered. */
const METADATA_PLANNED_KINDS = 1288;
export const METADATA_REQUIRED = 1296;
export const METADATA_DELIVERED = 1440;
const INT32_BYTES = 4;
const INT16_BYTES = 2;
/** Monument types of the three slots that the demand knows. */
const MONUMENT_TYPES = Object.freeze({
  mausoleum: BuildingType.Mausoleum, sunTemple: BuildingType.SunTemple, pyramid: BuildingType.Pyramid,
});

/** Resource model of each resource from Meat to Lamps (the workshop input that makes it, or -1 for none). */
const RESOURCE_MODELS = Object.freeze([
  WorkshopInput.Meat, -1, -1, -1, -1, -1, WorkshopInput.GameMeat, WorkshopInput.Straw, WorkshopInput.Weapons,
  WorkshopInput.Clay, WorkshopInput.Bricks, WorkshopInput.Pottery, WorkshopInput.Barley, WorkshopInput.Beer,
  WorkshopInput.Flax, WorkshopInput.Linen, WorkshopInput.Gems, -1, WorkshopInput.Wood, WorkshopInput.Gold,
  WorkshopInput.Reeds, WorkshopInput.Papyrus, WorkshopInput.PlainStone, WorkshopInput.Limestone, -1, -1,
  WorkshopInput.Chariots, WorkshopInput.Copper, WorkshopInput.Sandstone, WorkshopInput.Oil, WorkshopInput.Henna,
  WorkshopInput.Paint, WorkshopInput.Lamps,
]);

/** Building types beside the brewery to potter range that use a resource model (WorkshopTypeUsesResourceModel). */
const WORKSHOP_TYPES = new Set([
  BuildingType.SenetHouse, BuildingType.Mortuary, BuildingType.ScribalSchool, BuildingType.Library,
  BuildingType.Shipwright, BuildingType.CarpentersGuild, BuildingType.BricklayersGuild, BuildingType.VillagePalaceUp,
  BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.CattleRanch, BuildingType.PapyrusMaker,
  BuildingType.Brickworks, BuildingType.ChariotMaker, BuildingType.Zoo, BuildingType.ArtisansGuild,
  BuildingType.LampMaker, BuildingType.PaintMaker,
]);

/**
 * Tells whether a building type uses a resource model (native WorkshopTypeUsesResourceModel).
 * @param {number} type building type id
 * @returns {boolean} true for the brewery to potter range and the listed services and workshops
 */
function usesResourceModel(type) {
  return (type >= BuildingType.Brewery && type <= BuildingType.Potter) || WORKSHOP_TYPES.has(type);
}

/**
 * Counts the working buildings whose input model is the resource (native BuildingCountWorkshopsUsingResource).
 * @param {Object} state city state with buildings and highestBuildingId
 * @param {number} resource resource id
 * @returns {number} the number of workshops
 */
export function countWorkshopsUsingResource(state, resource) {
  const index = resource - ResourceId.Meat;
  const model = index >= 0 && index < RESOURCE_MODELS.length ? RESOURCE_MODELS[index] : -1;
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  let total = 0;
  for (let id = 1; id <= highest; id += 1) {
    const building = state.buildings[id];
    if (!building || building.state !== BuildingState.InUse || building.numWorkers === 0 ||
        !usesResourceModel(building.buildingType)) continue;
    if (building.subtype === model || building.secondaryResourceModel === model) total += 1;
  }
  return total;
}

/**
 * Limit of a resource in the city (native CityResourceCapAmount): a negative value is 0.
 * @param {number} resource resource id
 * @param {number} value amount to cap
 * @returns {number} the capped amount
 */
export function capResourceAmount(resource, value) {
  if (value < 0) return 0;
  let limit = CAP_DEFAULT;
  if (resource === ResourceId.Weapons || resource === ResourceId.Chariots) limit = CAP_ARMS;
  else if (resource === ResourceId.Bricks || resource === ResourceId.PlainStone || resource === ResourceId.Limestone ||
           resource === ResourceId.Granite || resource === ResourceId.Sandstone) limit = CAP_STONES;
  return value > limit ? limit : value;
}

/**
 * Stone cost still planned for a monument kind that is not placed yet (native PlannedCost): the kind is the workshop
 * input number of the scenario goal; 2 and 27 are the raw goal numbers the native table lists.
 * @param {number} kind planned monument kind of the slot
 * @param {number} resource resource id
 * @returns {number} the planned cost of the resource, 0 when the kind needs none
 */
export function plannedCost(kind, resource) {
  const { PlainStone, Limestone, Bricks, Granite, Sandstone } = ResourceId;
  const pick = (table) => table[resource] ?? 0;
  switch (kind) {
    case WorkshopInput.Flax: case WorkshopInput.Straw: return pick({ [PlainStone]: 4800, [Limestone]: 19200 });
    case 2: case WorkshopInput.Chariots: return pick({ [PlainStone]: 21600, [Limestone]: 43200 });
    case WorkshopInput.PlainStone: return pick({ [Bricks]: 4800, [Limestone]: 19200 });
    case WorkshopInput.Wood: return pick({ [Bricks]: 21600, [Limestone]: 43200 });
    case WorkshopInput.Clay: return pick({ [Bricks]: 67200, [Limestone]: 76800 });
    case WorkshopInput.Limestone: return pick({ [Bricks]: 144000, [Limestone]: 120000 });
    case WorkshopInput.Bricks: return pick({ [Bricks]: 264000, [Limestone]: 160000 });
    case WorkshopInput.Weapons: return pick({ [PlainStone]: 4800 });
    case WorkshopInput.Barley: return pick({ [PlainStone]: 21600 });
    case WorkshopInput.Gems: return pick({ [PlainStone]: 67200 });
    case WorkshopInput.Reeds: return pick({ [PlainStone]: 144000 });
    case WorkshopInput.Papyrus: return pick({ [PlainStone]: 264000 });
    case WorkshopInput.Gold: return pick({ [PlainStone]: 67200, [Limestone]: 76800 });
    case WorkshopInput.Linen: return pick({ [PlainStone]: 144000, [Limestone]: 120000 });
    case WorkshopInput.Copper: return pick({ [PlainStone]: 264000, [Limestone]: 160000 });
    case WorkshopInput.Sandstone: return pick({ [Bricks]: 10800 });
    case WorkshopInput.Beer: return pick({ [Bricks]: 24000 });
    case WorkshopInput.Henna: return pick({ [Bricks]: 42000 });
    case WorkshopInput.GameMeat: return pick({ [Granite]: 10000 });
    case WorkshopInput.Oil: return pick({ [Granite]: 20000 });
    case WorkshopInput.Pottery: return pick({ [Sandstone]: 38000 });
    case WorkshopInput.Paint: case WorkshopInput.Lamps: case 27: return pick({ [Sandstone]: 49600 });
    default: return 0;
  }
}

/**
 * Reads a table of the scenario metadata section.
 * @param {{data: Uint8Array}|undefined} section the scenario metadata section
 * @param {number} base byte offset of the table
 * @param {number} index element index
 * @param {boolean} wide true for int32 elements, false for int16 elements
 * @returns {number} the value, 0 when the section is missing or too short
 */
export function metadataValue(section, base, index, wide) {
  if (!section) return 0;
  const { data } = section;
  const width = wide ? INT32_BYTES : INT16_BYTES;
  const offset = base + index * width;
  if (offset + width > data.byteLength) return 0;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  return wide ? view.getInt32(offset, true) : view.getInt16(offset, true);
}

/**
 * Stock of a resource that the placed monuments and the planned kinds still need (native MonumentResourcesNeeded): a
 * placed mausoleum or sun temple needs the sandstone of its missing parts, a placed pyramid needs the blocks of its main
 * and casing rows (400 per block) of the resource its style uses; a slot without a placed monument costs its planned stone.
 * @param {Object} state city state with buildings, city.monumentBuildingIds, pyramidStyle, scenarioMetadata
 * @param {number} resource resource id
 * @returns {number} the amount, wrapped to 32 bits as the native sum
 */
export function monumentResourcesNeeded(state, resource) {
  let total = 0;
  for (let slot = 0; slot < MONUMENT_SLOTS; slot += 1) {
    const id = state.city?.monumentBuildingIds?.[slot] ?? 0;
    const building = state.buildings[id];
    if (id && building && building.state === BuildingState.InUse) {
      if (building.buildingType === MONUMENT_TYPES.mausoleum) {
        const root = id - (building.subtype ?? 0);
        if (resource === ResourceId.Sandstone) total += mausoleumProgress(state.buildings, root, state).cost;
      } else if (building.buildingType === MONUMENT_TYPES.sunTemple) {
        if (resource === ResourceId.Sandstone) total += sunTempleProgress(state.buildings, id, state).cost;
      } else if (building.buildingType === MONUMENT_TYPES.pyramid) {
        total += pyramidNeed(state, id, resource);
      }
    } else {
      total += plannedCost(metadataValue(state.scenarioMetadata, METADATA_PLANNED_KINDS, slot, false), resource);
    }
  }
  return total | 0;
}

/**
 * Blocks of a pyramid that a resource still has to supply (the pyramid branch of native MonumentResourcesNeeded), by the
 * style of the pyramid: the main rows use plain stone, bricks or both rows, the casing uses limestone.
 * @param {Object} state city state with pyramidStyle and buildings
 * @param {number} id id of a pyramid part
 * @param {number} resource resource id
 * @returns {number} the amount, 0 when the resource is not used by the style
 */
function pyramidNeed(state, id, resource) {
  const report = pyramidBuildProgressReport(state, id);
  const first = report.mainRemaining;
  const second = report.casingRemaining;
  switch (state.pyramidStyle) {
    case PyramidStyle.bent: case PyramidStyle.pyramid:
      if (resource === ResourceId.Limestone) return second > 0 ? second * PYRAMID_BLOCK_COST : 0;
      return resource === ResourceId.PlainStone && first > 0 ? first * PYRAMID_BLOCK_COST : 0;
    case PyramidStyle.mudbrick:
      if (resource === ResourceId.Limestone) return second > 0 ? second * PYRAMID_BLOCK_COST : 0;
      return resource === ResourceId.Bricks && first > 0 ? first * PYRAMID_BLOCK_COST : 0;
    case PyramidStyle.stepped:
      return resource === ResourceId.PlainStone && (first > 0 || second > 0) ? (first + second) * PYRAMID_BLOCK_COST : 0;
    case PyramidStyle.mastaba:
      return resource === ResourceId.Bricks && (first > 0 || second > 0) ? (first + second) * PYRAMID_BLOCK_COST : 0;
    default:
      return 0;
  }
}

/**
 * Population band of the recommendation rows: 0 below 1000 people, then 1, 2 and 3 from 5000.
 * @param {number} population city population
 * @returns {number} the row index
 */
function populationBand(population) {
  const band = BAND_LIMITS.findIndex((limit) => population < limit);
  return band < 0 ? BAND_LIMITS.length : band;
}

/**
 * Recomputes the export keep table (native EmpireUpdateExportKeep) and stores it in state.exportKeep.
 * @param {Object} state city state (see the file header for its inputs)
 * @returns {number[]} the table, 36 values
 */
export function updateExportKeep(state) {
  const costs = new Array(RESOURCE_COUNT).fill(0);
  for (const event of state.scenarioEvents ?? []) {
    if (event.type !== EventType.request || event.isActive === 0 || !isPendingRequest(event)) continue;
    const kind = event.itemRuntimeValue;
    if (kind > 0 && kind < RESOURCE_COUNT) costs[kind] = (costs[kind] + Math.imul(event.amountRuntimeValue, UNITS_PER_LOAD)) >>> 0;
  }
  const keep = state.exportKeep && state.exportKeep.length === RESOURCE_COUNT
    ? state.exportKeep : new Array(RESOURCE_COUNT).fill(0);
  const band = populationBand(state.city?.population ?? 0);
  const rows = state.tradeRecommendations ?? [];
  for (let resource = ResourceId.Grain; resource < RESOURCE_COUNT; resource += 1) {
    let base = DEFAULT_BASE;
    const need = metadataValue(state.scenarioMetadata, METADATA_REQUIRED, resource, true) -
      metadataValue(state.scenarioMetadata, METADATA_DELIVERED, resource, true);
    costs[resource] = (costs[resource] + Math.imul(need, UNITS_PER_LOAD)) >>> 0;
    const column = KEEP_CATEGORIES.findIndex((category) =>
      (category === CATEGORY_FOODS && resource <= ResourceId.GameMeat) || category === resource);
    if (column >= 0) {
      base = rows[band]?.[column] ?? DEFAULT_BASE;
    } else if (usesWorkshopKeep(resource)) {
      base = (countWorkshopsUsingResource(state, resource) + 1) * WORKSHOP_KEEP;
    } else if (isBuildingStone(resource)) {
      base = (monumentResourcesNeeded(state, resource) >>> 0) + MONUMENT_STONE_KEEP;
    }
    keep[resource] = capResourceAmount(resource, (base + costs[resource]) | 0);
  }
  state.exportKeep = keep;
  return keep;
}

/**
 * Tells whether the resource is a raw material of a workshop that keeps 200 per workshop.
 * @param {number} resource resource id
 * @returns {boolean} true for straw, clay, barley, flax, gems, wood, reeds, copper and henna
 */
function usesWorkshopKeep(resource) {
  const { Straw, Clay, Barley, Flax, Gems, Wood, Reeds, Copper, Henna } = ResourceId;
  return [Straw, Clay, Barley, Flax, Gems, Wood, Reeds, Copper, Henna].includes(resource);
}

/**
 * Tells whether the resource is a building stone of the monuments.
 * @param {number} resource resource id
 * @returns {boolean} true for bricks, plain stone, limestone, granite and sandstone
 */
function isBuildingStone(resource) {
  const { Bricks, PlainStone, Limestone, Granite, Sandstone } = ResourceId;
  return [Bricks, PlainStone, Limestone, Granite, Sandstone].includes(resource);
}
