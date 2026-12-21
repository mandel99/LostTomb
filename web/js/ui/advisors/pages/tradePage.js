/**
 * Trade (resources) advisor page (ResourceListDrawLive in ResourceListLive.c): the scrolled list of
 * resources with the stock in the granary, the trade status (import, export or the availability of trade)
 * and the amounts, plus the filter button at the foot. The price view and the scroll buttons are not drawn.
 */
import { innerPanel, border, sprite, text, centred, gameText } from "../advisorPage.js";
import { determineAvailable, supplyFromState } from "../../../sim/resourceSupply.js";
import { pressExportButton, pressImportButton, setTradeStatus } from "../../../sim/empireTrade.js";

/** Text groups: the trade page texts and the resource names. */
const TEXTS = 54;
const RESOURCE_TEXTS = 23;
/** Image tag of the resource icons and their offset base. */
const ImageTag = Object.freeze({ Resources: 713 });
/** Trade status values of a resource (commerce TradeStatus): none, import and export. */
export const TradeStatus = Object.freeze({ None: 0, Import: 1, Export: 2 });
/** Resources drawn at once, the row step and the first row's top. */
const VISIBLE_ROWS = 15;
const ROW_STEP = 22;
const FIRST_ROW_TOP = 61;
/** Resources with a unit-based stock (their stored amounts are in hundredths) and the special goods. */
const UNIT_RESOURCES = Object.freeze([10, 28, 36]);
const SPECIAL_RESOURCES = Object.freeze([24, 25, 26, 30, 35]);
/** Text entries of the page (TEXTS group); the price view and the scroll buttons are not drawn. */
const Entry = Object.freeze({
  Title: 0, Import: 5, Export: 6, Stockpiled: 3, Filter: 2, FilterPrices: 46, LeftButton: 30,
  AvailableBoth: 33, AvailableImport: 31, AvailableExport: 32,
  PotentialBoth: 36, PotentialImport: 34, PotentialExport: 35,
});
/** Layout in pixels (window origin at 0, 0). */
const LIST_PANEL_LEFT = 16;
const LIST_PANEL_TOP = 52;
const LIST_PANEL_WIDTH = 36;
const LIST_PANEL_HEIGHT = 21;
const ICON_LEFT = 22;
const NAME_LEFT = 44;
const STOCK_LEFT = 140;
const STOCK_WIDTH = 100;
const STOCKPILED_LEFT = 232;
const STATUS_LEFT = 324;
const PRICE_BUY_LEFT = 175;
const PRICE_SELL_LEFT = 275;
const FOOTER_TOP = 402;
const FILTER_BUTTON_LEFT = 98;
const FILTER_BUTTON_WIDTH = 200;
const FILTER_BUTTON_HEIGHT = 24;
const FILTER_BUTTON_TOP = 396;
const FILTER_BUTTON_RIGHT_LEFT = 398;
const TITLE_LEFT = 60;

/**
 * Whether a resource stock or amount is stored in hundredths of a unit (the native Unit test).
 * @param {number} resource resource code
 * @returns {boolean} true for unit-based resources
 */
export function isUnitResource(resource) {
  return SPECIAL_RESOURCES.includes(resource) || UNIT_RESOURCES.includes(resource);
}

/**
 * Stock to show for a resource: stored hundredths are divided by 100 for unit-based resources.
 * @param {number} resource resource code
 * @param {number} stored stored stock
 * @returns {number} the stock as shown
 */
export function stockValue(resource, stored) {
  return isUnitResource(resource) ? Math.trunc(stored / 100) : stored;
}

/**
 * Availability entry of a resource with no trade status: the import and export options, or the
 * potential ones (EmpireCanImport/ExportResource and their potential forms in the native list).
 * @param {{canImport: boolean, canExport: boolean, potentialImport: boolean, potentialExport: boolean}} flags
 * @returns {{entry: number, potential: boolean}|null} the text entry and whether the potential font is used
 */
export function availabilityEntry({ canImport, canExport, potentialImport, potentialExport }) {
  if (canImport && canExport) return { entry: Entry.AvailableBoth, potential: false };
  if (canImport) return { entry: Entry.AvailableImport, potential: false };
  if (canExport) return { entry: Entry.AvailableExport, potential: false };
  if (potentialImport && potentialExport) return { entry: Entry.PotentialBoth, potential: true };
  if (potentialImport) return { entry: Entry.PotentialImport, potential: true };
  if (potentialExport) return { entry: Entry.PotentialExport, potential: true };
  return null;
}

