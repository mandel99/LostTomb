/**
 * Monument text tokens of the building info panels (native MonumentTokens.c, MonumentNames.c and the monument rows of
 * the event token table in WindowsEventText.c). A monument text of group 178 carries [name] tokens; monumentTokenValues
 * gives the value of each, and expandMonumentText replaces them (native MonumentExpandText with TokenExpand). A token
 * whose value the native resolver does not give (it returns NULL) is replaced by nothing.
 */
import { followLink } from "../../sim/fire.js";
import { monumentDefinitionRow } from "../../sim/monumentMenu.js";
import { ResourceId } from "../../sim/buildMenu.js";

/** Text group of the monument texts and names (native NameGroup 178). */
export const MONUMENT_TEXT_GROUP = 178;
/** Text group of the amount words and the entry of "load" (plural follows) (TextGroupAmounts, AmountTextLoad). */
const AMOUNT_GROUP = 8;
const LOAD_WORD = 54;
/** Building types that the tokens tell apart (MonumentTokens.h). */
const Type = Object.freeze({
  pyramid: 183, smallObelisk: 207, largeObelisk: 208, sphinx: 210, sunTemple: 213, mausoleum: 222,
  library: 225, caesareum: 227, lighthouse: 228, smallTomb: 229, abuSimbel: 230, mediumTomb: 234,
  largeTomb: 235, grandTomb: 236,
});
/** Amount factors of MonumentTokens.c (MonumentTokenAmounts). */
const STORED_UNITS_PER_LOAD_COUNTED = 400;
const STORED_UNITS_COUNTED = 4;
const PROGRESS_PER_UNIT = 100;
const LOADS_PER_UNIT = 400;
const SCRIPTED_STOCK_LIMIT = 800;
const LIBRARY_STOCK_LIMIT = 4000;
const LIBRARY_STOCK_FIRST_PART = 3200;
const CAESAREUM_GRANITE_REMAINDER = 8;
const CAESAREUM_GRANITE_REMAINDER_LOADS = 2;
const LIBRARY_COPPER_REMAINDER_LOADS = 8;
const LIBRARY_REMAINDER_SMALL = 8;
const LIBRARY_REMAINDER_SMALL_LOADS = 2;
const SPHINX_STAGES = 16;
const COMPLETE = 100;
/** Monument kind of the pyramid definitions (MonumentKindPyramid). */
const KIND_PYRAMID = 1;
/** Name entries of MonumentName: by building type 222 to 236, by definition subkind 1 to 14, by pyramid style 1 to 5. */
const BY_TYPE = [0, 7, 7, 1, 7, 7, 2, 3, 7, 7, 7, 7, 4, 5, 6];
const TYPE_ENTRY = [89, 81, 88, 83, 84, 85, 86, 0];
const SUBKIND_ENTRY = [79, 78, 80, 89, 88, 81, 87, -1, -1, 83, 84, 85, 86, 82];
const STYLE_ENTRY = [76, 77, 75, 74, 73];
/** Name entries of the materials (MonumentResourceName). */
const RESOURCE_ENTRY = new Map([
  [ResourceId.Bricks, 94], [ResourceId.PlainStone, 90], [ResourceId.Limestone, 91], [ResourceId.Granite, 92],
  [ResourceId.Copper, 96], [ResourceId.Sandstone, 93], [ResourceId.Marble, 95],
]);
/** Serial number of a monument placed by the scenario editor rather than a goal (MonumentName). */
const NO_SERIAL = -1;
/** Goal slots of a city (MonumentName). */
const GOAL_SLOTS = 3;

/**
 * Name of a monument (native MonumentName): the type name for an editor monument, else the name of the goal it fills
 * (a pyramid by the pyramid style).
 * @param {object} context game context with texts
 * @param {Object} state city state with buildings, city.monumentBuildingIds, goalDefinitionIds and pyramidStyle
 * @param {number} building building id of any part
 * @returns {string | null} the name, or null when it has none
 */
export function monumentName(context, state, building) {
  const name = (entry) => context.texts.get(MONUMENT_TEXT_GROUP, entry) ?? "";
  const root = followLink(state.buildings, building);
  const b = state.buildings[root];
  if (b.serialNumber === NO_SERIAL) {
    const index = b.buildingType - Type.mausoleum;
    return name(index >= 0 && index <= 14 ? TYPE_ENTRY[BY_TYPE[index]] : 0);
  }
  const goals = state.city?.monumentBuildingIds ?? [];
  let slot = 0;
  for (;; slot++) {
    if (slot >= GOAL_SLOTS) return null;
    if (goals[slot] === root) break;
  }
  const goal = state.goalDefinitionIds?.[slot] ?? -1;
  if (goal < 0) return null;
  const row = monumentDefinitionRow(goal);
  if (!row) return null;
  if (row.kind === KIND_PYRAMID) {
    const style = (state.pyramidStyle ?? 0) - 1;
    return style >= 0 && style <= 4 ? name(STYLE_ENTRY[style]) : null;
  }
  const subkind = row.subkind - 1;
  if (subkind < 0 || subkind > 13 || SUBKIND_ENTRY[subkind] < 0) return null;
  return name(SUBKIND_ENTRY[subkind]);
}

