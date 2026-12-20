/**
 * The empire map window (EmpireMapDrawLive, EmpireWindowDrawFrame, EmpireWindowDrawCityTradeLive): the
 * full-screen city window with the empire map on a canvas, scrolled by drag (mouse or touch), the city
 * names, labels and trade routes drawn over it, and the trade panel of the selected city at the bottom.
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { tagImageUrl } from "../uiTextures.js";
import { locateRuntimeImage } from "../../core/startup.js";
import { border, centred, gameText, text } from "../advisors/advisorPage.js";
import {
  EmpireCityType, EmpireObjectKind, EmpireRouteKind, adjustedLimit, hasTradeLimit, isTradingCity,
  raTradeValues, readEmpire, routeIsOpen,
} from "../../sim/empire.js";

/** The 640 x 480 area of the window and the map's content size (the native world content values). */
const AREA_WIDTH = 640;
const AREA_HEIGHT = 480;
const CONTENT_WIDTH = 1200;
const CONTENT_HEIGHT = 1600;
/** Viewport insets: 16 pixels on the left, top and right; the bottom leaves room for the trade panel. */
const INSET_X = 16;
const INSET_Y = 16;
const INSET_BOTTOM = 130;
const VIEW_WIDTH = AREA_WIDTH - 2 * INSET_X;
const VIEW_HEIGHT = AREA_HEIGHT - INSET_Y - INSET_BOTTOM;
/** Pointer travel in pixels that turns a press into a drag. */
const DRAG_THRESHOLD = 4;
/** Image tags (image groups) of the window. */
const ImageTag = Object.freeze({
  Arrows: 440, Banner: 491, Dots: 418, Land: 447, Ship: 448, Resources: 713, EmpireMap: 576,
});
/** Banner frames of a trading city: the frames read from the banner group (the count is assumed). */
const BANNER_FRAMES = 4;
/** Text groups: trade panel, city names and map labels. */
const TRADE_TEXTS = 47;
const CITY_NAMES = 195;
const LABEL_TEXTS = 196;
/** Trade panel text entries (group 47). */
const Entry = Object.freeze({
  Hint: 9, BuysHeader: 4, SellsHeader: 5, OpenBuys: 10, OpenSells: 11, Separator: 12,
  LandRoute: 6, SeaRoute: 7,
});
/** Resource codes in the trade panel: the native loop runs from 1 to 35. */
const FIRST_RESOURCE = 1;
const LAST_RESOURCE = 35;
/** Trade panel layout in area pixels (the native positions for the 640 x 480 area). */
const PANEL_LEFT = 70;
const PANEL_TOP = 372;
const HINT_TOP = 404;
const HINT_WIDTH = 640;
const CENTRE_LEFT = 200;
const CENTRE_WIDTH = 240;
const CENTRE_TOP = 434;
const DIVIDER_OFFSET = 240;
const DIVIDER_TOP = 15;
const DIVIDER_HEIGHT = 75;
const ROW_STEP = 20;
const COLUMN_STEP = 135;
const BUY_COLUMN_OFFSET = 280;
const BUY_HEADER_OFFSET = 380;
const SELL_HEADER_OFFSET = 30;
const OPEN_ROW_TOP = 15;
const OPEN_NUMBER_DROP = 8;
const INSET_WIDTH = 19;
const INSET_HEIGHT = 17;
const ITEM_WIDTH = 32;
const CLOSED_ICON_LEFT = 100;
const CLOSED_ARROW_LEFT = 113;
const CLOSED_TEXT_LEFT = 50;
const CLOSED_BUY_ROW = 50;
const CLOSED_SELL_ROW = 28;
const CLOSED_SELL_TEXT = 33;
const CLOSED_BUY_TEXT = 53;
const BUTTON_LEFT = 50;
const BUTTON_TOP = 68;
const BUTTON_WIDTH = 400;
const BUTTON_HEIGHT = 20;
const COST_LEFT = 60;
const COST_TOP = 73;
const FIRST_ITEM_LEFT = 18;
/** Map name and label placement. */
const LABEL_WIDTH = 90;
const LABEL_DROP = 10;
const NAME_BELOW = 5;
/** Arrow picture by limit: above the high bound is the third, above the low bound the second. */
const ARROW_HIGH = 25;
const ARROW_LOW = 15;
/** Resources shown unscaled (the native Scaled table); the others show stored hundredths. */
const UNSCALED_RESOURCES = Object.freeze([10, 24, 25, 26, 28, 30, 35, 36]);
const SCALE = 100;
/** Trade panel hint entry of the non-trading city types. */
const HINT_BY_TYPE = Object.freeze({ [EmpireCityType.Ours]: 1, [EmpireCityType.Pharaoh]: 19, [EmpireCityType.Egyptian]: 13 });
/** Pointer-down position and state. */
const NO_PRESS = null;

