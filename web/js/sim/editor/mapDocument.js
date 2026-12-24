/**
 * The map file of the editor: the 24 chunks of a .map (native mapChunks of WindowsCustomScenario.c), the map reset of the
 * New map row (EditorMapReset) and the save (ScenarioSaveShortLive).
 */
import { compressedChunkBytes } from "../../assets/pkCompress.js";
import { SAVED_CHUNK_TABLE } from "../../assets/savedChunkTable.js";
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { groupRuntimeId } from "../buildingImages.js";
import { ROUTE, ROUTE_BYTES, ROUTE_CAPACITY } from "../empire.js";
import { gridIsInside, mapGridGeometry } from "../mapGeometry.js";
import { createRandomGenerator, advanceRandom } from "../random.js";
import { SAVE_FILE_VERSION, loadedChunk } from "../saveGameWriter.js";
import { shrubsToTrees } from "../savedGameImages.js";
import { attachSurfaceBounds, diamondRows } from "../surfaceBounds.js";
import { settleMap } from "./terrainRefresh.js";
import { MAP_SIZES } from "./editorIds.js";
import { POINT_FIELDS, clearMapPoints, setMapField } from "./editorState.js";
import { Terrain } from "./terrainFlags.js";

/** Chunks of a map file in order: saved name (null for the magic word) and whether the chunk is compressed. */
const MAP_CHUNKS = Object.freeze([
  [null, 0], ["fileVersion", 0], ["schemaPresent", 0], ["schema", 0], ["images", 0], ["edges", 0], ["terrain", 0],
  ["footprints", 0], ["random", 0], ["elevation", 0], ["randomFirst", 0], ["randomSecond", 0], ["cameraX", 0], ["cameraY", 0],
  ["scenario", 0], ["meadow", 0], ["events", 0], ["empireCitySlots", 1], ["empireObjects", 1], ["empireRoutes", 1],
  ["variation", 0], ["floodplain", 1], ["resourcePrices", 0], ["fertility", 1],
]);
/** First word of a map file. */
const MAGIC = "MAPS";
/** Destination words the native schema holds for the magic word and for the event upgrade; no reader uses them. */
const MAGIC_DESTINATION = 6166468;
const EVENT_MIGRATIONS = 6162784;
/** Records and words of the stored schema chunk. */
const SCHEMA_RECORDS = 300;
const SCHEMA_WORDS = 5;
const GRID_TILES = MAP_SIDE * MAP_SIDE;

/** Live grids of the map chunks with their element types. */
const GRID_CHUNKS = Object.freeze({
  images: Uint32Array, edges: Uint8Array, terrain: Uint32Array, footprints: Uint8Array, random: Uint8Array,
  elevation: Uint8Array, meadow: Uint8Array, variation: Uint8Array, fertility: Uint8Array,
});

/** First view cell of a new map and the picture of its empty tiles. */
const NEW_MAP_CAMERA = Object.freeze({ column: 109, row: 218 });
const NEW_MAP_IMAGE = 6;
/** Footprint bit of the alternate ground, value of an unset variation byte. */
const ALTERNATE_GROUND = 32;
const NO_VARIATION = 255;
/** Image groups of the native settlement and the offset of the meeting house. */
const NATIVE_GROUP = 452;
const NATIVE_CROPS_GROUP = 325;
const MEETING_OFFSET = 2;
/** Path cells of a stored empire route that the writer empties. */
const ROUTE_PATH = 4;

/**
 * Bytes of a little-endian double word.
 * @param {number} value the value
 * @returns {Uint8Array} four bytes
 */
function wordBytes(value) {
  const bytes = new Uint8Array(4);
  new DataView(bytes.buffer).setUint32(0, value >>> 0, true);
  return bytes;
}

/**
 * Reads a double word.
 * @param {Uint8Array} bytes chunk bytes
 * @returns {number} the value
 */
function wordOf(bytes) {
  return new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength).getUint32(0, true);
}

/**
 * Bytes of a grid.
 * @param {ArrayLike<number>} values grid values
 * @param {Function} ArrayType typed array of the stored element
 * @returns {Uint8Array} the bytes
 */
function gridBytes(values, ArrayType) {
  return new Uint8Array(new ArrayType(values).buffer);
}

