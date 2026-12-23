/**
 * Resources of the monument definitions and the monument-demand tests of the building info advisor buttons
 * (MonumentDefinition table at game/monuments/Definitions.c and MonumentResourceIsRequired in
 * game/monuments/BuildRequirements.c).
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { COMPLEX_ROWS } from "./monumentCompletion.js";
import { pyramidBuildProgressReport } from "./pyramidProgress.js";

/** Percent at which a monument counts as finished, and the sphinx stage and obelisk phase that mark the same. */
const FINISHED_PERCENT = 100;
const SPHINX_FINISHED_STAGE = 16;
const OBELISK_FINISHED_PHASE = 100;
/** The stone resources that make the stonemasons guild required, in the native probe order. */
const STONE_RESOURCES = Object.freeze([ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Granite,
  ResourceId.Sandstone, ResourceId.Lamps, ResourceId.Marble]);

/** The 38 monument definitions: the three resources of each and the flag the work camp reads (third flag byte). */
const DEFINITIONS = Object.freeze([
  { resources: [0, 0, 0], workCampFlag: 0 },
  { resources: [24, 25, 20], workCampFlag: 1 },
  { resources: [24, 25, 20], workCampFlag: 1 },
  { resources: [12, 25, 20], workCampFlag: 1 },
  { resources: [12, 25, 20], workCampFlag: 1 },
  { resources: [12, 25, 20], workCampFlag: 1 },
  { resources: [12, 25, 20], workCampFlag: 1 },
  { resources: [12, 25, 20], workCampFlag: 1 },
  { resources: [24, 0, 20], workCampFlag: 1 },
  { resources: [24, 0, 20], workCampFlag: 1 },
  { resources: [24, 0, 20], workCampFlag: 1 },
  { resources: [24, 0, 20], workCampFlag: 1 },
  { resources: [24, 0, 20], workCampFlag: 1 },
  { resources: [24, 25, 20], workCampFlag: 1 },
  { resources: [24, 25, 20], workCampFlag: 1 },
  { resources: [24, 25, 20], workCampFlag: 1 },
  { resources: [24, 25, 20], workCampFlag: 1 },
  { resources: [24, 25, 20], workCampFlag: 1 },
  { resources: [12, 0, 0], workCampFlag: 1 },
  { resources: [12, 0, 0], workCampFlag: 1 },
  { resources: [12, 0, 0], workCampFlag: 1 },
  { resources: [24, 20, 0], workCampFlag: 0 },
  { resources: [26, 20, 0], workCampFlag: 0 },
  { resources: [26, 20, 0], workCampFlag: 0 },
  { resources: [30, 20, 0], workCampFlag: 1 },
  { resources: [30, 20, 0], workCampFlag: 1 },
  { resources: [30, 20, 0], workCampFlag: 1 },
  { resources: [30, 20, 0], workCampFlag: 1 },
  { resources: [35, 20, 0], workCampFlag: 1 },
  { resources: [35, 29, 20], workCampFlag: 1 },
  { resources: [35, 26, 20], workCampFlag: 1 },
  { resources: [30, 25, 20], workCampFlag: 1 },
  { resources: [30, 25, 20], workCampFlag: 1 },
  { resources: [33, 34, 11], workCampFlag: 1 },
  { resources: [33, 34, 11], workCampFlag: 1 },
  { resources: [33, 34, 11], workCampFlag: 1 },
  { resources: [33, 34, 11], workCampFlag: 1 },
  { resources: [20, 30, 0], workCampFlag: 1 },
].map((entry) => Object.freeze(entry)));


/**
 * The three resources of a monument definition (native MonumentDefinition.resources).
 * @param {number} definition definition index
 * @returns {number[]} the resource ids, 0 for an unused place
 */
export function monumentDefinitionResources(definition) {
  return (DEFINITIONS[definition] ?? DEFINITIONS[0]).resources;
}

/**
 * Whether a monument definition uses a resource (MonumentDefinitionUsesResource).
 * @param {number} definition definition id
 * @param {number} resource resource id
 * @returns {boolean} true when one of the three resources matches
 */
function usesResource(definition, resource) {
  return DEFINITIONS[definition]?.resources.includes(resource) ?? false;
}

/**
 * Whether one of the three monument slots of the player needs a resource, completed monuments included
 * (MonumentResourceIsRequired with includeCompleted set): a slot with no definition yet uses the planned definition of
 * the scenario goal, a slot with a definition counts when its monument building exists.
 * @param {{city?: object, goalDefinitionIds?: number[]}} state city state
 * @param {number} resource resource id
 * @returns {boolean} true when a monument of the player uses the resource
 */
