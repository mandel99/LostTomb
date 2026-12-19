/**
 * Draws the city map on a <canvas> in isometric projection.
 * Placeholder diamonds for now; sprites come from js/assets once the loaders exist.
 */

/** Size of one isometric tile in screen pixels (original game tile footprint). */
export const TILE_WIDTH = 60;
export const TILE_HEIGHT = 30;

/** Converts map tile coordinates to screen pixels, relative to the camera. */
export function tileToScreen(x, y, camera) {
  return {
    sx: (x - y) * (TILE_WIDTH / 2) - camera.x,
    sy: (x + y) * (TILE_HEIGHT / 2) - camera.y,
  };
}

/** Converts screen pixels back to the tile under them (rounded down). */
export function screenToTile(sx, sy, camera) {
  const px = sx + camera.x;
  const py = sy + camera.y;
  return {
    x: Math.floor(px / TILE_WIDTH + py / TILE_HEIGHT),
    y: Math.floor(py / TILE_HEIGHT - px / TILE_WIDTH),
  };
}

/** Owns one canvas and redraws the map from the game state. */
export class MapCanvas {
  constructor(canvas) {
    this.canvas = canvas;
    this.ctx = canvas.getContext("2d");
    this.camera = { x: 0, y: 0 };
  }

  /** Matches the canvas bitmap to its CSS size. */
  resize() {
    this.canvas.width = this.canvas.clientWidth;
    this.canvas.height = this.canvas.clientHeight;
  }

  /** Draws every tile of the map as a placeholder diamond. */
  draw(state) {
    const { ctx, camera } = this;
    const { width, height } = state.map;
    ctx.clearRect(0, 0, this.canvas.width, this.canvas.height);
    ctx.strokeStyle = "#6b5a3a";
    for (let y = 0; y < height; y++) {
      for (let x = 0; x < width; x++) {
        const { sx, sy } = tileToScreen(x, y, camera);
        ctx.beginPath();
        ctx.moveTo(sx, sy);
        ctx.lineTo(sx + TILE_WIDTH / 2, sy + TILE_HEIGHT / 2);
        ctx.lineTo(sx, sy + TILE_HEIGHT);
        ctx.lineTo(sx - TILE_WIDTH / 2, sy + TILE_HEIGHT / 2);
        ctx.closePath();
        ctx.stroke();
      }
    }
  }
}
