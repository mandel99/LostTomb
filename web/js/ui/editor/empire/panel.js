/**
 * Bottom panel of the empire editor: the tool buttons and the details of the current tool (native UiEmpireTradeWindow,
 * UiEditorToolLabelsLive and EmpireEditorInfoDrawLive with the button tables of the window). All positions are those of
 * the whole screen of the display mode.
 */
import { routeAt } from "../../../sim/editor/scenario/empireRoutes.js";
import { el, place } from "../../dom.js";
import { centred, gameText, sprite, text } from "../../advisors/advisorPage.js";
import { EDITOR_TEXTS, RED, SCREEN, clickArea, squareButton } from "../windows/shared.js";
import { LABEL_TEXTS, cityNameGroup } from "./mapPaint.js";
import { EmpireCityType, EmpireObjectKind, EmpireRouteKind } from "../../../sim/empire.js";
import { EmpireTool, ImageStep } from "../../../sim/editor/scenario/empireEditor.js";

/** Corner of the detail panel, from which its click areas are measured. */
const PANEL = Object.freeze({
  x: 223,
  height: 109,
  /** @returns {number} top of the panel */
  get y() { return SCREEN.height - 114; },
  /** @returns {number} width of the panel */
  get width() { return SCREEN.width - 238; },
});
/** Text groups besides the editor's own. */
const CITY_TYPES = 39;
const NAME_SIDES = 86;
const RESOURCES = 23;
const RESOURCE_ICONS = 713;
/** Fill colours (RGB565 63291 and 50712). */
const SAND = "rgb(247, 231, 222)";
const GREY = "rgb(198, 195, 198)";

/** Tool buttons in the order of the panel: tool and text entry. */
const TOOL_BUTTONS = Object.freeze([
  [EmpireTool.Add, 0], [EmpireTool.Edit, 1], [EmpireTool.Delete, 2], [EmpireTool.None, 3], [EmpireTool.NewRoute, 166], [EmpireTool.Routes, 167],
  [EmpireTool.Load, 223], [EmpireTool.Exit, 7],
]);
/** Picture buttons of an ornament: runtime picture, position in the panel, step and name. */
const PICTURE_BUTTONS = Object.freeze([
  { image: 16, x: 8, y: 8, step: ImageStep.Previous, label: "Previous picture" }, { image: 18, x: 8, y: 32, step: ImageStep.Next, label: "Next picture" },
  { image: 25, x: 32, y: 8, step: ImageStep.First, label: "First picture" }, { image: 25, x: 32, y: 32, step: ImageStep.Middle, label: "Middle picture" },
  { image: 25, x: 32, y: 56, step: ImageStep.Last, label: "Last picture" },
]);

/**
 * Filled rectangle.
 * @param {number} x left
 * @param {number} y top
 * @param {number} width width
 * @param {number} height height
 * @param {string} colour CSS colour
 * @returns {HTMLElement} the node
 */
function fill(x, y, width, height, colour) {
  const node = place(el("div", { class: "editor-fill" }), x, y, width, height);
  node.style.background = colour;
  return node;
}

/**
 * Raised frame (GraphicsDrawRaisedRect).
 * @param {number} x left
 * @param {number} y top
 * @param {number} width width
 * @param {number} [height] height
 * @returns {HTMLElement} the node
 */
function raised(x, y, width, height = 20) {
  return place(el("div", { class: "editor-raised" }), x, y, width, height);
}

/**
 * Gives a text the red of the highlighted entries.
 * @param {HTMLElement} node text node
 * @param {boolean} red whether it is highlighted
 * @returns {HTMLElement} the node
 */
function coloured(node, red) {
  node.dataset.colour = String(red ? RED : 0);
  return node;
}

/**
 * The parts of the panel.
 * @param {object} view window view: context, scenario, editor, art and the actions of the buttons
 * @returns {Promise<object[]>} the nodes
 */
export async function panelNodes(view) {
  const { context, editor, actions } = view;
  const name = (entry) => gameText(context, EDITOR_TEXTS, entry);
  const tools = TOOL_BUTTONS.map(([tool, entry], i) => {
    const x = i < 4 ? 15 : 119;
    const y = SCREEN.height - 86 + 20 * (i % 4);
    // The first six labels show which tool is on.
    return [raised(x, y, 100, 18), coloured(centred(x, y + 2, 100, name(entry)), i < 6 && editor.tool === tool),
      clickArea(x, y, 100, 18, name(entry), () => actions.tool(tool))];
  });
  return [
    fill(10, SCREEN.height - 116, SCREEN.width - 20, 115, SAND), raised(10, SCREEN.height - 116, SCREEN.width - 20, 115), text(15, SCREEN.height - 116, name(222), "Title"),
    fill(PANEL.x, PANEL.y, PANEL.width, PANEL.height, SAND), raised(PANEL.x, PANEL.y, PANEL.width, PANEL.height),
    // The price button can be pressed with every tool, although only the empty tool draws it.
    clickArea(PANEL.x + 8, PANEL.y + 80, 120, 20, name(204), actions.prices), tools, await toolDetails(view),
  ];
}

