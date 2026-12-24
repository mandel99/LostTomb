/**
 * Empire trade rules: whether the empire can import or export a resource through an open trading city, the guard
 * that clears a trade status the empire can no longer serve, the per-route traded counts, and the trade status
 * setter used by the trade advisor. The empire data is `state.empire` (readEmpire in js/sim/empire.js):
 * {objects, routes, limits, traded}. A city sells a resource when its object lists it in `sold`, and buys it when
 * it lists it in `bought` (the native EmpireObjectCitySellsResource and BuysResource).
 * Original owners: game/commerce/EmpireQueries.c (EmpireCanTradeResource, EmpireCanImportResource,
 * EmpireCanExportResource), game/commerce/TradeModeLive.c (TradeDisableUnavailableMode), game/commerce/TradeIds.h
 * (TradeStatus) and game/walker/TraderLive.c (CountTraded).
 */
import { EmpireCityType, EmpireObjectKind, RESOURCE_COUNT, cityBuys, citySells, hasTradeLimit, isTradingCity, raTradeValues, shipTradeCity } from "./empire.js";
import { ResourceId } from "./buildMenu.js";

/** Trade status of a resource in the player record (game/commerce/TradeIds.h TradeStatus). */
export const TradeMode = Object.freeze({
  none: 0, import: 1, export: 2, importAsNeeded: 3, exportSurplus: 4,
});

/** Trade status values the advisor may set (all TradeMode values). */
const MODE_VALUES = Object.freeze(Object.values(TradeMode));

/**
 * Whether the empire has an open trading city for a resource (EmpireCanTradeResource): the city trades, is open
 * when required, lists the resource (sold for an import, bought for an export) and has a trade limit for it.
 * @param {{objects?: Array<object>, limits?: number[][]}} empire empire data
 * @param {number} resource resource code
 * @param {boolean} importing true to look for a city that sells the resource, false for one that buys it
 * @param {boolean} requireOpen true when the city must be open
 * @param {{bonus: number, penalty: number, minorPenalty: number}} ra RA trade values
 * @returns {boolean} true when a city can trade the resource
 */
export function canTradeResource(empire, resource, importing, requireOpen, ra) {
  const limits = empire?.limits ?? [];
  for (const city of empire?.objects ?? []) {
    if (city.kind !== EmpireObjectKind.City || !isTradingCity(city.cityType)) continue;
    if (requireOpen && !city.isOpen) continue;
    const listed = importing ? citySells(empire, city, resource) : cityBuys(empire, city, resource);
    if (listed && hasTradeLimit(city, limits, resource, ra)) return true;
  }
  return false;
}

/**
 * Whether the player can import a resource: an open city sells it (EmpireCanImportResource).
 * @param {{city?: object, empire?: object}} state city state with the empire data
 * @param {number} resource resource code
 * @returns {boolean} true when importable
 */
export function canImportResource(state, resource) {
  return canTradeResource(state.empire, resource, true, true, raTradeValues(state));
}

/**
 * Whether the player can export a resource: an open city buys it (EmpireCanExportResource).
 * @param {{city?: object, empire?: object}} state city state with the empire data
 * @param {number} resource resource code
 * @returns {boolean} true when exportable
 */
export function canExportResource(state, resource) {
  return canTradeResource(state.empire, resource, false, true, raTradeValues(state));
}

/**
 * Clears the trade status of a resource when the empire can no longer serve it (TradeDisableUnavailableMode):
 * an import needs an importable resource, an export needs an exportable one.
 * @param {{city: {tradeStatus: number[]}, empire?: object}} state city state with the empire data
 * @param {number} resource resource code
 * @returns {boolean} true when the status was cleared
 */
export function clearUnavailableTradeStatus(state, resource) {
  const statuses = state.city.tradeStatus;
  const mode = statuses[resource];
  if ((mode === TradeMode.import || mode === TradeMode.importAsNeeded) && !canImportResource(state, resource)) {
    statuses[resource] = TradeMode.none;
    return true;
  }
  if ((mode === TradeMode.export || mode === TradeMode.exportSurplus) && !canExportResource(state, resource)) {
    statuses[resource] = TradeMode.none;
    return true;
  }
  return false;
}

/**
 * Sets the trade status of a resource from the trade advisor, then clears it when the empire cannot serve it.
 * Values outside TradeMode or resources outside the table are refused.
 * @param {{city: {tradeStatus: number[]}, empire?: object}} state city state with the empire data
 * @param {number} resource resource code
 * @param {number} mode a TradeMode value
 * @returns {number} the resulting trade status, or -1 when the request was refused
 */
export function setTradeStatus(state, resource, mode) {
  if (!MODE_VALUES.includes(mode) || resource <= 0 || resource >= RESOURCE_COUNT) return -1;
  state.city.tradeStatus[resource] = mode;
  clearUnavailableTradeStatus(state, resource);
  return state.city.tradeStatus[resource];
}

/**
 * Next trade status of the import button (native ResourceSettingsImport): import as needed becomes import, import
 * becomes none, and none, export or surplus export becomes import as needed.
 * @param {number} mode current TradeMode value
 * @returns {number} the next TradeMode value
 */
