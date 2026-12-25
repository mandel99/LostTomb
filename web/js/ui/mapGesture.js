/**
 * Pointer gesture state machines of the city map. The mouse scrolls the view or drags a build with one button.
 * Fingers and pens have their own rules: one finger pans with inertia, moves the ghost of a single building or draws
 * a dragged tool, and two fingers always pan. Pure logic, no DOM: the caller feeds pointer events in game pixels,
 * asks for frames while `animating()` and carries out the returned actions.
 */
import { TILE_HALF_HEIGHT } from "../render/cityGeometry.js";

/** A mouse that moves less than this many game pixels between press and release is a tap. */
export const TAP_DISTANCE = 6;
/** A finger that stays within this many screen pixels of its press point is a tap. */
export const TOUCH_TAP_DISTANCE = 10;
/** Longest press in ms that counts as a tap without a tool. */
export const TAP_TIME = 500;
/** Smallest mean distance of the fingers from their centre, in screen pixels, at which a pinch zooms. */
export const PINCH_MIN_SPREAD = 20;
/** Height in game pixels of the ghost's tile above the finger: one and a half tiles. */
export const GHOST_LIFT = 1.5 * 2 * TILE_HALF_HEIGHT;
/** Distance in screen pixels from a view edge where a drawing finger scrolls the map. */
export const EDGE_MARGIN = 40;
/** Speed of the edge scroll in game pixels per ms. */
export const EDGE_SPEED = 0.4;
/** Longest frame in ms the edge scroll makes up for. */
const EDGE_FRAME_LIMIT = 50;
/** Time in ms in which the inertia speed falls to 1/e. */
export const INERTIA_DECAY = 325;
/** Inertia below this speed (game pixels per ms) stops. */
export const INERTIA_MIN_SPEED = 0.05;
/** Fastest inertia in game pixels per ms. */
const INERTIA_MAX_SPEED = 4;
/** The release speed is measured over this many last ms. */
const VELOCITY_WINDOW = 100;
/** A finger that rested this many ms before its release leaves no inertia. */
const REST_TIME = 50;
/** A drawing finger lifted within this many ms of the other one ends the two-finger pan, not the drawing. */
export const RESUME_GRACE = 150;
/** Vibration patterns in ms of an accepted and a refused placement. */
const PLACED_VIBRATION = Object.freeze([15]);
const REFUSED_VIBRATION = Object.freeze([40, 40, 40]);

/** What a single finger does, fixed when it goes down. */
const TouchMode = Object.freeze({ browse: "browse", ghost: "ghost", draw: "draw" });

/**
 * Vibration that answers a touch placement.
 * @param {boolean|undefined} placed the result of the tool: placed, refused, or undefined when nothing was tried
 * @returns {ReadonlyArray<number>|null} pattern for navigator.vibrate, or null for none
 */
export function placementVibration(placed) {
  if (placed === true) return PLACED_VIBRATION;
  return placed === false ? REFUSED_VIBRATION : null;
}

/**
 * Creates the gesture tracker of the map: the mouse and the touch tracker behind one set of handlers.
 * @param {{drawing: () => boolean, dragTool?: () => boolean, tileAt?: Function, view?: Function, scale?: () => number}} options
 *   `drawing` tells whether a tool is chosen, `dragTool` whether that tool is drawn by a drag; `tileAt(x, y)` gives the
 *   tile under a point in event pixels, `view()` the edges {left, top, right, bottom} of the map in event pixels, and
 *   `scale()` the screen pixels per game pixel
 * @returns {{down: Function, move: Function, up: Function, cancel: Function, frame: Function, animating: () => boolean,
 *   stop: () => void, longPress: () => boolean, panning: () => boolean}} handlers; the event ones return arrays of actions
 */
export function createMapGesture(options) {
  const mouse = createMouseGesture(options);
  const touch = createTouchGesture(options);
  /**
   * Tracker of a pointer type.
   * @param {{type: string}} e event
   * @returns {object} the tracker
   */
  const trackerOf = (e) => (e.type === "touch" || e.type === "pen" ? touch : mouse);
  return {
    down: (e) => trackerOf(e).down(e),
    move: (e) => trackerOf(e).move(e),
    up: (e) => trackerOf(e).up(e),
    cancel: (e) => trackerOf(e).cancel(e),
    frame: touch.frame,
    animating: touch.animating,
    stop: touch.stop,
    longPress: touch.longPress,
    panning: touch.panning,
  };
}

