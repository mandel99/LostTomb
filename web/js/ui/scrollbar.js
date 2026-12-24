/**
 * The original list scrollbar: two arrow image buttons, a track on an inner panel and a thumb picture
 * whose place follows the first visible row (UiProfileScreenDrawLive, MapSelectionWindowDraw).
 * The list itself still scrolls natively (wheel, keyboard); the scrollbar follows it.
 */
import { el, gamePixel, place } from "./dom.js";
import { imageButton, tagImageUrl } from "./uiTextures.js";
import { HoldKind, holdable } from "./holdRepeat.js";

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
 * The scroll position a held left button sets on a track (PlayerSelectionDragScrollbar, LoadDialogDragScrollbar,
 * CustomMapSelectionDragScrollbar, HighScoresDragScrollbar, RichTextHandleScrollbar, WarningScrollDragLive): the
 * distance from the origin is cut to the range and scaled over the hidden rows in whole percents.
 * @param {{left: number, right: number, top: number, bottom: number, origin: number, range: number}} drag area in game
 *   pixels, both edges included
 * @param {number} x pointer x in game pixels
 * @param {number} y pointer y in game pixels
 * @param {number} hidden rows that do not fit
 * @returns {{row: number, position: number} | null} first visible row and the place on the track, or null outside the area
 */
export function dragPosition(drag, x, y, hidden) {
  if (hidden <= 0 || x < drag.left || x > drag.right || y < drag.top || y > drag.bottom) return null;
  const position = Math.min(y - drag.origin, drag.range);
  return { row: Math.trunc((hidden * percentOf(position, drag.range)) / 100), position };
}

/**
 * Drag area beside a text or message panel (RichTextHandleScrollbar, WarningScrollDragLive). The thumb stays under the
 * pointer there until the text scrolls in another way.
 * @param {number} right right edge of the inner panel in game pixels
 * @param {number} top top edge of the inner panel
 * @param {number} heightBlocks height of the inner panel in blocks of 16 pixels
 * @returns {{left: number, right: number, top: number, bottom: number, origin: number, range: number, thumbDrop: number}}
 *   the drag area
 */
export function panelDrag(right, top, heightBlocks) {
  const range = heightBlocks * ROW - 52;
  return { left: right + 1, right: right + 41, top: top + 26, bottom: top + 26 + range, origin: top + 11, range, thumbDrop: 25 };
}

/**
 * Builds the scrollbar of `list` (a ListView placed in a `.native-frame`). Positions are game pixels:
 * `rowHeight` is the row pitch in game pixels (16 by default). `up` and `down` place the arrows, `track` is the inner panel ({x, y, widthBlocks, heightBlocks}),
 * `thumb` the thumb's top-left at the first row and `travel` how far it moves. `rows` rows are visible.
 * With `pageRows`, the up and down keys scroll one row and Page Up and Page Down that many rows, like the
 * window procedure does for the family, file and map lists (VerticalArrow and PageKey).
 * `holdArrows` makes the arrows scroll on while they are held (the text windows).
 * `drag` is the area where a held left button sets the position (see dragPosition and panelDrag), also when the press began
 * on an arrow. The arrows of the text windows come first where they lie over the area; those of the lists act on the press
 * only, so there the area sets the position after them (ImageButtonsHandleMouse returns no button while one is held).
 * Returns the elements to add to the frame.
 */
export async function listScrollbar(context, list, { up, down, track, thumb, travel, rows, pageRows = 0, rowHeight = ROW, drag = null, holdArrows = false }) {
  const scale = () => gamePixel(list.element);
  const first = () => Math.round(list.element.scrollTop / (rowHeight * scale()));
  const scrollTo = (row) => (list.element.scrollTop = row * rowHeight * scale());

  const thumbPicture = place(el("img", { class: "scroll-thumb", alt: "", hidden: true }), thumb.x, thumb.y);
  thumbPicture.addEventListener("load", () => place(thumbPicture, thumb.x, thumb.y, thumbPicture.naturalWidth, thumbPicture.naturalHeight), { once: true });
  thumbPicture.src = (await tagImageUrl(context, THUMB_TAG, THUMB)) ?? "";

  /** Place of a dragged thumb that stays under the pointer (native dragging flag), or null. */
  let draggedThumb = null;

  /** Moves the thumb to the first visible row, hidden while everything fits. */
  const update = () => {
    const range = list.element.children.length - rows;
    thumbPicture.hidden = range <= 0;
    if (range <= 0) return;
    const row = first();
    const percent = row <= 0 ? 0 : row + rows >= list.element.children.length ? 100 : percentOf(row, range);
    thumbPicture.style.setProperty("--y", thumb.y + (draggedThumb ?? Math.trunc((travel * percent) / 100)));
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
      draggedThumb = null;
      scrollTo(Math.max(0, first() + steps[event.key]));
    }, { signal: controller.signal });
  }

  const trackPanel = place(el("div", { class: "scroll-track" }), track.x, track.y, track.widthBlocks * ROW, track.heightBlocks * ROW);
  /** Position the drag area gives to the pointer of an event, or null outside the area. */
  const draggedTo = (event) => {
    if (!drag) return null;
    const corner = trackPanel.getBoundingClientRect();
    const x = Math.floor(track.x + (event.clientX - corner.left) / scale());
    const y = Math.floor(track.y + (event.clientY - corner.top) / scale());
    return dragPosition(drag, x, y, list.element.children.length - rows);
  };
  const arrow = async (offset, position, step, label) =>
    place(await imageButton(context, { tag: SCROLL_TAG, offset }, label, (event) => {
      // The drag has set the position of a list after the arrow's step.
      if (!holdArrows && event && draggedTo(event)) return;
      draggedThumb = null;
      scrollTo(first() + step);
    }), position.x, position.y);
  const arrows = [await arrow(UP_ARROW, up, -1, "Scroll up"), await arrow(DOWN_ARROW, down, 1, "Scroll down")];
  if (holdArrows) for (const button of arrows) holdable(button, HoldKind.Image);
  if (drag) {
    list.element.addEventListener("wheel", () => { draggedThumb = null; }, { passive: true });
    const controller = new AbortController();
    const options = { signal: controller.signal };
    /** Whether the held press began in the list's window. */
    let held = false;
    /** Scrolls to the pointer while the press is held inside the drag area. */
    const follow = (event) => {
      if (!held) return;
      const over = holdArrows ? document.elementFromPoint(event.clientX, event.clientY) : null;
      if (arrows.some((button) => button.contains(over))) return;
      const place = draggedTo(event);
      if (!place) return;
      event.preventDefault();
      if (drag.thumbDrop !== undefined) draggedThumb = Math.max(0, place.position - drag.thumbDrop);
      scrollTo(place.row);
      update();
    };
    addEventListener("pointerdown", (event) => {
      if (!list.element.isConnected) return controller.abort();
      const front = [...document.querySelectorAll("dialog[open]")].at(-1) ?? null;
      held = event.button === 0 && list.element.closest("dialog") === front;
      follow(event);
    }, options);
    addEventListener("pointermove", follow, options);
    for (const end of ["pointerup", "pointercancel"]) addEventListener(end, () => { held = false; }, options);
  }
  return [trackPanel, thumbPicture, ...arrows];
}
