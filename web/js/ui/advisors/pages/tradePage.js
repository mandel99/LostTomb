/**
 * Trade (resources) advisor page: the background (UiResourceAvailabilityPanel of WindowExtensionsLive.c) and the
 * resource list (ResourceListDrawLive of ResourceListLive.c) with the stock, the trade status or the prices, the
 * scroll arrows and scrollbar (UiPlayerListScrollDraw and UiPlayerListScrollClick of ListScrollLive.c), the row
 * buttons that open the resource settings window, and the price filter and empire map buttons at the foot.
 */
import { el, hold, place } from "../../dom.js";
import { panel, innerPanel, border, sprite, text, centred, centredNumber, gameText, runText, penLine } from "../advisorPage.js";
import { determineAvailable, supplyFromState } from "../../../sim/resourceSupply.js";
import { canExportResource, canImportResource, clearUnavailableTradeStatus, TradeMode } from "../../../sim/empireTrade.js";
import { canExportPotentially, canImportPotentially } from "../../../sim/resourceSettings.js";
import { countLuxuryKinds, LUXURY_KIND_COUNT } from "../../../sim/luxuryKinds.js";
import { adjustByPercentage, scaleValueToPercent } from "../../../sim/percentage.js";
import { locateRuntimeImage } from "../../../core/startup.js";
import { holdable } from "../../holdRepeat.js";

/** Text groups: the trade page texts, the resource names and the amount words. */
const TEXTS = 54;
const RESOURCE_TEXTS = 23;
const AMOUNT_TEXTS = 8;
/** Amount word of the special goods (InfoTextDrawAmount group 8 entry 56; the plural is the next entry). */
const SPECIAL_AMOUNT_WORD = 56;
/** Image tags: the resource icons, the advisor portraits (the trade portrait is entry 4) and the scrollbar thumb. */
const ImageTag = Object.freeze({ Resources: 713, Portraits: 397, PanelButtons: 284 });
const PORTRAIT = 4;
const THUMB = 39;
/** Trade status values of a resource (commerce TradeStatus): none, import and export. */
export const TradeStatus = Object.freeze({ None: 0, Import: 1, Export: 2 });
/** Font names of the native advisor fonts: FontNormal, FontHeading, FontHighlight, FontAlternate and FontTitle. */
const Font = Object.freeze({ Normal: "Black", Heading: "White", Highlight: "Red", Alternate: "Green", Title: "Title" });
/** Resources drawn at once, the row step and the first row's text y. */
const VISIBLE_ROWS = 15;
const ROW_STEP = 22;
const FIRST_ROW_TOP = 61;
/** The luxury goods (their import row names the luxury kinds). */
const LUXURY_GOODS = 19;
/** Resources with a unit-based stock (their stored amounts are in hundredths) and the special goods. */
const UNIT_RESOURCES = Object.freeze([10, 28, 36]);
const SPECIAL_RESOURCES = Object.freeze([24, 25, 26, 30, 35]);
/** Text entries of the page (TEXTS group). */
const Entry = Object.freeze({
  Title: 0, Header: 1, PriceBuy: 22, PriceSell: 23, Import: 5, Export: 6, Stockpiled: 3, Filter: 2, FilterPrices: 46,
  EmpireMap: 30, AvailableBoth: 33, AvailableImport: 31, AvailableExport: 32, PotentialBoth: 36, PotentialImport: 34,
  PotentialExport: 35, ImportAsNeeded: 37, ExportSurplus: 38, SeveralKinds: 45, UnitSpecial: 49, UnitWood: 47,
  UnitWeapons: 48, UnitLoads: 50,
});
/** First luxury kind name in the resource names group. */
const LUXURY_KIND_NAMES = 39;
/** Resources with their own unit word in the price view (wood 10 and weapons 28). */
const WOOD = 10;
const WEAPONS = 28;
/** Background (UiResourceAvailabilityPanel): the 40 x 27 panel, the portrait, the title and the column headers. */
const BACKGROUND = Object.freeze({ width: 40, height: 27, portraitX: 10, portraitY: 10, titleX: 60, titleY: 12,
  headerX: 100, headerY: 38, buyX: 175, sellX: 275 });
/** Layout of the list in pixels (window origin at 0, 0). */
const LIST = Object.freeze({ x: 16, y: 52, width: 36, height: 21, iconX: 22, iconDrop: 4, focusX: 20, focusDrop: 7,
  focusWidth: 570, focusHeight: 24, nameX: 44, stockX: 140, numberWidth: 100, stockpiledX: 232, statusX: 324,
  buyX: 175, sellX: 275, unitX: 425 });
