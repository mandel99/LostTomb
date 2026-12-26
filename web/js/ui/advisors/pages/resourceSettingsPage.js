/**
 * Resource settings window over the trade advisor (window WindowResourceSettings: ResourceSettingsDrawLive of
 * game/ui/ResourceSettingsLive.c, input of ResourceSettingsFrame in WindowsAdvisors.c). The trade page stays drawn
 * below without input. The window shows the resource, its industry and stock, the import and export buttons with
 * their amount arrows, the industry switch and the stockpile switch, plus the help and back buttons.
 */
import { el, hold, place } from "../../dom.js";
import { panel, border, sprite, text, centred, gameText, runText, penLine } from "../advisorPage.js";
import { imageButton } from "../../uiTextures.js";
import { GameFont } from "../../gameFont.js";
import { locateRuntimeImage } from "../../../core/startup.js";
import { canExportResource, canImportResource, TradeMode } from "../../../sim/empireTrade.js";
import { canProduceResource, supplyFromState } from "../../../sim/resourceSupply.js";
import { canExportPotentially, canImportPotentially, industryIndex } from "../../../sim/resourceSettings.js";
import { isSpecialResource, isUnitResource, tradePage } from "./tradePage.js";
import { holdable } from "../../holdRepeat.js";

/** Text groups: the trade texts, the resource names and the amount words. */
const TEXTS = 54;
const RESOURCE_TEXTS = 23;
const AMOUNT_TEXTS = 8;
const SPECIAL_AMOUNT_WORD = 56;
/** Resource icons. */
const RESOURCE_TAG = 713;
/** Font names of the native fonts: FontNormal (fonts[0]) and FontTitle. */
const Font = Object.freeze({ Normal: "Black", Title: "Title" });
/** Text entries (TEXTS group). */
const Entry = Object.freeze({
  Importing: 19, Exporting: 20, CanImport: 39, CanExport: 40, PotentialImport: 34, PotentialExport: 35,
  NoImport: 41, NoExport: 42, ImportAsNeeded: 43, ExportSurplus: 44,
  CannotProduce: 25, NoIndustry: 7, Separator: 12, Stored: 15, IndustryOn: 16, IndustryOff: 17,
  StockpileOff: 28, StockpileOn: 26,
});
/** Industry line entries: mothballed (one, several), all working (one, several), some idle (one, several). */
const IndustryEntry = Object.freeze({ Mothballed: [10, 11], Working: [8, 9], Partly: [13, 14] });
/** Layout relative to the window origin (ResourceSettingsDrawLive). */
const L = Object.freeze({
  panelX: 16, panelY: 128, panelWidth: 38, panelHeight: 15, iconX: 26, iconY: 136, nameX: 60, nameY: 137,
  lineX: 98, industryY: 172, stockY: 192, tradeY: 221, centredWidth: 200,
  importBorderX: 26, exportBorderX: 321, tradeBorderY: 212, tradeBorderWidth: 291, tradeBorderHeight: 30,
  exportDx: 300, labelDx: 31, specialDx: 24, numberDx: 26, importCentredX: 38, exportCentredX: 334,
  switchX: 98, switchWidth: 432, industryBorderY: 250, industryBorderHeight: 30, switchTextX: 114, switchTextWidth: 400,
  industryTextY: 259, stockpileBorderY: 288, stockpileBorderHeight: 50, stockpileFirstY: 296, stockpileSecondY: 316,
});
/** Generic rows of the window (tradeRows): industry, import, export and stockpile, left, top, right and bottom. */
const Row = Object.freeze({
  industry: { x: 98, y: 250, width: 432, height: 30 },
  import: { x: 26, y: 212, width: 291, height: 30 },
  export: { x: 321, y: 212, width: 291, height: 30 },
  stockpile: { x: 98, y: 288, width: 432, height: 50 },
});
/** Amount arrows (tradeArrows): the down arrow (image 18, parameter 1) and the up arrow (image 16, parameter 0). */
const ARROW_SIZE = 24;
const ARROW_Y = 215;
const Arrows = Object.freeze({
  [TradeMode.import]: [{ x: 266, image: 18, parameter: 1 }, { x: 290, image: 16, parameter: 0 }],
  [TradeMode.export]: [{ x: 561, image: 18, parameter: 1 }, { x: 585, image: 16, parameter: 0 }],
});
/** Help and back image buttons (tradeImages): tag 403, help offset 0 at (26, 332), back offset 4 at (590, 335). */
const HELP_BUTTON = Object.freeze({ x: 26, y: 332, width: 27, height: 27, tag: 403, offset: 0 });
const BACK_BUTTON = Object.freeze({ x: 590, y: 335, width: 24, height: 24, tag: 403, offset: 4 });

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
 * Import button label (the native ImportLabel): open import, or the potential or impossible import with the button
 * switched off.
 * @param {object} state city state with the empire data
 * @param {number} resource resource code
 * @returns {{entry: number, on: boolean}} the text entry and whether the button border is drawn
 */