export function monumentResourceRequired(state, resource) {
  const city = state.city ?? {};
  for (let slot = 0; slot < 3; slot += 1) {
    const kind = city.monumentDefinitionIds?.[slot] ?? 0;
    if (kind === 0) {
      if (usesResource(state.goalDefinitionIds?.[slot] ?? 0, resource)) return true;
    } else if ((city.monumentBuildingIds?.[slot] ?? 0) !== 0 && usesResource(kind, resource)) {
      return true;
    }
  }
  return false;
}

/**
 * Whether a monument slot of the work camp's player has the work camp flag set (the WorkCamp branch of
 * InfoAdvisorButtons): the slot's own definition, or the planned one when it has none.
 * @param {{city?: object, goalDefinitionIds?: number[]}} state city state
 * @returns {boolean} true when any slot's definition has the flag
 */
export function workCampRequired(state) {
  const city = state.city ?? {};
  for (let slot = 0; slot < 3; slot += 1) {
    const definition = (city.monumentDefinitionIds?.[slot] ?? 0) || (state.goalDefinitionIds?.[slot] ?? 0);
    if ((DEFINITIONS[definition]?.workCampFlag ?? 0) !== 0) return true;
  }
  return false;
}

/**
 * Whether a monument is still unfinished (the progress switch of MonumentResourceIsRequired): pyramids by their report
 * percent, obelisks by the work phase, the sphinx by the stage and the complex monuments by their progress percent (any other type is read as a mausoleum, as the native default does).
 * @param {Object} state city state with buildings and city
 * @param {number} id building id of the monument
 * @returns {boolean} true when the monument is not finished
 */
function monumentIncomplete(state, id) {
  const record = state.buildings[id];
  switch (record.buildingType) {
    case BuildingType.Pyramid: return pyramidBuildProgressReport(state, id).percent < FINISHED_PERCENT;
    case BuildingType.SmallObelisk:
    case BuildingType.LargeObelisk: return record.pyramidWorkPhase !== OBELISK_FINISHED_PHASE;
    case BuildingType.Sphinx: return state.city.sphinxStage < SPHINX_FINISHED_STAGE;
    default: {
      const row = COMPLEX_ROWS[record.buildingType] ?? COMPLEX_ROWS[BuildingType.Mausoleum];
      return row.progress(state.buildings, id, state) < FINISHED_PERCENT;
    }
  }
}

/**
 * Whether a monument of the player needs a resource (MonumentResourceIsRequired): a slot with no definition uses the
 * planned definition of the scenario goal, a slot with a monument building counts while the monument is unfinished, or
 * always when includeCompleted is set.
 * @param {Object} state city state with city, goalDefinitionIds and buildings
 * @param {number} resource resource id
 * @param {boolean} includeCompleted true to count finished monuments too
 * @returns {boolean} true when a monument of the player uses the resource
 */
export function monumentResourceIsRequired(state, resource, includeCompleted) {
  const city = state.city ?? {};
  for (let slot = 0; slot < 3; slot += 1) {
    const kind = city.monumentDefinitionIds?.[slot] ?? 0;
    if (kind === 0) {
      if (usesResource(state.goalDefinitionIds?.[slot] ?? 0, resource)) return true;
      continue;
    }
    const id = city.monumentBuildingIds?.[slot] ?? 0;
    if (id === 0) continue;
    if ((monumentIncomplete(state, id) || includeCompleted) && usesResource(kind, resource)) return true;
  }
  return false;
}

/**
 * Whether a guild building is required by the unfinished monuments (MonumentGuildIsRequired): the carpenters need
 * wood, the bricklayers bricks, the stonemasons any stone, the artisans paint or clay.
 * @param {Object} state city state
 * @param {number} buildingType building type of the guild
 * @returns {boolean} true when the guild is required
 */
export function monumentGuildRequired(state, buildingType) {
  switch (buildingType) {
    case BuildingType.CarpentersGuild: return monumentResourceIsRequired(state, ResourceId.Wood, false);
    case BuildingType.BricklayersGuild: return monumentResourceIsRequired(state, ResourceId.Bricks, false);
    case BuildingType.StonemasonsGuild: return STONE_RESOURCES.some((resource) => monumentResourceIsRequired(state, resource, false));
    case BuildingType.ArtisansGuild:
      return monumentResourceIsRequired(state, ResourceId.Paint, false) || monumentResourceIsRequired(state, ResourceId.Clay, false);
    default: return false;
  }
}