/**
 * First resource row shown for a scroll position: the scroll keeps a full page when there are enough
 * resources, and never goes below the first resource (ResourceListDrawLive).
 * @param {number} scroll stored scroll position (1-based)
 * @param {number} count number of resources in the list
 * @returns {number} the 1-based position of the first row
 */
export function firstVisibleRow(scroll, count) {
  let start = scroll;
  if (count - start + 1 < VISIBLE_ROWS) start = count - (VISIBLE_ROWS - 1);
  return Math.max(1, start);
}

/**
 * Rebuilds the resource list of the trade page as UiResourceAvailabilityPanel does on every draw
 * (CityResourceDetermineAvailable): the goods the empire can produce, import or receive by events, and the ones
 * already known, are listed in resource order and marked known.
 * @param {{city?: object}} state city state; `resourceIds` is set on it
 * @returns {number[]} the listed resource codes
 */
function listResources(state) {
  state.city ??= {};
  state.city.resourceKnown ??= [];
  state.city.foodKnown ??= [];
  state.resourceIds = determineAvailable(supplyFromState(state), state.city).resources;
  return state.resourceIds;
}

/**
 * Draws the trade page. `data.state.city` holds the player's stock, trade status and amounts;
 * `data.state.resourceIds` lists the resources in the list order.
 * @param {object} context render context with the texts and image lookups
 * @param {{state: object, info: object, parsed: object}} data advisor data
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
export async function tradePage(context, data) {
  const city = data.state?.city ?? {};
  const ids = data.state ? listResources(data.state) : [];
  const t = (entry) => gameText(context, TEXTS, entry);
  const goods = (resource) => gameText(context, RESOURCE_TEXTS, resource);
  const filterOn = (city.resourceListFilter ?? 0) !== 0;
  const nodes = [
    text(TITLE_LEFT, 12, t(Entry.Title), "Title"),
    innerPanel(LIST_PANEL_LEFT, LIST_PANEL_TOP, LIST_PANEL_WIDTH, LIST_PANEL_HEIGHT),
  ];
  const start = firstVisibleRow(city.resourceScroll ?? 1, ids.length);
  for (let row = 0; row < VISIBLE_ROWS && start - 1 + row < ids.length; row += 1) {
    const resource = ids[start - 1 + row];
    const top = FIRST_ROW_TOP + row * ROW_STEP;
    const stored = city.resourcesStored?.[resource] ?? 0;
    nodes.push(
      sprite(context, ImageTag.Resources, resource, ICON_LEFT, top - 4),
      text(NAME_LEFT, top, goods(resource), city.resourcePermissions?.[resource] === 1 ? "Red" : "White"),
      centred(STOCK_LEFT, top, STOCK_WIDTH, String(stockValue(resource, stored)), "White"),
    );
    if (city.resourceStockpiled?.[resource]) nodes.push(text(STOCKPILED_LEFT, top, t(Entry.Stockpiled)));
    if (filterOn) {
      nodes.push(
        centred(PRICE_BUY_LEFT, top, STOCK_WIDTH, String(city.prices?.[resource]?.first ?? 0), "White"),
        centred(PRICE_SELL_LEFT, top, STOCK_WIDTH, String(city.prices?.[resource]?.second ?? 0), "White"),
      );
      continue;
    }
    const mode = city.tradeStatus?.[resource] ?? TradeStatus.None;
    if (mode === TradeStatus.None) {
      const availability = availabilityEntry({
        canImport: city.canImport?.[resource] ?? false,
        canExport: city.canExport?.[resource] ?? false,
        potentialImport: city.potentialImport?.[resource] ?? false,
        potentialExport: city.potentialExport?.[resource] ?? false,
      });
      if (availability) nodes.push(text(STATUS_LEFT, top, t(availability.entry), availability.potential ? "Green" : "Black"));
    } else {
      const amount = stockValue(resource, (city.tradeAmountHundreds?.[resource] ?? 0) * 100);
      nodes.push(text(STATUS_LEFT, top, [t(mode === TradeStatus.Import ? Entry.Import : Entry.Export), " ", amount], "White"));
    }
  }
  nodes.push(
    border(FILTER_BUTTON_LEFT, FILTER_BUTTON_TOP, FILTER_BUTTON_WIDTH, FILTER_BUTTON_HEIGHT, false),
    centred(FILTER_BUTTON_LEFT, FOOTER_TOP, FILTER_BUTTON_WIDTH, t(Entry.LeftButton), "Black"),
    border(FILTER_BUTTON_RIGHT_LEFT, FILTER_BUTTON_TOP, FILTER_BUTTON_WIDTH, FILTER_BUTTON_HEIGHT, false),
    centred(FILTER_BUTTON_RIGHT_LEFT, FOOTER_TOP, FILTER_BUTTON_WIDTH, t(filterOn ? Entry.FilterPrices : Entry.Filter), "Black"),
  );
  return nodes;
}

/**
 * Resource shown in a visible row of the trade list, using the scroll position of the city.
 * @param {{city: {resourceScroll?: number}, resourceIds?: number[]}} state city state with the list order
 * @param {number} row visible row, 0 for the first
 * @returns {number} the resource code, or 0 when the row is empty
 */