/**
 * Value cells of the monument tokens (native MonumentTokenContext as RefreshMonument fills it). Fields that a monument
 * does not use may be left out.
 * @typedef {Object} MonumentTokenCells
 * @property {number} buildingId building of the info window
 * @property {number} buildingType its type
 * @property {{first: number, second: number}} resources the material pair of the panel (native text resources)
 * @property {{height?: number, frontierMain?: number, frontierCasing?: number, mainRemaining?: number,
 *   casingRemaining?: number, mainTotal?: number, casingTotal?: number, percent?: number}} [pyramid] pyramid report
 * @property {{material: number, percent: number, materialTotal?: number}} [mausoleum] mausoleum report cells
 * @property {{material: number, percent: number, materialTotal?: number}} [sunTemple] sun temple report cells 11 to 13
 * @property {{material?: number, percent: number}} [caesareum] Caesareum report cells 5 and 6
 * @property {{material: number, percent: number}} [lighthouse] lighthouse report cells 5 and 6
 * @property {{material: number, percent: number}} [library] library report cells 11 and 12
 * @property {number} [tombPercent] royal tomb percent (native report cell royalTomb[5])
 * @property {number} [abuSimbelPercent] Abu Simbel percent (native report cell abuSimbel[3])
 */

/**
 * Values of the monument tokens (native MonumentToken* resolvers), keyed by token name; a NULL value is "".
 * @param {object} context game context with texts
 * @param {Object} state city state (for the monument name)
 * @param {MonumentTokenCells} cells the report cells
 * @returns {Map<string, string>} token values
 */
