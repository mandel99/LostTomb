/**
 * The hailstorm over the elements that stand on the map canvas. The native effect changes the pixels of the finished frame
 * (game/runtime/GraphicsRefresh.c GraphicsRefreshScreen, game/runtime/FramePixelEffectLive.c FramePixelEffectLive), so
 * an open window, a menu and a tooltip in the map area turn grey or are strewn with specks together with the city.
 * The map canvas takes the effect on its own pixels (js/render/hailEffect.js); here the same numbers are laid on the page
 * elements: a flash step as an SVG filter cut to the map area, the hail as a half black canvas with the specks.
 */
import { CHANNEL_MAX, flashLevel } from "../render/hailEffect.js";

const SVG = "http://www.w3.org/2000/svg";
/** Rows at the top of the frame that the native effect leaves alone. */
const TOP_ROWS = 30;
/** Levels of a colour channel of the native 16-bit frame. */
const LEVELS = CHANNEL_MAX + 1;
/** Windows, menus, banners and tooltips that can stand on the map. */
const COVERS = "dialog[open], .city-dropdown, .city-build-popup, .city-overlay-menu, .city-hint, .city-paused, .city-mission-status, .game-tooltip";

/**
 * Table of the filter step that cuts a channel to the 32 levels of the native frame. Each entry stands a quarter above its
 * level, so that the mean of two channels falls inside one entry of flashTable.
 * @returns {number[]} channel values between 0 and 1
 */
export function levelTable() {
  return Array.from({ length: LEVELS }, (_, level) => (level + 0.25) / LEVELS);
}

/**
 * Grey levels before the first step of a flash: each level is its own.
 * @returns {number[]} result level by the level of the picture under the effect
 */
export function plainLevels() {
  return Array.from({ length: LEVELS }, (_, level) => level);
}

/**
 * Table of the filter step that turns the mean of red and blue into the grey of the flash after all its steps so far.
 * @param {number[]} levels result level by the level of the picture (plainLevels, then flashLevel for each step)
 * @returns {number[]} grey values between 0 and 1, by the sum of the red and the blue level
 */
export function flashTable(levels) {
  return Array.from({ length: LEVELS * 2 }, (_, sum) => levels[sum >> 1] / CHANNEL_MAX);
}

/**
 * Part of the map area that the effect changes, in the coordinates of an element.
 * @param {{left: number, top: number, right: number, bottom: number}} map screen rectangle of the map canvas
 * @param {{left: number, top: number}} box screen rectangle of the element
 * @param {number} scale screen pixels per game pixel of the top bar
 * @returns {{x: number, y: number, width: number, height: number}} the area, from the corner of the element
 */
export function effectArea(map, box, scale) {
  const top = map.top + TOP_ROWS * scale;
  return { x: map.left - box.left, y: top - box.top, width: Math.max(0, map.right - map.left), height: Math.max(0, map.bottom - top) };
}

/**
 * Makes an SVG element.
 * @param {string} name element name
 * @param {object} attributes attribute values
 * @param {...Element} children child elements
 * @returns {SVGElement} the element
 */
function svg(name, attributes, ...children) {
  const node = document.createElementNS(SVG, name);
  for (const [key, value] of Object.entries(attributes)) node.setAttribute(key, String(value));
  node.append(...children);
  return node;
}

/**
 * Filter step that maps red, green and blue through one table.
 * @param {number[]} table values between 0 and 1
 * @param {object} attributes further attributes of the step
 * @returns {SVGElement} the step
 */
function tableStep(table, attributes) {
  const tableValues = table.map((value) => value.toFixed(5)).join(" ");
  return svg("feComponentTransfer", attributes, ...["feFuncR", "feFuncG", "feFuncB"].map((name) => svg(name, { type: "discrete", tableValues })));
}

/**
 * Filter of a flash inside an area; the rest of the element keeps its picture.
 * @param {string} id id of the filter
 * @param {{x: number, y: number, width: number, height: number}} area area of the effect
 * @param {number[]} table flashTable of the steps so far
 * @param {Array<{x: number, y: number, width: number, height: number}>} fresh areas inside it that went through fewer steps
 * @param {number[]} freshTable flashTable of the steps of those areas
 * @returns {SVGElement} the filter
 */
