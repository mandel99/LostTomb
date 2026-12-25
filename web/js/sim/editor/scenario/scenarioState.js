/**
 * Live scenario of the map editor: named fields over the saved sections that the editor windows read and write.
 * Metadata, prices, trade limits and flood settings are written straight into their sections; the event table and the
 * empire tables are decoded here and go back into their sections with `save()`.
 */
import {
  EVENT_CAPACITY, EVENT_COUNT_BYTES, EVENT_RECORD, EVENT_RECORD_SIZE, META,
} from "../../../assets/saveFile.js";
import { FLOOD_SETTINGS_FIELDS, encodeFloodSettings, floodSettingsOf, loadFloodSettings } from "../../floodSettings.js";
import { floodSettingsDefaults } from "../../flood.js";
import { priceTableOf } from "../../scenarioHooks.js";
import {
  OBJECT, OBJECT_BYTES, OBJECT_CAPACITY, POINT_BYTES, POINT_CAPACITY, RESOURCE_COUNT, ROUTE, ROUTE_BYTES, ROUTE_CAPACITY,
  rebuildRoutePath,
} from "../../empire.js";
import { constructEvent } from "./eventList.js";

/** Slots of an empire city record that the reading side drops or names no field for. */
export const SOLD_SLOTS = 14;
export const BOUGHT_SLOTS = 8;
const OBJECT_COUNTDOWN = 51;
const OBJECT_TRADE_AMOUNTS = 62;
/** Selection and scroll of the event list, stored after the event records. */
const EVENTS_SELECTED = EVENT_COUNT_BYTES + EVENT_CAPACITY * EVENT_RECORD_SIZE;
const EVENTS_SCROLL = EVENTS_SELECTED + 4;

/** Editable scenario metadata fields: offset, type and, for a list, its length. */
export const SCENARIO_FIELDS = Object.freeze({
  startYear: { offset: META.startYear, type: "i16" },
  empireSlot: { offset: META.empireSlot, type: "i16" },
  godStatus: { offset: META.godStatus, type: "u16", count: 5 },
  initialFunds: { offset: META.initialFunds, type: "i32" },
  enemyKind: { offset: 36, type: "i16" },
  title: { offset: META.title, type: "text", bytes: META.titleBytes },
  description: { offset: META.description, type: "text", bytes: META.descriptionBytes },
  briefImage: { offset: META.briefImage, type: "i16" },
  kingdomFixed: { offset: META.kingdomFixed, type: "i16" },
  initialRank: { offset: 650, type: "i16" },
  ratingGoals: { offset: META.ratingGoals, type: "i32", count: 4 },
  houseGoal: { offset: META.houseGoal, type: "i32" },
  houseLevel: { offset: META.houseLevel, type: "i32" },
  ratingGoalEnabled: { offset: META.ratingGoalEnabled, type: "u8", count: 4 },
  survivalMode: { offset: META.survivalMode, type: "i32" },
  survivalYears: { offset: META.survivalYears, type: "i32" },
  deadlineMode: { offset: META.deadlineMode, type: "i32" },
  deadlineYears: { offset: META.deadlineYears, type: "i32" },
  populationGoalEnabled: { offset: META.populationGoalEnabled, type: "i32" },
  populationGoal: { offset: META.populationGoal, type: "i32" },
  bailoutAmount: { offset: META.bailoutAmount, type: "i32" },
  ratingMilestoneYears: { offset: META.ratingMilestoneYears, type: "i32", count: META.milestoneSlots },
  climate: { offset: META.climate, type: "u8" },
  empireExpanded: { offset: 988, type: "i32" },
  monumentEra: { offset: META.monumentEra, type: "u8" },
  openPlay: { offset: META.openPlay, type: "u8" },
  openPlayScenarioId: { offset: 998, type: "u8" },
  allowedBuildings: { offset: META.allowedBuildings, type: "u16", count: META.allowedBuildingSlots },
  templeComplexes: { offset: META.templeComplexes, type: "u16", count: 5 },
  debtInterestRate: { offset: 1284, type: "i32" },
  goalDefinitionIds: { offset: META.goalDefinitionIds, type: "i16", count: META.requirementSlots },
  monumentRequiredAmounts: { offset: 1296, type: "i32", count: RESOURCE_COUNT },
  monumentStoredAmounts: { offset: 1440, type: "i32", count: RESOURCE_COUNT },
  currentPharaoh: { offset: META.currentPharaoh, type: "i32" },
  playerTitle: { offset: META.playerTitle, type: "i32" },
});

