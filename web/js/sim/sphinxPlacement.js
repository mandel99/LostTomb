/**
 * Sphinx placement: the three linked square parts of one sphinx, their subtypes and pictures per view orientation, the
 * site rule and the part records. Ported from game/building/ConstructionCommit.c (case Sphinx and the shared footprint
 * check), game/building/ConstructionLoad.c (ConstructionPlaceSphinx) and game/rendering/TripleBuildingGhost.c (the
 * ghost turns red while a sphinx stands or the treasury is at its credit limit).
 * A sphinx is three records of size 6 side by side along the grid columns: the first at the anchor, the second 6 columns
 * on and the third 12 columns on, chained through prevPartBuildingId and nextPartBuildingId. Only one sphinx may stand
 * (city.sphinxStage is not zero while it does).
 * The scenario entry points (state.scenarioEntries, in map tiles) refuse the sphinx as the native commit does. The ghost
 * pictures of the three parts are drawn by sphinxGhost.js.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { groupRuntimeId } from "./buildingImages.js";
import { mapTileGridIndex, mapTileOfGrid } from "../render/cityGeometry.js";
import { areaHasEntryPoint } from "./entryPoints.js";

/** Side of each square part in tiles (native definitions size of the sphinx). */
export const SPHINX_PART_SIDE = 6;
/** Number of parts of a sphinx (native ConstructionPlaceSphinx: the anchor, +6 and +12 columns). */
export const SPHINX_PART_COUNT = 3;
/** Monument definition row of the sphinx (native monumentDefinitions row with kind 2, subkind sphinx). */
export const SPHINX_DEFINITION = 21;
/** Image groups of the three sphinx parts (native ImageGroupMonumentPartFirst, Second and Third). */
export const SPHINX_IMAGE_GROUPS = Object.freeze([564, 565, 566]);
/** Reason of a site that holds a scenario entry point (native WarningCannotBuildOverAnimalBreedingGrounds). */
export const PROTECTED_REGION = "protected-region";
/** Quarter turns of the view orientation (the native orientation Top, Right, Bottom and Left divided by 2). */
const View = Object.freeze({ top: 0, right: 1, bottom: 2, left: 3 });

/**
 * Subtypes of the three parts for a view orientation (native ConstructionPlaceSphinx): 0, 1 and 2 when the view is top or
 * bottom, else 3, 4 and 5.
 * @param {number} view view orientation in quarter turns, 0 to 3
 * @returns {number[]} the subtype of each part
 */
export function sphinxSubtypes(view) {
  const base = view === View.top || view === View.bottom ? 0 : 3;
  return [base, base + 1, base + 2];
}

/**
 * Pictures of the three parts for a view orientation (native ConstructionPlaceSphinx image selection from the first,
 * second and third monument part groups).
 * @param {number} view view orientation in quarter turns, 0 to 3
 * @param {(group: number) => number} firstImage runtime image id of the first image of a native image group
 * @returns {number[]} the image of each part
 */
export function sphinxPartImages(view, firstImage) {
  const [first, second, third] = SPHINX_IMAGE_GROUPS.map(firstImage);
  switch (view) {
    case View.top: return [first + 1, second + 1, third + 1];
    case View.bottom: return [third + 1, second + 1, first + 1];
    case View.right: return [third, second, first];
    default: return [first, second, third];
  }
}

/**
 * Tiles of the three square parts at an anchor, row-major from each part's anchor tile.
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @returns {Array<{size: number, tiles: Array<{x: number, y: number}>}>} the parts in chain order
 */
export function sphinxFootprint(x, y) {
  const parts = [];
  for (let part = 0; part < SPHINX_PART_COUNT; part++) {
    const tiles = [];
    for (let row = 0; row < SPHINX_PART_SIDE; row++) {
      for (let col = 0; col < SPHINX_PART_SIDE; col++) tiles.push({ x: x + part * SPHINX_PART_SIDE + col, y: y + row });
    }
    parts.push({ size: SPHINX_PART_SIDE, tiles });
  }
  return parts;
}

/**
 * Checks whether a sphinx can stand with its anchor at (x, y) (native ConstructionCommit): the first square passes the
 * shared footprint check, then no sphinx may stand yet, then the second and the third square pass it.
 * @param {(x: number, y: number) => {ok: boolean, reason: string | null}} checkSquare footprint check of one 6-tile square
 * @param {Object | null} state city state with city.sphinxStage, or null to skip the one-sphinx rule
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @returns {{ok: boolean, reason: string | null, onlyOne: boolean}} ok when placeable; onlyOne when a sphinx stands
 */
