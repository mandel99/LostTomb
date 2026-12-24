/**
 * The empire editor (window WindowEditorEmpireMap): the empire map with the tools that place and edit cities, ornaments,
 * labels and trade routes.
 *
 * Contract for the editor core:
 * - `openEmpireEditor(context)` needs `context.editor.scenario` (see js/ui/editor/windows/index.js) and works on
 *   scenario.empire: `objects` (200 slots: kind, inUse, position, picture, cityType, nameId, routeId, textAlign,
 *   costToOpen, sold, bought, tradeAmounts, invasionPathId, invasionYears), `routes` (50 slots: points, path, step, kind,
 *   inUse, end cities) and `scroll`. It also writes scenario.tradeLimits, scenario.prices, metadata.kingdomFixed (always 1
 *   while a city is edited, as the native does), and it withdraws allowedBuildings and goalDefinitionIds that lost their
 *   goods.
 * - `context.editor.empire` keeps the tool state between openings; the window opens with the empty tool.
 * - `context.editor.loadEmpireSlot?.(0)` runs for the "load" button (native EmpireFileLoadSlot): it reads the saved empire
 *   and replaces scenario.empire.objects and routes. Without it the button does nothing.
 * - The scenario is saved to its sections when the window closes; then `context.editor.onEmpireChanged?.()` runs.
 *
 * Mouse: the left button places or moves an object, the right one picks it. With the route tool the left button moves or
 * adds a point and the right one removes it; with the new route tool the left button adds points and the right one ends
 * the route. With the other tools dragging scrolls the map. Arrow keys scroll and move the selected object, by 8 pixels
 * with Ctrl. The exit button closes the window, unless the empire has more than four kinds of food.
 */
import { el, place } from "../../dom.js";
import { nativeWindow } from "../../dialogs.js";
import { familyPopup } from "../../popups.js";
import { sprite } from "../../advisors/advisorPage.js";
import { SpriteClock } from "../../empire/spriteClock.js";
import { clampScroll, nextSpriteFrame } from "../../empire/empireWindow.js";
import { edgeStep, trackEdgeCursor } from "../../edgeCursor.js";
import { NumericWidth, SCREEN, chooseItem, editNumber, scenarioOf, screenPoint } from "../windows/shared.js";
import { openEmpireWarning, openTradeAmounts, openTradePrices } from "../windows/tradeWindows.js";
import { EmpireArt } from "./art.js";
import { LABEL_TEXTS, VIEW, advanceBanners, cityNameGroup, cityNameWidths, paintObjects, paintRoutes } from "./mapPaint.js";
import { panelNodes } from "./panel.js";
import { EmpireCityType } from "../../../sim/empire.js";
import { empireCityImage, refreshEmpireObjectImages } from "../../../sim/empireCityImage.js";
import { EMPIRE_CULTURE_TABLE } from "../../../sim/empireCulture.js";
import { ResourceId } from "../../../sim/buildMenu.js";
import { isCity } from "../../../sim/editor/scenario/resources.js";
import * as rules from "../../../sim/editor/scenario/empireEditor.js";
import * as routeRules from "../../../sim/editor/scenario/empireRoutes.js";

const { EmpireTool, EmpirePopup } = rules;

/** Map size, its inset in the window and the scroll step. */
const CONTENT = Object.freeze({ width: 1200, height: 1600 });
const INSET = 16;
const SCROLL_STEP = 20;
/** Direction of each arrow key and the step of the selected object with Ctrl. */
const ARROWS = Object.freeze({ ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] });
const FAST_NUDGE = 8;
/** Frames of a blink step of the selection, its colours, and the last value of the route progress. */
const BLINK_FRAMES = 20;
const BLINK_COLOURS = 3;
const PROGRESS_LAST = 100;
/** Border pieces: image offsets, tile sizes and rows. */
const Border = Object.freeze({ tag: 441, Vertical: 0, Horizontal: 1, Corner: 2, Band: 3, run: 86, band: 70, edge: 16 });
/** Text groups and counts of the lists. */
const CITY_TYPES = Object.freeze({ group: 39, count: 7 });
const CITY_NAME_COUNT = 66;
const LABEL_COUNT = 17;
const RESOURCES = 23;
/** Sides a city name can stand on. */
const NAME_SIDES = 4;

/**
 * Start positions of border pieces along a length: whole tiles, then one flush with the end.
 * @param {number} length length in pixels
 * @param {number} tile piece size
 * @returns {number[]} positions
 */
function tiles(length, tile) {
  return [...Array.from({ length: Math.floor(length / tile) }, (_, i) => i * tile), length - tile];
}