/** Row buttons (resourceRows 3..17): (26, 56 + 22 row) to (506, 76 + 22 row). */
const ROW_BUTTON = Object.freeze({ x: 26, y: 56, width: 480, height: 20 });
/** Scroll arrows (square buttons, runtime images 16 up and 18 down), the track panel and the thumb. */
const SCROLL = Object.freeze({ upX: 597, upY: 52, downX: 597, downY: 364, size: 24, upImage: 16, downImage: 18,
  trackX: 593, trackY: 76, trackWidth: 2, trackHeight: 18, thumbX: 597, thumbY: 78, travel: 256,
  clickLeft: 592, clickRight: 620, clickTop: 78, clickBottom: 366 });
/** Foot buttons: the filter border and text at the right, the empire map border and text at the left. */
const FOOT = Object.freeze({ borderY: 396, borderWidth: 200, borderHeight: 24, textY: 402, filterBorderX: 398,
  filterTextX: 400, mapBorderX: 98, mapTextX: 100 });
/** Foot button areas (resourceRows 0 and 1): the filter (400, 398)-(600, 421) and the empire map (150, 398)-(350, 421). */
const FILTER_BUTTON = Object.freeze({ x: 400, y: 398, width: 200, height: 23 });
const MAP_BUTTON = Object.freeze({ x: 150, y: 398, width: 200, height: 23 });

/**
 * Whether a resource stock or amount is stored in hundredths of a unit (the native Unit test).
 * @param {number} resource resource code
 * @returns {boolean} true for unit-based resources
 */
export function isUnitResource(resource) {
  return SPECIAL_RESOURCES.includes(resource) || UNIT_RESOURCES.includes(resource);
}

/**
 * Whether a resource is one of the special goods counted with their own amount word (the native Special test).
 * @param {number} resource resource code
 * @returns {boolean} true for the special goods
 */
export function isSpecialResource(resource) {
  return SPECIAL_RESOURCES.includes(resource);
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
 * @returns {{entry: number, potential: boolean}|null} the text entry and whether the alternate font is used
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
 * URL of a runtime image (the square button arrows).
 * @param {object} context render context with the runtime images
 * @param {number} id runtime image id
 * @returns {Promise<string>} the picture URL, or "" when it is missing
 */
async function runtimePicture(context, id) {
  const location = locateRuntimeImage(context.runtimeImages, id);
  return location ? ((await context.sprites.imageUrl(location.library, location.imageIndex)) ?? "") : "";
}

/**
 * Background of the page (UiResourceAvailabilityPanel): the panel, the trade portrait, the title and the column
 * header, or the buy and sell headers while the price filter is on.
 * @param {object} context render context
 * @param {boolean} filterOn whether the price view is shown
 * @returns {Promise<HTMLElement[]>} the nodes
 */
async function background(context, filterOn) {
  const B = BACKGROUND;
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, B.width, B.height),
    await sprite(context, ImageTag.Portraits, PORTRAIT, B.portraitX, B.portraitY),
    text(B.titleX, B.titleY, t(Entry.Title), Font.Title),
  ];
  if (!filterOn) nodes.push(text(B.headerX, B.headerY, t(Entry.Header), Font.Normal));
  else nodes.push(text(B.buyX, B.headerY, t(Entry.PriceBuy), Font.Normal), text(B.sellX, B.headerY, t(Entry.PriceSell), Font.Normal));
  return nodes;
}

/**
 * Status runs of the luxury goods row (the native Luxury): the import or import-as-needed text, the import amount,
 * then the one luxury kind that is offered, or the "several kinds" text.
 * @param {object} context render context
 * @param {object} state city state with the empire data
 * @param {number} mode the trade status of the luxury goods
 * @returns {Array<object>} penLine runs
 */
function luxuryRuns(context, state, mode) {
  const city = state.city;
  const { counts, total } = countLuxuryKinds(state);
  const runs = [{ text: runText(context, TEXTS, mode === TradeMode.import ? Entry.Import : Entry.ImportAsNeeded) }];
  if (mode === TradeMode.import) runs.push({ number: (city.tradeAmountHundreds?.[LUXURY_GOODS] ?? 0) * 100 });
  if (total === 1) {
    const kind = counts.findIndex((count) => count !== 0);
    if (kind >= 0 && kind < LUXURY_KIND_COUNT) runs.push({ text: runText(context, RESOURCE_TEXTS, LUXURY_KIND_NAMES + kind) });
  } else if (total !== 0) {
    runs.push({ text: runText(context, TEXTS, Entry.SeveralKinds) });
  }
  return runs;
}