function importLabel(state, resource) {
  if (canImportResource(state, resource)) return { entry: Entry.CanImport, on: true };
  return { entry: canImportPotentially(state, resource) ? Entry.PotentialImport : Entry.NoImport, on: false };
}

/**
 * Export button label (the native ExportLabel).
 * @param {object} state city state with the empire data
 * @param {number} resource resource code
 * @returns {{entry: number, on: boolean}} the text entry and whether the button border is drawn
 */
function exportLabel(state, resource) {
  if (canExportResource(state, resource)) return { entry: Entry.CanExport, on: true };
  return { entry: canExportPotentially(state, resource) ? Entry.PotentialExport : Entry.NoExport, on: false };
}

/**
 * Labels of the import and export buttons by trade status (the switch of ResourceSettingsDrawLive).
 * @param {object} state city state with the empire data
 * @param {number} resource resource code
 * @returns {{imp: {entry: number, on: boolean}, exp: {entry: number, on: boolean}}} the two labels
 */
export function tradeLabels(state, resource) {
  switch (state.city.tradeStatus?.[resource] ?? TradeMode.none) {
    case TradeMode.none: return { imp: importLabel(state, resource), exp: exportLabel(state, resource) };
    case TradeMode.import: return { imp: { entry: Entry.Importing, on: true }, exp: exportLabel(state, resource) };
    case TradeMode.export: return { imp: importLabel(state, resource), exp: { entry: Entry.Exporting, on: true } };
    case TradeMode.importAsNeeded: return { imp: { entry: Entry.ImportAsNeeded, on: true }, exp: exportLabel(state, resource) };
    default: return { imp: importLabel(state, resource), exp: { entry: Entry.ExportSurplus, on: true } };
  }
}

/**
 * Runs of the industry line (the native Industry): cannot produce, no buildings, the mothballed or working count,
 * or the working and idle counts.
 * @param {object} state city state with the industry counts
 * @param {number} resource resource code
 * @param {(entry: number) => string} t text of the TEXTS group
 * @returns {Array<object>} penLine runs
 */
export function industryRuns(state, resource, t) {
  const index = industryIndex(resource);
  if (!canProduceResource(supplyFromState(state), index)) return [{ text: t(Entry.CannotProduce) }];
  const total = state.serviceTotals?.[index] ?? 0;
  if (total <= 0) return [{ text: t(Entry.NoIndustry) }];
  const active = state.serviceActives?.[index] ?? 0;
  if (state.city.resourcePermissions?.[resource] === 1) {
    return [{ number: total }, { text: t(IndustryEntry.Mothballed[total === 1 ? 0 : 1]) }];
  }
  if (total === active) return [{ number: total }, { text: t(IndustryEntry.Working[total === 1 ? 0 : 1]) }];
  return [{ number: active }, { text: t(Entry.Separator) }, { number: total - active },
    { text: t(IndustryEntry.Partly[active === 1 ? 0 : 1]) }];
}

