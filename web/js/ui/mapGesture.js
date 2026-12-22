/**
 * Pointer gesture state machine of the city map: one pointer (mouse button or finger) scrolls the view or, in
 * the construction mode, drags a build; a second finger turns the gesture into a two-finger pan, and two fingers
 * lifted without moving are a two-finger tap (the touch stand-in for the R key of the original). Pure logic,
 * no DOM: the caller feeds pointer events in game pixels and carries out the returned actions.
 */

/** A pointer that moves less than this many game pixels between press and release is a tap. */
export const TAP_DISTANCE = 6;

/**
 * Creates the gesture tracker.
 * @param {{drawing: () => boolean, tapDistance?: number}} options `drawing` tells whether a drag builds (a building type is chosen)
 * @returns {{down: Function, move: Function, up: Function, cancel: Function, panning: () => boolean}} event handlers; each returns an array of actions
 */
export function createMapGesture({ drawing, tapDistance = TAP_DISTANCE }) {
  /** Active touch pointers by id. */
  const touches = new Map();
  /** The one-pointer press (scroll, tap or build drag), or null. */
  let drag = null;
  /** Centre of the last two-finger move, or null with fewer than two fingers. */
  let pan = null;
  /** A two-finger press that may end as a two-finger tap: the most fingers down and how far the centre moved. */
  let multi = null;

  /**
   * Mean position of the active touches.
   * @returns {{x: number, y: number}} centre
   */
  const centre = () => {
    let x = 0;
    let y = 0;
    for (const p of touches.values()) {
      x += p.x;
      y += p.y;
    }
    return { x: x / touches.size, y: y / touches.size };
  };

  /**
   * Forgets a touch; the two-finger pan ends when fewer than two fingers remain.
   * @param {number} id pointer id
   * @returns {boolean} whether the pointer was a known touch
   */
  const release = (id) => {
    if (!touches.delete(id)) return false;
    if (touches.size < 2) pan = null;
    return true;
  };

  /**
   * Ends a two-finger press when the last finger is lifted.
   * @param {boolean} cancelled true when the system cancelled the pointer
   * @returns {Array<object>} a two-finger tap action when the fingers stayed put
   */
  const endMulti = (cancelled) => {
    if (!multi || touches.size > 0) return [];
    const done = multi;
    multi = null;
    return !cancelled && done.fingers === 2 && done.moved < tapDistance ? [{ kind: "twoFingerTap" }] : [];
  };

  return {
    /**
     * A pointer went down.
     * @param {{id: number, type: string, button?: number, x: number, y: number, tile: object|null}} e event in game pixels
     * @returns {Array<object>} actions
     */
    down(e) {
      const actions = [];
      if (e.type === "touch") {
        touches.set(e.id, { x: e.x, y: e.y });
        if (touches.size > 1) {
          // A second finger turns the gesture into a pan: the first finger's tap or build is dropped.
          if (drag?.building) actions.push({ kind: "dragCancel" });
          // The first finger's movement before the second one came counts against a two-finger tap.
          multi = { fingers: Math.max(multi?.fingers ?? 0, touches.size), moved: multi?.moved ?? drag?.moved ?? 0 };
          drag = null;
          pan = centre();
          actions.push({ kind: "capture", id: e.id });
          return actions;
        }
      }
      if (e.button === 2) return actions;
      drag = { id: e.id, x: e.x, y: e.y, moved: 0, startTile: e.tile, building: false };
      actions.push({ kind: "capture", id: e.id });
      return actions;
    },

    /**
     * A pointer moved.
     * @param {{id: number, type: string, x: number, y: number, tile: object|null}} e event in game pixels
     * @returns {Array<object>} actions
     */
    move(e) {
      if (touches.has(e.id)) {
        const last = touches.get(e.id);
        if (multi) multi.moved += Math.abs(last.x - e.x) + Math.abs(last.y - e.y);
        touches.set(e.id, { x: e.x, y: e.y });
        if (touches.size > 1) {
          // Two fingers pan by the movement of their centre, every move event, pixel by pixel.
          const next = centre();
          const actions = pan ? [{ kind: "scroll", dx: pan.x - next.x, dy: pan.y - next.y }] : [];
          pan = next;
          return actions;
        }
      }
      if (drag?.id !== e.id) return e.type === "mouse" ? [{ kind: "hover", tile: e.tile }] : [];
      const dx = drag.x - e.x;
      const dy = drag.y - e.y;
      drag.moved += Math.abs(dx) + Math.abs(dy);
      if (drawing()) {
        drag.x = e.x;
        drag.y = e.y;
        if (drag.moved < tapDistance) return [];
        const actions = [];
        if (!drag.building) {
          drag.building = true;
          actions.push({ kind: "dragStart", tile: drag.startTile });
        }
        actions.push({ kind: "dragMove", tile: e.tile });
        return actions;
      }
      if (drag.moved < tapDistance) return [];
      drag.x = e.x;
      drag.y = e.y;
      return [{ kind: "scroll", dx, dy }];
    },

    /**
     * A pointer was lifted.
     * @param {{id: number, tile: object|null}} e event in game pixels
     * @returns {Array<object>} actions
     */
    up(e) {
      release(e.id);
      if (drag?.id !== e.id) return endMulti(false);
      const done = drag;
      drag = null;
      if (done.building) return [{ kind: "dragEnd", tile: e.tile }];
      return done.moved < tapDistance ? [{ kind: "tap", tile: e.tile }] : [];
    },

    /**
     * The system cancelled a pointer.
     * @param {{id: number}} e event
     * @returns {Array<object>} actions
     */
    cancel(e) {
      release(e.id);
      if (drag?.id !== e.id) return endMulti(true);
      const done = drag;
      drag = null;
      return done.building ? [{ kind: "dragCancel" }] : [];
    },

    /**
     * Whether a two-finger pan is running.
     * @returns {boolean} true with two or more fingers down
     */
    panning: () => pan !== null,
  };
}
