/**
 * Two fingers tapped together are the right mouse button on a touch screen. The city and editor maps read the tap
 * from their own gesture tracker (mapGesture.js); this module covers everything else: it follows the fingers on the
 * page and, once two of them went down and up again without moving, sends the events of a right mouse press at
 * the point between them, so every window, menu and button answers as it does to the mouse.
 */

/** Longest time from the first finger down to the last finger up, in milliseconds. */
export const TWO_FINGER_TAP_TIME = 500;
/** Farthest a finger may move from its press point, in screen pixels. */
export const TWO_FINGER_TAP_DISTANCE = 10;
/** The maps that read the tap themselves. */
const MAP_SELECTOR = ".map-canvas";

/**
 * Follows the touch pointers and tells when a press of exactly two fingers ended as a tap.
 * @returns {{down: (e: object) => void, move: (e: object) => void, up: (e: object) => {x: number, y: number} | null,
 *   cancel: (e: object) => void}} tracker; events are {id, x, y, time}; `up` returns the point between the fingers
 */
export function createTwoFingerTap() {
  /** Fingers down by pointer id: the press point. */
  const fingers = new Map();
  /** The press under way: start time, press points, most fingers down and whether it can still be a tap. */
  let press = null;
  return {
    down(e) {
      if (fingers.size === 0) press = { time: e.time, points: [], most: 0, valid: true };
      fingers.set(e.id, { x: e.x, y: e.y });
      press.points.push({ x: e.x, y: e.y });
      press.most = Math.max(press.most, fingers.size);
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
      return { x: (done.points[0].x + done.points[1].x) / 2, y: (done.points[0].y + done.points[1].y) / 2 };
    },
    cancel(e) {
      fingers.delete(e.id);
      if (press) press.valid = false;
      if (fingers.size === 0) press = null;
    },
  };
}

/**
 * Sends the events of a right mouse press and release at a point of the page: press, release, then the context
 * menu event that the windows and the step back listen to.
 * @param {number} x client x
 * @param {number} y client y
 * @returns {void}
 */
function sendRightClick(x, y) {
  const target = document.elementFromPoint(x, y);
  if (!target || target.closest(MAP_SELECTOR)) return;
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
  if (installTwoFingerRightClick.active) return;
  installTwoFingerRightClick.active = true;
  const tap = createTwoFingerTap();
  /** Tracker event of a touch pointer event. */
  const of = (event) => ({ id: event.pointerId, x: event.clientX, y: event.clientY, time: event.timeStamp });
  /** Whether the event comes from a finger and not from this module. */
  const finger = (event) => event.isTrusted && event.pointerType === "touch";
  addEventListener("pointerdown", (event) => { if (finger(event)) tap.down(of(event)); }, true);
  addEventListener("pointermove", (event) => { if (finger(event)) tap.move(of(event)); }, true);
  addEventListener("pointercancel", (event) => { if (finger(event)) tap.cancel(of(event)); }, true);
  addEventListener("pointerup", (event) => {
    if (!finger(event)) return;
    const point = tap.up(of(event));
    // After the handlers of the release itself, so the right press meets a page with no finger down.
    if (point) setTimeout(() => sendRightClick(point.x, point.y), 0);
  }, true);
}
