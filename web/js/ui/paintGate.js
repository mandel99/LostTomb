/**
 * Waiting for the game pictures of new interface parts. Frames and texts are drawn from the sprite
 * libraries asynchronously; while that runs, their elements carry a pending class and CSS keeps them
 * invisible. Screens and windows are revealed only once everything in them is drawn, so a window
 * appears in one piece like the original draws it into its back buffer.
 */

/** Class of a framed element whose picture is still being drawn. */
export const PAINT_PENDING = "paint-pending";
/** Class of a text element whose glyph pictures are still being drawn. */
export const TEXT_PENDING = "text-pending";

/** Longest wait for the pictures; anything later simply appears when it is ready. */
const LIMIT_MS = 2000;

/**
 * Resolves in the next rendering step, after the frame painter's resize observer (created earlier) has
 * run, but before the browser paints. Pictures already drawn are applied by then, so a part whose
 * pictures are all cached is revealed in the very frame it was added.
 */
function nextLayout() {
  return new Promise((resolve) => {
    const observer = new ResizeObserver(() => {
      observer.disconnect();
      resolve();
    });
    observer.observe(document.documentElement);
  });
}

/** Resolves at the next animation frame. */
function nextFrame() {
  return new Promise((resolve) => requestAnimationFrame(() => resolve()));
}

/** Resolves after `ms` milliseconds; a hidden page renders no frames, so the limit needs a timer too. */
function delay(ms) {
  return new Promise((resolve) => setTimeout(resolve, Math.max(0, ms)));
}

/** Whether an element takes up space on the page (hidden and empty elements are never drawn). */
function laidOut(element) {
  return element.offsetWidth > 0 || element.offsetHeight > 0;
}

/** Whether anything inside `root` is still being drawn or loaded. */
function busy(root) {
  for (const element of root.querySelectorAll(`.${PAINT_PENDING}, .${TEXT_PENDING}`)) if (laidOut(element)) return true;
  for (const image of root.querySelectorAll("img")) if (!image.complete && laidOut(image)) return true;
  return false;
}

/** Resolves once every frame, text and picture inside `root` is drawn (or after a time limit). */
export async function whenPainted(root, limit = LIMIT_MS) {
  const end = performance.now() + limit;
  await Promise.race([nextLayout(), delay(limit)]);
  // Later checks start at a frame, so each observer is delivered within its own rendering step.
  while (busy(root) && performance.now() < end) {
    await Promise.race([nextFrame().then(nextLayout), delay(end - performance.now())]);
  }
}
