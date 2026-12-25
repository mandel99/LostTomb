// Tests for the empire data (js/sim/empire.js) and the pure helpers of the empire window.
// The save-file test reads the local game folder (see gameFiles.js) and skips when it is absent.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame } from "../js/assets/saveFile.js";
import {
  OBJECT_BYTES, ROUTE_BYTES, TRADE_TABLE_BYTES, EmpireCityType, EmpireObjectKind, EmpireRouteKind,
  adjustTradeQuota, adjustedLimit, linkCityRecords, decodeEmpireObjects, decodeStrayEmpireObjects, decodeEmpireRoutes, decodeTradeTable,
  hasTradeLimit, isTradingCity, openTradeRoute, tradeRoutePopup, rebuildRoutePath, raTradeValues, readEmpire, routeIsOpen,
} from "../js/sim/empire.js";
import {
  clampScroll, objectAt, displayedAmount, invasionMarkerPlacement, namePlacement, nearestTarget, nextSpriteFrame, openTipSpan, routeDrawn,
  routeInfoEntry, tradeRowResources,
} from "../js/ui/empire/empireWindow.js";

const SAVE_PATH = "Save/00000000.sav";
/** Object record fields used to build test data (saved layout). */
const FIELD = Object.freeze({ kind: 0, inUse: 1, x: 4, y: 6, imageWidth: 8, imageHeight: 10, textAlign: 19, cityType: 24, nameId: 25, routeId: 26, isOpen: 27, sold: 30, bought: 52 });
const ROUTE_FIELD = Object.freeze({ step: 0, points: 8, pointCount: 321, kind: 320, inUse: 322 });
const SAMPLE_CITY_NAME = 33;

/**
 * Writes an int16 into a byte buffer.
 * @param {Uint8Array} bytes target
 * @param {number} at byte offset
 * @param {number} value value to write
 */
function putInt16(bytes, at, value) {
  new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength).setInt16(at, value, true);
}

/**
 * Builds one saved object record for the tests.
 * @param {object} fields field values by name
 * @returns {Uint8Array} the record
 */
function objectRecord(fields) {
  const bytes = new Uint8Array(OBJECT_BYTES);
  bytes[FIELD.kind] = fields.kind ?? 0;
  bytes[FIELD.inUse] = fields.inUse ?? 1;
  putInt16(bytes, FIELD.x, fields.x ?? 0);
  putInt16(bytes, FIELD.y, fields.y ?? 0);
  putInt16(bytes, FIELD.imageWidth, fields.imageWidth ?? 0);
  putInt16(bytes, FIELD.imageHeight, fields.imageHeight ?? 0);
  bytes[FIELD.textAlign] = fields.textAlign ?? 0;
  bytes[FIELD.cityType] = fields.cityType ?? 0;
  bytes[FIELD.nameId] = fields.nameId ?? 0;
  bytes[FIELD.routeId] = fields.routeId ?? 0;
  bytes[FIELD.isOpen] = fields.isOpen ? 1 : 0;
  (fields.sold ?? []).forEach((r, i) => { bytes[FIELD.sold + i] = r; });
  (fields.bought ?? []).forEach((r, i) => { bytes[FIELD.bought + i] = r; });
  return bytes;
}

/**
 * Concatenates byte arrays.
 * @param {Uint8Array[]} parts parts in order
 * @returns {Uint8Array} the joined bytes
 */
function joinBytes(parts) {
  const out = new Uint8Array(parts.reduce((n, p) => n + p.length, 0));
  let at = 0;
  for (const p of parts) {
    out.set(p, at);
    at += p.length;
  }
  return out;
}

test("RA milestones adjust trade quotas like GodsRaAdjustValue", () => {
  assert.equal(adjustTradeQuota(0, 1, 0, 0), 0);
  assert.equal(adjustTradeQuota(25, 1, 0, 0), 40);
  assert.equal(adjustTradeQuota(15, 1, 0, 0), 25);
  assert.equal(adjustTradeQuota(5, 1, 0, 0), 15);
  assert.equal(adjustTradeQuota(40, 0, 0, 1), 25);
  assert.equal(adjustTradeQuota(25, 0, 0, 1), 15);
  assert.equal(adjustTradeQuota(15, 0, 0, 1), 0);
  assert.equal(adjustTradeQuota(40, 0, 1, 0), 15);
  assert.equal(adjustTradeQuota(25, 0, 1, 0), 0);
  assert.equal(adjustTradeQuota(30, 0, 0, 0), 30);
  assert.equal(adjustTradeQuota(30, 0, 1, 1), 30);
});

