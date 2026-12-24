/**
 * The monuments build menu: which construction tool a scenario monument slot starts (game/ui/CityIngameDispatch.c,
 * case MenuMonuments) from the monument definition table (game/monuments/Definitions.c).
 */
import { BuildingType } from "./buildMenu.js";

/** Monument kinds and subkinds (Definitions.h). */
const Kind = Object.freeze({ pyramid: 1, monument: 2 });
const Subkind = Object.freeze({
  sphinx: 1, obelisk: 2, sunTemple: 3, mausoleum: 4, lighthouse: 5, library: 6, caesareum: 7,
  smallTomb: 10, mediumTomb: 11, largeTomb: 12, grandTomb: 13, abuSimbel: 14,
});
/** Tool number of the small obelisk; the tool of an obelisk is this plus its definition size. */
const OBELISK_TOOL_BASE = BuildingType.SmallObelisk;

/** Kind, subkind and size of each of the 38 monument definitions (native monumentDefinitions rows). */
const DEFINITIONS = Object.freeze([
  [0, 0, 0],
  [1, 1, 0], [1, 1, 1], [1, 2, 0], [1, 2, 1], [1, 2, 2], [1, 2, 3], [1, 2, 4],
  [1, 3, 0], [1, 3, 1], [1, 3, 2], [1, 3, 3], [1, 3, 4],
  [1, 4, 0], [1, 4, 1], [1, 4, 2], [1, 4, 3], [1, 4, 4],
  [1, 5, 0], [1, 5, 1], [1, 5, 2],
  [2, 1, 0], [2, 2, 0], [2, 2, 1], [2, 3, 0], [2, 4, 0], [2, 4, 1], [2, 4, 2], [2, 5, 0], [2, 6, 0], [2, 7, 0],
  [2, 8, 0], [2, 9, 0], [2, 10, 0], [2, 11, 1], [2, 12, 2], [2, 13, 3], [2, 14, 0],
].map((row) => Object.freeze(row)));

/**
 * Kind and subkind of a monument definition row (native monumentDefinitions kind and subkind).
 * @param {number} definition definition index
 * @returns {{kind: number, subkind: number} | null} the row, or null past the table
 */
export function monumentDefinitionRow(definition) {
  const row = DEFINITIONS[definition];
  return row ? { kind: row[0], subkind: row[1] } : null;
}

/**
 * Number of monument definition rows (native MonumentDefinitionCount).
 * @returns {number} the row count, 38
 */
export function monumentDefinitionCount() {
  return DEFINITIONS.length;
}

/**
 * Kind, subkind and size of a monument definition row.
 * @param {number} definition definition index
 * @returns {{kind: number, subkind: number, size: number}} the row
 */
export function monumentDefinitionOf(definition) {
  const row = DEFINITIONS[definition];
  return { kind: row[0], subkind: row[1], size: row[2] };
}

/** Tool of each monument subkind that has its own building type. */
const SUBKIND_TOOLS = new Map([
  [Subkind.sunTemple, BuildingType.SunTemple],
  [Subkind.library, BuildingType.AlexandriaLibrary],
  [Subkind.abuSimbel, BuildingType.AbuSimbel],
  [Subkind.caesareum, BuildingType.Caesareum],
  [Subkind.smallTomb, BuildingType.SmallRoyalTomb],
  [Subkind.mediumTomb, BuildingType.MediumRoyalTomb],
  [Subkind.largeTomb, BuildingType.LargeRoyalTomb],
  [Subkind.grandTomb, BuildingType.GrandRoyalTomb],
  [Subkind.lighthouse, BuildingType.Lighthouse],
  [Subkind.mausoleum, BuildingType.Mausoleum],
]);

/**
 * Tool that a monument definition starts when it is picked from the monuments menu.
 * @param {number} definition monument definition id of the scenario slot (1 to 37)
 * @returns {{tool: number, sphinx: boolean, pyramidSize?: number} | null} the tool, with the size variant a pyramid puts
 *   in the size selector and sphinx set when the native loads the first stage libraries for the preview; null for the subkinds the native leaves without a tool (colossi, temple of luxor)
 */
export function monumentMenuTool(definition) {
  const row = DEFINITIONS[definition];
  if (!row) return null;
  const [kind, subkind, size] = row;
  if (kind === Kind.pyramid) return { tool: BuildingType.Pyramid, sphinx: false, pyramidSize: size };
  if (subkind === Subkind.sphinx) return { tool: BuildingType.Sphinx, sphinx: true };
  if (subkind === Subkind.obelisk) return { tool: OBELISK_TOOL_BASE + size, sphinx: false };
  const tool = SUBKIND_TOOLS.get(subkind);
  return tool === undefined ? null : { tool, sphinx: false };
}