export function nextImportMode(mode) {
  switch (mode) {
    case TradeMode.importAsNeeded: return TradeMode.import;
    case TradeMode.import: return TradeMode.none;
    case TradeMode.none: case TradeMode.export: case TradeMode.exportSurplus: return TradeMode.importAsNeeded;
    default: return mode;
  }
}

/**
 * Next trade status of the export button (native ResourceSettingsExport): surplus export becomes export, export
 * becomes none, and none, import or import as needed becomes surplus export.
 * @param {number} mode current TradeMode value
 * @returns {number} the next TradeMode value
 */
export function nextExportMode(mode) {
  switch (mode) {
    case TradeMode.exportSurplus: return TradeMode.export;
    case TradeMode.export: return TradeMode.none;
    case TradeMode.none: case TradeMode.import: case TradeMode.importAsNeeded: return TradeMode.exportSurplus;
    default: return mode;
  }
}

/**
 * Presses the import button of a resource: the native gates (a potential import, then an open city that sells it)
 * refuse the press, otherwise the status moves to nextImportMode.
 * @param {{city: {tradeStatus: number[]}, empire?: object}} state city state with the empire data
 * @param {number} resource resource code
 * @returns {number} the resulting trade status, or -1 when the press is refused
 */
export function pressImportButton(state, resource) {
  if (!canTradeResource(state.empire, resource, true, false, raTradeValues(state))) return -1;
  if (!canImportResource(state, resource)) return -1;
  return setTradeStatus(state, resource, nextImportMode(state.city.tradeStatus[resource]));
}

/**
 * Presses the export button of a resource: the native gates (a potential export, then an open city that buys it)
 * refuse the press, otherwise the status moves to nextExportMode.
 * @param {{city: {tradeStatus: number[]}, empire?: object}} state city state with the empire data
 * @param {number} resource resource code
 * @returns {number} the resulting trade status, or -1 when the press is refused
 */
export function pressExportButton(state, resource) {
  if (!canTradeResource(state.empire, resource, false, false, raTradeValues(state))) return -1;
  if (!canExportResource(state, resource)) return -1;
  return setTradeStatus(state, resource, nextExportMode(state.city.tradeStatus[resource]));
}

/**
 * Counts one trade in the per-route traded table (CountTraded): the route of the trading city gets one more of the
 * resource. Nothing changes when the city or the table is missing.
 * @param {{empire?: {objects?: Array<object>, traded?: number[][]}}} state city state with the empire data
 * @param {number} cityId empire city id of the trading city (0 for none)
 * @param {number} resource resource code
 * @returns {void}
 */
export function countTraded(state, cityId, resource) {
  const empire = state.empire;
  const route = shipTradeCity(empire, cityId)?.routeId;
  if (route === undefined || !empire.traded || resource <= 0 || resource >= RESOURCE_COUNT) return;
  empire.traded[route] ??= new Array(RESOURCE_COUNT).fill(0);
  empire.traded[route][resource] += 1;
}

/**
 * Whether a trading city sells a resource (native EmpireTradeCitySellsResource): one of the three trade city types
 * lists it in `sold`, open or not.
 * @param {Array<{kind: number, cityType: number, sold: number[]}>} objects empire objects in use
 * @param {number} resource resource code
 * @returns {boolean} true when a trade city sells it
 */
export function tradeCitySellsResource(objects, resource) {
  return objects.some((city) => city.kind === EmpireObjectKind.City && isTradingCity(city.cityType)
    && city.sold.includes(resource));
}

/** Goods of our cities that are made from a raw material, mapped to that material (native EmpireOurCityCanGetResource). */
const OUR_CITY_RAW_MATERIAL = new Map([
  [ResourceId.Beer, ResourceId.Barley],
  [ResourceId.Linen, ResourceId.Flax],
  [ResourceId.Paint, ResourceId.Henna],
  [ResourceId.LuxuryGoods, ResourceId.Gems],
  [ResourceId.Pottery, ResourceId.Clay],
  [ResourceId.Weapons, ResourceId.Copper],
  [ResourceId.Chariots, ResourceId.Wood],
  [ResourceId.Papyrus, ResourceId.Reeds],
]);

/**
 * Whether one of our cities can get a resource (native EmpireOurCityCanGetResource). For each city of ours, a
 * made good is first replaced by its raw material; the trade cities are checked for that material, then our city
 * itself. The replacement is kept for the cities after it, as natively, so a later city sees the raw material.
 * @param {Array<{kind: number, cityType: number, sold: number[]}>} objects empire objects in use
 * @param {number} resource resource code asked for
 * @returns {boolean} true when one of our cities can get it
 */
export function ourCityCanGetResource(objects, resource) {
  let resourceKind = resource;
  for (const city of objects) {
    if (city.kind !== EmpireObjectKind.City || city.cityType !== EmpireCityType.Ours) continue;
    const raw = OUR_CITY_RAW_MATERIAL.get(resourceKind);
    const remapped = raw !== undefined;
    if (remapped) resourceKind = raw;
    if (remapped && tradeCitySellsResource(objects, resourceKind)) return true;
    if (city.sold.includes(resourceKind)) return true;
  }
  return false;
}
