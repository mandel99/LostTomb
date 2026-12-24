/** Tests of the editor's map file: reset to a new map, serialization, and loading as a map and as a new game. */
import test from "node:test";
import assert from "node:assert/strict";
import { parseScenarioFile, scenarioInfo } from "../js/assets/saveFile.js";
import { SAVED_CHUNK_TABLE } from "../js/assets/savedChunkTable.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { MAP_SIZES } from "../js/sim/editor/editorIds.js";
import { createEditorCells, mapField, mapPoint, setMapPoint } from "../js/sim/editor/editorState.js";
import { captureMap, resetMap, saveMapFile, serializeMap } from "../js/sim/editor/mapDocument.js";
import { applyEditorTool } from "../js/sim/editor/paintApply.js";
import { Terrain } from "../js/sim/editor/terrainFlags.js";
import { EditorTool } from "../js/sim/buildMenu.js";
import { newGameFromMap } from "../js/sim/newGame.js";
import { loadedChunk, savedGridsOf } from "../js/sim/saveGameWriter.js";

/** A loaded game with empty chunks, standing for the map the editor was opened with. */
function emptyParsed() {
  const sections = {};
  for (const [name, , size, count] of SAVED_CHUNK_TABLE) sections[name] = { name, data: new Uint8Array(size * count) };
  sections.randomFirst.data[0] = 7;
  sections.randomSecond.data[0] = 9;
  return { format: "save", sections };
}

/** The editor source of a parsed game: state and grids. */
function sourceOf(parsed) {
  const read = (name) => new Uint8Array(loadedChunk(parsed, name));
  const grids = { ...savedGridsOf(parsed), elevation: read("elevation"), heat: new Int16Array(MAP_SIDE * MAP_SIDE) };
  const size = scenarioInfo(parsed);
  const section = parsed.sections.scenario;
  const state = {
    grids, buildings: [], city: {}, editorActive: 1, scenarioMetadata: section, gridStart: mapField(section, "gridStart"),
    mapOrigin: mapField(section, "gridStart"), mapWidth: mapField(section, "mapWidth"), mapHeight: mapField(section, "mapHeight"),
  };
  assert.ok(size);
  return { parsed, state, grids, cells: createEditorCells(), cameraCell: () => ({ row: 200, column: 100 }) };
}

/** Blank document captured from an empty game. */
function blank() {
  const parsed = emptyParsed();
  return captureMap({ parsed, state: {}, grids: {}, cameraCell: () => ({ row: 0, column: 0 }) });
}

test("a new map takes its size, unset points and bare ground", () => {
  MAP_SIZES.forEach((size, index) => {
    const map = resetMap(blank(), index);
    const section = { data: loadedChunk(map, "scenario") };
    assert.equal(mapField(section, "mapWidth"), size.width);
    assert.equal(mapField(section, "gridStart"), size.gridStart);
    assert.deepEqual(mapPoint(section, "landEntry"), { x: -1, y: -1 });
    assert.deepEqual(mapPoint(section, "landing", 2), { x: -1, y: -1 });
    const { terrain, images } = savedGridsOf(map);
    const middle = 114 * MAP_SIDE + 114;
    assert.deepEqual([terrain[middle], images[middle]], [0, 6]);
    assert.equal(terrain[0], Terrain.Tree | Terrain.Water | Terrain.OutsideMap);
  });
});

test("a map file reads back and starts a game with the painted ground and points", () => {
  const map = resetMap(blank(), 1);
  const game = newGameFromMap(map, { difficulty: 2 });
  const source = sourceOf(game);
  const at = (x, y) => source.state.gridStart + y * MAP_SIDE + x;
  source.cells.brushSize = 4;
  applyEditorTool(source.state, source.cells, EditorTool.Water, 42, 42);
  setMapPoint(source.state.scenarioMetadata, "fishing", 0, 42, 42);
  const file = saveMapFile(source);
  const again = parseScenarioFile(file);
  assert.equal(again.version, 160);
  assert.equal(again.sectionList.length, 24);
  assert.equal(again.trailingBytes, 0);
  const grids = savedGridsOf(again);
  assert.ok(grids.terrain[at(42, 42)] & Terrain.Water);
  assert.ok(grids.fertility[at(48, 42)] > 0, "waiting water settles before the save");
  const started = newGameFromMap(again, { difficulty: 2 });
  assert.deepEqual(mapPoint(started.sections.scenario, "fishing"), { x: 42, y: 42 });
  assert.deepEqual(savedGridsOf(started).terrain, grids.terrain);
  assert.equal(loadedChunk(again, "cameraX")[0], 100);
});

test("serializing a parsed map keeps every chunk", () => {
  const map = resetMap(blank(), 0);
  const again = parseScenarioFile(serializeMap(map));
  map.sectionList.forEach((section, index) => assert.deepEqual(again.sectionList[index].data, section.data, `chunk ${index}`));
});