/**
 * Stock and trade status of one row (the native TradeRow): the centred stock, the stockpiled note, then the
 * availability, the import or export amount, the import-as-needed text or the surplus export text.
 * @param {object} context render context
 * @param {object} state city state with the empire data
 * @param {number} resource resource code
 * @param {number} top text y of the row
 * @returns {Promise<HTMLElement[]>} the nodes
 */
async function tradeRow(context, state, resource, top) {
  const city = state.city;
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [centredNumber(LIST.stockX, top, LIST.numberWidth, stockValue(resource, city.resourcesStored?.[resource] ?? 0), Font.Heading)];
  if ((city.resourceStockpiled?.[resource] ?? 0) !== 0) nodes.push(text(LIST.stockpiledX, top, t(Entry.Stockpiled), Font.Heading));
  const mode = city.tradeStatus?.[resource] ?? TradeMode.none;
  if (mode === TradeMode.none) {
    const availability = availabilityEntry({
      canImport: canImportResource(state, resource),
      canExport: canExportResource(state, resource),
      potentialImport: canImportPotentially(state, resource),
      potentialExport: canExportPotentially(state, resource),
    });
    if (availability) nodes.push(text(LIST.statusX, top, t(availability.entry), availability.potential ? Font.Alternate : Font.Heading));
  } else if (mode === TradeMode.import || mode === TradeMode.export) {
    if (mode === TradeMode.import && resource === LUXURY_GOODS) {
      nodes.push(...await penLine(context, LIST.statusX, top, luxuryRuns(context, state, mode), Font.Heading));
    } else {
      const value = stockValue(resource, (city.tradeAmountHundreds?.[resource] ?? 0) * 100);
      const amount = mode === TradeMode.import && isSpecialResource(resource)
        ? { amount: { value, word: (plural) => runText(context, AMOUNT_TEXTS, SPECIAL_AMOUNT_WORD + (plural ? 1 : 0)) } }
        : { number: value };
      nodes.push(...await penLine(context, LIST.statusX, top, [{ text: runText(context, TEXTS, mode === TradeMode.import ? Entry.Import : Entry.Export) }, amount], Font.Heading));
    }
  } else if (mode === TradeMode.importAsNeeded) {
    if (resource === LUXURY_GOODS) nodes.push(...await penLine(context, LIST.statusX, top, luxuryRuns(context, state, mode), Font.Heading));
    else nodes.push(text(LIST.statusX, top, t(Entry.ImportAsNeeded), Font.Heading));
  } else {
    nodes.push(text(LIST.statusX, top, t(Entry.ExportSurplus), Font.Heading));
  }
  return nodes;
}

/**
 * Prices of one row in the price view: the buy and sell prices (the resourcePrices chunk) and the unit word.
 * @param {object} context render context
 * @param {object} state city state with the event trade prices
 * @param {number} resource resource code
 * @param {number} top text y of the row
 * @returns {HTMLElement[]} the nodes
 */
function priceRow(context, state, resource, top) {
  const prices = state.trade?.prices ?? [];
  const unit = isSpecialResource(resource) ? Entry.UnitSpecial : resource === WOOD ? Entry.UnitWood
    : resource === WEAPONS ? Entry.UnitWeapons : Entry.UnitLoads;
  return [
    centredNumber(LIST.buyX, top, LIST.numberWidth, prices[resource * 2] ?? 0, Font.Heading),
    centredNumber(LIST.sellX, top, LIST.numberWidth, prices[resource * 2 + 1] ?? 0, Font.Heading),
    text(LIST.unitX, top, gameText(context, TEXTS, unit), Font.Heading),
  ];
}

/**
 * Highlights a border while the pointer is over a button area (the native generic button focus).
 * @param {HTMLElement} area the button area
 * @param {HTMLElement} frame the border
 * @param {boolean} hidden whether the border is drawn only while focused
 * @returns {void}
 */