/**
 * Creates the mouse tracker: a press scrolls the view or drags a build, a press without movement is a tap.
 * @param {{drawing: () => boolean}} options `drawing` tells whether a drag builds
 * @returns {{down: Function, move: Function, up: Function, cancel: Function}} event handlers; each returns actions
 */
function createMouseGesture({ drawing }) {
  /** The press under way, or null. */
  let drag = null;
  return {
    /**
     * A button went down.
     * @param {{id: number, button?: number, x: number, y: number, tile: object|null}} e event in game pixels
     * @returns {Array<object>} actions
     */
    down(e) {
      if (e.button === 2) return [];
      drag = { id: e.id, x: e.x, y: e.y, moved: 0, startTile: e.tile, building: false };
      return [{ kind: "capture", id: e.id }];
    },

    /**
     * The mouse moved.
     * @param {{id: number, x: number, y: number, tile: object|null}} e event in game pixels
     * @returns {Array<object>} actions
     */
    move(e) {
      if (drag?.id !== e.id) return [{ kind: "hover", tile: e.tile }];
      const dx = drag.x - e.x;
      const dy = drag.y - e.y;
      drag.moved += Math.abs(dx) + Math.abs(dy);
      if (drawing()) {
        drag.x = e.x;
        drag.y = e.y;
        if (drag.moved < TAP_DISTANCE) return [];
        const actions = [];
        if (!drag.building) {
          drag.building = true;
          actions.push({ kind: "dragStart", tile: drag.startTile });
        }
        actions.push({ kind: "dragMove", tile: e.tile });
        return actions;
      }
      if (drag.moved < TAP_DISTANCE) return [];
      drag.x = e.x;
      drag.y = e.y;
      return [{ kind: "scroll", dx, dy }];
    },

    /**
     * The button was released.
     * @param {{id: number, tile: object|null}} e event
     * @returns {Array<object>} actions
     */
    up(e) {
      if (drag?.id !== e.id) return [];
      const done = drag;
      drag = null;
      if (done.building) return [{ kind: "dragEnd", tile: e.tile }];
      return done.moved < TAP_DISTANCE ? [{ kind: "tap", tile: e.tile }] : [];
    },

    /**
     * The system cancelled the pointer.
     * @param {{id: number}} e event
     * @returns {Array<object>} actions
     */
    cancel(e) {
      if (drag?.id !== e.id) return [];
      const done = drag;
      drag = null;
      return done.building ? [{ kind: "dragCancel" }] : [];
    },
  };
}

/**
 * Creates the finger tracker. Without a tool a finger pans, with inertia after its release; with a single building it
 * moves the ghost and places on release; with a dragged tool it draws. A second finger pauses a drawing and pans.
 * @param {object} options the options of createMapGesture
 * @returns {object} the handlers of createMapGesture
 */
