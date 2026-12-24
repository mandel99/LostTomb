/**
 * Drawing of the empire map in the editor (EmpireMapDrawLive in the editor window): the objects with their names, the
 * selection, all routes and the points of the selected one.
 */
import { el, place } from "../../dom.js";
import { cityScreenSize } from "../../uiTextures.js";
import { FontColour, GameFont } from "../../gameFont.js";
import { gameText } from "../../advisors/advisorPage.js";
import { namePlacement, nextSpriteFrame, pathPosition } from "../../empire/empireWindow.js";
import { EmpireObjectKind, EmpireRouteKind, isTradingCity } from "../../../sim/empire.js";
import { EmpireTool, LABEL_SIZE } from "../../../sim/editor/scenario/empireEditor.js";

/** Size of the visible map. */
export const VIEW = Object.freeze({
  /** @returns {number} width between the side borders */
  get width() { return cityScreenSize.width - 32; },
  /** @returns {number} height above the bottom panel */
  get height() { return cityScreenSize.height - 146; },
});
/** Text groups of the city names (and the classical ones) and of the labels. */
export const CityNames = Object.freeze({ Egyptian: 195, Classical: 21 });
export const LABEL_TEXTS = 196;
/** Native text positions lie three pixels under the glyph tops. */
const TEXT_DROP = 3;
const LABEL_COLOUR = 43786;
const WHITE = 65535;
const RED = 63488;
/** Selection rectangle: its margin, the length of a dash, the frames of a blink step and its colours in turn. */
const SELECTION_MARGIN = 4;
const DASH = 4;
const DASH_COLOURS = Object.freeze(["white", "red", "black"]);

/**
 * Text group of the city names.
 * @param {object} context render context
 * @returns {number} the group
 */
export function cityNameGroup(context) {
  return context.settings?.classicalNames ? CityNames.Classical : CityNames.Egyptian;
}

/**
 * Position an object is drawn at: the second one on the expanded empire map.
 * @param {object} object empire object
 * @param {boolean} expanded whether the scenario uses the expanded map
 * @returns {{x: number, y: number}} the position on the map
 */
export function objectPosition(object, expanded) {
  return expanded ? { x: object.secondaryX, y: object.secondaryY } : { x: object.x, y: object.y };
}

/**
 * Text on the map.
 * @param {string} value the text
 * @param {number} x left in the view
 * @param {number} y native top in the view
 * @param {number} colour RGB565 colour
 * @param {number} [width] width to centre in
 * @param {string} [font] font name
 * @returns {HTMLElement} the node
 */
function mapText(value, x, y, colour, width = 0, font = "Small") {
  const node = place(el("span", { class: width ? "empire-label" : "empire-name", "data-font": font, "data-colour": String(colour) }, value), x, y - TEXT_DROP,
    ...(width ? [width] : []));
  if (width) node.style.textAlign = "center";
  return node;
}

/**
 * Placed objects in the order they are drawn: the table ends at its first free slot.
 * @param {object[]} objects empire objects
 * @returns {object[]} the objects
 */
export function drawnObjects(objects) {
  const end = objects.findIndex((object) => object.inUse === 0);
  return end < 0 ? objects : objects.slice(0, end);
}

/**
 * Draws the selection rectangle in dashes of three colours (GraphicsDrawDashedRect).
 * @param {CanvasRenderingContext2D} ctx canvas context
 * @param {{x: number, y: number, width: number, height: number}} rect rectangle in the view
 * @param {number} blink colour the dashes start with
 * @returns {void}
 */
function dashedRect(ctx, { x, y, width, height }, blink) {
  let step = 0;
  const draw = (length, at) => {
    for (let i = 0; i < length; i += 1, step += 1) {
      ctx.fillStyle = DASH_COLOURS[(blink + Math.trunc(step / DASH)) % DASH_COLOURS.length];
      ctx.fillRect(...at(i), 1, 1);
    }
  };
  draw(width, (i) => [x + i, y]);
  draw(width, (i) => [x + i, y + height - 1]);
  draw(height, (i) => [x, y + i]);
  draw(height, (i) => [x + width - 1, y + i]);
}

/**
 * Paints the objects on the lower canvas and places their names.
 * @param {object} view window view
 * @param {boolean} [names] false keeps the names as they are
 * @returns {void}
 */