/**
 * Label and amount of one trade button (the native TradeState): centred when the resource has another status,
 * otherwise the label at dx + 31 and the amount after it, measured from dx + 24 (special goods) or dx + 26.
 * @param {object} context render context
 * @param {object} state city state
 * @param {number} resource resource code
 * @param {number} entry label entry
 * @param {number} status the status of this button
 * @param {number} dx left offset of the button
 * @param {number} centredX left of the centred label
 * @returns {Promise<HTMLElement[]>} the nodes
 */
async function tradeState(context, state, resource, entry, status, dx, centredX) {
  const label = gameText(context, TEXTS, entry);
  if ((state.city.tradeStatus?.[resource] ?? 0) !== status) return [centred(centredX, L.tradeY, L.centredWidth, label, Font.Normal)];
  const width = await context.fonts.penAdvance(label, GameFont[Font.Normal]);
  const amount = state.city.tradeAmountHundreds?.[resource] ?? 0;
  const nodes = [text(dx + L.labelDx, L.tradeY, label, Font.Normal)];
  if (isSpecialResource(resource)) {
    nodes.push(...await penLine(context, dx + L.specialDx + width, L.tradeY,
      [{ amount: { value: amount, word: (plural) => gameText(context, AMOUNT_TEXTS, SPECIAL_AMOUNT_WORD + (plural ? 1 : 0)) } }], Font.Normal));
  } else {
    nodes.push(...await penLine(context, dx + L.numberDx + width, L.tradeY,
      [{ number: isUnitResource(resource) ? amount : amount * 100 }], Font.Normal));
  }
  return nodes;
}

/**
 * Button of a generic row, holding the row's border and texts; it focuses the border while the pointer is over it.
 * @param {{x: number, y: number, width: number, height: number}} rect the row
 * @param {HTMLElement | null} frame the border, or null
 * @param {() => void} onclick the row action
 * @param {...HTMLElement} contents the row's texts
 * @returns {HTMLElement} the placed button
 */
function rowArea(rect, frame, onclick, ...contents) {
  const area = el("button", { type: "button", class: "plain", onclick });
  if (frame) {
    area.addEventListener("pointerenter", () => frame.classList.add("focused"));
    area.addEventListener("pointerleave", () => frame.classList.remove("focused"));
  }
  return hold(place(area, rect.x, rect.y, rect.width, rect.height), frame, ...contents);
}

/**
 * Draws the trade page without input and the resource settings window over it. `data.settingsResource` is the
 * resource; `data.settingsActions` holds the row, arrow, help and back actions.
 * @param {object} context render context
 * @param {{state: object, settingsResource: number, settingsActions?: object}} data advisor data
 * @returns {Promise<HTMLElement[]>} the nodes
 */