function createTouchGesture({ drawing, dragTool = () => true, tileAt = () => null, view = () => null, scale = () => 1 }) {
  /** Fingers down by pointer id: position now and at the press. */
  const touches = new Map();
  /** The one-finger gesture, kept while a second finger pauses its drawing, or null. */
  let press = null;
  /** Centre of the last two-finger move, or null with fewer than two fingers. */
  let pan = null;
  /**
   * A press of several fingers that may end as a two- or three-finger tap: the most fingers down, the farthest a finger
   * went from where it was when the fingers came together (`moved`), how far the first finger had gone before that
   * (`before`), and the centre of the fingers.
   */
  let multi = null;
  /** Running inertia {vx, vy, time}, or null. */
  let inertia = null;
  /** Last positions of a panning finger, for its release speed. */
  let samples = [];
  /** Time of the last edge scroll frame, or null while no edge scrolls. */
  let edgeTime = null;

  /**
   * Mean position of the fingers.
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
   * Centre of the fingers and their mean distance from it, which a pinch changes.
   * @returns {{x: number, y: number, spread: number}} centre and spread
   */
  const grip = () => {
    const middle = centre();
    let spread = 0;
    for (const p of touches.values()) spread += Math.hypot(p.x - middle.x, p.y - middle.y);
    return { ...middle, spread: spread / touches.size };
  };

  /**
   * Distance of a finger from its press point.
   * @param {{x: number, y: number, downX: number, downY: number}} p finger
   * @returns {number} distance in screen pixels
   */
  const travel = (p) => Math.hypot(p.x - p.downX, p.y - p.downY) * scale();

  /**
   * Tile of the ghost for a finger: the one a little above it.
   * @param {{x: number, y: number}} p finger position
   * @returns {object|null} tile
   */
  const ghostTile = (p) => tileAt(p.x, p.y - GHOST_LIFT);

  /**
   * Direction in which a drawing finger scrolls: towards every edge it is near, unless it was pressed there and has
   * not moved closer to that edge.
   * @returns {{x: number, y: number}} -1, 0 or 1 per axis
   */
  const edgeDirection = () => {
    const none = { x: 0, y: 0 };
    const edges = press?.building && !press.paused ? view() : null;
    if (!edges) return none;
    const p = touches.get(press.id);
    const margin = EDGE_MARGIN / scale();
    /**
     * Direction along one axis.
     * @param {number} at finger position
     * @param {number} from press position
     * @param {number} low lower edge
     * @param {number} high upper edge
     * @returns {number} -1, 0 or 1
     */
    const along = (at, from, low, high) => {
      if (at < low + margin && at < from) return -1;
      return at > high - margin && at > from ? 1 : 0;
    };
    return { x: along(p.x, p.downX, edges.left, edges.right), y: along(p.y, p.downY, edges.top, edges.bottom) };
  };

  /**
   * Inertia of a panning finger at its release.
   * @param {number} time release time in ms
   * @returns {{vx: number, vy: number, time: number}|null} the inertia, or null for a slow or resting finger
   */
  const releaseInertia = (time) => {
    const recent = samples.filter((s) => time - s.time <= VELOCITY_WINDOW);
    const first = recent[0];
    const last = recent[recent.length - 1];
    if (!first || last.time <= first.time || time - last.time > REST_TIME) return null;
    const vx = (first.x - last.x) / (last.time - first.time);
    const vy = (first.y - last.y) / (last.time - first.time);
    const speed = Math.hypot(vx, vy);
    if (speed < INERTIA_MIN_SPEED) return null;
    const limit = Math.min(1, INERTIA_MAX_SPEED / speed);
    return { vx: vx * limit, vy: vy * limit, time };
  };

  /**
   * Goes on with the finger left after a two-finger pan: a paused drawing resumes, a free view keeps panning, and any
   * other tool waits for a new press.
   * @param {number} time time in ms
   * @returns {Array<object>} actions
   */
  const continueWithOne = (time) => {
    const [id, p] = touches.entries().next().value;
    if (press) {
      press.id = id;
      press.paused = false;
      press.resumedAt = time;
      return [{ kind: "dragMove", tile: tileAt(p.x, p.y) }];
    }
    if (!drawing()) {
      samples = [];
      press = { id, mode: TouchMode.browse, panned: true, x: p.x, y: p.y };
    }
    return [];
  };

  /**
   * Ends the one-finger gesture at its release.
   * @param {object} done the gesture
   * @param {{x: number, y: number, time: number, tile: object|null}} e release event
   * @returns {Array<object>} actions
   */
  const finish = (done, e) => {
    if (done.mode === TouchMode.ghost) return [{ kind: "tap", tile: ghostTile(e) }];
    if (done.mode === TouchMode.draw) {
      if (!done.building) return [{ kind: "tap", tile: e.tile }];
      // Both fingers lifted together: the pan is over and nothing may be committed.
      if (done.resumedAt !== undefined && e.time - done.resumedAt < RESUME_GRACE) return [{ kind: "dragCancel" }];
      return [{ kind: "dragEnd", tile: e.tile }];
    }
    if (done.panned) {
      inertia = releaseInertia(e.time);
      return [];
    }
    return !done.stoppedInertia && e.time - done.time <= TAP_TIME ? [{ kind: "tap", tile: e.tile }] : [];
  };

  return {
    /**
     * A finger went down.
     * @param {{id: number, button?: number, x: number, y: number, time: number, tile: object|null}} e event in game pixels
     * @returns {Array<object>} actions
     */
    down(e) {
      if (e.button === 2) return [];
      const stoppedInertia = inertia !== null;
      inertia = null;
      edgeTime = null;
      const moved = press ? travel(touches.get(press.id)) : 0;
      touches.set(e.id, { x: e.x, y: e.y, downX: e.x, downY: e.y, tapX: e.x, tapY: e.y });
      const actions = [{ kind: "capture", id: e.id }];
      if (touches.size > 1) {
        // A tap of several fingers is measured from where each finger was when the fingers came together.
        if (!multi) for (const p of touches.values()) Object.assign(p, { tapX: p.x, tapY: p.y });
        // The first finger's movement before the second one came counts against a two-finger tap.
        multi = { fingers: Math.max(multi?.fingers ?? 0, touches.size), moved: multi?.moved ?? 0, before: multi?.before ?? moved, time: multi?.time ?? e.time, centre: centre() };
        if (press?.building) press.paused = true;
        else press = null;
        pan = grip();
        return actions;
      }
      const mode = !drawing() ? TouchMode.browse : dragTool() ? TouchMode.draw : TouchMode.ghost;
      press = { id: e.id, mode, time: e.time, x: e.x, y: e.y, startTile: e.tile, stoppedInertia };
      samples = [{ x: e.x, y: e.y, time: e.time }];
      if (mode !== TouchMode.browse) actions.push({ kind: "hover", tile: mode === TouchMode.ghost ? ghostTile(e) : e.tile });
      return actions;
    },

    /**
     * A finger moved.
     * @param {{id: number, x: number, y: number, time: number, tile: object|null}} e event in game pixels
     * @returns {Array<object>} actions
     */
    move(e) {
      const p = touches.get(e.id);
      if (!p) return [];
      p.x = e.x;
      p.y = e.y;
      // How far the finger is from its place, not the length of its path: a finger that rests on the glass trembles.
      if (multi) multi.moved = Math.max(multi.moved, Math.hypot(p.x - p.tapX, p.y - p.tapY) * scale());
      if (touches.size > 1) {
        // Two fingers pan by the movement of their centre, every move event, pixel by pixel.
        const next = grip();
        const actions = [{ kind: "scroll", dx: pan.x - next.x, dy: pan.y - next.y }];
        // Fingers moving apart or together zoom the map about their centre, once they moved too far for a two-finger tap.
        if (Math.max(multi.moved, multi.before) >= TOUCH_TAP_DISTANCE && pan.spread * scale() >= PINCH_MIN_SPREAD && next.spread * scale() >= PINCH_MIN_SPREAD && next.spread !== pan.spread) {
          actions.push({ kind: "zoom", factor: next.spread / pan.spread, x: next.x, y: next.y });
        }
        pan = next;
        return actions;
      }
      if (!press) return [];
      const far = travel(p) >= TOUCH_TAP_DISTANCE;
      if (far) press.moved = true;
      if (press.mode === TouchMode.ghost) return [{ kind: "hover", tile: ghostTile(e) }];
      if (press.mode === TouchMode.draw) {
        if (press.building) return [{ kind: "dragMove", tile: e.tile }];
        if (!far) return [];
        press.building = true;
        return [{ kind: "dragStart", tile: press.startTile }, { kind: "dragMove", tile: e.tile }];
      }
      if (!press.panned && !far) return [];
      press.panned = true;
      const action = { kind: "scroll", dx: press.x - e.x, dy: press.y - e.y };
      press.x = e.x;
      press.y = e.y;
      samples = samples.filter((s) => e.time - s.time <= VELOCITY_WINDOW);
      samples.push({ x: e.x, y: e.y, time: e.time });
      return [action];
    },

    /**
     * A finger was lifted.
     * @param {{id: number, x: number, y: number, time: number, tile: object|null}} e event in game pixels
     * @returns {Array<object>} actions
     */
    up(e) {
      if (!touches.delete(e.id)) return [];
      edgeTime = null;
      pan = touches.size > 1 ? grip() : null;
      if (touches.size > 1) return [];
      if (touches.size === 1) return continueWithOne(e.time);
      const done = press;
      const fingers = multi;
      press = null;
      multi = null;
      const actions = done ? finish(done, e) : [];
      // A drag under way counts only the movement since the second finger came, and only a quick tap whose drag was not committed.
      const tapMoved = fingers ? Math.max(fingers.moved, done?.building ? 0 : fingers.before) : Infinity;
      const uncommitted = !done?.building || (actions[0]?.kind === "dragCancel" && e.time - fingers.time <= TAP_TIME);
      if (uncommitted && tapMoved < TOUCH_TAP_DISTANCE) {
        // Two fingers tapped together are the right mouse button at their centre; three turn the building being placed.
        if (fingers.fingers === 2) actions.push({ kind: "twoFingerTap", tile: tileAt(fingers.centre.x, fingers.centre.y) });
        else if (fingers.fingers === 3) actions.push({ kind: "threeFingerTap" });
      }
      return actions;
    },

    /**
     * The browser cancelled a finger: nothing is committed and the preview of a tool goes away.
     * @param {{id: number}} e event
     * @returns {Array<object>} actions
     */
    cancel(e) {
      if (!touches.delete(e.id)) return [];
      const tool = drawing() || press?.building;
      press = null;
      edgeTime = null;
      pan = touches.size > 1 ? grip() : null;
      // The fingers left can no longer make a two-finger tap.
      multi = touches.size > 0 ? { fingers: Infinity, moved: Infinity, before: Infinity } : null;
      return tool ? [{ kind: "dragCancel" }] : [];
    },

    /**
     * Advances the inertia and the edge scroll.
     * @param {number} now time in ms on the clock of the events
     * @returns {Array<object>} actions
     */
    frame(now) {
      if (inertia) {
        const decay = Math.exp(-Math.max(0, now - inertia.time) / INERTIA_DECAY);
        const reach = INERTIA_DECAY * (1 - decay);
        const action = { kind: "scroll", dx: inertia.vx * reach, dy: inertia.vy * reach };
        inertia = { vx: inertia.vx * decay, vy: inertia.vy * decay, time: Math.max(now, inertia.time) };
        if (Math.hypot(inertia.vx, inertia.vy) < INERTIA_MIN_SPEED) inertia = null;
        return [action];
      }
      const direction = edgeDirection();
      if (!direction.x && !direction.y) {
        edgeTime = null;
        return [];
      }
      const step = edgeTime === null ? 0 : EDGE_SPEED * Math.min(Math.max(0, now - edgeTime), EDGE_FRAME_LIMIT);
      edgeTime = now;
      // The tile is read before the scroll of this frame, so it follows the scroll of the last one.
      const p = touches.get(press.id);
      return [{ kind: "dragMove", tile: tileAt(p.x, p.y) }, { kind: "scroll", dx: direction.x * step, dy: direction.y * step }];
    },

    /**
     * Whether the caller must ask for frames.
     * @returns {boolean} true while inertia or an edge scroll runs
     */
    animating() {
      if (inertia) return true;
      const direction = edgeDirection();
      return direction.x !== 0 || direction.y !== 0;
    },

    /** Stops the inertia. */
    stop() {
      inertia = null;
    },

    /**
     * The browser reports a long press (its context menu event). A finger that rests on its press point gives its
     * gesture up to it; a moving finger or a second one keeps the gesture.
     * @returns {boolean} whether the long press may act as a right click
     */
    longPress() {
      if (touches.size === 0) return true;
      if (touches.size > 1 || !press || press.moved || press.panned) return false;
      press = null;
      return true;
    },

    /**
     * Whether a two-finger pan is running.
     * @returns {boolean} true with two or more fingers down
     */
    panning: () => pan !== null,
  };
}