function flashFilter(id, area, table, fresh, freshTable) {
  const everything = { x: "-200%", y: "-200%", width: "500%", height: "500%" };
  const mean = "0.5 0 0.5 0 0";
  return svg("filter", { id, ...everything, "color-interpolation-filters": "sRGB" },
    svg("feFlood", { ...area, "flood-color": "#000", result: "area" }),
    tableStep(levelTable(), { in: "SourceGraphic" }),
    svg("feColorMatrix", { type: "matrix", values: `${mean} ${mean} ${mean} 0 0 0 1 0`, result: "mean" }),
    tableStep(table, { in: "mean", result: "grey" }),
    svg("feComposite", { in: "grey", in2: "area", operator: "in", result: "flash" }),
    svg("feComposite", { in: "SourceGraphic", in2: "area", operator: "out", result: "rest" }),
    ...(fresh.length === 0 ? [] : [tableStep(freshTable, { in: "mean", result: "freshGrey" })]),
    ...fresh.flatMap((part, index) => [
      svg("feFlood", { ...part, "flood-color": "#000", result: `part${index}` }),
      svg("feComposite", { in: "freshGrey", in2: `part${index}`, operator: "in" }),
      svg("feComposite", { in2: "area", operator: "in", result: `fresh${index}` }),
    ]),
    svg("feMerge", {}, svg("feMergeNode", { in: "rest" }), svg("feMergeNode", { in: "flash" }),
      ...fresh.map((_, index) => svg("feMergeNode", { in: `fresh${index}` }))));
}

/**
 * Lays the hailstorm on the page elements over a map canvas.
 * @param {HTMLCanvasElement} canvas the map canvas
 * @param {() => number} scaleOf screen pixels per game pixel of the map
 * @param {() => number} [barScaleOf] screen pixels per game pixel of the top bar, which a zoomed map does not share
 * @returns {{flash: (brightness: number) => void, hail: (phases: number[], isSpeck: (x: number, phase: number) => boolean) => void,
 *   clear: () => void, redrawButtons: () => void}}
 *   the effect: one more step of a flash, a frame of hail from the speck phase of each row, the plain picture, and the next
 *   frame of an open popup, which draws its buttons again and leaves its panel as the flash made it (native
 *   PopupMessageDrawForeground)
 */
export function hailCovers(canvas, scaleOf, barScaleOf = scaleOf) {
  let levels = plainLevels();
  let buttonLevels = null;
  let shown = 0;
  let filtered = [];
  let filters = null;
  let specks = null;
  const covers = () => [...document.querySelectorAll(COVERS)].filter((node) => node.getClientRects().length > 0);
  /** Takes the effect off the elements; the levels stay. */
  const uncover = () => {
    for (const node of filtered) {
      node.style.filter = "";
      node.classList.remove("hail-flash");
    }
    filtered = [];
    filters?.remove();
    filters = null;
    specks?.remove();
    specks = null;
  };
  const clear = () => {
    uncover();
    levels = plainLevels();
    buttonLevels = null;
  };
  return {
    clear,
    redrawButtons() {
      buttonLevels = plainLevels();
    },
    flash(brightness) {
      uncover();
      levels = levels.map((level) => flashLevel(level, brightness));
      buttonLevels = buttonLevels?.map((level) => flashLevel(level, brightness)) ?? null;
      shown += 1;
      const map = canvas.getBoundingClientRect();
      const table = flashTable(levels);
      const buttonTable = buttonLevels ? flashTable(buttonLevels) : [];
      filtered = covers();
      if (filtered.length === 0) return;
      filters = svg("svg", { width: 0, height: 0, "aria-hidden": "true", style: "position:absolute" });
      filtered.forEach((node, index) => {
        // A new id each step: a browser may keep the picture of a filter whose content changed.
        const id = `hail-flash-${shown}-${index}`;
        const box = node.getBoundingClientRect();
        const buttons = buttonLevels ? [...node.querySelectorAll("button")].map((button) => button.getBoundingClientRect()) : [];
        const parts = buttons.map(({ left, top, width, height }) => ({ x: left - box.left, y: top - box.top, width, height }));
        filters.append(flashFilter(id, effectArea(map, box, barScaleOf()), table, parts, buttonTable));
        node.style.filter = `url("#${id}")`;
        node.classList.add("hail-flash");
      });
      document.body.append(filters);
    },
    hail(phases, isSpeck) {
      clear();
      const nodes = covers();
      if (nodes.length === 0) return;
      const map = canvas.getBoundingClientRect();
      const scale = scaleOf();
      const firstRow = Math.round((TOP_ROWS * barScaleOf()) / scale);
      specks = document.createElement("canvas");
      specks.className = "map-canvas city-hail";
      specks.width = canvas.width;
      specks.height = canvas.height;
      const context = specks.getContext("2d");
      for (const node of nodes) {
        const box = node.getBoundingClientRect();
        const left = Math.max(0, Math.round((box.left - map.left) / scale));
        const top = Math.max(firstRow, Math.round((box.top - map.top) / scale));
        const right = Math.min(canvas.width, Math.round((box.right - map.left) / scale));
        const bottom = Math.min(canvas.height, Math.round((box.bottom - map.top) / scale));
        if (right <= left || bottom <= top) continue;
        context.clearRect(left, top, right - left, bottom - top);
        context.fillStyle = "rgb(0 0 0 / 0.5)";
        context.fillRect(left, top, right - left, bottom - top);
        context.fillStyle = "#fff";
        for (let y = top; y < bottom; y += 1) {
          for (let x = left; x < right; x += 1) if (isSpeck(x, phases[y])) context.fillRect(x, y, 1, 1);
        }
      }
      canvas.after(specks);
    },
  };
}
