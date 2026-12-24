/** Tests of the empire editor's objects, routes, trade and city checks. */
import { test } from "node:test";
import assert from "node:assert/strict";
import * as editor from "../js/sim/editor/scenario/empireEditor.js";
import * as routes from "../js/sim/editor/scenario/empireRoutes.js";
import * as trade from "../js/sim/editor/scenario/trade.js";
import { EmpireObjectKind } from "../js/sim/empire.js";
import { ResourceId } from "../js/sim/buildMenu.js";
import { addCity, emptyScenario } from "./editorWindows.fixture.js";

const ornaments = { base: 100, limit: 109 };
const images = { ornaments, cityImage: () => 500, sizeOf: () => ({ width: 40, height: 20 }) };

test("an ornament follows the mouse until the button is let go", () => {
  const { scenario } = emptyScenario();
  const { objects } = scenario.empire;
  const state = Object.assign(editor.createEmpireEditorState(), { tool: editor.EmpireTool.Add, image: 103 });
  editor.placeObject(scenario, state, { index: 0, at: { x: 100, y: 50 }, released: false, isNew: true }, images);
  assert.equal(editor.nextObjectSlot(objects), 0);
  editor.placeObject(scenario, state, { index: 0, at: { x: 120, y: 50 }, released: true, isNew: true }, images);
  assert.deepEqual([objects[0].x, objects[0].y, objects[0].imageOffset, objects[0].inUse], [100, 40, 3, 2]);
  assert.equal(editor.nextObjectSlot(objects), 1);
  editor.pressTool(scenario, state, editor.EmpireTool.Edit, images);
  assert.equal(state.image, 103);
  editor.stepImage(objects, state, editor.ImageStep.Last, ornaments);
  editor.stepImage(objects, state, editor.ImageStep.Next, ornaments);
  assert.deepEqual([objects[0].imageId, objects[0].imageOffset], [100, 0]);
  assert.equal(editor.nudgeObject(scenario, state, 1, 0), true);
  assert.equal(objects[0].x, 101);
});

test("deleting an object moves the later ones up", () => {
  const { scenario } = emptyScenario();
  const { objects } = scenario.empire;
  for (let i = 0; i < 3; i += 1) addCity(scenario, i, { nameId: i + 1 });
  editor.removeObject(objects, 0);
  assert.deepEqual(objects.slice(0, 3).map(({ index, nameId, inUse }) => [index, nameId, inUse]), [[0, 2, 2], [1, 3, 2], [2, 0, 0]]);
});

test("route clicks add, move, split and remove points", () => {
  const { scenario } = emptyScenario();
  const { objects, routes: all } = scenario.empire;
  addCity(scenario, 0, { x: -10, y: -10 });
  const route = Object.assign(all[1], { step: 5, kind: 1 });
  routes.extendRoute(route, { x: 0, y: 0 }, objects);
  routes.moveRoutePoint(route, 1, { x: 60, y: 0 }, objects);
  routes.extendRoute(route, { x: 100, y: 0 }, objects);
  assert.equal(route.points.length, 3);
  assert.equal(route.inUse, 1);
  assert.equal(route.firstObject, 0);
  assert.equal(route.lastObject, -1);
  const split = routes.pressRoute(all, 1, { x: 50, y: 4 }, objects);
  assert.deepEqual(split, { selected: 1, drag: 1 });
  assert.deepEqual(route.points[1], { x: 50, y: 4 });
  assert.equal(routes.removeRoutePoint(route, { x: 50, y: 4 }, objects), true);
  while (route.points.length) routes.removeRoutePoint(route, route.points[0], objects);
  assert.equal(route.inUse, 0);
  assert.equal(routes.freeRoute(all), 1);
});

test("typing an unused route number starts a new route", () => {
  const { scenario } = emptyScenario();
  const state = editor.createEmpireEditorState();
  editor.selectRoute(scenario.empire.routes, state, 25);
  assert.deepEqual([state.route, state.tool], [1, editor.EmpireTool.None]);
  editor.selectRoute(scenario.empire.routes, state, 7);
  assert.deepEqual([state.route, state.tool], [7, editor.EmpireTool.NewRoute]);
});