export function sphinxSiteCheck(checkSquare, state, x, y) {
  const entries = state?.scenarioEntries;
  const tile = mapTileOfGrid(x, y, state?.gridStart ?? 0);
  // The commit tests the first square for an entry point before any other check.
  if (areaHasEntryPoint(entries, tile.x, tile.y, tile.x + SPHINX_PART_SIDE - 1, tile.y + SPHINX_PART_SIDE - 1)) {
    return { ok: false, reason: PROTECTED_REGION, onlyOne: false };
  }
  const first = checkSquare(x, y);
  if (!first.ok) return { ...first, onlyOne: false };
  if ((state?.city?.sphinxStage ?? 0) !== 0) return { ok: false, reason: "only-one", onlyOne: true };
  for (let part = 1; part < SPHINX_PART_COUNT; part++) {
    const square = checkSquare(x + part * SPHINX_PART_SIDE, y);
    if (!square.ok) return { ...square, onlyOne: false };
  }
  // The second and the third square must also be free of entry points.
  for (let part = 1; part < SPHINX_PART_COUNT; part++) {
    const left = tile.x + part * SPHINX_PART_SIDE;
    if (areaHasEntryPoint(entries, left, tile.y, left + SPHINX_PART_SIDE - 1, tile.y + SPHINX_PART_SIDE - 1)) {
      return { ok: false, reason: PROTECTED_REGION, onlyOne: false };
    }
  }
  return { ok: true, reason: null, onlyOne: false };
}

/**
 * Writes the three part records of a placed sphinx (native ConstructionPlaceSphinx with creating set).
 * @param {Object} state city state with buildings and gridStart
 * @param {number[]} ids record ids of the three parts in chain order
 * @param {number} x anchor column
 * @param {number} y anchor row
 * @param {number} view view orientation in quarter turns, 0 to 3
 * @param {number} player owning city id
 * @returns {void}
 */
export function writeSphinxRecords(state, ids, x, y, view, player) {
  const subtypes = sphinxSubtypes(view);
  ids.forEach((id, part) => {
    const tile = mapTileOfGrid(x + part * SPHINX_PART_SIDE, y, state.gridStart);
    Object.assign(state.buildings[id], {
      state: BuildingState.Created,
      player,
      size: SPHINX_PART_SIDE,
      houseSize: 0,
      x: tile.x,
      y: tile.y,
      gridOffset: mapTileGridIndex(tile.x, tile.y, state.gridStart),
      buildingType: BuildingType.Sphinx,
      subtype: subtypes[part],
      prevPartBuildingId: part === 0 ? 0 : ids[part - 1],
      nextPartBuildingId: part + 1 < ids.length ? ids[part + 1] : 0,
      housePopulation: 0,
    });
  });
}

/**
 * Registers the sphinx in a monument slot (native ConstructionMonumentRegister through sphinxCreate): the first slot whose
 * scenario goal names the sphinx definition and whose definition is still unset takes the definition and the root id.
 * @param {Object} state city state with city, goalDefinitionIds
 * @param {number} id root record id
 * @returns {number} the slot, or -1 when no slot takes it
 */
export function sphinxRegister(state, id) {
  if (state.buildings[id].prevPartBuildingId) return -1;
  const city = state.city;
  city.monumentDefinitionIds ??= [0, 0, 0];
  city.monumentBuildingIds ??= [0, 0, 0];
  for (let slot = 0; slot < 3; slot++) {
    if ((state.goalDefinitionIds?.[slot] ?? 0) !== SPHINX_DEFINITION || city.monumentDefinitionIds[slot] !== 0) continue;
    city.monumentDefinitionIds[slot] = SPHINX_DEFINITION;
    city.monumentBuildingIds[slot] = id;
    return slot;
  }
  return -1;
}

/**
 * Runtime image id of a native image group for the sphinx pictures, 0 when the group is not loaded.
 * @param {Object} context game context with imageTags and runtimeImages
 * @returns {(group: number) => number} the lookup
 */
export function sphinxGroupLookup(context) {
  return (group) => groupRuntimeId(context, group) ?? 0;
}