/**
 * Border of the window (EmpireWindowDrawBorder).
 * @param {object} context render context
 * @returns {Promise<HTMLElement[]>} the pieces
 */
function borderNodes(context) {
  const { width, height } = SCREEN;
  const piece = (offset, x, y) => sprite(context, Border.tag, offset, x, y);
  const rows = [0, height - 130, height - Border.edge];
  const edges = [...Array.from({ length: Math.floor(height / Border.run) }, (_, i) => Border.edge + i * Border.run), height - Border.run];
  const right = width - Border.edge;
  return Promise.all([
    ...tiles(width, Border.band).flatMap((x) => [120, 80, 40].map((row) => piece(Border.Band, x, height - row))),
    ...tiles(width, Border.run).flatMap((x) => rows.map((y) => piece(Border.Horizontal, x, y))),
    ...edges.flatMap((y) => [piece(Border.Vertical, 0, y), piece(Border.Vertical, right, y)]),
    ...rows.flatMap((y) => [piece(Border.Corner, 0, y), piece(Border.Corner, right, y)]),
  ]);
}

/**
 * Gives the cities and ornaments their pictures and sizes (EmpireRefreshObjectImages, EmpireRefreshCityImageDimensions).
 * @param {object} context render context
 * @param {object} scenario editor scenario
 * @param {EmpireArt} art pictures
 * @returns {void}
 */
function refreshImages(context, scenario, art) {
  const { objects } = scenario.empire;
  refreshEmpireObjectImages(objects, {
    context, scenarioRank: scenario.metadata.initialRank, defaultImageBase: art.ornaments.base, defaultImageLimit: art.ornaments.limit,
  });
  for (const city of objects) {
    if (!isCity(city)) continue;
    const { width, height } = art.sizeOf(city.imageId);
    Object.assign(city, { imageWidth: width, imageHeight: height });
  }
}

/**
 * Actions of the panel buttons.
 * @param {object} view window view
 * @returns {object} the actions by name
 */
export function panelActions(view) {
  const { context, scenario, editor, art } = view;
  const { metadata } = scenario;
  const images = {
    ornaments: art.ornaments, cityImage: (city) => empireCityImage(context, city, metadata.initialRank),
  };
  const pick = async (city, options, store) => {
    if (!rules.beginCityEdit(city)) return;
    const chosen = await chooseItem(context, options);
    if (chosen !== null) store(chosen);
  };
  const run = (action) => async (...args) => {
    await action(...args);
    await view.refresh();
  };
  const routes = () => scenario.empire.routes;
  return {
    tool: run(async (tool) => {
      if (tool === EmpireTool.Exit) {
        if (rules.foodKindsValid(scenario.empire.objects)) view.close();
        else await familyPopup(context, EmpirePopup.TooManyFoods);
      } else if (tool === EmpireTool.Load) {
        await context.editor.loadEmpireSlot?.(0);
        refreshImages(context, scenario, art);
      }
      else rules.pressTool(scenario, editor, tool, images);
    }),
    prices: run(() => openTradePrices(context)),
    amounts: run(() => openTradeAmounts(context)),
    addKind: run((kind) => Object.assign(editor, { addKind: kind, image: art.firstOfKind(kind) })),
    stepImage: run((step) => rules.stepImage(scenario.empire.objects, editor, step, art.ornaments)),
    number: run(async (object, field) => {
      if (!rules.beginCityEdit(object)) return;
      const cost = field === "costToOpen";
      const at = screenPoint(cost ? 653 : 453, SCREEN.height - 314);
      await editNumber(context, object, field, at, cost ? NumericWidth.Int16 : NumericWidth.Int8);
      if (field === "routeId") object.routeId = Math.min(object.routeId, routeRules.ROUTE_LIMIT - 1);
    }),
    cityType: run((city) => pick(city, { at: screenPoint(443, SCREEN.height - 314), ...CITY_TYPES }, (type) => { city.cityType = type; })),
    cityName: run((city) => pick(city, { at: screenPoint(20, SCREEN.height - 534), group: cityNameGroup(context), count: CITY_NAME_COUNT },
      (name) => { city.nameId = name; })),
    labelText: run((label) => pick(label, { at: screenPoint(373, SCREEN.height - 534), group: LABEL_TEXTS, count: LABEL_COUNT },
      (name) => { label.nameId = name; })),
    nameSide: run((city) => {
      if (rules.beginCityEdit(city)) city.textAlign = city.textAlign + 1 >= NAME_SIDES ? 0 : city.textAlign + 1;
    }),
    resource: run(async (city, list, slot) => {
      const ours = city.cityType === EmpireCityType.Ours;
      const items = rules.resourceChoices(city, list, slot);
      const rows = ours ? Math.trunc(items.length / 2) + 1 : 18;
      // A list of several columns names the luxury goods after the culture of the city.
      const luxury = EMPIRE_CULTURE_TABLE[city.nameId]?.[1] ?? ResourceId.LuxuryGoods;
      const entryOf = (item) => (item === ResourceId.LuxuryGoods && rows < items.length ? luxury : item);
      const chosen = await chooseItem(context, { at: ours ? screenPoint(200, 150) : screenPoint(200, 0), group: RESOURCES, items, rows, entryOf });
      if (chosen === null) return;
      const warning = rules.chooseResource(scenario, city, list, slot, chosen);
      if (warning !== 0) await openEmpireWarning(context, warning);
    }),
    routeNumber: run(async () => {
      const typed = { route: editor.route };
      if (await editNumber(context, typed, "route", screenPoint(453, SCREEN.height - 314))) rules.selectRoute(routes(), editor, typed.route);
    }),
    routeKind: run(() => routeRules.toggleRouteKind(routeRules.routeAt(routes(), editor.route))),
    routeSpacing: run(async () => {
      const route = routeRules.routeAt(routes(), editor.route);
      if (await editNumber(context, route, "step", screenPoint(453, SCREEN.height - 314), NumericWidth.Int8)) {
        routeRules.resampleRoute(route, scenario.empire.objects);
      }
    }),
    routeDelete: run(() => rules.deleteRoute(routes(), editor)),
  };
}