/**
 * Loads an image once and caches the promise, so every redraw reuses the decoded picture.
 * @param {Map<string, Promise<HTMLImageElement|null>>} cache picture cache
 * @param {string|null} url picture address, or null when the game has no such picture
 * @returns {Promise<HTMLImageElement|null>} the decoded picture or null
 */
function loadPicture(cache, url) {
  if (!url) return Promise.resolve(null);
  if (!cache.has(url)) {
    cache.set(url, new Promise((resolve) => {
      const picture = new Image();
      picture.onload = () => resolve(picture);
      picture.onerror = () => resolve(null);
      picture.src = url;
    }));
  }
  return cache.get(url);
}

/**
 * Address of a runtime image id (the object pictures of the map), or null when no library holds it.
 * @param {object} context render context with runtimeImages and sprites
 * @param {number} id runtime image id
 * @returns {Promise<string|null>} the picture address
 */
async function runtimeImageUrl(context, id) {
  const location = locateRuntimeImage(context.runtimeImages, id);
  return location ? context.sprites.imageUrl(location.library, location.imageIndex) : null;
}

/**
 * Loads every picture of the map and the trade panel before the window opens.
 * @param {object} context render context
 * @param {object[]} objects decoded empire objects
 * @param {Map<string, Promise<HTMLImageElement|null>>} cache picture cache
 * @returns {Promise<object>} the pictures by role
 */
async function loadArt(context, objects, cache) {
  const tag = (group, offset) => tagImageUrl(context, group, offset);
  const ids = [...new Set(objects.filter((o) => o.imageId > 0 && o.kind !== EmpireObjectKind.Label
    && o.kind !== EmpireObjectKind.InvasionPoint).map((o) => o.imageId))];
  const [background, dots, land, ship] = await Promise.all([
    tag(ImageTag.EmpireMap, 0), tag(ImageTag.Dots, 1), tag(ImageTag.Land, 0), tag(ImageTag.Ship, 0),
  ]);
  const banners = await Promise.all(Array.from({ length: BANNER_FRAMES }, (_, i) => tag(ImageTag.Banner, i)));
  const resources = await Promise.all(Array.from({ length: LAST_RESOURCE + 1 }, (_, r) => tag(ImageTag.Resources, r)));
  const arrows = await Promise.all([0, 1, 2].map((i) => tag(ImageTag.Arrows, i)));
  const objectUrls = await Promise.all(ids.map(async (id) => [id, await runtimeImageUrl(context, id)]));
  const load = (url) => loadPicture(cache, url);
  const objectPictures = new Map();
  for (const [id, url] of objectUrls) objectPictures.set(id, await load(url));
  return {
    background: await load(background),
    dots: await load(dots),
    land: await load(land),
    ship: await load(ship),
    banners: await Promise.all(banners.map(load)),
    resources: await Promise.all(resources.map(load)),
    arrows: await Promise.all(arrows.map(load)),
    objects: objectPictures,
  };
}

/**
 * Whether a route is drawn on the map: it is in use, has its path and its city is open.
 * @param {object} route decoded route
 * @param {object[]} objects decoded objects
 * @returns {boolean} true when the route is drawn
 */
