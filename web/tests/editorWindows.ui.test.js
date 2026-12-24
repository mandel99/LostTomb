/** Tests that open the editor windows on a stub document and press their buttons. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawnTexts, installDomStub, stubContext } from "./domStub.js";
import { addCity, emptyScenario } from "./editorWindows.fixture.js";
import { openEditorWindow } from "../js/ui/editor/windows/index.js";
import { linkedEvent } from "../js/ui/editor/windows/eventWindows.js";
import { panelNodes } from "../js/ui/editor/empire/panel.js";
import { checkSelectedCity, mapActions, panelActions } from "../js/ui/editor/empire/index.js";
import { EmpireTool, createEmpireEditorState } from "../js/sim/editor/scenario/empireEditor.js";
import { EventFlag } from "../js/sim/events.js";

installDomStub();

/** Open dialogs of the stub document, the front one last. */
const dialogs = [];

/**
 * Lets the pending promises of a window run.
 * @returns {Promise<void>} resolves after a few timer turns
 */
async function settle() {
  for (let i = 0; i < 5; i += 1) await new Promise((resolve) => { setTimeout(resolve, 2); });
}

const createElement = document.createElement.bind(document);
/**
 * Creates an element that can also be a dialog.
 * @param {string} tag element name
 * @returns {object} the element
 */
document.createElement = (tag) => {
  const node = createElement(tag);
  node.showModal = () => dialogs.push(node);
  node.close = () => {
    dialogs.splice(dialogs.indexOf(node), 1);
    for (const handler of node.listeners.close ?? []) handler({});
  };
  node.remove = () => {};
  node.replaceChildren = (...nodes) => { node.children = nodes; };
  node.querySelectorAll = () => [];
  return node;
};
document.body = createElement("body");
document.querySelectorAll = (selector) => (selector === "dialog[open]" ? [...dialogs] : []);
document.querySelector = () => null;
globalThis.addEventListener ??= () => {};
globalThis.requestAnimationFrame ??= (callback) => setTimeout(callback, 1);
globalThis.ResizeObserver ??= class {
  /** @param {() => void} callback runs once after the layout */
  constructor(callback) { this.callback = callback; }

  /** Reports the layout at once. */
  observe() { setTimeout(this.callback, 1); }

  /** Nothing to stop. */
  disconnect() {}
};

/**
 * All elements below a node.
 * @param {object} node stub element
 * @returns {object[]} the elements in drawing order
 */
function below(node) {
  return node.children.filter((child) => typeof child === "object").flatMap((child) => [child, ...below(child)]);
}

/**
 * Newest layer of the front window.
 * @returns {object[]} its elements
 */
function front() {
  const window = below(dialogs.at(-1)).find((node) => node.attributes.class === "native-window" || node.className.includes("native-window"));
  return below(window.children.at(-1));
}

/**
 * Presses a button of the front window.
 * @param {string} label its name
 * @param {number} [place] which one of several
 * @returns {Promise<void>} resolves when the window has settled
 */
async function press(label, place = 0) {
  const area = front().filter((node) => node.attributes["aria-label"] === label)[place];
  assert.ok(area, `no button ${label}`);
  area.click();
  await settle();
}

/**
 * Context with an empty scenario.
 * @returns {{context: object, scenario: object}} the context and its scenario
 */
function editorContext() {
  const { scenario } = emptyScenario();
  return { context: stubContext({ editor: { scenario } }), scenario };
}

test("the settings take a typed number and return to the map dialog", async () => {
  const { context, scenario } = editorContext();
  const changed = [];
  context.editor.onScenarioChanged = (id) => changed.push(id);
  void openEditorWindow("ScenarioDialog", context);
  await settle();
  await press("44/88", 1);
  assert.equal(dialogs.length, 2);
  await press("44/39");
  for (const digit of ["7", "5", "0"]) await press(digit);
  await press("44/16");
  assert.equal(scenario.metadata.initialFunds, 750);
  assert.ok(drawnTexts(front()).some(({ text }) => text === "@750 "));
  dialogs.at(-1).close();
  await settle();
  assert.deepEqual([dialogs.length, changed], [1, ["WindowEditorSettings"]]);
  await press("44/77");
  assert.equal(scenario.metadata.climate, 1);
  dialogs.at(-1).close();
  await settle();
});

test("win criteria, gods, flood and buildings write their fields", async () => {
  const { context, scenario } = editorContext();
  const visit = async (id, ...labels) => {
    void openEditorWindow(id, context);
    await settle();
    for (const [label, place] of labels) await press(label, place);
    dialogs.at(-1).close();
    await settle();
  };
  await visit("WindowEditorWinCriteria", ["44/54", 0], ["44/50", 0]);
  assert.deepEqual([scenario.metadata.survivalMode, scenario.metadata.ratingGoalEnabled[0]], [1, 1]);
  await visit("WindowEditorGods", ["187/0", 2], ["18/0", 2]);
  assert.deepEqual([scenario.metadata.godStatus[2], scenario.metadata.templeComplexes[2]], [1, 1]);
  await visit("WindowEditorFlood", ["44/193", 0]);
  assert.equal(scenario.flood.initialQuality > 0, true);
  await visit("WindowEditorAllowedBuildings", ["67/2", 0]);
  assert.equal(scenario.metadata.allowedBuildings[2], 1);
  await visit("WindowEditorMonuments", ["311/0", 0], ["311/1", 0]);
  assert.equal(scenario.metadata.monumentEra, 1);
});