function focusOnHover(area, frame, hidden) {
  if (hidden) frame.style.visibility = "hidden";
  area.addEventListener("pointerenter", () => { frame.classList.add("focused"); if (hidden) frame.style.visibility = "visible"; });
  area.addEventListener("pointerleave", () => { frame.classList.remove("focused"); if (hidden) frame.style.visibility = "hidden"; });
}

/**
 * Scroll arrows, track and thumb of the list (shown from 15 resources on). The thumb follows the first row
 * (UiPlayerListScrollDraw) and a press or drag on the track sets it (UiPlayerListScrollClick).
 * @param {object} context render context
 * @param {object} data advisor data with the trade actions
 * @param {number} count number of listed resources
 * @param {number} scroll the first row
 * @returns {Promise<HTMLElement[]>} the nodes
 */
async function scrollNodes(context, data, count, scroll) {
  const S = SCROLL;
  const arrow = async (image, x, y, direction, label) => {
    const picture = el("img", { alt: "", src: await runtimePicture(context, image) });
    const node = el("button", { type: "button", class: "image-button", "aria-label": label,
      onclick: () => data.tradeActions?.scroll(direction) }, picture);
    return place(holdable(node), x, y, S.size, S.size);
  };
  const nodes = [
    await arrow(S.upImage, S.upX, S.upY, 0, "Scroll up"),
    await arrow(S.downImage, S.downX, S.downY, 1, "Scroll down"),
    innerPanel(S.trackX, S.trackY, S.trackWidth, S.trackHeight),
  ];
  const extra = count - VISIBLE_ROWS;
  if (extra > 0) {
    const percent = scroll <= 1 ? 0 : scroll + VISIBLE_ROWS - 1 > count ? 100 : scaleValueToPercent(scroll - 1, extra).value;
    nodes.push(await sprite(context, ImageTag.PanelButtons, THUMB, S.thumbX, S.thumbY + adjustByPercentage(S.travel, percent)));
    const height = S.clickBottom - S.clickTop + 1;
    const track = place(el("div", { class: "plain" }), S.clickLeft, S.clickTop, S.clickRight - S.clickLeft + 1, height);
    // A finger on the track moves the list; the browser must not take the touch for a page scroll.
    track.style.touchAction = "none";
    const pick = (event) => {
      if ((event.buttons & 1) === 0) return;
      const rect = track.getBoundingClientRect();
      const position = Math.min(S.travel, Math.trunc(((event.clientY - rect.top) * height) / rect.height));
      data.tradeActions?.scrollTo(adjustByPercentage(extra, scaleValueToPercent(position, S.travel).value) + 1);
    };
    track.addEventListener("pointerdown", (event) => { track.setPointerCapture?.(event.pointerId); pick(event); });
    track.addEventListener("pointermove", pick);
    nodes.push(track);
  }
  return nodes;
}

/**
 * Draws the trade page. `data.state.city` holds the player's stock, trade status and amounts; the list is rebuilt
 * on every draw and the stored first row is kept within the list (ResourceListDrawLive writes it back).
 * @param {object} context render context with the texts and image lookups
 * @param {{state: object, tradeActions?: object}} data advisor data
 * @returns {Promise<Array>} nodes placed in the advisor area
 */
