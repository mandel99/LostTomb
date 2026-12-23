/**
 * The mouse at the edges of the screen, for the windows that scroll their map there (CameraScrollDirection). A cursor
 * that leaves the browser window stays on the edge it crossed, as the original's cursor stays on the screen edge.
 */

/**
 * Follows the mouse until the signal ends.
 * @param {AbortSignal} signal ends the tracking
 * @returns {{x: number, y: number, active: boolean}} live cursor in page pixels; inactive until the mouse moves
 */
export function trackEdgeCursor(signal) {
  const cursor = { x: -1, y: -1, active: false };
  addEventListener("pointermove", (event) => {
    if (event.pointerType !== "mouse") return;
    Object.assign(cursor, { x: event.clientX, y: event.clientY, active: true });
  }, { signal });
  document.addEventListener("mouseout", (event) => {
    if (event.relatedTarget !== null || !cursor.active) return;
    const right = innerWidth - 1;
    const bottom = innerHeight - 1;
    const x = Math.min(Math.max(event.clientX, 0), right);
    const y = Math.min(Math.max(event.clientY, 0), bottom);
    const edges = [x, right - x, y, bottom - y];
    const nearest = edges.indexOf(Math.min(...edges));
    cursor.x = nearest === 0 ? 0 : nearest === 1 ? right : x;
    cursor.y = nearest === 2 ? 0 : nearest === 3 ? bottom : y;
  }, { signal });
  addEventListener("blur", () => { cursor.active = false; }, { signal });
  return cursor;
}

/**
 * Scroll step of a cursor: the first or last pixel of an axis scrolls that way.
 * @param {{x: number, y: number, active: boolean}} cursor cursor in page pixels
 * @param {number} width page width in pixels
 * @param {number} height page height in pixels
 * @returns {{x: number, y: number}} -1, 0 or 1 on each axis
 */
export function edgeStep(cursor, width, height) {
  if (!cursor.active) return { x: 0, y: 0 };
  return {
    x: cursor.x < 1 ? -1 : cursor.x >= width - 1 ? 1 : 0,
    y: cursor.y < 1 ? -1 : cursor.y >= height - 1 ? 1 : 0,
  };
}