test("trading city types and route kinds follow the native enums", () => {
  assert.equal(isTradingCity(EmpireCityType.PharaohTrade), true);
  assert.equal(isTradingCity(EmpireCityType.EgyptianTrade), true);
  assert.equal(isTradingCity(EmpireCityType.ForeignTrade), true);
  assert.equal(isTradingCity(EmpireCityType.Pharaoh), false);
  assert.equal(EmpireRouteKind.Sea, 2);
  assert.equal(EmpireObjectKind.City, 1);
});

test("object table stops at the first unused record", () => {
  const data = joinBytes([
    objectRecord({ kind: EmpireObjectKind.City, x: 100, y: 200, imageWidth: 37, imageHeight: 34, nameId: SAMPLE_CITY_NAME, cityType: 1, routeId: 3, isOpen: true, sold: [8], bought: [5] }),
    objectRecord({ kind: EmpireObjectKind.Label, nameId: 2 }),
    objectRecord({ inUse: 0, kind: EmpireObjectKind.City }),
    objectRecord({ kind: EmpireObjectKind.City }),
  ]);
  const objects = decodeEmpireObjects(data);
  assert.equal(objects.length, 2);
  assert.equal(objects[0].x, 100);
  assert.equal(objects[0].nameId, SAMPLE_CITY_NAME);
  assert.equal(objects[0].isOpen, true);
  assert.deepEqual(objects[0].sold, [8]);
  assert.deepEqual(objects[0].bought, [5]);
  assert.equal(objects[1].kind, EmpireObjectKind.Label);
});

test("the records in use behind the first unused record are read apart, with their table index", () => {
  const data = joinBytes([
    objectRecord({ kind: EmpireObjectKind.City }),
    objectRecord({ inUse: 0 }),
    objectRecord({ kind: EmpireObjectKind.Ornament, inUse: 176, x: 7 }),
    objectRecord({ inUse: 0, kind: EmpireObjectKind.City }),
    objectRecord({ kind: EmpireObjectKind.City, x: 9 }),
  ]);
  assert.deepEqual(decodeEmpireObjects(data).map((object) => object.index), [0]);
  const stray = decodeStrayEmpireObjects(data);
  assert.deepEqual(stray.map((object) => [object.index, object.kind, object.inUse, object.x]), [
    [2, EmpireObjectKind.Ornament, 176, 7], [4, EmpireObjectKind.City, 1, 9],
  ]);
  assert.deepEqual(decodeStrayEmpireObjects(joinBytes([objectRecord({ kind: EmpireObjectKind.City })])), []);
});

test("route rebuild samples every step along each segment, its end included", () => {
  const route = { step: 5, points: [{ x: 0, y: 0 }, { x: 10, y: 0 }, { x: 10, y: -10 }] };
  const path = rebuildRoutePath(route);
  assert.deepEqual(path.map((p) => [p.x, p.y, p.segment]), [[0, 0, 0], [5, 0, 0], [10, 0, 0], [10, 0, 1], [10, -5, 1], [10, -10, 1]]);
});

test("route table decodes points, kind and open state", () => {
  const bytes = new Uint8Array(ROUTE_BYTES * 50);
  bytes[ROUTE_FIELD.step] = 5;
  bytes[ROUTE_FIELD.kind] = EmpireRouteKind.Sea;
  bytes[ROUTE_FIELD.inUse] = 1;
  bytes[ROUTE_FIELD.pointCount] = 2;
  putInt16(bytes, ROUTE_FIELD.points, 0);
  putInt16(bytes, ROUTE_FIELD.points + 6, 10);
  const routes = decodeEmpireRoutes(bytes);
  assert.equal(routes.length, 50);
  assert.equal(routes[0].inUse, true);
  assert.equal(routes[0].kind, EmpireRouteKind.Sea);
  assert.deepEqual(routes[0].path.map((p) => p.x), [0, 5, 10]);
  assert.equal(routes[1].inUse, false);
});

test("trade tables decode 36 resource amounts per row", () => {
  const bytes = new Uint8Array(TRADE_TABLE_BYTES * 2);
  new DataView(bytes.buffer).setInt32(TRADE_TABLE_BYTES + 4 * 8, 25, true);
  const rows = decodeTradeTable(bytes);
  assert.equal(rows.length, 2);
  assert.equal(rows[1][8], 25);
  assert.equal(rows[0][8], 0);
});