export function resourceForRow(state, row) {
  const ids = state.resourceIds ?? [];
  const start = firstVisibleRow(state.city?.resourceScroll ?? 1, ids.length);
  return ids[start - 1 + row] ?? 0;
}

/**
 * Trade advisor command: sets the trade status of the resource in a visible row (empireTrade.js setTradeStatus).
 * @param {{city: object, empire?: object, resourceIds?: number[]}} state city state with the list order and empire
 * @param {number} row visible row, 0 for the first
 * @param {number} mode a TradeMode value
 * @returns {number} the resulting status, or -1 when the row is empty or the mode is refused
 */
export function setRowTradeStatus(state, row, mode) {
  const resource = resourceForRow(state, row);
  return resource ? setTradeStatus(state, resource, mode) : -1;
}

/**
 * Trade advisor command: flips the filter that shows the buy and sell prices in place of the trade status.
 * @param {{city: {resourceListFilter?: number}}} state city state
 * @returns {number} the filter after the flip (0 or 1)
 */
export function toggleTradeFilter(state) {
  state.city.resourceListFilter = (state.city.resourceListFilter ?? 0) !== 0 ? 0 : 1;
  return state.city.resourceListFilter;
}

/**
 * Trade advisor command: scrolls the resource list by rows. The first row stays between 1 and the number of
 * resources less the visible rows, plus one (a list that fits shows row 1).
 * @param {{city: {resourceScroll?: number}, resourceIds?: number[]}} state city state with the list order
 * @param {number} delta rows to scroll (negative scrolls up)
 * @returns {number} the new first row
 */
export function scrollTradeList(state, delta) {
  const last = Math.max(1, (state.resourceIds ?? []).length - VISIBLE_ROWS + 1);
  state.city.resourceScroll = Math.min(last, Math.max(1, (state.city.resourceScroll ?? 1) + delta));
  return state.city.resourceScroll;
}

/**
 * Import and export buttons of the resource settings window (native trade rows of WindowsAdvisors.c): the rectangles
 * in window pixels, left, top, right and bottom. A press on a button goes to the same gates as the native
 * ResourceSettingsImport and ResourceSettingsExport (pressTradeSettingsButton).
 */
export const TRADE_SETTINGS_BUTTONS = Object.freeze({
  import: Object.freeze({ left: 26, top: 212, right: 317, bottom: 242 }),
  export: Object.freeze({ left: 321, top: 212, right: 612, bottom: 242 }),
});

/**
 * Button of the resource settings window under a point.
 * @param {number} x window x of the point
 * @param {number} y window y of the point
 * @returns {"import"|"export"|null} the button name, or null when no trade button is there
 */
export function tradeSettingsButtonAt(x, y) {
  for (const [name, rect] of Object.entries(TRADE_SETTINGS_BUTTONS)) {
    if (x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom) return name;
  }
  return null;
}

/**
 * Presses an import or export button for a resource (the native ResourceSettingsImport and ResourceSettingsExport):
 * the status moves to the next mode when the trade gates allow it.
 * @param {{city: {tradeStatus: number[]}, empire?: object}} state city state with the empire data
 * @param {number} resource resource code
 * @param {"import"|"export"} button the pressed button
 * @returns {number} the resulting trade status, or -1 when the press is refused
 */
export function pressTradeSettingsButton(state, resource, button) {
  if (button === "import") return pressImportButton(state, resource);
  if (button === "export") return pressExportButton(state, resource);
  return -1;
}