export function routeDrawn(route, objects) {
  return route.inUse && route.path.length > 0 && routeIsOpen(objects, route.index);
}

/**
 * Keeps a scroll offset inside the map: from zero to the content size minus the viewport.
 * @param {number} value scroll offset
 * @param {number} content content size on that axis
 * @param {number} view viewport size on that axis
 * @returns {number} the clamped scroll offset
 */
export function clampScroll(value, content, view) {
  return Math.min(Math.max(0, value), Math.max(0, content - view));
}

/**
 * Top-left position and CSS transform of a city name for its anchor (textAlign: 0 left of the picture,
 * 1 above, 2 right, 3 below). The position is in viewport pixels.
 * @param {object} object city object
 * @param {number} sx picture left in the viewport
 * @param {number} sy picture top in the viewport
 * @returns {{left: number, top: number, transform: string}} the name placement
 */
export function namePlacement(object, sx, sy) {
  const w = object.imageWidth;
  const h = object.imageHeight;
  if (object.textAlign === 0) return { left: sx, top: sy + h / 2, transform: "translate(-100%, 0)" };
  if (object.textAlign === 1) return { left: sx + w / 2, top: sy - LABEL_DROP, transform: "translate(-50%, 0)" };
  if (object.textAlign === 2) return { left: sx + w, top: sy + h / 2, transform: "translate(0, 0)" };
  return { left: sx + w / 2, top: sy + h + NAME_BELOW, transform: "translate(-50%, 0)" };
}

/**
 * The city object under a world point, the one whose picture contains it and is nearest its centre.
 * @param {object[]} objects decoded objects
 * @param {{x: number, y: number}} world point in world coordinates
 * @returns {object|null} the city object or null
 */
export function cityAt(objects, world) {
  let best = null;
  let bestDistance = Infinity;
  for (const object of objects) {
    if (object.kind !== EmpireObjectKind.City) continue;
    const inside = world.x >= object.x && world.x < object.x + object.imageWidth
      && world.y >= object.y && world.y < object.y + object.imageHeight;
    if (!inside) continue;
    const distance = Math.hypot(world.x - (object.x + object.imageWidth / 2), world.y - (object.y + object.imageHeight / 2));
    if (distance < bestDistance) {
      best = object;
      bestDistance = distance;
    }
  }
  return best;
}

/**
 * Resources drawn in a trade row, in code order: those in the city's list that have a trade limit.
 * @param {object} city city object
 * @param {number[][]} limits trade limit rows
 * @param {boolean} buying true for the bought list, false for the sold list
 * @param {{bonus: number, penalty: number, minorPenalty: number}} ra RA trade values
 * @returns {number[]} resource codes
 */
export function tradeRowResources(city, limits, buying, ra) {
  const list = buying ? city.bought : city.sold;
  const out = [];
  for (let r = FIRST_RESOURCE; r <= LAST_RESOURCE; r += 1) {
    if (list.includes(r) && hasTradeLimit(city, limits, r, ra)) out.push(r);
  }
  return out;
}

/**
 * Amount shown for a resource: stored hundredths unless the resource is unscaled (the native Scaled table).
 * @param {number} resource resource code
 * @param {number} value stored amount
 * @returns {number} the displayed amount
 */
export function displayedAmount(resource, value) {
  return UNSCALED_RESOURCES.includes(resource) ? value : value * SCALE;
}

/**
 * Picture of a resource or arrow at (x, y) of the area; nothing when the game has no such picture.
 * @param {HTMLImageElement|null} pic decoded picture
 * @param {number} x left in the area
 * @param {number} y top in the area
 * @returns {HTMLElement|null} the image node
 */
function picture(pic, x, y) {
  if (!pic) return null;
  return place(el("img", { alt: "", class: "advisor-sprite", src: pic.src }), x, y);
}

/**
 * Arrow of a trade limit: none for a zero limit, otherwise the picture of its size.
 * @param {object} pictures loaded pictures
 * @param {number} limit trade limit
 * @param {number} x left in the area
 * @param {number} y top in the area
 * @returns {HTMLElement|null} the arrow node
 */