/**
 * Details of the current tool.
 * @param {object} view window view
 * @returns {Promise<object[]>} the nodes
 */
async function toolDetails(view) {
  const { context, scenario, editor } = view;
  switch (editor.tool) {
    case EmpireTool.Add: return addDetails(view);
    case EmpireTool.Edit: return editDetails(view, scenario.empire.objects[editor.selected]);
    case EmpireTool.NewRoute: case EmpireTool.Routes: return routeDetails(view);
    case EmpireTool.None: {
      const y = SCREEN.height - 34;
      return [raised(231, y, 150), centred(231, y + 4, 120, gameText(context, EDITOR_TEXTS, 204))];
    }
    default: return [];
  }
}

/**
 * Number of the selected picture.
 * @param {object} view window view
 * @param {number} y native text y
 * @returns {HTMLElement} the number
 */
function pictureNumber(view, y) {
  return centred(225, y, 48, `@${view.editor.image + 1} `);
}

/**
 * Preview of the selected ornament with its animation, and the buttons that step through the pictures.
 * @param {object} view window view; it gets the preview canvas
 * @returns {Promise<object[]>} the nodes
 */
async function ornamentPreview(view) {
  view.preview = place(el("canvas", { class: "empire-canvas", width: 88, height: 88 }), 294, SCREEN.height - 103, 88, 88);
  return [
    fill(293, SCREEN.height - 104, 90, 90, "white"), view.preview,
    ...await Promise.all(PICTURE_BUTTONS.map(({ image, x, y, step, label }) => (
      squareButton(view.context, image, PANEL.x + x, PANEL.y + y, label, () => view.actions.stepImage(step))))),
  ];
}

/**
 * Details of the tool that adds objects: the kind of the new object.
 * @param {object} view window view
 * @returns {Promise<object[]>} the nodes
 */
async function addDetails(view) {
  const { context, editor, actions } = view;
  return [
    fill(387, SCREEN.height - 110, SCREEN.width - 408, 98, GREY), pictureNumber(view, SCREEN.height - 28),
    editor.addKind === EmpireObjectKind.Ornament ? await ornamentPreview(view) : null,
    [0, 1, 2].map((kind) => {
      const y = SCREEN.height - 106 + 25 * kind;
      const label = gameText(context, EDITOR_TEXTS, 8 + kind);
      return [raised(393, y, 180), coloured(centred(393, y + 4, 180, label), editor.addKind === kind),
        clickArea(393, y, 180, 20, label, () => actions.addKind(kind))];
    }),
  ];
}

/**
 * Raised box with a centred text and its click area.
 * @param {{x: number, y: number, width: number, value: string, drop?: number, textWidth?: number, font?: string}} box box
 *   corner and width, its text, and the text's distance from the top, width and font
 * @param {string} label name for assistive technology
 * @param {() => void} action click action
 * @returns {HTMLElement[]} the nodes
 */
function valueBox({ x, y, width, value, drop = 4, textWidth = width, font = "Black" }, label, action) {
  return [raised(x, y, width), centred(x, y + drop, textWidth, value, font), clickArea(x, y, width, 20, label, action)];
}

/**
 * Details of the selected object.
 * @param {object} view window view
 * @param {object} object selected object
 * @returns {Promise<object[]>} the nodes
 */
async function editDetails(view, object) {
  const { context, actions } = view;
  const name = (entry) => gameText(context, EDITOR_TEXTS, entry);
  const number = (x, y, width, field, label) => valueBox({ x, y, width, value: `@${object[field]} ` }, label, () => actions.number(object, field));
  const details = async () => {
    switch (object.kind) {
      case EmpireObjectKind.Ornament: return ornamentPreview(view);
      case EmpireObjectKind.City: return cityDetails(view, object);
      case EmpireObjectKind.InvasionPoint: return [
        text(393, SCREEN.height - 100, name(69), "Title"), text(423, SCREEN.height - 64, name(70)), number(523, SCREEN.height - 68, 50, "invasionPathId", name(70)),
        text(423, SCREEN.height - 34, name(71)), number(523, SCREEN.height - 38, 50, "invasionYears", name(71)),
      ];
      case EmpireObjectKind.Label: {
        const label = gameText(context, LABEL_TEXTS, object.nameId);
        return valueBox({ x: 393, y: SCREEN.height - 84, width: 180, value: label, drop: 0, font: "Small" }, label, () => actions.labelText(object));
      }
      default: return [];
    }
  };
  return [pictureNumber(view, SCREEN.height - 52), fill(387, SCREEN.height - 110, SCREEN.width - 408, 98, SAND), pictureNumber(view, SCREEN.height - 28), await details()];
}