/**
 * Table row of a saved chunk.
 * @param {string} name chunk name
 * @returns {Array} [name, codec, element size, element count, destination]
 */
function tableRow(name) {
  return SAVED_CHUNK_TABLE.find((row) => row[0] === name);
}

/**
 * Builds the schema chunk: one record per map chunk, then empty records.
 * @returns {Uint8Array} the bytes
 */
function schemaBytes() {
  const words = new Uint32Array(SCHEMA_RECORDS * SCHEMA_WORDS);
  MAP_CHUNKS.forEach(([name, codec], index) => {
    const [, , size, count, destination] = name ? tableRow(name) : [null, 0, 4, 1, MAGIC_DESTINATION];
    words.set([codec, destination, size, count, name === "events" ? EVENT_MIGRATIONS : 0], index * SCHEMA_WORDS);
  });
  return new Uint8Array(words.buffer);
}

/**
 * Builds a parsed map from chunk bytes, in the form parseScenarioFile gives for a file of the current version.
 * @param {(name: string) => Uint8Array} chunkOf bytes of a chunk by its saved name
 * @returns {{format: string, version: number, sectionList: Object[]}} the map
 */
function mapFrom(chunkOf) {
  const fixed = {
    fileVersion: () => wordBytes(SAVE_FILE_VERSION), schemaPresent: () => wordBytes(MAP_CHUNKS.length), schema: schemaBytes,
  };
  const sectionList = MAP_CHUNKS.map(([name, codec], index) => {
    if (!name) return { name: "magic", index, codec, elementSize: 4, elementCount: 1, data: new TextEncoder().encode(MAGIC) };
    const [, , elementSize, elementCount] = tableRow(name);
    const data = new Uint8Array(elementSize * elementCount);
    const bytes = (fixed[name] ?? (() => chunkOf(name)))();
    if (bytes) data.set(bytes.subarray(0, data.length));
    return { name, index, codec, elementSize, elementCount, data };
  });
  return { format: "map", version: SAVE_FILE_VERSION, sectionList };
}

/**
 * Takes the live map of the editor as a parsed map: the grids, the random seeds and the view from the running editor, the
 * scenario, events, empire, prices and flood settings from their sections.
 * @param {{parsed: Object, state: Object, grids: Object, cameraCell: () => {row: number, column: number}}} source the editor
 * @returns {{format: string, version: number, sectionList: Object[]}} the map
 */
export function captureMap({ parsed, state, grids, cameraCell }) {
  const camera = cameraCell();
  const live = {
    cameraX: () => wordBytes(camera.column), cameraY: () => wordBytes(camera.row),
    randomFirst: () => wordBytes(state.rng?.values?.seed1 ?? wordOf(loadedChunk(parsed, "randomFirst"))),
    randomSecond: () => wordBytes(state.rng?.values?.seed2 ?? wordOf(loadedChunk(parsed, "randomSecond"))),
    empireRoutes: () => routesWithoutPaths(loadedChunk(parsed, "empireRoutes")),
  };
  return mapFrom((name) => {
    if (GRID_CHUNKS[name] && grids[name]?.length === GRID_TILES) return gridBytes(grids[name], GRID_CHUNKS[name]);
    return (live[name] ?? (() => loadedChunk(parsed, name)))();
  });
}

/**
 * Empties the path buffers of the empire routes for the file (native ClearRouteBuffers): route 0 loses its points too.
 * @param {Uint8Array|null} stored route chunk
 * @returns {Uint8Array|null} a changed copy
 */
function routesWithoutPaths(stored) {
  if (!stored) return null;
  const bytes = stored.slice();
  const view = new DataView(bytes.buffer);
  for (let index = 0; index < ROUTE_CAPACITY; index += 1) {
    view.setUint32(index * ROUTE_BYTES + ROUTE_PATH, 0, true);
    view.setInt32(index * ROUTE_BYTES + ROUTE.pathCapacity, 0, true);
  }
  view.setInt32(ROUTE.pathLength, 0, true);
  view.setUint8(ROUTE.pointCount, 0);
  return bytes;
}

/**
 * Clears a map to an empty one of a chosen size (native EditorMapReset): every point is unset, the ground is bare and
 * takes new random bytes. The rest of the scenario stays.
 * @param {{sectionList: Object[]}} map parsed map, for example from captureMap
 * @param {number} sizeIndex row of the size list (MAP_SIZES)
 * @returns {{format: string, version: number, sectionList: Object[]}} the new map
 */