function arrow(pictures, limit, x, y) {
  if (limit <= 0) return null;
  const index = limit > ARROW_HIGH ? 2 : limit > ARROW_LOW ? 1 : 0;
  return picture(pictures.arrows[index], x, y);
}

/**
 * The inset frame of a resource slot (19 x 17 pixels).
 * @param {number} x left in the area
 * @param {number} y top in the area
 * @returns {HTMLElement} the frame node
 */
function inset(x, y) {
  return place(el("div", { class: "border-box" }), x, y, INSET_WIDTH, INSET_HEIGHT);
}

/**
 * Trade panel of the selected city (EmpireWindowDrawCityTradeLive): the hint when no city is selected or
 * a non-trading city, the closed rows with the open-route button, or the open rows.
 * @param {object} view window view
 * @returns {HTMLElement[]} panel nodes in area coordinates
 */
function tradePanel(view) {
  const { texts, objects, limits, traded, pictures, state, onOpenRoute } = view;
  const city = view.selected >= 0 ? objects[view.selected] : null;
  if (!city) return [centred(0, HINT_TOP, HINT_WIDTH, texts(TRADE_TEXTS, Entry.Hint))];
  if (!isTradingCity(city.cityType)) {
    const hint = HINT_BY_TYPE[city.cityType] ?? 0;
    return [centred(CENTRE_LEFT, CENTRE_TOP, CENTRE_WIDTH, texts(TRADE_TEXTS, hint))];
  }
  const ra = raTradeValues(state);
  const nodes = [];
  const x = PANEL_LEFT;
  const y = PANEL_TOP;
  if (!city.isOpen) {
    nodes.push(text(x + CLOSED_TEXT_LEFT, y + CLOSED_SELL_TEXT, texts(TRADE_TEXTS, Entry.SellsHeader)));
    nodes.push(text(x + CLOSED_TEXT_LEFT, y + CLOSED_BUY_TEXT, texts(TRADE_TEXTS, Entry.BuysHeader)));
    let width = 0;
    for (const buying of [false, true]) {
      width = 0;
      const row = y + (buying ? CLOSED_BUY_ROW : CLOSED_SELL_ROW);
      const iconTop = row + (buying ? 0 : 1);
      for (const r of tradeRowResources(city, limits, buying, ra)) {
        nodes.push(inset(x + CLOSED_ICON_LEFT + width, row));
        nodes.push(picture(pictures.resources[r], x + CLOSED_ICON_LEFT + 1 + width, iconTop));
        nodes.push(arrow(pictures, adjustedLimit(city, limits, r, ra), x + CLOSED_ARROW_LEFT + width, iconTop));
        width += ITEM_WIDTH;
      }
    }
    nodes.push(border(x + BUTTON_LEFT, y + BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT));
    const route = el("button", {
      type: "button", class: "empire-open", disabled: !onOpenRoute,
      "aria-label": `${city.costToOpen}`,
      onclick: () => onOpenRoute?.(city.index),
    });
    Object.assign(route.style, { background: "transparent", border: "0", padding: "0" });
    nodes.push(place(route, x + BUTTON_LEFT, y + BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT));
    nodes.push(text(x + COST_LEFT, y + COST_TOP, `${city.costToOpen}`, "Black"));
    const routeKind = view.routes[city.routeId]?.kind;
    const entry = routeKind === EmpireRouteKind.Land ? Entry.LandRoute : Entry.SeaRoute;
    nodes.push(text(x + COST_LEFT + width, y + COST_TOP, texts(TRADE_TEXTS, entry)));
    return nodes;
  }
  for (const buying of [false, true]) {
    const left = x + (buying ? BUY_COLUMN_OFFSET : 0);
    const headerEntry = buying ? Entry.OpenBuys : Entry.OpenSells;
    nodes.push(text(x + (buying ? BUY_HEADER_OFFSET : SELL_HEADER_OFFSET), y, texts(TRADE_TEXTS, headerEntry)));
    let column = 0;
    let rowY = y + OPEN_ROW_TOP;
    for (const r of tradeRowResources(city, limits, buying, ra)) {
      const cx = left + column * COLUMN_STEP;
      const limit = adjustedLimit(city, limits, r, ra);
      const tradedAmount = traded[city.routeId]?.[r] ?? 0;
      const cap = Math.max(limit, tradedAmount);
      nodes.push(inset(cx, rowY + (buying ? 0 : 1)));
      nodes.push(picture(pictures.resources[r], cx + 1, rowY + (buying ? 1 : 2)));
      nodes.push(arrow(pictures, limit, cx + 13, rowY));
      // The sold-and-bought goods show no amounts in the sold list (EmpireWindowDrawCityTradeLive).
      const hidden = !buying && city.sold.includes(r) && city.bought.includes(r);
      if (!hidden) {
        const numbers = `${displayedAmount(r, tradedAmount)} ${texts(TRADE_TEXTS, Entry.Separator)} ${displayedAmount(r, cap)}`;
        nodes.push(text(cx + FIRST_ITEM_LEFT, rowY + OPEN_NUMBER_DROP, numbers, "Small"));
      }
      column += 1;
      if (column === 2) {
        column = 0;
        rowY += ROW_STEP;
      }
    }
  }
  nodes.push(place(el("div", { class: "empire-divider" }), x + DIVIDER_OFFSET, y + DIVIDER_TOP, 1, DIVIDER_HEIGHT));
  return nodes;
}

