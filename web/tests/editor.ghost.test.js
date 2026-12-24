/** Tests of the empire slot, the route tool with a full table and the rules of the editor ghost. */
import assert from "node:assert/strict";
import { test } from "node:test";
import { readEmpireSlot } from "../js/sim/editor/empireSlot.js";
import { extendRoute, freeRoute, pressRoute, routeAt } from "../js/sim/editor/scenario/empireRoutes.js";
import { decodeRouteSlots, encodeRouteSlots } from "../js/sim/editor/scenario/scenarioState.js";
import { EmpireTool, deleteRoute, pressTool } from "../js/sim/editor/scenario/empireEditor.js";
import { hasEditorGhost } from "../js/ui/editor/editorGhost.js";
import { EditorTool } from "../js/sim/buildMenu.js";

const ROUTE_BYTES = 324;
const ROUTES_AT = 785280;
const FILE_BYTES = 1910880;

/** An empire file with one city in the first slot and a two-point route 1. */
function empireFile() {
  const bytes = new Uint8Array(FILE_BYTES);
  const view = new DataView(bytes.buffer);
  bytes[0] = 7; // header of slot 0
  view.setUint8(1280, 1); // kind: city
  view.setUint8(1281, 1); // in use
  view.setInt16(1284, 100, true); // x
  view.setInt16(1286, 100, true); // y
  view.setInt16(1288, 20, true); // width
  view.setInt16(1290, 20, true); // height
  view.setUint32(1280 + 64, 4, true); // high trade of resource 2
  view.setUint32(1280 + 72, 8, true); // low trade of resource 3
  for (const [route, step] of [[0, 5], [1, 5], [2, 90]]) {
    const at = ROUTES_AT + route * ROUTE_BYTES;
    view.setUint8(at, step);
    view.setInt16(at + 8, 105, true);
    view.setInt16(at + 10, 105, true);
    view.setInt16(at + 14, 205, true);
    view.setInt16(at + 16, 105, true);
    view.setUint8(at + 320, 1);
    view.setUint8(at + 321, 2);
    view.setUint8(at + 322, 1);
  }
  return bytes.buffer;
}

test("a slot fills the objects with upgraded trade levels and rebuilds the routes", () => {
  const sections = { empireObjects: { data: new Uint8Array(200 * 98) }, empireCitySlots: { data: new Uint8Array(1280) } };
  sections.empireCitySlots.data[0] = 9;
  const { objects, routes } = readEmpireSlot(empireFile(), 0, sections, 2);
  assert.equal(objects[0].x, 100);
  assert.equal(objects[0].tradeAmounts[2], 3);
  assert.equal(objects[0].tradeAmounts[3], 1);
  assert.equal(objects[0].tradeAmounts[35], 2);
  assert.equal(routes[0].points.length, 0);
  assert.equal(routes[1].points.length, 2);
  assert.equal(routes[1].firstObject, 0);
  assert.equal(routes[1].lastObject, -1);
  assert.ok(routes[1].path.length > 0);
  assert.deepEqual([routes[2].step, routes[2].inUse, routes[2].points.length], [5, 0, 0]);
  assert.equal(sections.empireCitySlots.data[64], 9);
});

test("a slot outside the file loads nothing", () => {
  const sections = { empireObjects: { data: new Uint8Array(200 * 98) } };
  assert.equal(readEmpireSlot(empireFile(), 40, sections, 0), null);
  assert.equal(readEmpireSlot(empireFile(), -1, sections, 0), null);
});

test("with every route taken the new route tool selects -1 and clears two trade limits of route 18", () => {
  const routes = decodeRouteSlots(undefined);
  for (const route of routes) Object.assign(route, { inUse: 1, points: [{ x: 1, y: 1 }, { x: 2, y: 2 }] });
  assert.equal(freeRoute(routes), -1);
  const objects = Array.from({ length: 200 }, (_, index) => ({ index, inUse: 0, kind: 0 }));
  const editor = { route: 1, selected: 0, next: 0, tool: EmpireTool.None };
  const tradeLimits = Array.from({ length: 20 * 36 }, () => 4660);
  pressTool({ empire: { objects, routes }, tradeLimits }, editor, EmpireTool.NewRoute, {});
  assert.equal(editor.route, -1);
  assert.equal(-1 in routes, false);
  // Pomegranates (5) become 0; game meat (8) keeps its low byte only.
  assert.deepEqual([tradeLimits[18 * 36 + 5], tradeLimits[18 * 36 + 8]], [0, 52]);
  assert.equal(tradeLimits.filter((limit) => limit !== 4660).length, 2);
  extendRoute(routeAt(routes, -1), { x: 5, y: 5 }, objects);
  assert.deepEqual(pressRoute(routes, -1, { x: 900, y: 900 }, objects), { selected: -1, drag: -1 });
  deleteRoute(routes, editor);
  assert.deepEqual([editor.route, -1 in routes, routeAt(routes, -1).points.length], [-1, false, 0]);
  assert.equal(routes.every((route) => route.points.length === 2), true);
  assert.equal(routes[19].points.length, 2);
  const section = { data: new Uint8Array(50 * ROUTE_BYTES) };
  encodeRouteSlots(section, routes);
  assert.equal(section.data[19 * ROUTE_BYTES + 321], 2);
});

test("the ghost shows for the tools of the editor only", () => {
  assert.equal(hasEditorGhost(null), false);
  assert.equal(hasEditorGhost(EditorTool.FishingPoint), true);
});
