/**
 * Drawing helpers for the advisor pages. Each helper returns an element placed in the 640 x 480 area of the
 * advisor window at the coordinates the original draws at (relative to the window origin), so a page reads
 * like its native draw function: panels, sprites, text and numbers.
 */
import { el, place } from "../dom.js";
import { tagImageUrl } from "../uiTextures.js";

/** Size of one panel block in pixels. */
export const BLOCK = 16;
/** Bitmap text is drawn this many pixels below the position given to the text elements. */
const TEXT_DROP = 3;
/** The title font is drawn twice as far below its position (its baseline sits lower than the body fonts). */
const LARGE_FONTS = new Set(["Title"]);

/** Top of a text element for a native text position `y` in `font`. */
function textTop(y, font) {
  return y - (LARGE_FONTS.has(font) ? 2 * TEXT_DROP : TEXT_DROP);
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
  return place(el("span", { class: "advisor-text", "data-font": font }, [parts].flat().map(String).join("")), x, textTop(y, font));
}

/** Text centred in a box `width` pixels wide starting at x (TextDrawCentered). */
export function centred(x, y, width, parts, font = "Black") {
  return place(el("span", { class: "centred", "data-font": font }, [parts].flat().map(String).join("")), x, textTop(y, font), width);
}

/** Text wrapped to `width` pixels starting at (x, y) (TextDrawMultiline). */
export function multiline(x, y, width, parts, font = "Black") {
  return place(el("p", { class: "wrapped", "data-wrap": width, "data-font": font }, [parts].flat().map(String).join("")), x, textTop(y, font), width);
}

/** Text right-aligned so that it ends at x (NumberDrawRightAligned and similar). */
export function rightAligned(x, y, parts, font = "Black") {
  const node = el("span", { class: "advisor-text right", "data-font": font }, [parts].flat().map(String).join(""));
  node.style.setProperty("--right-edge", x);
  return place(node, 0, textTop(y, font), x);
}

/** Text of entry `entry` in text group `group`, or "" when it is missing. */
export function gameText(context, group, entry) {
  return context.texts.get(group, entry) ?? "";
}