/**
 * Draws the scene into the viewport: the map picture, the open routes, the objects with their pictures,
 * the city banners and the names (the native EmpireMapDrawLive on the world map).
 * @param {object} view window view
 */
function paintScene(view) {
  const { canvas, labels, scroll, pictures, objects, routes, texts } = view;
  const ctx = canvas.getContext("2d");
  ctx.clearRect(0, 0, VIEW_WIDTH, VIEW_HEIGHT);
  if (pictures.background) ctx.drawImage(pictures.background, -scroll.x, -scroll.y);
  for (const route of routes) {
    if (!pictures.dots || !routeDrawn(route, objects)) continue;
    for (const p of route.path) ctx.drawImage(pictures.dots, p.x - scroll.x, p.y - scroll.y);
  }
  const nodes = [];
  for (const object of objects) {
    const sx = object.x - scroll.x;
    const sy = object.y - scroll.y;
    if (object.kind === EmpireObjectKind.Label) {
      const node = el("span", { class: "empire-label", "data-font": "Small" }, texts(LABEL_TEXTS, object.nameId));
      Object.assign(node.style, { position: "absolute", left: `${sx}px`, top: `${sy}px`, width: `${LABEL_WIDTH}px`, textAlign: "center" });
      nodes.push(node);
      continue;
    }
    if (object.kind === EmpireObjectKind.InvasionPoint) continue;
    const picturePart = object.imageId > 0 ? pictures.objects.get(object.imageId) : null;
    if (picturePart) ctx.drawImage(picturePart, sx, sy);
    if (object.kind !== EmpireObjectKind.City) continue;
    const frames = pictures.banners.filter(Boolean);
    const banner = isTradingCity(object.cityType) && frames.length > 0 ? frames[object.animationFrame % frames.length] : null;
    if (banner) ctx.drawImage(banner, sx + object.imageWidth / 2, sy + object.imageHeight - banner.height);
    const pos = namePlacement(object, sx, sy);
    const name = el("span", { class: "empire-name", "data-font": "Small" }, texts(CITY_NAMES, object.nameId));
    Object.assign(name.style, { position: "absolute", left: `${pos.left}px`, top: `${pos.top}px`, transform: pos.transform });
    nodes.push(name);
  }
  labels.replaceChildren(...nodes);
}