test("route open state and trade limits use the route's city", () => {
  const objects = decodeEmpireObjects(joinBytes([
    objectRecord({ kind: EmpireObjectKind.City, routeId: 4, isOpen: true, cityType: EmpireCityType.PharaohTrade, sold: [8], bought: [9] }),
  ]));
  assert.equal(routeIsOpen(objects, 4), true);
  assert.equal(routeIsOpen(objects, 5), false);
  const limits = [];
  limits[4] = Array.from({ length: 36 }, (_, r) => (r === 8 ? 25 : 0));
  const ra = raTradeValues({});
  assert.equal(adjustedLimit(objects[0], limits, 8, ra), 25);
  assert.equal(hasTradeLimit(objects[0], limits, 8, ra), true);
  assert.equal(hasTradeLimit(objects[0], limits, 9, ra), false);
  assert.deepEqual(tradeRowResources(objects[0], limits, false, ra), [8]);
  assert.deepEqual(tradeRowResources(objects[0], limits, true, ra), []);
});

test("displayed amounts scale stored hundredths except unscaled resources", () => {
  assert.equal(displayedAmount(8, 3), 300);
  assert.equal(displayedAmount(10, 3), 3);
});

test("scroll clamps to the map", () => {
  // Native EmpireCheckScrollBoundariesBorrowed (game/commerce/EmpireQueries.c): an offset at or past the bound
  // (content minus viewport, 1200 - 608 here) becomes the bound minus one.
  assert.equal(clampScroll(-5, 1200, 608), 0);
  assert.equal(clampScroll(900, 1200, 608), 591);
  assert.equal(clampScroll(592, 1200, 608), 591);
  assert.equal(clampScroll(100, 1200, 608), 100);
});

test("the tooltip box of an open slot starts where the box of the slot above ends", () => {
  assert.deepEqual([0, 1, 2, 5].map(openTipSpan), [
    { drop: 0, height: 26 }, { drop: 0, height: 26 }, { drop: 6, height: 20 }, { drop: 6, height: 20 },
  ]);
});

test("city names anchor to their picture", () => {
  const size = { width: 40, height: 21 };
  assert.deepEqual(namePlacement(2, size, 10, 10, 25), { left: 50, top: 20 });
  assert.deepEqual(namePlacement(0, size, 10, 10, 25), { left: -15, top: 20 });
  assert.deepEqual(namePlacement(1, size, 10, 10, 25), { left: 17, top: 0 });
  assert.deepEqual(namePlacement(3, size, 10, 10, 25), { left: 17, top: 36 });
});

test("a banner frame runs from one to its last frame and back when reversible", () => {
  const forward = { sprites: 3, canReverse: false };
  assert.equal(nextSpriteFrame(0, forward, false), 1);
  assert.equal(nextSpriteFrame(2, forward, false), 2);
  assert.equal(nextSpriteFrame(2, forward, true), 3);
  assert.equal(nextSpriteFrame(3, forward, true), 1);
  const both = { sprites: 3, canReverse: true };
  assert.equal(nextSpriteFrame(3, both, true), 131);
  assert.equal(nextSpriteFrame(131, both, true), 130);
  assert.equal(nextSpriteFrame(129, both, true), 1);
});

test("a running invasion marches along its route and can be picked", () => {
  const path = Array.from({ length: 100 }, (_, i) => ({ x: i, y: 0 }));
  const routes = [{ path, pathLength: 100, step: 20, kind: EmpireRouteKind.Sea }];
  const state = { year: -100, month: 4, scenario: { startYear: -100 } };
  const event = { type: 2, flags: 0, yearRuntimeValue: 0, month: 2, monthsInitial: 4, invasionValue: 0 };
  // Two of the five travel months remain: sixty percent of the way, plus the animation offset past its middle.
  assert.deepEqual(invasionMarkerPlacement(state, routes, event, 0), { x: 60, y: 0, land: false });
  assert.deepEqual(invasionMarkerPlacement(state, routes, event, 100), { x: 72, y: 0, land: false });
  assert.equal(invasionMarkerPlacement({ ...state, month: 1 }, routes, event, 0), null);
  assert.equal(routeInfoEntry(event), 15);
  assert.equal(routeInfoEntry({ type: 1, state: 5 }), 16);
  assert.equal(routeInfoEntry({ type: 1, state: 6 }), 17);
  const marker = { x: 60, y: 0, width: 20, height: 10 };
  assert.equal(nearestTarget([], [marker], { x: 70, y: 5 }, { x: 0, y: 0 }).marker, marker);
  assert.equal(nearestTarget([], [marker], { x: 110, y: 5 }, { x: 0, y: 0 }).marker, null);
});

