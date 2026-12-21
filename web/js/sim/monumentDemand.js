/**
 * Resources of the monument definitions and the monument-demand tests of the building info advisor buttons
 * (MonumentDefinition table at game/monuments/Definitions.c and MonumentResourceIsRequired in
 * game/monuments/BuildRequirements.c).
 */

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