/**
 * Opens the empire map window. `data` holds the city state, the scenario info and the parsed save; the
 * window resolves when it closes. `context.empire.openRoute(objectIndex)` is an optional hook called when
 * the route button of a closed trading city is pressed.
 * @param {object} context render context (texts, sprites, runtimeImages)
 * @param {{state?: object, info?: object, parsed?: object}} data window data
 * @returns {Promise<void>} resolves when the window closes
 */
export async function openEmpire(context, { state, parsed } = {}) {
  const empire = readEmpire(parsed);
  const cache = new Map();
  const pictures = await loadArt(context, empire.objects, cache);
  const view = {
    texts: (group, entry) => gameText(context, group, entry),
    state,
    pictures,
    objects: empire.objects,
    routes: empire.routes,
    limits: empire.limits,
    traded: empire.traded,
    onOpenRoute: context.empire?.openRoute,
    scroll: { x: 0, y: 0 },
    selected: -1,
    canvas: null,
    labels: null,
  };
  let redraw = null;

  /**
   * Selects the city under a pointer position on the canvas and rebuilds the trade panel.
   * @param {number} clientX pointer x in the page
   * @param {number} clientY pointer y in the page
   */
  const pickAt = (clientX, clientY) => {
    const rect = view.canvas.getBoundingClientRect();
    const scale = rect.width / VIEW_WIDTH || 1;
    const world = { x: (clientX - rect.left) / scale + view.scroll.x, y: (clientY - rect.top) / scale + view.scroll.y };
    const city = cityAt(view.objects, world);
    view.selected = city ? city.index : -1;
    redraw?.();
  };

  /**
   * Creates the map canvas: a drag (mouse or touch, through pointer events) scrolls the map, a click selects.
   * @returns {HTMLCanvasElement} the canvas
   */
  const mapCanvas = () => {
    const canvas = el("canvas", { class: "empire-canvas", width: VIEW_WIDTH, height: VIEW_HEIGHT });
    canvas.style.touchAction = "none";
    let press = NO_PRESS;
    let dragged = false;
    canvas.addEventListener("pointerdown", (event) => {
      press = { x: event.clientX, y: event.clientY, scrollX: view.scroll.x, scrollY: view.scroll.y };
      dragged = false;
      canvas.setPointerCapture?.(event.pointerId);
    });
    canvas.addEventListener("pointermove", (event) => {
      if (!press) return;
      const dx = event.clientX - press.x;
      const dy = event.clientY - press.y;
      if (!dragged && Math.hypot(dx, dy) < DRAG_THRESHOLD) return;
      dragged = true;
      view.scroll.x = clampScroll(press.scrollX - dx, CONTENT_WIDTH, VIEW_WIDTH);
      view.scroll.y = clampScroll(press.scrollY - dy, CONTENT_HEIGHT, VIEW_HEIGHT);
      paintScene(view);
    });
    canvas.addEventListener("pointerup", (event) => {
      if (press && !dragged) pickAt(event.clientX, event.clientY);
      press = NO_PRESS;
    });
    canvas.addEventListener("pointercancel", () => { press = NO_PRESS; });
    return canvas;
  };

  /**
   * Builds the window content: the viewport with the map canvas and the city names, then the trade panel.
   * @returns {HTMLElement[]} nodes of the window
   */
  const build = () => {
    view.canvas = mapCanvas();
    place(view.canvas, 0, 0, VIEW_WIDTH, VIEW_HEIGHT);
    view.labels = el("div", { class: "empire-labels" });
    Object.assign(view.labels.style, { position: "absolute", left: "0px", top: "0px", width: `${VIEW_WIDTH}px`, height: `${VIEW_HEIGHT}px` });
    const viewport = el("div", { class: "empire-viewport" }, view.canvas, view.labels);
    place(viewport, INSET_X, INSET_Y, VIEW_WIDTH, VIEW_HEIGHT);
    viewport.style.overflow = "hidden";
    paintScene(view);
    return [viewport, ...tradePanel(view)];
  };

  await nativeWindow((again) => {
    redraw = again;
    return build();
  }, null, "city-window empire-window");
}