/**
 * Mouse actions on the map; positions are map positions.
 * @param {object} view window view
 * @returns {{press: Function, move: Function, release: Function, rightPress: Function, rightRelease: Function}} the
 *   actions; `press` and `move` return true when the tool took the mouse, else the map scrolls
 */
export function mapActions(view) {
  const { context, scenario, editor, art } = view;
  const places = () => editor.tool === EmpireTool.Add || editor.tool === EmpireTool.Edit;
  const route = () => routeRules.routeAt(scenario.empire.routes, editor.route);
  const objects = () => scenario.empire.objects;
  const put = (at, released) => {
    const isNew = editor.tool === EmpireTool.Add;
    editor.next = rules.nextObjectSlot(objects());
    const popup = rules.placeObject(scenario, editor, { index: isNew ? editor.next : editor.selected, at, released, isNew },
      { ornaments: art.ornaments, sizeOf: (id) => art.sizeOf(id) });
    if (released) refreshImages(context, scenario, art);
    if (popup !== 0) void familyPopup(context, popup).then(() => view.refresh());
    else if (released) void view.refresh();
    view.paint();
  };
  const drag = (at) => { if (editor.drag >= 0) routeRules.moveRoutePoint(route(), editor.drag, at, objects()); };
  return {
    press(at) {
      if (places()) put(at, false);
      else if (editor.tool === EmpireTool.Routes) {
        const { selected, drag: point } = routeRules.pressRoute(scenario.empire.routes, editor.route, at, objects());
        Object.assign(editor, { route: selected, drag: point });
        void view.refresh();
      } else return editor.tool === EmpireTool.NewRoute;
      return true;
    },
    move(at, held) {
      if (editor.tool === EmpireTool.NewRoute) {
        routeRules.moveRoutePoint(route(), route().points.length - 1, at, objects());
        return true;
      }
      if (held && places()) put(at, false);
      else if (held && editor.tool === EmpireTool.Routes) drag(at);
      else return false;
      return true;
    },
    release(at) {
      if (places()) put(at, true);
      else if (editor.tool === EmpireTool.Routes) {
        drag(at);
        editor.drag = -1;
        void view.refresh();
      } else if (editor.tool === EmpireTool.NewRoute) {
        routeRules.extendRoute(route(), at, objects());
        void view.refresh();
      }
    },
    rightPress(at) {
      if (!places()) return;
      const index = rules.pickObject(scenario, at);
      if (index < 0) return;
      Object.assign(editor, { tool: EmpireTool.Edit, selected: index, image: objects()[index].imageId });
      void view.refresh();
    },
    rightRelease(at) {
      if (editor.tool === EmpireTool.NewRoute) editor.tool = EmpireTool.Routes;
      else if (editor.tool !== EmpireTool.Routes || !routeRules.removeRoutePoint(route(), at, objects())) return;
      void view.refresh();
    },
  };
}

/**
 * Map canvas with its mouse and touch handling.
 * @param {object} view window view
 * @returns {HTMLCanvasElement} the canvas
 */