/** Byte width, reader and writer of each stored type. */
const TYPES = Object.freeze({
  u8: { size: 1, get: (v, at) => v.getUint8(at), set: (v, at, value) => v.setUint8(at, value) },
  i16: { size: 2, get: (v, at) => v.getInt16(at, true), set: (v, at, value) => v.setInt16(at, value, true) },
  u16: { size: 2, get: (v, at) => v.getUint16(at, true), set: (v, at, value) => v.setUint16(at, value, true) },
  i32: { size: 4, get: (v, at) => v.getInt32(at, true), set: (v, at, value) => v.setInt32(at, value, true) },
  u32: { size: 4, get: (v, at) => v.getUint32(at, true), set: (v, at, value) => v.setUint32(at, value, true) },
});

/**
 * View over the bytes of a section.
 * @param {Uint8Array} data section bytes
 * @returns {DataView} the view
 */
function viewOf(data) {
  return new DataView(data.buffer, data.byteOffset, data.byteLength);
}

/**
 * Reads a zero-terminated single-byte text.
 * @param {Uint8Array} data section bytes
 * @param {number} offset first byte
 * @param {number} bytes field length
 * @returns {string} the text
 */
function readText(data, offset, bytes) {
  const field = data.subarray(offset, offset + bytes);
  const end = field.indexOf(0);
  return String.fromCharCode(...(end < 0 ? field : field.subarray(0, end)));
}

/**
 * Writes a text and clears the rest of its field; the last byte stays the terminator.
 * @param {Uint8Array} data section bytes
 * @param {number} offset first byte
 * @param {number} bytes field length
 * @param {string} text the text, one byte per character
 * @returns {void}
 */
function writeText(data, offset, bytes, text) {
  data.fill(0, offset, offset + bytes);
  for (let i = 0; i < Math.min(text.length, bytes - 1); i += 1) data[offset + i] = text.charCodeAt(i);
}

/**
 * List of numbers stored in a section, read and written by index.
 * @param {DataView} view section view
 * @param {{offset: number, type: string, count: number}} field field layout
 * @returns {number[]} fixed-length object whose index properties go to the section bytes
 */
function listView(view, { offset, type, count }) {
  const { size, get, set } = TYPES[type];
  const list = [];
  for (let i = 0; i < count; i += 1) {
    Object.defineProperty(list, i, {
      enumerable: true, get: () => get(view, offset + i * size), set: (value) => set(view, offset + i * size, value),
    });
  }
  return Object.seal(list);
}

/**
 * Object whose named properties read and write the scenario metadata section.
 * @param {{data: Uint8Array}} section scenario section
 * @returns {Object} the fields of SCENARIO_FIELDS
 */
export function scenarioMetadataFields(section) {
  const { data } = section;
  const view = viewOf(data);
  const fields = {};
  for (const [name, field] of Object.entries(SCENARIO_FIELDS)) {
    if (field.count) {
      const list = listView(view, field);
      Object.defineProperty(fields, name, { enumerable: true, value: list });
    } else if (field.type === "text") {
      Object.defineProperty(fields, name, {
        enumerable: true, get: () => readText(data, field.offset, field.bytes), set: (text) => writeText(data, field.offset, field.bytes, text),
      });
    } else {
      const { get, set } = TYPES[field.type];
      Object.defineProperty(fields, name, { enumerable: true, get: () => get(view, field.offset), set: (value) => set(view, field.offset, value) });
    }
  }
  return fields;
}

/**
 * Decodes the whole event table: every record slot, the count, the selection and the scroll.
 * @param {{data: Uint8Array}|undefined} section events section
 * @returns {{count: number, selectedEvent: number, listScroll: number, events: Object[]}} the table
 */
export function decodeEventTable(section) {
  const events = Array.from({ length: EVENT_CAPACITY }, (_, id) => ({ ...constructEvent(), id }));
  const table = { count: 0, selectedEvent: -1, listScroll: 0, events };
  if (!section) return table;
  const view = viewOf(section.data);
  events.forEach((event, index) => {
    const base = EVENT_COUNT_BYTES + index * EVENT_RECORD_SIZE;
    // The bytes without a named field move with their record when the list is edited.
    event.storedBytes = section.data.slice(base, base + EVENT_RECORD_SIZE);
    for (const [name, field] of Object.entries(EVENT_RECORD)) {
      const { size, get } = TYPES[field.type];
      event[name] = field.count
        ? Array.from({ length: field.count }, (_, i) => get(view, base + field.offset + i * size)) : get(view, base + field.offset);
    }
  });
  table.count = Math.max(0, Math.min(EVENT_CAPACITY, view.getInt32(0, true)));
  const selected = view.getInt32(EVENTS_SELECTED, true);
  table.selectedEvent = selected >= 0 && selected < table.count ? selected : -1;
  const scroll = view.getInt32(EVENTS_SCROLL, true);
  table.listScroll = scroll >= 0 && scroll < table.count ? scroll : 0;
  return table;
}

