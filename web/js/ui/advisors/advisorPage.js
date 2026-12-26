/**
 * Drawing helpers for the advisor pages. Each helper returns an element placed in the 640 x 480 area of the
 * advisor window at the coordinates the original draws at (relative to the window origin), so a page reads
 * like its native draw function: panels, sprites, text and numbers.
 */
import { button, el, place } from "../dom.js";
import { tagImageUrl } from "../uiTextures.js";
import { GameFont } from "../gameFont.js";

/** Size of one panel block in pixels. */
export const BLOCK = 16;
/** Bitmap text is drawn this many pixels below the position given to the text elements. */
const TEXT_DROP = 3;

/** Top of a text element for a native text position `y`: every font drops the glyphs 3 pixels (BitmapFontDrawGlyph). */
function textTop(y) {
  return y - TEXT_DROP;
}

/** Outer panel of `widthBlocks` x `heightBlocks` blocks (PanelFrameDraw). */
export function panel(x, y, widthBlocks, heightBlocks) {
  return place(el("div", { class: "panel" }), x, y, widthBlocks * BLOCK, heightBlocks * BLOCK);
}

/** Inner (sunken) panel of `widthBlocks` x `heightBlocks` blocks (InnerPanelFrameDraw). */
export function innerPanel(x, y, widthBlocks, heightBlocks) {
  return place(el("div", { class: "inner-panel" }), x, y, widthBlocks * BLOCK, heightBlocks * BLOCK);
}

/** Thin border box of `width` x `height` pixels (BorderDraw); `focused` uses the focus picture. */
export function border(x, y, width, height, focused = false) {
  return place(el("div", { class: focused ? "border-box focused" : "border-box" }), x, y, width, height);
}

/** Image `offset` of game image tag `tag` drawn with its top-left corner at (x, y). */
export async function sprite(context, tag, offset, x, y) {
  const picture = el("img", { alt: "", class: "advisor-sprite" });
  picture.src = (await tagImageUrl(context, tag, offset)) ?? "";
  return place(picture, x, y);
}

/**
 * Text drawn left-aligned at (x, y). `parts` are strings or numbers drawn one after another, as the
 * original continues a line at the end of the previous text.
 */
export function text(x, y, parts, font = "Black") {
  return place(el("span", { class: "advisor-text", "data-font": font }, [parts].flat().map(String).join("")), x, textTop(y));
}

/** Text centred in a box `width` pixels wide starting at x (TextDrawCentered). */
export function centred(x, y, width, parts, font = "Black") {
  return place(el("span", { class: "centred", "data-font": font }, [parts].flat().map(String).join("")), x, textTop(y), width);
}

/**
 * A number centred in a box (BitmapTextDrawNumberCenteredNative): the blank prefix glyph, the digits and the suffix
 * space all count in the centring width.
 * @param {number} x left of the box
 * @param {number} y native text y of the line
 * @param {number} width box width in pixels
 * @param {number} value the number
 * @param {string} [font] font name of the line
 * @returns {HTMLElement} the text node
 */
export function centredNumber(x, y, width, value, font = "Black") {
  return centred(x, y, width, `@${value} `, font);
}

/** Text wrapped to `width` pixels starting at (x, y) (TextDrawMultiline). */
export function multiline(x, y, width, parts, font = "Black") {
  return place(el("p", { class: "wrapped", "data-wrap": width, "data-font": font }, [parts].flat().map(String).join("")), x, textTop(y), width);
}

/** Text right-aligned so that it ends at x (NumberDrawRightAligned and similar). */
export function rightAligned(x, y, parts, font = "Black") {
  const node = el("span", { class: "advisor-text right", "data-font": font }, [parts].flat().map(String).join(""));
  node.style.setProperty("--right-edge", x);
  return place(node, 0, textTop(y), x);
}

/** Text of entry `entry` in text group `group`, or "" when it is missing. */
export function gameText(context, group, entry) {
  return context.texts.get(group, entry) ?? "";
}

/**
 * Text of an entry with the spaces at its ends, which the native text width counts for the run drawn after it.
 * @param {object} context game context with the texts
 * @param {number} group text group
 * @param {number} entry text entry
 * @returns {string} the stored text, "" when it is missing
 */
export function runText(context, group, entry) {
  return (context.texts.getUntrimmed?.(group, entry) ?? context.texts.get(group, entry)) ?? "";
}

