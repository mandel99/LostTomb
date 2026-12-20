/**
 * Monument animation registry of a city (native MonumentSceneDataInitialize in game/rendering/MonumentSceneData.c).
 * It copies the scene tables of monumentSceneData.js into live state: one script list, the spot states of every group,
 * the work-spot bindings that point at those spots, the royal tomb groups and the obelisk lookup. The result is
 * stored as state.monumentAnimation and read by animateMonuments (simulationTick.js) and the monument draw.
 */
import {
  MONUMENT_ANIM_SCRIPTS, MONUMENT_LIBRARY_POSITION_VARIANTS, MONUMENT_SPOT_GROUPS,
  ROYAL_TOMB_GROUP_STARTS,
} from "./monumentSceneData.js";
import { BuildingType } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { MonumentKind } from "./monuments.js";
import { monumentDefinition } from "./monumentPlacement.js";

/** Bindings that one royal tomb group animates (native MonumentAnimateRoyalTombGroup: three spots). */
const ROYAL_TOMB_GROUP_BINDINGS = 3;

/**
 * Creates the live spot states of one group and their bindings. Each binding points at one spot of the group.
 * @param {{initial: Array<Object>, bindings: Array<Object>}} group scene table of the group (monumentSceneData.js)
 * @returns {{spots: Array<Object>, bindings: Array<Object>}} fresh spot states and bindings
 */
function groupSpots(group) {
  const spots = group.initial.map((spot) => ({ ...spot, mode: spot.mode }));
  const bindings = group.bindings.map((binding) => ({
    spot: spots[binding.spot],
    initialWorkRemaining: binding.work,
    tag: binding.tag,
    aux: binding.aux,
  }));
  return { spots, bindings };
}

/**
 * Finds the first obelisk of the city that is in use and not finished (native ObeliskFirstUnfinished, the same rule
 * as oneObeliskAtATimeBlocks in monumentPlacement.js).
 * @param {Object} state city state with buildings, currentCity and completedMonuments
 * @returns {number} the building id, or 0 when every obelisk is finished
 */
export function firstUnfinishedObelisk(state) {
  const finished = new Set(state.completedMonuments ?? []);
  const buildings = state.buildings ?? [];
  for (let i = 1; i < buildings.length; i++) {
    const b = buildings[i];
    if (b.state !== BuildingState.InUse || b.player !== state.currentCity) continue;
    if (monumentDefinition(b.buildingType)?.kind !== MonumentKind.obelisk) continue;
    if (!finished.has(b.id ?? i)) return i;
  }
  return 0;
}

/**
 * Builds the monument animation registry of a city from the scene tables. Scripts are copied so the library can
 * switch its positions variant without changing the shared tables.
 * @param {Object} state city state (buildings, currentCity, completedMonuments) read lazily by the obelisk lookup
 * @returns {Object} registry with scripts, the spot bindings of each group, royalTomb (25 groups of three bindings),
 *   royalTombBindings (flat list), libraryVariant, and obelisks {findIncomplete, buildingTypeOf, small, large, smallType}
 */
export function createMonumentRegistry(state) {
  const scripts = MONUMENT_ANIM_SCRIPTS.map((script) => ({ ...script }));
  const groups = {};
  for (const [key, group] of Object.entries(MONUMENT_SPOT_GROUPS)) groups[key] = groupSpots(group);
  const royalTombBindings = groups.royalTomb.bindings;
  const royalTomb = ROYAL_TOMB_GROUP_STARTS.map((start) =>
    royalTombBindings.slice(start, start + ROYAL_TOMB_GROUP_BINDINGS));
  return {
    scripts,
    libraryVariant: 0,
    sphinx: groups.sphinx.bindings,
    sunTemple: groups.sunTemple.bindings,
    library: groups.library.bindings,
    abuSimbel: groups.abuSimbel.bindings,
    caesareum: groups.caesareum.bindings,
    lighthouse: groups.lighthouse.bindings,
    royalTomb,
    royalTombBindings,
    obelisks: {
      findIncomplete: () => firstUnfinishedObelisk(state),
      buildingTypeOf: (id) => state.buildings?.[id]?.buildingType ?? 0,
      small: groups.smallObelisk.bindings,
      large: groups.largeObelisk.bindings,
      smallType: BuildingType.SmallObelisk,
    },
  };
}

/**
 * Switches the library work spots to a positions variant (native LibrarySpotTableSetVariant): the alternate table
 * for building variants other than 0 and 4, the standard table otherwise. Only scripts that use a variant table change.
 * @param {Object} registry monument animation registry (see createMonumentRegistry)
 * @param {number} buildingVariant building variant value (the map orientation / 2 bit, or the building variant)
 * @returns {void}
 */
export function setLibraryPositionVariant(registry, buildingVariant) {
  const alternate = buildingVariant !== 0 && buildingVariant !== 4;
  const variant = alternate ? 1 : 0;
  if (registry.libraryVariant === variant) return;
  const from = MONUMENT_LIBRARY_POSITION_VARIANTS[1 - variant];
  const to = MONUMENT_LIBRARY_POSITION_VARIANTS[variant];
  for (const script of registry.scripts) {
    if (script.positions === from) script.positions = to;
  }
  registry.libraryVariant = variant;
}