function mapCanvas(view) {
  const canvas = el("canvas", { class: "empire-canvas", width: VIEW.width, height: VIEW.height });
  canvas.style.touchAction = "none";
  const { scroll } = view.scenario.empire;
  const position = (event) => {
    const rect = canvas.getBoundingClientRect();
    const scale = rect.width / VIEW.width || 1;
    const x = Math.trunc((event.clientX - rect.left) / scale);
    const y = Math.trunc((event.clientY - rect.top) / scale);
    // The right and bottom 16 pixels of the map take no press.
    return { x: x + scroll.x, y: y + scroll.y, scale, inside: x >= 0 && y >= 0 && x < VIEW.width - INSET && y < VIEW.height - INSET };
  };
  canvas.addEventListener("pointerdown", (event) => {
    const at = position(event);
    if (!at.inside) return;
    canvas.setPointerCapture?.(event.pointerId);
    if (event.button === 2) view.map.rightPress(at);
    if (event.button !== 0) return;
    const taken = view.map.press(at);
    view.held = taken ? { taken } : { taken, x: event.clientX, y: event.clientY, scrollX: scroll.x, scrollY: scroll.y };
  });
  canvas.addEventListener("pointermove", (event) => {
    const at = position(event);
    const { held } = view;
    if (held && !held.taken) {
      view.scrollTo(Math.round(held.scrollX - (event.clientX - held.x) / at.scale), Math.round(held.scrollY - (event.clientY - held.y) / at.scale));
    } else if (at.inside) view.map.move(at, Boolean(held));
  });
  canvas.addEventListener("pointerup", (event) => {
    const at = position(event);
    if (event.button === 2 && at.inside) view.map.rightRelease(at);
    if (event.button !== 0) return;
    const { held } = view;
    view.held = null;
    if (!held?.taken) return;
    if (at.inside) view.map.release(at);
    else view.editor.drag = -1;
  });
  canvas.addEventListener("pointercancel", () => {
    view.held = null;
    view.editor.drag = -1;
  });
  return canvas;
}

/**
 * Paints the preview of the selected ornament with its running animation.
 * @param {object} view window view
 * @param {Uint8Array} due due updates of each speed slot
 * @returns {void}
 */
function paintPreview(view, due) {
  const { editor, art, preview } = view;
  const ctx = preview?.isConnected ? preview.getContext("2d") : null;
  if (!ctx) return;
  const animation = art.record(editor.image)?.animation;
  ctx.clearRect(0, 0, preview.width, preview.height);
  const picture = art.picture(editor.image);
  if (picture) ctx.drawImage(picture, 0, 0);
  if (!animation?.speed) return;
  // Only the edit tool runs the animation; a new object shows the frame it stopped at.
  if (editor.tool === EmpireTool.Edit) {
    view.previewFrame = nextSpriteFrame(view.previewFrame, animation, false);
    for (let i = 0; i < due[animation.speed]; i += 1) view.previewFrame = nextSpriteFrame(view.previewFrame, animation, true);
  }
  const overlay = art.picture(editor.image + view.previewFrame);
  if (overlay) ctx.drawImage(overlay, animation.offsetX, animation.offsetY);
}

/**
 * Checks the selected city as the native does in every frame of the edit tool.
 * @param {object} view window view
 * @returns {void}
 */
export function checkSelectedCity(view) {
  const { context, scenario, editor, art } = view;
  const city = scenario.empire.objects[editor.selected];
  if (editor.tool !== EmpireTool.Edit || !isCity(city)) return;
  const before = [...city.sold, ...city.bought].join();
  const warning = rules.validateCity(scenario, city);
  const changed = rules.settleCityTypes(scenario);
  if (changed) refreshImages(context, scenario, art);
  if (warning !== 0) void openEmpireWarning(context, warning).then(() => view.refresh());
  else if (changed || before !== [...city.sold, ...city.bought].join()) void view.refresh();
}

/**
 * Whether another window is open over the map.
 * @returns {boolean} true when the map must wait
 */
function covered() {
  return [...document.querySelectorAll("dialog[open]")].at(-1)?.classList.contains("empire-editor") !== true;
}

/**
 * Opens the empire editor.
 * @param {object} context render context with `editor.scenario`
 * @returns {Promise<void>} resolves when the window closes
 */