export async function tradePage(context, data) {
  const state = data.state ?? { city: {} };
  const city = state.city ?? {};
  const ids = data.state ? listResources(data.state) : [];
  const count = ids.length;
  const t = (entry) => gameText(context, TEXTS, entry);
  const filterOn = (city.resourceListFilter ?? 0) !== 0;
  city.resourceScroll = firstVisibleRow(city.resourceScroll ?? 1, count);
  const start = city.resourceScroll;
  const nodes = [...await background(context, filterOn), innerPanel(LIST.x, LIST.y, LIST.width, LIST.height)];
  if (count >= VISIBLE_ROWS) nodes.push(...await scrollNodes(context, data, count, start));
  // The native row loop runs at least once; an empty list reads no resource here, so nothing is drawn.
  for (let row = 0; row < VISIBLE_ROWS && start - 1 + row < count; row += 1) {
    const resource = ids[start - 1 + row];
    const top = FIRST_ROW_TOP + row * ROW_STEP;
    const frame = border(LIST.focusX, top - LIST.focusDrop, LIST.focusWidth, LIST.focusHeight, true);
    const contents = [
      await sprite(context, ImageTag.Resources, resource, LIST.iconX, top - LIST.iconDrop),
      frame,
      text(LIST.nameX, top, gameText(context, RESOURCE_TEXTS, resource),
        city.resourcePermissions?.[resource] === 1 ? Font.Highlight : Font.Heading),
      ...(await Promise.all(filterOn ? priceRow(context, state, resource, top) : await tradeRow(context, state, resource, top))).flat(Infinity),
    ];
    // The row button holds the resource's picture, border and texts.
    const area = el("button", { type: "button", class: "plain", "aria-label": gameText(context, RESOURCE_TEXTS, resource),
      onclick: () => data.tradeActions?.select(row) });
    focusOnHover(area, frame, true);
    nodes.push(hold(place(area, ROW_BUTTON.x, ROW_BUTTON.y + row * ROW_STEP, ROW_BUTTON.width, ROW_BUTTON.height), ...contents));
  }
  const filterFrame = border(FOOT.filterBorderX, FOOT.borderY, FOOT.borderWidth, FOOT.borderHeight);
  const mapFrame = border(FOOT.mapBorderX, FOOT.borderY, FOOT.borderWidth, FOOT.borderHeight);
  const filterArea = el("button", { type: "button", class: "plain", onclick: () => data.tradeActions?.toggleFilter() });
  const mapArea = el("button", { type: "button", class: "plain", onclick: () => data.tradeActions?.empireMap() });
  focusOnHover(filterArea, filterFrame, false);
  focusOnHover(mapArea, mapFrame, false);
  nodes.push(
    hold(place(filterArea, FILTER_BUTTON.x, FILTER_BUTTON.y, FILTER_BUTTON.width, FILTER_BUTTON.height), filterFrame,
      centred(FOOT.filterTextX, FOOT.textY, FOOT.borderWidth, t(filterOn ? Entry.FilterPrices : Entry.Filter), Font.Normal)),
    hold(place(mapArea, MAP_BUTTON.x, MAP_BUTTON.y, MAP_BUTTON.width, MAP_BUTTON.height), mapFrame,
      centred(FOOT.mapTextX, FOOT.textY, FOOT.borderWidth, t(Entry.EmpireMap), Font.Normal)),
  );
  return nodes;
}

/**
 * Resource shown in a visible row of the trade list (ResourceAdvisorSelect: the list entry after the first row).
 * @param {{city: {resourceScroll?: number}, resourceIds?: number[]}} state city state with the list order
 * @param {number} row visible row, 0 for the first
 * @returns {number} the resource code, or 0 when the row is empty
 */
export function resourceForRow(state, row) {
  const ids = state.resourceIds ?? [];
  return ids[(state.city?.resourceScroll ?? 1) - 1 + row] ?? 0;
}

/**
 * Selects the resource of a row for the resource settings window (ResourceAdvisorSelect): its trade status is
 * cleared when the empire can no longer serve it.
 * @param {{city: object, empire?: object, resourceIds?: number[]}} state city state with the list order and empire
 * @param {number} row visible row, 0 for the first
 * @returns {number} the resource code, or 0 when the row is empty
 */
export function selectTradeRow(state, row) {
  const resource = resourceForRow(state, row);
  if (resource && state.empire && state.city?.tradeStatus) clearUnavailableTradeStatus(state, resource);
  return resource;
}

/**
 * Trade advisor command: flips the filter that shows the buy and sell prices (ResourceAdvisorToggleFilter).
 * @param {{city: {resourceListFilter?: number}}} state city state
 * @returns {number} the filter after the flip (0 or 1)
 */
export function toggleTradeFilter(state) {
  state.city.resourceListFilter = (state.city.resourceListFilter ?? 0) === 0 ? 1 : 0;
  return state.city.resourceListFilter;
}

/**
 * Scrolls the resource list by one row with an arrow (TradeAdvisorScroll): direction 0 moves up to row 1 at the
 * least, direction 1 moves down while 13 rows follow the first; the next draw keeps a full page.
 * @param {{city: {resourceScroll?: number}, resourceIds?: number[]}} state city state with the list order
 * @param {number} direction 0 for up, 1 for down
 * @returns {number} the stored first row
 */
export function scrollTradeList(state, direction) {
  const count = (state.resourceIds ?? []).length;
  let first = state.city.resourceScroll ?? 1;
  if (direction === 0) {
    first -= 1;
    if (first < 1) first = 1;
  } else {
    first += 1;
    if (first + 13 > count) first = count - 13;
  }
  state.city.resourceScroll = first;
  return first;
}
