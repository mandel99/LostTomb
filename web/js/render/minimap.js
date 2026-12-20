/**
 * Minimap of the whole city: one pixel per map tile, turned like the main view, with the visible area outlined.
 * Clicking the minimap reports the map tile under the pointer, so the owner can centre the view there.
 */
import { MAP_SIDE, insideMap, rotateTile, unrotateTile } from "./cityGeometry.js";
import { TerrainFlag } from "./cityRenderer.js";

/** Colours of the minimap as 0xRRGGBB, by the kind of ground under a tile. */
export const MinimapColour = Object.freeze({
  sand: 0xd2b27a,
  building: 0x8a7c63,
  water: 0x2e6fa8,
  canal: 0x3c8fb0,
  road: 0x5a5a5a,
  tree: 0x2f5d2a,
  rock: 0x6b5e4e,
  meadow: 0x7da24a,
  outline: 0xffffff,
});

/**
 * Picks the minimap colour of one grid tile.
 * @param {number} buildingId building index of the tile (0 when empty)
 * @param {number} flags terrain flags of the tile
 * @returns {number} colour as 0xRRGGBB
 */
export function tileColour(buildingId, flags) {
  if (buildingId > 0) return MinimapColour.building;
  if (flags & TerrainFlag.water) return MinimapColour.water;
  if (flags & TerrainFlag.canal) return MinimapColour.canal;
  if (flags & TerrainFlag.road) return MinimapColour.road;
  if (flags & TerrainFlag.tree) return MinimapColour.tree;
  if (flags & TerrainFlag.rock) return MinimapColour.rock;
  if (flags & TerrainFlag.meadow) return MinimapColour.meadow;
  return MinimapColour.sand;
}

/** Draws and handles clicks for the minimap of a CityRenderer. */
export class Minimap {
  /** Click handler bound once in the constructor. */
  #onClick;

  /**
   * @param {HTMLCanvasElement} canvas minimap canvas; it is drawn with one pixel per map tile, scaled to fit
   * @param {import("./cityRenderer.js").CityRenderer} renderer renderer whose loaded city is shown
   */
  constructor(canvas, renderer) {
    this.canvas = canvas;
    this.ctx = canvas.getContext("2d");
    this.renderer = renderer;
    this.pickCallback = null;
    this.buffer = new OffscreenCanvas(MAP_SIDE, MAP_SIDE);
    this.bufferCtx = this.buffer.getContext("2d");
    this.image = this.bufferCtx.createImageData(MAP_SIDE, MAP_SIDE);
    this.#onClick = (event) => this.#pick(event);
    canvas.addEventListener("click", this.#onClick);
  }

  /**
   * Draws the city's ground and buildings, then the outline of the visible area.
   * @returns {void}
   */
  draw() {
    const { renderer } = this;
    if (!renderer.images) return;
    this.#paintGround();
    const width = this.canvas.width;
    const height = this.canvas.height;
    this.ctx.clearRect(0, 0, width, height);
    this.ctx.imageSmoothingEnabled = false;
    this.ctx.drawImage(this.buffer, 0, 0, width, height);
    this.#outline(width, height);
  }

  /**
   * Sets the function called with the map tile `{x, y}` after a click on the minimap.
   * @param {(tile: {x: number, y: number}) => void} cb callback; replaces the previous one
   * @returns {void}
   */
  onPick(cb) {
    this.pickCallback = cb;
  }

  /**
   * Stops listening for clicks and drops the callback.
   * @returns {void}
   */
  dispose() {
    this.canvas.removeEventListener("click", this.#onClick);
    this.pickCallback = null;
  }

  /**
   * Converts a click position into a map tile and reports it.
   * @param {MouseEvent} event click event on the minimap canvas
   * @returns {void}
   */
  #pick(event) {
    if (!this.pickCallback || !this.renderer.images) return;
    const rect = this.canvas.getBoundingClientRect();
    const a = Math.floor(((event.clientX - rect.left) / rect.width) * MAP_SIDE);
    const b = Math.floor(((event.clientY - rect.top) / rect.height) * MAP_SIDE);
    const tile = unrotateTile(a, b, this.renderer.orientation);
    if (insideMap(tile.x, tile.y)) this.pickCallback(tile);
  }

  /**
   * Writes one colour per tile into the buffer, turned by the city orientation.
   * @returns {void}
   */
  #paintGround() {
    const { renderer } = this;
    const data = this.image.data;
    for (let index = 0; index < MAP_SIDE * MAP_SIDE; index++) {
      const x = index % MAP_SIDE;
      const y = (index - x) / MAP_SIDE;
      const t = rotateTile(x, y, renderer.orientation);
      const colour = tileColour(renderer.buildingIds[index], renderer.terrain ? renderer.terrain[index] : 0);
      const p = (t.b * MAP_SIDE + t.a) * 4;
      data[p] = (colour >> 16) & 255;
      data[p + 1] = (colour >> 8) & 255;
      data[p + 2] = colour & 255;
      data[p + 3] = 255;
    }
    this.bufferCtx.putImageData(this.image, 0, 0);
  }

  /**
   * Outlines the area the main view shows, in minimap pixels.
   * @param {number} width minimap canvas width
   * @param {number} height minimap canvas height
   * @returns {void}
   */
  #outline(width, height) {
    const corners = this.renderer.visibleQuad().map((tile) => {
      const t = rotateTile(tile.x, tile.y, this.renderer.orientation);
      return { x: ((t.a + 0.5) / MAP_SIDE) * width, y: ((t.b + 0.5) / MAP_SIDE) * height };
    });
    const ctx = this.ctx;
    ctx.beginPath();
    corners.forEach((c, i) => (i === 0 ? ctx.moveTo(c.x, c.y) : ctx.lineTo(c.x, c.y)));
    ctx.closePath();
    ctx.strokeStyle = `#${MinimapColour.outline.toString(16).padStart(6, "0")}`;
    ctx.lineWidth = 1;
    ctx.stroke();
  }
}