/**
 * Details of a city: type, name, side of the name, route, trade amounts, cost and resources.
 * @param {object} view window view
 * @param {object} city selected city
 * @returns {Promise<object[]>} the nodes
 */
async function cityDetails(view, city) {
  const { context, actions } = view;
  const name = (entry) => gameText(context, EDITOR_TEXTS, entry);
  const top = SCREEN.height - 112;
  const second = SCREEN.height - 87;
  const ours = city.cityType === EmpireCityType.Ours;
  const icon = async (list, slot, x, y) => {
    const resource = city[list][slot];
    return [
      place(el("div", { class: "empire-inset" }), x - 1, y - 1, 26, 26), await sprite(context, RESOURCE_ICONS, resource, x, y),
      clickArea(x - 1, y - 1, 26, 26, gameText(context, RESOURCES, resource), () => actions.resource(city, list, slot)),
    ];
  };
  const typeName = gameText(context, CITY_TYPES, city.cityType);
  const cityName = gameText(context, cityNameGroup(context), city.nameId);
  const side = gameText(context, NAME_SIDES, city.textAlign);
  const lists = ours
    ? city.sold.map((_, slot) => icon("sold", slot, 399 + 27 * (slot % 7), slot < 7 ? SCREEN.height - 61 : SCREEN.height - 33))
    : [...city.bought.keys()].flatMap((slot) => [icon("sold", slot, 524 + 30 * slot, SCREEN.height - 61), icon("bought", slot, 524 + 30 * slot, SCREEN.height - 33)]);
  return [
    valueBox({ x: 393, y: top, width: 180, value: typeName }, typeName, () => actions.cityType(city)),
    valueBox({ x: 593, y: top, width: 180, value: cityName }, cityName, () => actions.cityName(city)),
    valueBox({ x: 293, y: top, width: 100, value: side }, side, () => actions.nameSide(city)),
    text(393, SCREEN.height - 83, name(32)),
    valueBox({ x: 453, y: second, width: 50, value: `@${city.routeId} ` }, name(32), () => actions.number(city, "routeId")),
    // Our own city trades nothing by itself, but its amounts window opens natively too.
    ours ? clickArea(523, second, 100, 20, name(33), actions.amounts) : valueBox({ x: 523, y: second, width: 100, value: name(33) }, name(33), actions.amounts),
    text(653, SCREEN.height - 83, name(34)),
    valueBox({ x: 703, y: second, width: 80, value: `@${city.costToOpen} `, textWidth: 60 }, name(34), () => actions.number(city, "costToOpen")),
    ours ? null : [text(393, SCREEN.height - 55, name(36)), text(393, SCREEN.height - 27, name(5))],
    ...await Promise.all(lists),
  ];
}

/**
 * Details of the selected route: number, kind, delete, its two cities and its length.
 * @param {object} view window view
 * @returns {Promise<object[]>} the nodes
 */
async function routeDetails(view) {
  const { context, scenario, editor, actions } = view;
  const name = (entry) => gameText(context, EDITOR_TEXTS, entry);
  const { routes, objects } = scenario.empire;
  const route = routeAt(routes, editor.route);
  const kind = route.kind === EmpireRouteKind.Land ? 171 : route.kind === EmpireRouteKind.Sea ? 170 : 169;
  const cityName = (index, y) => (index < 0 ? null : centred(593, y, 180, gameText(context, cityNameGroup(context), objects[index].nameId)));
  // Only the route tool takes these rows; the third one has no drawing.
  const row = (y, label, action) => (editor.tool === EmpireTool.Routes ? clickArea(393, PANEL.y + y, 180, 25, label, action) : null);
  return [
    raised(393, SCREEN.height - 104, 180), text(413, SCREEN.height - 100, `${name(32)} ${editor.route}`),
    raised(393, SCREEN.height - 79, 180), text(413, SCREEN.height - 75, name(kind)), raised(393, SCREEN.height - 29, 180), text(413, SCREEN.height - 25, name(168)),
    cityName(route.firstObject, SCREEN.height - 108), cityName(route.lastObject, SCREEN.height - 88),
    text(593, SCREEN.height - 68, `${name(173)} ${route.path.length * route.step}`),
    row(10, name(32), actions.routeNumber), row(35, name(kind), actions.routeKind), row(60, name(173), actions.routeSpacing),
    row(85, name(168), actions.routeDelete),
  ];
}
