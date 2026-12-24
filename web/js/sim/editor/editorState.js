/**
 * Tool cells of the map editor (native WindowsEditorCells) and the map points kept in the scenario metadata.
 */
import { EditorAction } from "./editorIds.js";

/** Value of a point that is not set. */
export const UNSET_POINT = -1;

/** Map points of the scenario metadata: byte offsets of the column and row lists, their type and their length. */
export const POINT_FIELDS = Object.freeze({
  earthquake: { x: 904, y: 906, type: "i16", count: 1 },
  landEntry: { x: 908, y: 910, type: "i16", count: 1 },
  landExit: { x: 912, y: 914, type: "i16", count: 1 },
  riverEntry: { x: 948, y: 950, type: "i16", count: 1 },
  riverExit: { x: 952, y: 954, type: "i16", count: 1 },
  predators: { x: 652, y: 660, type: "i16", count: 4 },
  fishing: { x: 668, y: 684, type: "i16", count: 8 },
  invasion: { x: 744, y: 776, type: "i16", count: 16 },
  prey: { x: 1000, y: 1016, type: "i32", count: 4 },
  landing: { x: 1260, y: 1272, type: "i32", count: 3 },
});

/** Metadata cells of the map itself and of the save (native ScenarioMetadata). */
export const MAP_FIELDS = Object.freeze({
  mapWidth: { offset: 44, type: "i32" }, mapHeight: { offset: 48, type: "i32" }, gridStart: { offset: 52, type: "i32" },
  gridBorder: { offset: 56, type: "i32" }, predatorVariant: { offset: 700, type: "i16" },
  kingdomSuppliesGrain: { offset: 740, type: "i32" }, hutImage: { offset: 972, type: "i32" },
  meetingImage: { offset: 976, type: "i32" }, cropsImage: { offset: 980, type: "i32" }, climate: { offset: 984, type: "u8" },
  riverTraffic: { offset: 985, type: "u8" },
});

/** Readers, writers and sizes of the stored types. */
const ACCESS = Object.freeze({
  u8: { size: 1, get: (view, at) => view.getUint8(at), set: (view, at, value) => view.setUint8(at, value) },
  i16: { size: 2, get: (view, at) => view.getInt16(at, true), set: (view, at, value) => view.setInt16(at, value, true) },
  i32: { size: 4, get: (view, at) => view.getInt32(at, true), set: (view, at, value) => view.setInt32(at, value, true) },
});

/**
 * Creates the tool cells with their native start values.
 * @returns {{category: number, brushSize: number, preview: number, invasionPoint: number, fishingPoint: number, animalPoint: number, landingPoint: number, entryPoint: number, selectedElevation: number, revalidationPending: boolean, paintBlocked: number, paintChanged: number}}
 *   the cells; the point indexes count from 1
 */
export function createEditorCells() {
  return {
    category: EditorAction.Clear, brushSize: 2, preview: 0, invasionPoint: 0, fishingPoint: 0, animalPoint: 0, landingPoint: 0,
    entryPoint: 0, selectedElevation: 0, revalidationPending: false, paintBlocked: 0, paintChanged: 0,
  };
}

/**
 * View over the metadata bytes.
 * @param {{data: Uint8Array}} section scenario section
 * @returns {DataView} the view
 */
function viewOf(section) {
  return new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
}

/**
 * Reads one metadata cell.
 * @param {{data: Uint8Array}} section scenario section
 * @param {keyof typeof MAP_FIELDS} name cell name
 * @returns {number} the value
 */
export function mapField(section, name) {
  const { offset, type } = MAP_FIELDS[name];
  return ACCESS[type].get(viewOf(section), offset);
}

/**
 * Writes one metadata cell.
 * @param {{data: Uint8Array}} section scenario section
 * @param {keyof typeof MAP_FIELDS} name cell name
 * @param {number} value the value
 * @returns {void}
 */
export function setMapField(section, name, value) {
  const { offset, type } = MAP_FIELDS[name];
  ACCESS[type].set(viewOf(section), offset, value);
}

/**
 * Reads a map point.
 * @param {{data: Uint8Array}} section scenario section
 * @param {keyof typeof POINT_FIELDS} name point list
 * @param {number} [index] place in the list, from 0
 * @returns {{x: number, y: number}} map column and row, -1 when not set
 */
export function mapPoint(section, name, index = 0) {
  const { x, y, type } = POINT_FIELDS[name];
  const { size, get } = ACCESS[type];
  const view = viewOf(section);
  return { x: get(view, x + index * size), y: get(view, y + index * size) };
}

/**
 * Writes a map point.
 * @param {{data: Uint8Array}} section scenario section
 * @param {keyof typeof POINT_FIELDS} name point list
 * @param {number} index place in the list, from 0
 * @param {number} x map column, -1 to clear
 * @param {number} y map row, -1 to clear
 * @returns {void}
 */
export function setMapPoint(section, name, index, x, y) {
  const field = POINT_FIELDS[name];
  const { size, set } = ACCESS[field.type];
  const view = viewOf(section);
  // The native tables are indexed from 1 without a check; a point before the first one would hit another field.
  if (index < 0 || index >= field.count) return;
  set(view, field.x + index * size, x);
  set(view, field.y + index * size, y);
}

/**
 * Clears a point list (the native Resets menu and the map reset).
 * @param {{data: Uint8Array}} section scenario section
 * @param {keyof typeof POINT_FIELDS} name point list
 * @returns {void}
 */
export function clearMapPoints(section, name) {
  for (let index = 0; index < POINT_FIELDS[name].count; index += 1) setMapPoint(section, name, index, UNSET_POINT, UNSET_POINT);
}

/**
 * All points of a list.
 * @param {{data: Uint8Array}} section scenario section
 * @param {keyof typeof POINT_FIELDS} name point list
 * @returns {Array<{x: number, y: number}>} the points in order
 */
export function mapPoints(section, name) {
  return Array.from({ length: POINT_FIELDS[name].count }, (_, index) => mapPoint(section, name, index));
}

/**
 * Copies the predator and prey points into the entry point list that the construction checks read (native shortEntry and
 * wideEntry are the metadata itself).
 * @param {Object} state city state of the editor
 * @returns {void}
 */
export function syncEntryPoints(state) {
  const predators = mapPoints(state.scenarioMetadata, "predators");
  const prey = mapPoints(state.scenarioMetadata, "prey");
  state.scenarioEntries = {
    primaryX: predators.map((point) => point.x), primaryY: predators.map((point) => point.y),
    secondaryX: prey.map((point) => point.x), secondaryY: prey.map((point) => point.y),
  };
}
