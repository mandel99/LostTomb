/**
 * Help panels drawn over an advisor page: the help of one god over the religion page (native AdvisorOpenGodHelp, window
 * WindowGodHelp, HelpPanelDrawLive in game/ui/HelpPanelLive.c) and the advice of one summary row over the chief
 * advisor's page (AdvisorOpenSummaryAdvice, window WindowSummaryAdvice, CitySummaryAdviceLive). The page under a panel
 * stays as it was drawn; a grey area covers its rows and an outer panel holds the text and the closing line of group 13
 * (entry 1). A right click returns to the advisor page.
 */
import { panel, centred, multiline, gameText } from "./advisorPage.js";
import { el, place } from "../dom.js";

/** Size of the advisor area the page is drawn in. */
const AREA_WIDTH = 640;
const AREA_HEIGHT = 480;
/** Id of the SVG filter of the grey area. */
const GREY_FILTER_ID = "advisor-grey-filter";

/**
 * Value of a 5-bit and a 6-bit colour channel in 8 bits (the expansion the RGB565 surface shows).
 * @param {number} value channel value
 * @param {number} bits channel width
 * @returns {number} the value scaled to 0..1
 */
function channel(value, bits) {
  return ((value << (8 - bits)) | (value >> (2 * bits - 8))) / 255;
}

/**
 * Adds the SVG filter of the grey area once: every pixel becomes the average of its colour channels, kept in 5 bits and
 * written to red, green (as twice the value in 6 bits) and blue, as UnitPanelGreyRect does on the RGB565 surface. The
 * average is taken over the drawn colour values before the 5-bit step.
 * @returns {void}
 */
function ensureGreyFilter() {
  if (document.getElementById(GREY_FILTER_ID)) return;
  const levels = Array.from({ length: 32 }, (_, k) => k);
  const fiveBits = levels.map((k) => channel(k, 5).toFixed(5)).join(" ");
  const sixBits = levels.map((k) => channel(2 * k, 6).toFixed(5)).join(" ");
  const third = (1 / 3).toFixed(5);
  const row = `${third} ${third} ${third} 0 0`;
  const holder = document.createElementNS("http://www.w3.org/2000/svg", "svg");
  holder.setAttribute("width", "0");
  holder.setAttribute("height", "0");
  holder.style.position = "absolute";
  holder.innerHTML = `<filter id="${GREY_FILTER_ID}" color-interpolation-filters="sRGB">`
    + `<feColorMatrix type="matrix" values="${row} ${row} ${row} 0 0 0 1 0"/>`
    + `<feComponentTransfer><feFuncR type="discrete" tableValues="${fiveBits}"/><feFuncG type="discrete" tableValues="${sixBits}"/>`
    + `<feFuncB type="discrete" tableValues="${fiveBits}"/></feComponentTransfer></filter>`;
  document.body.append(holder);
}

/**
 * Grey area over a box (UnitPanelGreyRect) with the grey filter added on first use.
 * @param {number} x left of the area
 * @param {number} y top of the area
 * @param {number} width width in pixels
 * @param {number} height height in pixels
 * @returns {HTMLElement} the grey area node
 */
export function greyArea(x, y, width, height) {
  ensureGreyFilter();
  return place(el("div", { class: "advisor-grey" }), x, y, width, height);
}

/** Grey area over the page (UnitPanelGreyRect at x + 32, y + 60, 576 by 272 pixels, shift 0). */
const GREY = Object.freeze({ x: 32, y: 60, width: 576, height: 272 });
/** Outer panel of the help (PanelFrameDrawNative at x + 16, y + 144, 38 blocks wide; 13 blocks for a god, 11 for advice). */
const PANEL = Object.freeze({ x: 16, y: 144, widthBlocks: 38 });
/** Panel text (InfoUiDrawMultiline at x + 32, y + 160, 612 pixels wide). */
const BODY = Object.freeze({ x: 32, y: 160, width: 612 });
/** Closing line (UiTextDrawCenteredLanguage, group 13, entry 1, at x + 16, 608 pixels wide). */
const CLOSE_TEXT = Object.freeze({ group: 13, entry: 1, x: 16, width: 608 });
/** God help: text group 59 at entry god + 32, 13 blocks high, closing line at y + 328. */
const GOD_HELP = Object.freeze({ group: 59, entryOffset: 32, heightBlocks: 13, closeY: 328 });
/** Summary advice: text group 61, 11 blocks high, closing line at y + 296. */
const ADVICE = Object.freeze({ group: 61, heightBlocks: 11, closeY: 296 });

/**
 * Nodes of one help panel. A transparent layer over the whole area keeps the page and the tabs from taking clicks, as
 * the native windows read only their own buttons and the right button.
 * @param {object} context game context with the texts
 * @param {number} group text group of the panel text
 * @param {number} entry text entry of the panel text
 * @param {number} heightBlocks panel height in blocks
 * @param {number} closeY native y of the closing line
 * @returns {HTMLElement[]} the nodes, drawn after the page
 */
function helpPanelNodes(context, group, entry, heightBlocks, closeY) {
  ensureGreyFilter();
  return [
    place(el("div", { class: "advisor-modal-block" }), 0, 0, AREA_WIDTH, AREA_HEIGHT),
    place(el("div", { class: "advisor-grey" }), GREY.x, GREY.y, GREY.width, GREY.height),
    panel(PANEL.x, PANEL.y, PANEL.widthBlocks, heightBlocks),
    multiline(BODY.x, BODY.y, BODY.width, gameText(context, group, entry)),
    centred(CLOSE_TEXT.x, closeY, CLOSE_TEXT.width, gameText(context, CLOSE_TEXT.group, CLOSE_TEXT.entry)),
  ];
}

/**
 * Nodes of the god help over the religion page (HelpPanelDrawLive): nothing for a negative entry.
 * @param {object} context game context with the texts
 * @param {number} god god index of the clicked row (the button parameter, 0 to 4)
 * @returns {HTMLElement[]} the nodes, drawn after the page
 */
export function godHelpNodes(context, god) {
  const entry = god + GOD_HELP.entryOffset;
  if (entry < 0) return [];
  return helpPanelNodes(context, GOD_HELP.group, entry, GOD_HELP.heightBlocks, GOD_HELP.closeY);
}

/**
 * Nodes of the advice of one summary row (CitySummaryAdviceLive): only the layer that keeps the page from clicks when
 * the row has no advice, else the panel with the advice text.
 * @param {object} context game context with the texts
 * @param {number} entry advice entry of group 61, or -1 for none
 * @returns {HTMLElement[]} the nodes, drawn after the page
 */
export function summaryAdviceNodes(context, entry) {
  if (entry < 0) return [place(el("div", { class: "advisor-modal-block" }), 0, 0, AREA_WIDTH, AREA_HEIGHT)];
  return helpPanelNodes(context, ADVICE.group, entry, ADVICE.heightBlocks, ADVICE.closeY);
}