export async function resourceSettingsPage(context, data) {
  const state = data.state;
  const city = state.city;
  const resource = data.settingsResource;
  const actions = data.settingsActions ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  /** Stored text of an entry with the spaces at its ends, which the pen of a line counts. */
  const run = (entry) => runText(context, TEXTS, entry);
  const below = (await tradePage(context, { state })).flat();
  for (const node of below) node.inert = true;
  city.resourceSettingsSeen = 1;
  const frame = panel(L.panelX, L.panelY, L.panelWidth, L.panelHeight);
  // The panel is its own native window for the hover tooltips (WindowResourceSettings), which shows none.
  frame.dataset.tipPopup = "resourceSettings";
  const nodes = [
    ...below,
    frame,
    await sprite(context, RESOURCE_TAG, resource, L.iconX, L.iconY),
    text(L.nameX, L.nameY, gameText(context, RESOURCE_TEXTS, resource), Font.Title),
    ...await penLine(context, L.lineX, L.industryY, industryRuns(state, resource, run), Font.Normal),
  ];
  const stock = city.resourcesStored?.[resource] ?? 0;
  const stockRun = isSpecialResource(resource)
    ? { amount: { value: Math.trunc(stock / 100), word: (plural) => runText(context, AMOUNT_TEXTS, SPECIAL_AMOUNT_WORD + (plural ? 1 : 0)) } }
    : { number: isUnitResource(resource) ? Math.trunc(stock / 100) : stock };
  nodes.push(...await penLine(context, L.lineX, L.stockY, [stockRun, { text: run(Entry.Stored) }], Font.Normal));

  const { imp, exp } = tradeLabels(state, resource);
  const importFrame = imp.on ? border(L.importBorderX, L.tradeBorderY, L.tradeBorderWidth, L.tradeBorderHeight) : null;
  const exportFrame = exp.on ? border(L.exportBorderX, L.tradeBorderY, L.tradeBorderWidth, L.tradeBorderHeight) : null;
  const importTexts = await tradeState(context, state, resource, imp.entry, TradeMode.import, 0, L.importCentredX);
  const exportTexts = await tradeState(context, state, resource, exp.entry, TradeMode.export, L.exportDx, L.exportCentredX);

  const index = industryIndex(resource);
  const industryFrame = (state.serviceTotals?.[index] ?? 0) > 0 ? border(L.switchX, L.industryBorderY, L.switchWidth, L.industryBorderHeight) : null;
  const industryTexts = industryFrame ? [centred(L.switchTextX, L.industryTextY, L.switchTextWidth,
    t(city.resourcePermissions?.[resource] === 0 ? Entry.IndustryOn : Entry.IndustryOff), Font.Normal)] : [];
  const stockpileFrame = border(L.switchX, L.stockpileBorderY, L.switchWidth, L.stockpileBorderHeight);
  const stockpileLabel = (city.resourceStockpiled?.[resource] ?? 0) === 0 ? Entry.StockpileOff : Entry.StockpileOn;
  const stockpileTexts = [
    centred(L.switchTextX, L.stockpileFirstY, L.switchTextWidth, t(stockpileLabel), Font.Normal),
    centred(L.switchTextX, L.stockpileSecondY, L.switchTextWidth, t(stockpileLabel + 1), Font.Normal),
  ];

  const help = await imageButton(context, HELP_BUTTON, "Help", () => actions.help?.());
  const back = await imageButton(context, BACK_BUTTON, "Back", () => actions.back?.());
  nodes.push(place(help, HELP_BUTTON.x, HELP_BUTTON.y, HELP_BUTTON.width, HELP_BUTTON.height),
    place(back, BACK_BUTTON.x, BACK_BUTTON.y, BACK_BUTTON.width, BACK_BUTTON.height));

  /* The generic rows: industry (always pressable), import, export and stockpile, each holding its border and texts. */
  nodes.push(rowArea(Row.industry, industryFrame, () => actions.industry?.(), ...industryTexts),
    rowArea(Row.import, importFrame, () => actions.import?.(), ...importTexts),
    rowArea(Row.export, exportFrame, () => actions.export?.(), ...exportTexts),
    rowArea(Row.stockpile, stockpileFrame, () => actions.stockpile?.(), ...stockpileTexts));
  /* The amount arrows of the import or export status (drawn and pressed only for that status), over the rows: the native input tries them first. */
  const mode = city.tradeStatus?.[resource] ?? TradeMode.none;
  for (const arrow of Arrows[mode] ?? []) {
    const picture = el("img", { alt: "", src: await runtimePicture(context, arrow.image) });
    const button = el("button", { type: "button", class: "image-button", "aria-label": arrow.parameter === 1 ? "Less" : "More",
      onclick: () => actions.amount?.(arrow.parameter) }, picture);
    nodes.push(place(holdable(button), arrow.x, ARROW_Y, ARROW_SIZE, ARROW_SIZE));
  }
  return nodes;
}