test("an event is created, opened and edited", async () => {
  const { context, scenario } = editorContext();
  void openEditorWindow("WindowEditorEventList", context);
  await settle();
  await press("44/96");
  assert.equal(scenario.events.count, 1);
  front().find((node) => node.attributes["aria-label"]?.startsWith(" 0 156/1")).click();
  await settle();
  await press("156/1");
  await press("156/2");
  const [event] = scenario.events.events;
  assert.equal(event.type, 2);
  assert.ok(drawnTexts(front()).some(({ text }) => text === "36/0"));
  await press("44/157");
  assert.equal(event.flags, EventFlag.recurring);
  for (const dialog of [...dialogs].reverse()) dialog.close();
  await settle();
});

test("a link names another event that only follows one", () => {
  const { scenario } = emptyScenario();
  const table = scenario.events;
  table.count = 2;
  Object.assign(table.events[0], { id: 0, flags: 0 });
  Object.assign(table.events[1], { id: 1, flags: EventFlag.chainOnly });
  assert.equal(linkedEvent(table, table.events[0], 1), table.events[1]);
  assert.equal(linkedEvent(table, table.events[1], 0), null);
  assert.equal(linkedEvent(table, table.events[1], 1), null);
  assert.equal(linkedEvent(table, table.events[0], 5), null);
});

/**
 * View of the empire editor without its window.
 * @returns {{view: object, scenario: object, log: string[]}} the view, its scenario and what it was asked to do
 */
function empireView() {
  const { context, scenario } = editorContext();
  const log = [];
  const editor = context.editor.empire = createEmpireEditorState();
  const art = {
    ornaments: { base: 100, limit: 109 }, sizeOf: () => ({ width: 40, height: 20 }), record: () => null, picture: () => null, firstOfKind: (kind) => 109 + kind,
  };
  const view = { context, scenario, editor, art, paint: () => {}, refresh: async () => { log.push("refresh"); }, close: () => log.push("close") };
  view.actions = panelActions(view);
  view.map = mapActions(view);
  return { view, scenario, log };
}

test("the empire editor adds an object, picks it and draws its details", async () => {
  const { view, scenario } = empireView();
  await view.actions.tool(EmpireTool.Add);
  await view.actions.addKind(1);
  view.map.press({ x: 200, y: 100 });
  view.map.move({ x: 220, y: 100 }, true);
  view.map.release({ x: 220, y: 100 });
  const city = scenario.empire.objects[0];
  assert.deepEqual([city.kind, city.inUse, city.cityType, city.x], [1, 2, 3, 200]);
  view.map.rightPress({ x: 220, y: 100 });
  assert.equal(view.editor.tool, EmpireTool.Edit);
  await view.actions.nameSide(city);
  assert.equal(city.textAlign, 1);
  const labels = (await panelNodes(view)).flat(Infinity).filter(Boolean).map((node) => node.attributes["aria-label"]).filter(Boolean);
  assert.ok(labels.includes("39/3"));
  assert.equal(labels.filter((label) => label === "23/0").length, 16);
});

test("the empire editor draws a route with both route tools", async () => {
  const { view, scenario } = empireView();
  await view.actions.tool(EmpireTool.NewRoute);
  const route = scenario.empire.routes[view.editor.route];
  route.step = 5;
  view.map.release({ x: 0, y: 0 });
  view.map.move({ x: 50, y: 0 }, false);
  view.map.release({ x: 50, y: 0 });
  assert.equal(route.points.length, 3);
  view.map.rightRelease({ x: 50, y: 0 });
  assert.equal(view.editor.tool, EmpireTool.Routes);
  view.map.press({ x: 0, y: 0 });
  view.map.move({ x: 0, y: 30 }, true);
  view.map.release({ x: 0, y: 30 });
  assert.deepEqual(route.points[0], { x: 0, y: 30 });
  await view.actions.routeDelete();
  assert.equal(route.points.length, 0);
});

test("too many foods keep the empire editor open, and a city without straw warns", async () => {
  const { view, scenario, log } = empireView();
  addCity(scenario, 0, { cityType: 0, sold: [1, 3, 4, 5, 6] });
  void view.actions.tool(EmpireTool.Exit);
  await settle();
  assert.deepEqual([log.includes("close"), dialogs.length], [false, 1]);
  dialogs.at(-1).close();
  await settle();
  scenario.empire.objects[0].sold.fill(0);
  await view.actions.tool(EmpireTool.Exit);
  assert.ok(log.includes("close"));
  scenario.empire.objects[0].sold[0] = 2;
  Object.assign(view.editor, { tool: EmpireTool.Edit, selected: 0 });
  checkSelectedCity(view);
  await settle();
  assert.equal(dialogs.length, 1);
  assert.equal(scenario.empire.objects[0].sold[0], 0);
  dialogs.at(-1).close();
});