export async function openEmpireEditor(context) {
  const scenario = scenarioOf(context);
  const editor = context.editor.empire ??= rules.createEmpireEditorState();
  Object.assign(editor, { tool: EmpireTool.None, drag: -1, next: rules.nextObjectSlot(scenario.empire.objects) });
  const { scroll } = scenario.empire;
  const art = await new EmpireArt(context).load();
  refreshImages(context, scenario, art);
  const widths = await cityNameWidths(context, CITY_NAME_COUNT);
  const borders = await borderNodes(context);
  const controller = new AbortController();
  const { signal } = controller;
  const view = {
    context, scenario, editor, art, canvas: null, overlay: null, labels: null, preview: null, previewFrame: 0, held: null, blink: 0, progress: 0,
    nameWidth: (id) => widths[id] ?? 0, close: () => {},
    paint: () => {
      paintObjects(view);
      paintRoutes(view);
    },
    scrollTo: (x, y) => {
      scroll.x = clampScroll(x, CONTENT.width, VIEW.width);
      scroll.y = clampScroll(y, CONTENT.height, VIEW.height);
      view.paint();
    },
  };
  const panel = el("div", { class: "editor-empire-panel" });
  let version = 0;
  view.refresh = async () => {
    version += 1;
    const current = version;
    refreshImages(context, scenario, art);
    const nodes = await panelNodes(view);
    if (current !== version || signal.aborted) return;
    panel.replaceChildren(...nodes.flat(Infinity).filter(Boolean));
    view.paint();
  };
  view.actions = panelActions(view);
  view.map = mapActions(view);
  view.canvas = mapCanvas(view);
  view.labels = el("div", { class: "empire-labels" });
  view.overlay = el("canvas", { class: "empire-canvas", width: VIEW.width, height: VIEW.height });
  for (const layer of [view.canvas, view.labels, view.overlay]) place(layer, 0, 0, VIEW.width, VIEW.height);
  for (const layer of [view.labels, view.overlay]) layer.style.pointerEvents = "none";
  const viewport = place(el("div", { class: "empire-viewport" }, view.canvas, view.labels, view.overlay), INSET, INSET, VIEW.width, VIEW.height);
  viewport.style.overflow = "hidden";
  art.whenLoaded(() => view.paint());
  view.scrollTo(scroll.x, scroll.y);
  await view.refresh();

  // The right button belongs to the tools: it never closes this window.
  addEventListener("contextmenu", (event) => {
    if (covered()) return;
    event.preventDefault();
    event.stopImmediatePropagation();
  }, { signal, capture: true });
  const keys = new Set();
  addEventListener("keydown", (event) => {
    const direction = ARROWS[event.key];
    if (!direction || covered()) return;
    event.preventDefault();
    const step = event.ctrlKey ? FAST_NUDGE : 1;
    if (rules.nudgeObject(scenario, editor, direction[0] * step, direction[1] * step)) view.paint();
    keys.add(event.key);
  }, { signal });
  addEventListener("keyup", (event) => keys.delete(event.key), { signal });
  addEventListener("blur", () => keys.clear(), { signal });
  const cursor = trackEdgeCursor(signal);
  const clock = new SpriteClock();
  const laidOutFor = SCREEN.height;
  addEventListener("resize", () => {
    if (laidOutFor !== SCREEN.height) view.close();
  }, { signal });
  let blinkFrame = 0;
  const frame = (now) => {
    if (signal.aborted) return;
    requestAnimationFrame(frame);
    const due = clock.advance(now);
    if (covered()) return;
    blinkFrame += 1;
    if (blinkFrame >= BLINK_FRAMES) {
      blinkFrame = 0;
      view.blink = (view.blink + 1) % BLINK_COLOURS;
    }
    view.progress = view.progress + 1 > PROGRESS_LAST ? 0 : view.progress + 1;
    if (!view.held) checkSelectedCity(view);
    const step = edgeStep(cursor, innerWidth, innerHeight);
    if (step.x === 0 && step.y === 0) for (const key of keys) [step.x, step.y] = [step.x + ARROWS[key][0], step.y + ARROWS[key][1]];
    if (step.x !== 0 || step.y !== 0) view.scrollTo(scroll.x + step.x * SCROLL_STEP, scroll.y + step.y * SCROLL_STEP);
    else if (advanceBanners(view, due)) paintObjects(view, false);
    paintRoutes(view);
    paintPreview(view, due);
  };
  requestAnimationFrame(frame);
  try {
    await nativeWindow((_, close) => {
      view.close = close;
      return [place(el("div", { class: "empire-screen" }, borders, viewport, panel), -SCREEN.left, -SCREEN.top)];
    }, null, "city-window empire-editor");
  } finally {
    controller.abort();
  }
  // Another display mode lays the window out again.
  if (laidOutFor !== SCREEN.height) return openEmpireEditor(context);
  scenario.save();
  await context.editor.onEmpireChanged?.();
  return undefined;
}
