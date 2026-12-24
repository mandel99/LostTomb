/**
 * The original list scrollbar: two arrow image buttons, a track on an inner panel and a thumb picture
 * whose place follows the first visible row (UiProfileScreenDrawLive, MapSelectionWindowDraw).
 * The list itself still scrolls natively (wheel, keyboard); the scrollbar follows it.
 */
import { el, place } from "./dom.js";
import { imageButton, tagImageUrl } from "./uiTextures.js";

/** Tag of the scroll arrows and their offsets. */
const SCROLL_TAG = 365;
const UP_ARROW = 8;
const DOWN_ARROW = 12;
/** The thumb: picture 39 of the panel button images (group 284, ListScrollLive). */
const THUMB_TAG = 284;
const THUMB = 39;
/** Height of one list row in game pixels. */
const ROW = 16;

/** Percentage of `value` in `range`, like ScaleValueToPercent for a positive range. */
function percentOf(value, range) {
  return Math.trunc((value * 100) / range);
}

/**
 * Builds the scrollbar of `list` (a ListView placed in a `.native-frame`). Positions are game pixels:
 * `rowHeight` is the row pitch in game pixels (16 by default). `up` and `down` place the arrows, `track` is the inner panel ({x, y, widthBlocks, heightBlocks}),
 * `thumb` the thumb's top-left at the first row and `travel` how far it moves. `rows` rows are visible.
 * With `pageRows`, the up and down keys scroll one row and Page Up and Page Down that many rows, like the
 * window procedure does for the family, file and map lists (VerticalArrow and PageKey).
 * Returns the elements to add to the frame.
 */
export async function listScrollbar(context, list, { up, down, track, thumb, travel, rows, pageRows = 0, rowHeight = ROW }) {
  const scale = () => Number.parseFloat(getComputedStyle(document.documentElement).getPropertyValue("--px")) || 1;
  const first = () => Math.round(list.element.scrollTop / (rowHeight * scale()));
  const scrollTo = (row) => (list.element.scrollTop = row * rowHeight * scale());

  const thumbPicture = place(el("img", { class: "scroll-thumb", alt: "", hidden: true }), thumb.x, thumb.y);
  thumbPicture.addEventListener("load", () => place(thumbPicture, thumb.x, thumb.y, thumbPicture.naturalWidth, thumbPicture.naturalHeight), { once: true });
  thumbPicture.src = (await tagImageUrl(context, THUMB_TAG, THUMB)) ?? "";

  /** Moves the thumb to the first visible row, hidden while everything fits. */
  const update = () => {
    const range = list.element.children.length - rows;
    thumbPicture.hidden = range <= 0;
    if (range <= 0) return;
    const row = first();
    const percent = row <= 0 ? 0 : row + rows >= list.element.children.length ? 100 : percentOf(row, range);
    thumbPicture.style.setProperty("--y", thumb.y + Math.trunc((travel * percent) / 100));
  };
  list.element.addEventListener("scroll", update);
  new MutationObserver(update).observe(list.element, { childList: true });
  requestAnimationFrame(update);

  if (pageRows > 0) {
    const steps = { ArrowUp: -1, ArrowDown: 1, PageUp: -pageRows, PageDown: pageRows };
    const controller = new AbortController();
    addEventListener("keydown", (event) => {
      // The listener ends with the list; typing in a text field keeps its own keys.
      if (!list.element.isConnected) return controller.abort();
      // Only the window in front takes the keys: the last dialog opened, or the screen when none is open.
      const front = [...document.querySelectorAll("dialog[open]")].at(-1) ?? null;
      if (!(event.key in steps) || list.element.closest("dialog") !== front) return;
      event.preventDefault();
      scrollTo(Math.max(0, first() + steps[event.key]));
    }, { signal: controller.signal });
  }

  const arrow = async (offset, position, step, label) =>
    place(await imageButton(context, { tag: SCROLL_TAG, offset }, label, () => scrollTo(first() + step)), position.x, position.y);
  const trackPanel = place(el("div", { class: "scroll-track" }), track.x, track.y, track.widthBlocks * ROW, track.heightBlocks * ROW);
  return [trackPanel, thumbPicture, await arrow(UP_ARROW, up, -1, "Scroll up"), await arrow(DOWN_ARROW, down, 1, "Scroll down")];
}