/**
 * One line of consecutive drawn runs placed where the native text width carries the pen (the g->textWidth the
 * advisor draws read): a text run draws at the pen, a number run draws the value after a blank prefix glyph and
 * before its suffix (a space unless the run names another), a percent run draws the value after a blank prefix glyph
 * with the percent sign, and an amount run (InfoTextDrawAmount) draws a blank-prefixed number followed by the singular
 * or plural word. The native amount draw restarts the text width and its caller adds the width of the runs before it
 * back for the run after it (InfoDrawHouseTaxes), so the pen carries on past the amount. Every drawn string adds its
 * glyph widths and one end space to the pen. A shift run draws nothing and moves the pen: the native adds the carried
 * text width to another left edge for the runs after it (LaborAdvisorDraw).
 * @param {object} context game context with the fonts
 * @param {number} x left of the line
 * @param {number} y native text y of the line
 * @param {Array<{text?: string, number?: number, suffix?: string, percent?: number, shift?: number, year?: {value: number, era: string}, amount?: {value: number, word: (plural: boolean) => string}}>} runs runs in drawing order
 * @param {string} [font] font name of the line
 * @returns {Promise<HTMLElement[]>} the text nodes
 */
export async function penLine(context, x, y, runs, font = "White") {
  const tag = GameFont[font];
  const fonts = context.fonts;
  const space = await fonts.spaceWidth(tag);
  const nodes = [];
  let pen = 0;
  for (const run of runs) {
    if (run.shift !== undefined) {
      pen += run.shift;
    } else if (run.text !== undefined) {
      nodes.push(text(x + pen, y, run.text, font));
      pen += await fonts.penAdvance(run.text, tag);
    } else if (run.number !== undefined) {
      const digits = String(run.number);
      const suffix = run.suffix ?? " ";
      nodes.push(text(x + pen + space, y, `${digits}${suffix.trimEnd()}`, font));
      pen += await fonts.penAdvance(`@${digits}${suffix}`, tag);
    } else if (run.percent !== undefined) {
      // BitmapTextDrawNumberNative with the blank prefix glyph and the percent suffix: "@45%".
      const digits = String(run.percent);
      nodes.push(text(x + pen + space, y, `${digits}%`, font));
      pen += await fonts.penAdvance(`@${digits}%`, tag);
    } else if (run.year !== undefined) {
      // BitmapTextDrawYearNative: a negative year is its number then the era word, a positive one the era word then the number.
      const { value, era } = run.year;
      const digits = String(Math.abs(value));
      const numberRun = ` ${digits} `;
      const origin = x + pen;
      const numberAt = value < 0 ? 0 : await fonts.penAdvance(era, tag);
      nodes.push(text(origin + numberAt + space, y, digits, font));
      nodes.push(text(origin + (value < 0 ? await fonts.penAdvance(numberRun, tag) : 0), y, era, font));
      pen = (await fonts.penAdvance(numberRun, tag)) + (await fonts.penAdvance(era, tag));
    } else {
      const { value, word } = run.amount;
      const digits = String(Math.abs(value));
      const prefix = value < 0 ? "-" : " ";
      const origin = x + pen;
      nodes.push(text(origin + (value < 0 ? await fonts.advance("-", tag) : space), y, digits, font));
      const numberWidth = await fonts.penAdvance(`${prefix}${digits}`, tag);
      const label = word(value !== 1 && value !== -1);
      nodes.push(text(origin + numberWidth, y, label, font));
      pen += numberWidth + await fonts.penAdvance(label, tag);
    }
  }
  return nodes;
}

/**
 * Invisible button over a native hit rectangle (the bounds of a GenericButton): the page draws the artwork and this
 * element takes the click. A given border is drawn focused while the pointer is over the button (the focus border
 * of the foreground draw).
 * @param {number} x left in window pixels
 * @param {number} y top in window pixels
 * @param {number} width width in pixels
 * @param {number} height height in pixels
 * @param {Function} onclick click handler
 * @param {HTMLElement} [frame] border element lit while hovered
 * @returns {object} the placed button element
 */
export function hitArea(x, y, width, height, onclick, frame = null) {
  const node = button("", onclick, { className: "image-button hit-area" });
  if (frame) {
    node.addEventListener("pointerenter", () => frame.classList.add("focused"));
    node.addEventListener("pointerleave", () => frame.classList.remove("focused"));
  }
  return place(node, x, y, width, height);
}
