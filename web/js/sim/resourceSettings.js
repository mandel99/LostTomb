/**
 * Actions of the resource settings window that the trade advisor opens on a resource row (native
 * ResourceSettingsToggleIndustry, ResourceSettingsImport, ResourceSettingsExport, ResourceSettingsAmount and
 * ResourceSettingsStockpile of game/ui/WindowStateActions.c). The import and export buttons refuse a resource the
 * empire cannot trade and name the warning to show (text group 5).
 * The player values are on `state.city`: tradeStatus, tradeAmountHundreds, resourcePermissions and resourceStockpiled.
 * The industry counts are `state.serviceTotals` (the industryTotal chunk).
 */
import { canExportResource, canImportResource, canTradeResource, TradeMode } from "./empireTrade.js";
import { raTradeValues } from "./empire.js";
import { updateExportKeep } from "./exportKeep.js";

/** Straw is counted with the industry of resource 1 (the native industry index). */
const STRAW = 9;
const STRAW_INDUSTRY = 1;
/** Text group of the trade warnings and their title and body entries. */
export const WARNING_GROUP = 5;
const Warning = Object.freeze({
  noImport: { title: 112, body: 113 },
  noExport: { title: 114, body: 115 },
  closedExport: { title: 116, body: 117 },
  closedImport: { title: 116, body: 118 },
});
/** Trade amount limits (TradeAmountLimit): resources 10..30 use the kind table, the others 15000. */
const LIMIT_FIRST = 10;
const LIMIT_KINDS = Object.freeze([0, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 0, 2, 1]);
const LIMITS = Object.freeze([10000, 30000, 15000]);
const DEFAULT_LIMIT = 15000;
/** Amounts are kept in hundreds. */
const HUNDRED = 100;

/**
 * Industry index of a resource: straw counts the industry of resource 1.
 * @param {number} resource resource code
 * @returns {number} the industry index
 */
export function industryIndex(resource) {
  return resource === STRAW ? STRAW_INDUSTRY : resource;
}

/**
 * Whether an import of the resource is possible at all, through any trading city (EmpireCanImportResourcePotentially).
 * @param {object} state city state with the empire data
 * @param {number} resource resource code
 * @returns {boolean} true when some city sells it
 */
export function canImportPotentially(state, resource) {
  return canTradeResource(state.empire, resource, true, false, raTradeValues(state));
}

/**
 * Whether an export of the resource is possible at all, through any trading city (EmpireCanExportResourcePotentially).
 * @param {object} state city state with the empire data
 * @param {number} resource resource code
 * @returns {boolean} true when some city buys it
 */
export function canExportPotentially(state, resource) {
  return canTradeResource(state.empire, resource, false, false, raTradeValues(state));
}

/**
 * Turns the industry of a resource on or off when the city has buildings of it (ResourceSettingsToggleIndustry).
 * @param {object} state city state
 * @param {number} resource resource code
 * @returns {void}
 */
export function toggleIndustry(state, resource) {
  const total = state.serviceTotals?.[industryIndex(resource)] ?? 0;
  if (total > 0) state.city.resourcePermissions[resource] = state.city.resourcePermissions[resource] === 0 ? 1 : 0;
}

/**
 * Sets the trade amount of a resource from the export keep table (TradeAmountFromKeep).
 * @param {object} state city state
 * @param {number} resource resource code
 * @returns {void}
 */
function amountFromKeep(state, resource) {
  const keep = updateExportKeep(state);
  state.city.tradeAmountHundreds[resource] = Math.trunc(keep[resource] / HUNDRED);
}

/**
 * Presses the import button (ResourceSettingsImport): import as needed becomes import with the amount of the export
 * keep table, import becomes none, and the other statuses become import as needed.
 * @param {object} state city state with the empire data
 * @param {number} resource resource code
 * @returns {{title: number, body: number} | null} the warning to show (group WARNING_GROUP), or null
 */
export function pressImport(state, resource) {
  if (!canImportPotentially(state, resource)) return Warning.noImport;
  if (!canImportResource(state, resource)) return Warning.closedImport;
  const status = state.city.tradeStatus;
  switch (status[resource]) {
    case TradeMode.import: status[resource] = TradeMode.none; break;
    case TradeMode.importAsNeeded: status[resource] = TradeMode.import; amountFromKeep(state, resource); break;
    case TradeMode.none: case TradeMode.export: case TradeMode.exportSurplus: status[resource] = TradeMode.importAsNeeded; break;
    default: break;
  }
  return null;
}

/**
 * Presses the export button (ResourceSettingsExport): surplus export becomes export with the amount of the export
 * keep table, export becomes none, and the other statuses clear the stockpile flag and become surplus export.
 * @param {object} state city state with the empire data
 * @param {number} resource resource code
 * @returns {{title: number, body: number} | null} the warning to show (group WARNING_GROUP), or null
 */
export function pressExport(state, resource) {
  if (!canExportPotentially(state, resource)) return Warning.noExport;
  if (!canExportResource(state, resource)) return Warning.closedExport;
  const status = state.city.tradeStatus;
  switch (status[resource]) {
    case TradeMode.export: status[resource] = TradeMode.none; break;
    case TradeMode.exportSurplus: status[resource] = TradeMode.export; amountFromKeep(state, resource); break;
    case TradeMode.none: case TradeMode.import: case TradeMode.importAsNeeded:
      state.city.resourceStockpiled[resource] = 0;
      status[resource] = TradeMode.exportSurplus;
      break;
    default: break;
  }
  return null;
}

/**
 * Keeps a trade amount between 0 and the limit of the resource (TradeAmountLimit).
 * @param {number} resource resource code
 * @param {number} amount amount in units
 * @returns {number} the clamped amount
 */
export function tradeAmountLimit(resource, amount) {
  if (amount < 0) return 0;
  const index = resource - LIMIT_FIRST;
  const limit = index >= 0 && index < LIMIT_KINDS.length ? LIMITS[LIMIT_KINDS[index]] : DEFAULT_LIMIT;
  return amount > limit ? limit : amount;
}

/**
 * Changes the trade amount by one hundred with an arrow (ResourceSettingsAmount): parameter 1 lowers it, 0 raises
 * it, and the result is kept within the limit.
 * @param {object} state city state
 * @param {number} resource resource code
 * @param {number} parameter the arrow's primary parameter
 * @returns {void}
 */
export function changeTradeAmount(state, resource, parameter) {
  const amounts = state.city.tradeAmountHundreds;
  if (parameter === 1) amounts[resource] -= 1;
  else if (parameter === 0) amounts[resource] += 1;
  amounts[resource] = Math.trunc(tradeAmountLimit(resource, amounts[resource] * HUNDRED) / HUNDRED);
}

/**
 * Flips the stockpile flag of a resource (ResourceSettingsStockpile); stockpiling ends an export.
 * @param {object} state city state
 * @param {number} resource resource code
 * @returns {void}
 */
export function toggleStockpile(state, resource) {
  const city = state.city;
  if (city.resourceStockpiled[resource] !== 0) {
    city.resourceStockpiled[resource] = 0;
    return;
  }
  city.resourceStockpiled[resource] = 1;
  if (city.tradeStatus[resource] === TradeMode.export || city.tradeStatus[resource] === TradeMode.exportSurplus) {
    city.tradeStatus[resource] = TradeMode.none;
  }
}
