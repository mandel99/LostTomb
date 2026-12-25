/**
 * Two fingers tapped together are the right mouse button on a touch screen. The city and editor maps read a tap of
 * two fingers on the map from their own gesture tracker (mapGesture.js); this module covers everything else, also a
 * tap with a finger beside the map: it follows the fingers on the page and, once two of them went down and up again
 * without moving, announces the tap (the `twofingertap` event, which a screen may take for itself: the city ends its
 * construction tool with it) and then sends the events of a right mouse press at the point between them, so every
 * window, menu and button answers as it does to the mouse.
 */

/** Longest time from the first finger down to the last finger up, in milliseconds. */
export const TWO_FINGER_TAP_TIME = 500;
/** Farthest a finger may move from its press point, in screen pixels. */
export const TWO_FINGER_TAP_DISTANCE = 10;
/** Name of the event that announces a tap at its point; a listener that prevents its default keeps the right click away. */
export const TWO_FINGER_TAP_EVENT = "twofingertap";
/** The maps that read a tap of two fingers on them themselves. */
const MAP_SELECTOR = ".map-canvas";

/**
 * Follows the touch pointers and tells when a press of exactly two fingers ended as a tap.
 * @returns {{down: (e: object) => void, move: (e: object) => void,
 *   up: (e: object) => {x: number, y: number, onMap: boolean} | null, cancel: (e: object) => void,
 *   reachesBeyondMap: (time: number) => boolean}} tracker; events are {id, x, y, time} and, when a finger goes down,
 *   `onMap` for a finger on a map; `up` returns the point between the fingers and whether both went down on a map
 */
export function createTwoFingerTap() {
  /** Fingers down by pointer id: the press point. */
  const fingers = new Map();
  /**
   * The press under way: start time, press points, most fingers down, whether it can still be a tap and whether every
   * finger went down on a map.
   */
  let press = null;
  /** The release that completed the last tap: its time and whether the tap was on a map, for the handlers of that release. */
  let ended = null;
  return {
    down(e) {
      if (fingers.size === 0) press = { time: e.time, points: [], most: 0, valid: true, onMap: true };
      fingers.set(e.id, { x: e.x, y: e.y });
      press.points.push({ x: e.x, y: e.y });
      press.most = Math.max(press.most, fingers.size);
      if (!e.onMap) press.onMap = false;
    },
    move(e) {
      const start = fingers.get(e.id);
      if (start && press && Math.hypot(e.x - start.x, e.y - start.y) >= TWO_FINGER_TAP_DISTANCE) press.valid = false;
    },
    up(e) {
      if (!fingers.delete(e.id) || fingers.size > 0) return null;
      const done = press;
      press = null;
      if (!done || !done.valid || done.most !== 2 || done.points.length !== 2 || e.time - done.time > TWO_FINGER_TAP_TIME) return null;
      ended = { time: e.time, onMap: done.onMap };
      return { x: (done.points[0].x + done.points[1].x) / 2, y: (done.points[0].y + done.points[1].y) / 2, onMap: done.onMap };
    },
    cancel(e) {
      fingers.delete(e.id);
      if (press) press.valid = false;
      if (fingers.size === 0) press = null;
    },
    /**
     * Whether a finger lifted at `time` belongs to a press of several fingers that reaches beyond the maps and can
     * still become a tap, or has just become one: such a finger is half of a right click and not a tap of its own.
     * @param {number} time time of the release in ms
     * @returns {boolean} true for a finger of such a press
     */
    reachesBeyondMap(time) {
      if (press) return press.valid && press.most > 1 && !press.onMap && time - press.time <= TWO_FINGER_TAP_TIME;
      return ended !== null && ended.time === time && !ended.onMap;
    },
  };
}

/** The tracker of the page, once the right click is installed. */
let pageTap = null;

/**
 * Tells a map whether the finger it sees lifted is part of a tap of several fingers that reaches beyond the map
 * (createTwoFingerTap reachesBeyondMap): the map then leaves the tap to the right click.
 * @param {number} time time stamp of the release event
 * @returns {boolean} true when the finger is not a tap of its own
 */
export function fingerOfWiderTap(time) {
  return pageTap !== null && pageTap.reachesBeyondMap(time);
}

/**
 * Announces a tap at a point of the page and, unless a listener took it, sends the events of a right mouse press and
 * release there: press, release, then the context menu event that the windows, the maps and the step back listen to.
 * @param {number} x client x
 * @param {number} y client y
 * @returns {void}
 */
function sendRightClick(x, y) {
  const target = document.elementFromPoint(x, y);
  if (!target) return;
  const announced = new CustomEvent(TWO_FINGER_TAP_EVENT, { bubbles: true, cancelable: true, composed: true, detail: { x, y } });
  if (!target.dispatchEvent(announced)) return;
  const shared = { bubbles: true, cancelable: true, composed: true, clientX: x, clientY: y, button: 2, view: window };
  target.dispatchEvent(new PointerEvent("pointerdown", { ...shared, buttons: 2, pointerType: "mouse", isPrimary: true }));
  target.dispatchEvent(new PointerEvent("pointerup", { ...shared, buttons: 0, pointerType: "mouse", isPrimary: true }));
  target.dispatchEvent(new MouseEvent("contextmenu", { ...shared, buttons: 0 }));
}

/**
 * Starts the two-finger right click on the page. Safe to call more than once.
 * @returns {void}
 */
export function installTwoFingerRightClick() {
  if (pageTap) return;
  const tap = createTwoFingerTap();
  pageTap = tap;
  /** Tracker event of a touch pointer event. */
  const of = (event) => ({
    id: event.pointerId, x: event.clientX, y: event.clientY, time: event.timeStamp, onMap: Boolean(event.target?.closest?.(MAP_SELECTOR)),
  });
  /** Whether the event comes from a finger and not from this module. */
  const finger = (event) => event.isTrusted && event.pointerType === "touch";
  addEventListener("pointerdown", (event) => { if (finger(event)) tap.down(of(event)); }, true);
  addEventListener("pointermove", (event) => { if (finger(event)) tap.move(of(event)); }, true);
  addEventListener("pointercancel", (event) => { if (finger(event)) tap.cancel(of(event)); }, true);
  addEventListener("pointerup", (event) => {
    if (!finger(event)) return;
    const point = tap.up(of(event));
    // A tap of two fingers on a map is the map's own. Any other is sent after the handlers of the release itself, so
    // the right press meets a page with no finger down.
    if (point && !point.onMap) setTimeout(() => sendRightClick(point.x, point.y), 0);
  }, true);
}