export function resetMap(map, sizeIndex) {
  const size = MAP_SIZES[sizeIndex];
  const parsed = { ...map, format: "map" };
  const scenario = { data: loadedChunk(parsed, "scenario").slice() };
  setMapField(scenario, "mapWidth", size.width);
  setMapField(scenario, "mapHeight", size.height);
  setMapField(scenario, "gridStart", size.gridStart);
  setMapField(scenario, "gridBorder", size.border);
  for (const name of Object.keys(POINT_FIELDS)) clearMapPoints(scenario, name);

  const terrain = new Uint32Array(GRID_TILES);
  const geometry = mapGridGeometry(size.width, size.height);
  for (let tile = 0; tile < GRID_TILES; tile += 1) {
    if (!gridIsInside(geometry, tile % MAP_SIDE, Math.trunc(tile / MAP_SIDE))) terrain[tile] = Terrain.Tree | Terrain.Water | Terrain.OutsideMap;
  }
  const generator = createRandomGenerator(wordOf(loadedChunk(parsed, "randomFirst")), wordOf(loadedChunk(parsed, "randomSecond")));
  const random = new Uint8Array(GRID_TILES);
  for (let tile = 0; tile < GRID_TILES; tile += 1) random[tile] = advanceRandom(generator).seed1 & 255;
  const images = new Uint32Array(GRID_TILES);
  const footprints = new Uint8Array(GRID_TILES);
  for (const row of diamondRows(size.width, size.height)) {
    for (let tile = row.start; tile < row.start + row.count; tile += 1) {
      images[tile] = NEW_MAP_IMAGE;
      if ((random[tile] & 1) !== 0) footprints[tile] |= ALTERNATE_GROUND;
    }
  }
  const empty = new Uint8Array(GRID_TILES);
  const fresh = {
    scenario: scenario.data, terrain: gridBytes(terrain, Uint32Array), images: gridBytes(images, Uint32Array), random, footprints,
    edges: empty, elevation: empty, meadow: empty, fertility: empty, variation: new Uint8Array(GRID_TILES).fill(NO_VARIATION),
    randomFirst: wordBytes(generator.values.seed1), randomSecond: wordBytes(generator.values.seed2),
    cameraX: wordBytes(NEW_MAP_CAMERA.column), cameraY: wordBytes(NEW_MAP_CAMERA.row),
  };
  return mapFrom((name) => fresh[name] ?? loadedChunk(parsed, name));
}

/**
 * Serializes a map into the bytes of a .map file.
 * @param {{sectionList: Array<{codec: number, data: Uint8Array}>}} map the map
 * @returns {ArrayBuffer} the file
 */
export function serializeMap(map) {
  const parts = map.sectionList.map(({ codec, data }) => (codec === 0 ? data : compressedChunkBytes(data)));
  const bytes = new Uint8Array(parts.reduce((sum, part) => sum + part.length, 0));
  let at = 0;
  for (const part of parts) {
    bytes.set(part, at);
    at += part.length;
  }
  return bytes.buffer;
}

/**
 * Saves the map of the editor (native ScenarioSaveShortLive): the settlement pictures and the save marks go into the
 * scenario, the waiting water changes settle and the shrubs become trees before the chunks are written.
 * @param {{parsed: Object, state: Object, grids: Object, cells: Object, cameraCell: () => {row: number, column: number}}} source the editor
 * @returns {ArrayBuffer} the .map file
 */
export function saveMapFile(source) {
  const { state, grids, cells } = source;
  const context = state.evolveContext?.imageContext ?? null;
  const section = state.scenarioMetadata;
  const hut = groupRuntimeId(context, NATIVE_GROUP) ?? 0;
  setMapField(section, "hutImage", hut);
  setMapField(section, "meetingImage", hut + MEETING_OFFSET);
  setMapField(section, "cropsImage", groupRuntimeId(context, NATIVE_CROPS_GROUP) ?? 0);
  setMapField(section, "riverTraffic", 0);
  setMapField(section, "kingdomSuppliesGrain", 0);
  settleMap(state, cells);
  attachSurfaceBounds(grids, state);
  shrubsToTrees(grids);
  return serializeMap(captureMap(source));
}