export function monumentTokenValues(context, state, cells) {
  const text = (group, entry) => context.texts.get(group, entry) ?? null;
  const p = { height: 0, frontierMain: 0, frontierCasing: 0, mainRemaining: 0, casingRemaining: 0, mainTotal: 0, casingTotal: 0, percent: 0, ...cells.pyramid };
  const { first, second } = cells.resources;
  const type = cells.buildingType;
  const countedInLoads = (resource) => resource === ResourceId.Bricks || resource === ResourceId.Copper;
  const firstAmount = (value) => (countedInLoads(first) ? value * STORED_UNITS_PER_LOAD_COUNTED : value * STORED_UNITS_COUNTED);
  const secondBricksOnly = (value) => (second === ResourceId.Bricks ? value * STORED_UNITS_PER_LOAD_COUNTED : value * STORED_UNITS_COUNTED);
  const amountText = (resource, amount) => {
    const entry = RESOURCE_ENTRY.get(resource);
    const name = entry === undefined ? null : text(MONUMENT_TEXT_GROUP, entry);
    return name === null ? null : `${amount} ${name}`;
  };
  const loadsWord = (count) => text(AMOUNT_GROUP, (count !== 1 ? 1 : 0) + LOAD_WORD);
  const loadsText = (count) => `${count} ${loadsWord(count) ?? ""}`;
  /** The stored material of the report cells (native sunTempleMaterial, lighthouse, Caesareum, library, mausoleum). */
  const material = type === Type.mausoleum ? cells.mausoleum?.material ?? 0
    : type === Type.sunTemple ? cells.sunTemple?.material ?? 0
      : type === Type.lighthouse ? cells.lighthouse?.material ?? 0
        : type === Type.caesareum ? cells.caesareum?.material ?? 0
          : type === Type.library ? cells.library?.material ?? 0 : null;
  /** Native RemainingMainLoads. */
  const remainingMainLoads = () => {
    if (type === Type.pyramid) return p.mainRemaining;
    let value = material;
    if (type === Type.caesareum) {
      if (first === ResourceId.Granite && value > SCRIPTED_STOCK_LIMIT) return CAESAREUM_GRANITE_REMAINDER_LOADS;
    } else if (type === Type.library) {
      if (first === ResourceId.Copper) {
        if (material > LIBRARY_STOCK_LIMIT) return LIBRARY_COPPER_REMAINDER_LOADS;
        value = material - SCRIPTED_STOCK_LIMIT;
      } else if (material > LIBRARY_STOCK_LIMIT) value = material - LIBRARY_STOCK_FIRST_PART;
      else return material < SCRIPTED_STOCK_LIMIT ? 0 : LIBRARY_REMAINDER_SMALL_LOADS;
    } else if (material === null) return null;
    return Math.trunc(value / LOADS_PER_UNIT);
  };
  /** Native RemainingMainAmount for the first resource. */
  const remainingMainAmount = () => {
    if (type === Type.pyramid) return firstAmount(p.mainRemaining);
    let value = material;
    if (type === Type.caesareum) {
      if (first === ResourceId.Granite && value > SCRIPTED_STOCK_LIMIT) return CAESAREUM_GRANITE_REMAINDER;
    } else if (type === Type.library) {
      if (first === ResourceId.Copper) return material > LIBRARY_STOCK_LIMIT ? LIBRARY_STOCK_FIRST_PART : material - SCRIPTED_STOCK_LIMIT;
      if (material <= LIBRARY_STOCK_LIMIT) return material < SCRIPTED_STOCK_LIMIT ? 0 : LIBRARY_REMAINDER_SMALL;
      value = material - LIBRARY_STOCK_FIRST_PART;
    } else if (material === null) return null;
    return Math.trunc(value / PROGRESS_PER_UNIT);
  };
  /** Native MonumentTokenPercentComplete for the monuments these cells describe. */
  const percentComplete = () => {
    let value;
    if (type === Type.pyramid) value = p.percent;
    else if (type === Type.mausoleum) value = cells.mausoleum?.percent ?? 0;
    else if (type === Type.caesareum) value = cells.caesareum?.percent ?? 0;
    else if (type === Type.sunTemple) value = cells.sunTemple?.percent ?? 0;
    else if (type === Type.library) value = cells.library?.percent ?? 0;
    else if (type === Type.lighthouse) value = cells.lighthouse?.percent ?? 0;
    else if (type === Type.smallTomb || type === Type.mediumTomb || type === Type.largeTomb || type === Type.grandTomb) {
      value = cells.tombPercent ?? 0;
    }
    else if (type === Type.smallObelisk || type === Type.largeObelisk) {
      value = state.buildings?.[cells.buildingId]?.pyramidWorkPhase ?? 0; // the obelisk progress of the window building
    } else if (type === Type.sphinx) value = Math.trunc(((state.city?.sphinxStage ?? 0) * COMPLETE) / SPHINX_STAGES);
    else if (type === Type.abuSimbel) value = cells.abuSimbelPercent ?? 0;
    else return null;
    value = Math.min(Math.max(value, 0), COMPLETE);
    return `${value}%`;
  };
  /** Native MonumentTokenTotalMain for the monuments these cells describe. */
  const totalMain = () => {
    if (type === Type.pyramid) return amountText(first, firstAmount(p.mainTotal));
    if (type === Type.mausoleum) return amountText(first, Math.trunc((cells.mausoleum?.materialTotal ?? 0) / PROGRESS_PER_UNIT));
    if (type === Type.sunTemple) return amountText(first, Math.trunc((cells.sunTemple?.materialTotal ?? 0) / PROGRESS_PER_UNIT));
    return null;
  };
  const neededMain = remainingMainAmount();
  const loadsMain = remainingMainLoads();
  const values = [
    ["monument_name", monumentName(context, state, cells.buildingId)],
    ["percent_complete", percentComplete()],
    ["number_courses_complete", `${p.height}`],
    ["quantity_needed_current_course_main", amountText(first, firstAmount(p.frontierMain))],
    ["quantity_needed_current_course_secondary", amountText(second, secondBricksOnly(p.frontierCasing))],
    ["quantity_needed_remainder_main", neededMain === null ? null : amountText(first, neededMain)],
    ["quantity_needed_remainder_secondary",
      amountText(second, countedInLoads(second) ? p.casingRemaining * STORED_UNITS_PER_LOAD_COUNTED : p.casingRemaining * STORED_UNITS_COUNTED)],
    ["number_loads_current_course_main", loadsWord(p.frontierMain) === null ? null : `${p.frontierMain} ${loadsWord(p.frontierMain)}`],
    ["number_loads_current_course_secondary", loadsText(p.frontierCasing)],
    ["number_loads_remainder_main", loadsMain === null ? null : loadsText(loadsMain)],
    ["number_loads_remainder_secondary", loadsText(p.casingRemaining)],
    ["quantity_total_main", totalMain()],
    ["quantity_total_secondary", amountText(second, secondBricksOnly(p.casingTotal))],
  ];
  return new Map(values.map(([name, value]) => [name, value ?? ""]));
}

/**
 * Expands a monument text of group 178 (native MonumentExpandText with TokenExpand): each [name] token is replaced by its
 * value. Like the native expansion, an unknown or unterminated token stops it and the text written so far is kept.
 * @param {object} context game context with texts
 * @param {number} entry text entry of group 178
 * @param {Map<string, string>} values token values (monumentTokenValues)
 * @returns {string} the expanded text
 */
export function expandMonumentText(context, entry, values) {
  const template = context.texts.getUntrimmed(MONUMENT_TEXT_GROUP, entry) ?? "";
  let out = "";
  let position = 0;
  for (;;) {
    const open = template.indexOf("[", position);
    if (open === -1) return out + template.slice(position);
    out += template.slice(position, open);
    const close = template.indexOf("]", open + 1);
    if (close === -1) return out;
    const name = template.slice(open + 1, close);
    if (!values.has(name)) return out;
    out += values.get(name);
    position = close + 1;
  }
}