test("a chosen resource sets its yearly amount and a fifth food is refused", () => {
  const { scenario } = emptyScenario();
  const city = addCity(scenario, 0, { cityType: 5, routeId: 1, sold: [1, 3, 4, 5] });
  assert.equal(editor.countFoodKinds(scenario.empire.objects), 4);
  assert.equal(editor.chooseResource(scenario, city, "sold", 4, 6), 69);
  assert.equal(city.sold[4], 0);
  assert.equal(editor.chooseResource(scenario, city, "bought", 0, ResourceId.Wood), 0);
  assert.equal(city.tradeAmounts[ResourceId.Wood], 2);
  assert.equal(editor.resourceChoices(city, "bought", 1).includes(ResourceId.Wood), false);
  editor.chooseResource(scenario, city, "bought", 0, 0);
  assert.equal(city.tradeAmounts[ResourceId.Wood], 0);
  editor.initTradeLimits(scenario);
  trade.normalizeTradeAmounts(scenario.empire.objects);
  editor.initTradeLimits(scenario);
  assert.equal(scenario.tradeLimits[36 + 3], 25);
});

test("our meat needs straw", () => {
  const { scenario } = emptyScenario();
  const ours = addCity(scenario, 0, { cityType: 0 });
  assert.equal(editor.chooseResource(scenario, ours, "sold", 0, ResourceId.Meat), 70);
  ours.sold[3] = ResourceId.Meat;
  assert.equal(editor.validateCity(scenario, ours), 71);
  assert.equal(ours.sold.includes(ResourceId.Meat), false);
});

test("straw missing withdraws sold meat only, not another resource", () => {
  const { scenario } = emptyScenario();
  const ours = addCity(scenario, 0, { cityType: 0, sold: [ResourceId.Lettuce, ResourceId.Meat] });
  editor.validateCity(scenario, ours);
  assert.deepEqual([ours.sold.includes(ResourceId.Lettuce), ours.sold.includes(ResourceId.Meat)], [true, false]);
});

test("the label box is for labels, other kinds take their picture's size", () => {
  const { scenario } = emptyScenario();
  const { objects } = scenario.empire;
  const sizes = [[editor.EmpireTool.Add, EmpireObjectKind.Label], [editor.EmpireTool.Add, EmpireObjectKind.InvasionPoint]].map(([tool, addKind], index) => {
    const state = Object.assign(editor.createEmpireEditorState(), { tool, addKind });
    editor.placeObject(scenario, state, { index, at: { x: 200, y: 200 }, released: true, isNew: true }, images);
    return [objects[index].imageWidth, objects[index].imageHeight];
  });
  assert.deepEqual(sizes, [[90, 20], [40, 20]]);
});

test("only one city of ours and one of the Pharaoh stay", () => {
  const { scenario } = emptyScenario();
  const first = addCity(scenario, 0, { cityType: 0 });
  const second = addCity(scenario, 1, { cityType: 0 });
  editor.beginCityEdit(second);
  assert.equal(editor.settleCityTypes(scenario), true);
  assert.deepEqual([first.cityType, second.cityType, scenario.metadata.kingdomFixed], [4, 0, 1]);
  assert.equal(editor.settleCityTypes(scenario), false);
});

test("trade amounts cycle and prices reset", () => {
  const { scenario } = emptyScenario();
  const city = addCity(scenario, 0, { cityType: 5, sold: [3], bought: [20] });
  assert.deepEqual(trade.tradedResources(city), [3, 20]);
  for (const expected of [1, 2, 3, 0]) {
    trade.nextTradeAmount(city, 3);
    assert.equal(city.tradeAmounts[3], expected);
  }
  trade.resetPrices(scenario.prices);
  assert.deepEqual([scenario.prices[2], scenario.prices[3], scenario.prices[42]], [28, 21, 0]);
  assert.equal(trade.PRICE_RESOURCES.length, 33);
  // The native entry -1 would write before the table; the last resource gets its own default.
  assert.deepEqual([-1 in scenario.prices, -2 in scenario.prices, scenario.prices[70], scenario.prices[71]], [false, false, 72, 54]);
  assert.equal(trade.isTraded(scenario, 20), true);
  assert.equal(trade.isTraded(scenario, 4), false);
});
