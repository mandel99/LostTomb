/**
 * Fixed-step game loop: the simulation advances in whole ticks, rendering runs every frame.
 */

/** Milliseconds per simulation tick at normal game speed. */
export const TICK_MS = 50;

/**
 * Starts the loop; `update(tick)` runs once per elapsed tick, `render()` once per frame.
 * Returns a function that stops the loop.
 */
export function startGameLoop({ update, render, getSpeed = () => 1 }) {
  let last = performance.now();
  let pending = 0;
  let frame = 0;
  let running = true;

  /** Advances accumulated ticks and draws one frame. */
  function step(now) {
    if (!running) return;
    pending += (now - last) * getSpeed();
    last = now;
    while (pending >= TICK_MS) {
      update();
      pending -= TICK_MS;
    }
    render();
    frame = requestAnimationFrame(step);
  }

  frame = requestAnimationFrame(step);
  return () => {
    running = false;
    cancelAnimationFrame(frame);
  };
}