test("the open flag of a city comes from its city record and an opened route is written there", () => {
  const objects = decodeEmpireObjects(joinBytes([
    objectRecord({ kind: EmpireObjectKind.City, cityType: EmpireCityType.EgyptianTrade }),
  ]));
  const cities = [{ inUse: 0, isOpen: 0, mapObject: 0 }, { inUse: 1, isOpen: 1, mapObject: 0 }];
  linkCityRecords(objects, cities);
  assert.equal(objects[0].isOpen, true);
  assert.equal(objects[0].scenarioIsOpen, 0);
  cities[1].isOpen = 0;
  linkCityRecords(objects, cities);
  const state = { city: { treasury: 1000 }, empire: { objects, cities } };
  assert.equal(openTradeRoute(state, objects[0]), true);
  assert.equal(cities[1].isOpen, 1);
});

test("a left press picks the nearest object around the pointer", () => {
  const objects = decodeEmpireObjects(joinBytes([
    objectRecord({ kind: EmpireObjectKind.City, x: 100, y: 100, imageWidth: 40, imageHeight: 30 }),
  ]));
  assert.equal(objectAt(objects, { x: 110, y: 110 })?.index, 0);
  // The picture widened by eight pixels still picks it.
  assert.equal(objectAt(objects, { x: 93, y: 112 })?.index, 0);
  assert.equal(objectAt(objects, { x: 91, y: 112 }), null);
  assert.equal(objectAt(objects, { x: 10, y: 10 }), null);
});

test("routes draw only when open and rebuilt", () => {
  const objects = decodeEmpireObjects(joinBytes([
    objectRecord({ kind: EmpireObjectKind.City, routeId: 0, isOpen: true }),
  ]));
  const bytes = new Uint8Array(ROUTE_BYTES);
  bytes[ROUTE_FIELD.step] = 5;
  bytes[ROUTE_FIELD.inUse] = 1;
  bytes[ROUTE_FIELD.pointCount] = 2;
  putInt16(bytes, ROUTE_FIELD.points + 6, 10);
  const [route] = decodeEmpireRoutes(bytes);
  assert.equal(routeDrawn(route, objects), true);
  assert.equal(routeDrawn(route, []), false);
});

test("readEmpire returns empty tables for a missing save section", () => {
  const empty = readEmpire({ sections: {} });
  assert.deepEqual(empty, {
    objects: [], strayObjects: [], routes: [], cities: [], limits: [], traded: [], scroll: { x: 0, y: 0 }, selected: -1,
  });
});

test("openTradeRoute pays the cost once and opens a closed trading city", () => {
  const city = { kind: EmpireObjectKind.City, cityType: EmpireCityType.PharaohTrade, isOpen: false, costToOpen: 300 };
  const events = [];
  const state = { city: { treasury: 1000 }, onEvent: (name, data) => events.push([name, data.treasury]) };
  assert.equal(openTradeRoute(state, city), true);
  assert.equal(state.city.treasury, 700);
  assert.equal(state.city.constructionCurrentYear, 300);
  assert.equal(city.isOpen, true);
  assert.deepEqual(events, [["treasuryChanged", 700]]);
  assert.equal(openTradeRoute(state, city), false);
  assert.equal(state.city.treasury, 700);
});

test("the open route button refuses at the native credit limit and asks by route kind", () => {
  const trading = { kind: EmpireObjectKind.City, cityType: EmpireCityType.EgyptianTrade, isOpen: false, costToOpen: 10, routeId: 1 };
  const routes = [{ kind: 0 }, { kind: EmpireRouteKind.Land }];
  assert.deepEqual(tradeRoutePopup({ city: { treasury: -5000 } }, trading, routes), { popup: 119, ask: false });
  assert.deepEqual(tradeRoutePopup({ city: { treasury: -4999 } }, trading, routes), { popup: 2, ask: true });
  assert.deepEqual(tradeRoutePopup({ city: { treasury: 0 } }, { ...trading, routeId: 0 }, routes), { popup: 4, ask: true });
  const plain = { ...trading, cityType: EmpireCityType.Pharaoh };
  assert.equal(openTradeRoute({ city: { treasury: 50 } }, plain), false);
});

test("the save's empire sections decode with the saved sizes", (t) => {
  const buffer = gameFile(SAVE_PATH);
  if (!buffer) return t.skip("game folder not available");
  const parsed = parseSaveGame(buffer);
  const empire = readEmpire(parsed);
  assert.equal(empire.routes.length, 50);
  assert.equal(empire.limits.length, 20);
  assert.ok(empire.objects.length > 0);
  assert.equal(empire.objects[0].kind, EmpireObjectKind.City);
  assert.equal(empire.objects[0].nameId, SAMPLE_CITY_NAME);
});