export function paintObjects(view, names = true) {
  const { canvas, labels, art, context, scenario } = view;
  const ctx = canvas?.getContext("2d");
  if (!ctx) return;
  const { objects, scroll } = scenario.empire;
  const nameGroup = cityNameGroup(context);
  ctx.clearRect(0, 0, VIEW.width, VIEW.height);
  if (art.background) ctx.drawImage(art.background, -scroll.x, -scroll.y);
  const nodes = [];
  for (const object of drawnObjects(objects)) {
    // The native draws every object at its first position, only the selection moves with the expanded map.
    const x = object.x - scroll.x;
    const y = object.y - scroll.y;
    if (object.kind === EmpireObjectKind.Label) {
      const label = gameText(context, LABEL_TEXTS, object.nameId);
      nodes.push(mapText(label, x, y, 0, LABEL_SIZE.width), mapText(label, x - 1, y - 1, LABEL_COLOUR, LABEL_SIZE.width));
      continue;
    }
    if (object.kind > EmpireObjectKind.InvasionPoint) continue;
    if (object.kind === EmpireObjectKind.InvasionPoint) {
      nodes.push(mapText(`@${object.invasionPathId} `, x - 8, y - 10, 0), mapText(`@${object.invasionPathId} `, x - 9, y - 9, WHITE),
        mapText(`@${object.invasionYears} `, x + 16, y - 10, 0), mapText(`@${object.invasionYears} `, x + 15, y - 9, RED));
    }
    const picture = art.picture(object.imageId);
    if (picture) ctx.drawImage(picture, x, y);
    if (object.kind !== EmpireObjectKind.City || object.imageId === 0) continue;
    const size = art.sizeOf(object.imageId);
    const banner = isTradingCity(object.cityType) ? art.banners[object.animationFrame] : null;
    if (banner) ctx.drawImage(banner, x + Math.trunc(size.width / 2), y + size.height - banner.height);
    const at = namePlacement(object.textAlign, size, x, y, view.nameWidth(object.nameId));
    nodes.push(mapText(gameText(context, nameGroup, object.nameId), at.left, at.top, FontColour.CityName));
  }
  if (names) labels.replaceChildren(...nodes);
}

/**
 * Paints the selection, the routes and the marker that travels the selected route.
 * @param {object} view window view
 * @returns {void}
 */
export function paintRoutes(view) {
  const { overlay, art, scenario, editor } = view;
  const ctx = overlay?.getContext("2d");
  if (!ctx) return;
  const { objects, routes, scroll } = scenario.empire;
  ctx.clearRect(0, 0, VIEW.width, VIEW.height);
  const selected = objects[editor.selected];
  if (selected.inUse !== 0) {
    const at = objectPosition(selected, scenario.metadata.empireExpanded !== 0);
    const { width, height } = art.sizeOf(selected.imageId);
    const size = selected.kind === EmpireObjectKind.Label ? LABEL_SIZE : { width: width + 2 * SELECTION_MARGIN, height: height + 2 * SELECTION_MARGIN };
    dashedRect(ctx, { x: at.x - scroll.x - SELECTION_MARGIN, y: at.y - scroll.y - SELECTION_MARGIN, ...size }, view.blink);
  }
  const draw = (picture, point) => { if (picture && point) ctx.drawImage(picture, point.x - scroll.x, point.y - scroll.y); };
  const editing = editor.tool === EmpireTool.NewRoute || editor.tool === EmpireTool.Routes;
  routes.forEach((route, index) => {
    if (route.points.length < 2) route.inUse = 0;
    if (route.inUse === 0) return;
    for (const point of route.path) draw(art.dot, point);
    if (!editing || index !== editor.route) return;
    if (route.path.length > 0) for (const point of route.points) draw(art.point, point);
    draw(route.kind === EmpireRouteKind.Sea ? art.ship : art.land, pathPosition(route.path, view.progress, 0));
  });
}

/**
 * Advances the banners of the trading cities.
 * @param {object} view window view
 * @param {Uint8Array} due due updates of each speed slot
 * @returns {boolean} true when one changed
 */
export function advanceBanners(view, due) {
  const animation = view.art.bannerAnimation;
  if (!animation) return false;
  let changed = false;
  for (const object of view.scenario.empire.objects) {
    if (object.inUse === 0 || object.kind !== EmpireObjectKind.City || !isTradingCity(object.cityType)) continue;
    let frame = nextSpriteFrame(object.animationFrame, animation, false);
    for (let i = 0; i < due[animation.speed]; i += 1) frame = nextSpriteFrame(frame, animation, true);
    changed ||= frame !== object.animationFrame;
    object.animationFrame = frame;
  }
  return changed;
}

/**
 * Measures the city names, so that they can be placed without waiting.
 * @param {object} context render context
 * @param {number} count number of city names
 * @returns {Promise<number[]>} width by name id
 */
export function cityNameWidths(context, count) {
  const group = cityNameGroup(context);
  return Promise.all(Array.from({ length: count }, (_, id) => context.fonts.centringWidth(gameText(context, group, id), GameFont.Small)));
}