/** Event fields that share their bytes with another name; the earthquake view of the army data is not written. */
const ALIASED_EVENT_FIELDS = Object.freeze(["invasionShipCount", "earthquakeDuration", "earthquakeDelay", "earthquakeTicks", "earthquakeLocations"]);

/**
 * Writes the event table into its section.
 * @param {{data: Uint8Array}} section events section, updated in place
 * @param {{count: number, selectedEvent: number, listScroll: number, events: Object[]}} table the table
 * @returns {void}
 */
export function encodeEventTable(section, table) {
  const view = viewOf(section.data);
  view.setInt32(0, table.count, true);
  table.events.forEach((event, index) => {
    const base = EVENT_COUNT_BYTES + index * EVENT_RECORD_SIZE;
    if (event.storedBytes) section.data.set(event.storedBytes, base);
    for (const [name, field] of Object.entries(EVENT_RECORD)) {
      if (ALIASED_EVENT_FIELDS.includes(name)) continue;
      const { size, set } = TYPES[field.type];
      if (field.count) event[name].forEach((value, i) => set(view, base + field.offset + i * size, value));
      else set(view, base + field.offset, event[name]);
    }
  });
  view.setInt32(EVENTS_SELECTED, table.selectedEvent, true);
  view.setInt32(EVENTS_SCROLL, table.listScroll, true);
}

/** Object fields stored as one number each. */
const OBJECT_NUMBERS = Object.freeze({
  kind: "u8", inUse: "u8", animationFrame: "u8", x: "i16", y: "i16", imageWidth: "i16", imageHeight: "i16", imageId: "u16",
  imageOffset: "u16", textAlign: "u8", secondaryX: "i16", secondaryY: "i16", cityType: "u8", nameId: "u8", routeId: "u8",
  isOpen: "u8", costToOpen: "i16", invasionPathId: "u8", invasionYears: "u8",
});

/** Object fields stored as byte lists: offset and length. */
const OBJECT_LISTS = Object.freeze({
  sold: [OBJECT.soldResources, SOLD_SLOTS], bought: [OBJECT.boughtResources, BOUGHT_SLOTS], tradeAmounts: [OBJECT_TRADE_AMOUNTS, RESOURCE_COUNT],
});

/**
 * An unused empire object record.
 * @param {number} index object index
 * @returns {Object} the cleared record
 */
export function emptyEmpireObject(index) {
  const object = { index, cityTypeCountdown: 0 };
  for (const name of Object.keys(OBJECT_NUMBERS)) object[name] = 0;
  for (const [name, [, length]] of Object.entries(OBJECT_LISTS)) object[name] = new Array(length).fill(0);
  return object;
}

/**
 * Decodes every empire object slot. Unlike the reading of the world map the resource lists keep their empty slots,
 * because the editor edits a slot by its place.
 * @param {{data: Uint8Array}|undefined} section empire objects section
 * @returns {Object[]} the 200 records
 */
export function decodeObjectSlots(section) {
  const objects = Array.from({ length: OBJECT_CAPACITY }, (_, index) => emptyEmpireObject(index));
  if (!section) return objects;
  const view = viewOf(section.data);
  for (const object of objects) {
    const base = object.index * OBJECT_BYTES;
    for (const [name, type] of Object.entries(OBJECT_NUMBERS)) object[name] = TYPES[type].get(view, base + OBJECT[name]);
    for (const [name, [offset, length]] of Object.entries(OBJECT_LISTS)) {
      object[name] = Array.from({ length }, (_, i) => view.getUint8(base + offset + i));
    }
    object.cityTypeCountdown = view.getUint8(base + OBJECT_COUNTDOWN);
  }
  return objects;
}

/**
 * Writes the empire objects into their section.
 * @param {{data: Uint8Array}} section empire objects section, updated in place
 * @param {Object[]} objects the 200 records
 * @returns {void}
 */
export function encodeObjectSlots(section, objects) {
  const view = viewOf(section.data);
  objects.forEach((object, index) => {
    const base = index * OBJECT_BYTES;
    for (const [name, type] of Object.entries(OBJECT_NUMBERS)) TYPES[type].set(view, base + OBJECT[name], object[name]);
    for (const [name, [offset]] of Object.entries(OBJECT_LISTS)) object[name].forEach((value, i) => view.setUint8(base + offset + i, value));
    view.setUint8(base + OBJECT_COUNTDOWN, object.cityTypeCountdown);
  });
}

/**
 * Decodes every empire route slot with its points and samples.
 * @param {{data: Uint8Array}|undefined} section empire routes section
 * @returns {Object[]} the 50 routes
 */
