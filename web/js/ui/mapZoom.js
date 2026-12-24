/**
 * Zoom of the city and editor map (not in the original): the limits of the zoom and the rule that keeps a zoom inside
 * them. The view is zoomed by sizing the canvas in fewer or more game pixels, so the renderer draws a smaller or
 * larger part of the map with its usual rules.
 */

/** Closest zoom: a game pixel is this many times its plain size. */
export const MAX_MAP_ZOOM = 3;
/** Farthest zoom allowed on any map. */
export const MIN_MAP_ZOOM = 0.5;
/** Zoom step of one notch of the mouse wheel. */
const WHEEL_ZOOM_STEP = 1.1;
/** Distances that one wheel notch reports in pixels and in lines, by the deltaMode of the event. */
const NOTCH_PIXELS = 100;
const NOTCH_LINES = 3;
/** Most notches one wheel event may count. */
const MAX_NOTCHES = 3;
/** A zoom this close to the plain view becomes the plain view, which shows the pictures pixel for pixel. */
const PLAIN_SNAP = 0.04;

/**
 * Limits of the zoom for a view: zooming out ends where the view would be larger than the part of the map the camera
 * may show, and never passes the plain view on a map smaller than it.
 * @param {{width: number, height: number}} plain size of the plain (unzoomed) view in game pixels
 * @param {{width: number, height: number, top?: number} | null} largest largest view the map allows below the top bar and
 *   the height of that bar in the plain view, or null when unknown
 * @returns {{min: number, max: number}} smallest and largest zoom
 */
export function mapZoomLimits(plain, largest) {
  if (!largest || largest.width <= 0 || largest.height <= 0) return { min: 1, max: MAX_MAP_ZOOM };
  const fits = Math.max(plain.width / largest.width, (plain.height - (largest.top ?? 0)) / largest.height, MIN_MAP_ZOOM);
  return { min: Math.min(1, fits), max: MAX_MAP_ZOOM };
}

/**
 * Zoom factor of a wheel event: a wheel notch is one step, the many small events of a touchpad are parts of one.
 * @param {{deltaY: number, deltaMode: number}} event wheel event
 * @returns {{factor: number, notch: boolean}} the factor, and whether the event is a whole notch, which may snap
 */
export function wheelZoom(event) {
  const notches = event.deltaMode === 0 ? event.deltaY / NOTCH_PIXELS : event.deltaMode === 1 ? event.deltaY / NOTCH_LINES : event.deltaY;
  const bounded = Math.max(-MAX_NOTCHES, Math.min(MAX_NOTCHES, notches));
  return { factor: WHEEL_ZOOM_STEP ** -bounded, notch: Math.abs(bounded) > 1 / 2 };
}

/**
 * Scroll that keeps a map point in its place while the canvas takes a new size. The camera is the centre of the canvas,
 * so the distance of the point from the centre changes with the size.
 * @param {number} share place of the point along the axis of the canvas, 0 to 1
 * @param {number} before canvas size before the zoom in game pixels
 * @param {number} after canvas size after the zoom in game pixels
 * @returns {number} scroll along the axis in game pixels
 */
export function zoomScroll(share, before, after) {
  return (share - 1 / 2) * (before - after);
}

/**
 * Keeps a zoom inside its limits.
 * @param {number} zoom wanted zoom
 * @param {{min: number, max: number}} limits limits from mapZoomLimits
 * @param {boolean} [snap] whether a zoom close to the plain view becomes the plain view (a wheel notch, the end of a pinch)
 * @returns {number} the allowed zoom
 */
export function limitMapZoom(zoom, limits, snap = false) {
  const inside = Math.min(limits.max, Math.max(limits.min, Number.isFinite(zoom) ? zoom : 1));
  return snap && Math.abs(inside - 1) < PLAIN_SNAP ? 1 : inside;
}
