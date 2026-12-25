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
import { obeliskFirstUnfinished } from "./obeliskWork.js";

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
 * Finds the first obelisk of the city that is in use and not finished (native ObeliskFirstUnfinished, obeliskWork.js).
 * @param {Object} state city state with buildings and city.monumentBuildingIds
 * @returns {number} the building id, or 0 when every obelisk is finished
 */
export function firstUnfinishedObelisk(state) {
  return obeliskFirstUnfinished(state);
}

/** Byte size and field offsets of one saved work spot (native MonumentSpotAnimation: five words, then mode, walker, action, reverse). */
export const SAVED_SPOT = Object.freeze({ size: 24, script: 0, sequence: 4, frame: 8, workRemaining: 12, mode: 16, walkerId: 18, walkerAction: 20, reverse: 21 });
/**
 * Registry groups restored from the saved game, with their section names and spot counts. A section holds the spot states of
 * its group in the order of the spot table, which is not the order of the bindings for the caesareum and the lighthouse.
 * The sphinx, obelisk and sun temple spots keep the script of the scene table (SavedGameStateRead puts the script ids back
 * after the load).
 */
export const SAVED_SPOT_GROUPS = Object.freeze([
  { section: "sphinxSpots", keepScript: true, count: 22, spots: (registry) => registry.spotStates?.sphinx },
  { section: "smallObeliskSpots", keepScript: true, count: 10, spots: (registry) => registry.spotStates?.smallObelisk },
  { section: "largeObeliskSpots", keepScript: true, count: 18, spots: (registry) => registry.spotStates?.largeObelisk },
  { section: "sunTempleSpots", keepScript: true, count: 13, spots: (registry) => registry.spotStates?.sunTemple },
  { section: "librarySpots", count: 27, spots: (registry) => registry.spotStates?.library },
  { section: "caesareumSpots", count: 27, spots: (registry) => registry.spotStates?.caesareum },
  { section: "lighthouseSpots", count: 15, spots: (registry) => registry.spotStates?.lighthouse },
  { section: "abuSimbelSpots", count: 56, spots: (registry) => registry.spotStates?.abuSimbel },
  { section: "royalTombSpots", count: 75, spots: (registry) => registry.spotStates?.royalTomb },
]);

/**
 * Restores the work spots of every monument group from the saved game sections (the native saved monument spot tables),
 * record by record in the order of the spot table. A section that is missing or too short leaves the scene table values.
 * @param {Object} registry monument animation registry (see createMonumentRegistry)
 * @param {Object} sections parsed saved game sections, each {data: Uint8Array}
 * @returns {void}
 */
export function loadSavedWorkSpots(registry, sections) {
  for (const group of SAVED_SPOT_GROUPS) {
    const data = sections?.[group.section]?.data;
    const spots = group.spots(registry);
    if (!spots || !data || data.byteLength < group.count * SAVED_SPOT.size) continue;
    const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
    spots.slice(0, group.count).forEach((spot, index) => {
      const at = index * SAVED_SPOT.size;
      Object.assign(spot, {
        script: group.keepScript ? spot.script : view.getInt32(at + SAVED_SPOT.script, true),
        sequence: view.getInt32(at + SAVED_SPOT.sequence, true),
        frame: view.getInt32(at + SAVED_SPOT.frame, true),
        workRemaining: view.getInt32(at + SAVED_SPOT.workRemaining, true),
        mode: view.getInt16(at + SAVED_SPOT.mode, true),
        walkerId: view.getInt16(at + SAVED_SPOT.walkerId, true),
        walkerAction: view.getUint8(at + SAVED_SPOT.walkerAction),
        reverse: view.getUint8(at + SAVED_SPOT.reverse),
      });
    });
  }
}

/**
 * Builds the monument animation registry of a city from the scene tables. Scripts are copied so the library can
 * switch its positions variant without changing the shared tables.
 * @param {Object} state city state (buildings, city.monumentBuildingIds) read lazily by the obelisk lookup
 * @returns {Object} registry with scripts, the spot bindings of each group, royalTomb (25 groups of three bindings),
 *   royalTombBindings (flat list), libraryVariant, obelisks {findIncomplete, buildingTypeOf, small, large, smallType} and
 *   spotStates (the spot states of each group in the order of its spot table, the order of the saved sections)
 */
export function createMonumentRegistry(state) {
  const scripts = MONUMENT_ANIM_SCRIPTS.map((script) => ({ ...script }));
  const groups = {};
  for (const [key, group] of Object.entries(MONUMENT_SPOT_GROUPS)) groups[key] = groupSpots(group);
  const royalTombBindings = groups.royalTomb.bindings;
  const royalTomb = ROYAL_TOMB_GROUP_STARTS.map((start) =>
    royalTombBindings.slice(start, start + ROYAL_TOMB_GROUP_BINDINGS));
  const spotStates = Object.fromEntries(Object.entries(groups).map(([key, group]) => [key, group.spots]));
  return {
    scripts,
    spotStates,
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