export function decodeRouteSlots(section) {
  const view = section ? viewOf(section.data) : null;
  return Array.from({ length: ROUTE_CAPACITY }, (_, index) => {
    const route = { index, step: 0, kind: 0, inUse: 0, firstObject: -1, lastObject: -1, points: [], path: [] };
    if (!view) return route;
    const base = index * ROUTE_BYTES;
    route.step = view.getUint8(base + ROUTE.step);
    route.kind = view.getUint8(base + ROUTE.kind);
    route.inUse = view.getUint8(base + ROUTE.inUse);
    route.firstObject = view.getInt16(base + ROUTE.firstObject, true);
    route.lastObject = view.getInt16(base + ROUTE.lastObject, true);
    const count = Math.min(POINT_CAPACITY, view.getUint8(base + ROUTE.pointCount));
    route.points = Array.from({ length: count }, (__, p) => {
      const at = base + ROUTE.points + p * POINT_BYTES;
      return { x: view.getInt16(at, true), y: view.getInt16(at + 2, true) };
    });
    route.path = rebuildRoutePath(route);
    return route;
  });
}

/**
 * Writes the empire routes into their section; the samples are rebuilt when the routes are read.
 * @param {{data: Uint8Array}} section empire routes section, updated in place
 * @param {Object[]} routes the 50 routes
 * @returns {void}
 */
export function encodeRouteSlots(section, routes) {
  const view = viewOf(section.data);
  routes.forEach((route, index) => {
    const base = index * ROUTE_BYTES;
    view.setUint8(base + ROUTE.step, route.step);
    view.setUint8(base + ROUTE.kind, route.kind);
    view.setUint8(base + ROUTE.inUse, route.inUse);
    view.setInt16(base + ROUTE.firstObject, route.firstObject, true);
    view.setInt16(base + ROUTE.lastObject, route.lastObject, true);
    view.setUint8(base + ROUTE.pointCount, route.points.length);
    view.setInt32(base + ROUTE.pathLength, route.path.length, true);
    route.points.forEach((point, p) => {
      const at = base + ROUTE.points + p * POINT_BYTES;
      view.setInt16(at, point.x, true);
      view.setInt16(at + 2, point.y, true);
    });
  });
}

/**
 * Flat trade limit table (route * 36 + resource) over its section.
 * @param {{data: Uint8Array}|undefined} section trade limits section
 * @returns {number[]} the values; writes go to the section bytes
 */
function tradeLimitTable(section) {
  return section ? listView(viewOf(section.data), { offset: 0, type: "i32", count: Math.floor(section.data.length / 4) }) : [];
}

/**
 * Builds the live scenario of the editor from the saved sections.
 * @param {Object} sections parsed sections by name (scenario, events, empireObjects, empireRoutes, tradeLimits,
 *   resourcePrices, floodplain); a missing one gets an empty table that is not saved
 * @param {Object} [state] city state of the editor: its flood settings, formations and walkers are used when present
 * @returns {Object} the scenario: metadata, events, prices, tradeLimits, flood, empire, formations, walkers,
 *   mummyRevenge, currentYear, currentMonth and save()
 */
export function createEditorScenario(sections, state = {}) {
  const metadata = scenarioMetadataFields(sections.scenario);
  const flood = floodSettingsOf(state) ?? loadFloodSettings(sections.floodplain) ?? floodSettingsDefaults();
  const scenario = {
    metadata,
    metadataSection: sections.scenario,
    events: decodeEventTable(sections.events),
    prices: priceTableOf(sections.resourcePrices),
    tradeLimits: tradeLimitTable(sections.tradeLimits),
    flood,
    empire: { objects: decodeObjectSlots(sections.empireObjects), routes: decodeRouteSlots(sections.empireRoutes), scroll: { x: 0, y: 0 } },
    get formations() { return state.formations ?? []; },
    get walkers() { return state.walkers ?? []; },
    get currentYear() { return state.year ?? metadata.startYear; },
    get currentMonth() { return state.month ?? 0; },
    /** The mummy cheat puts the mummy into the event type list. */
    get mummyRevenge() { return Boolean(state.mummyRevenge); },
    save() {
      if (sections.events) encodeEventTable(sections.events, scenario.events);
      if (sections.empireObjects) encodeObjectSlots(sections.empireObjects, scenario.empire.objects);
      if (sections.empireRoutes) encodeRouteSlots(sections.empireRoutes, scenario.empire.routes);
      if (sections.floodplain && sections.floodplain.data.length >= FLOOD_SETTINGS_FIELDS.length * 4) encodeFloodSettings(sections.floodplain.data, flood);
    },
  };
  return scenario;
}
