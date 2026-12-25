/** Tests of the map editor tools: tile changes, brushes, points, elevation, the tool menus and the refresh. */
import test from "node:test";
import assert from "node:assert/strict";
import { BUILD_MENU_TYPES, BuildMenuGroup, BuildingType, EditorTool } from "../js/sim/buildMenu.js";
import { MAP_SIDE } from "../js/render/cityGeometry.js";
import { BRUSH_OFFSETS, BRUSH_TILES, CANAL_BRUSH, EditorAction, MAP_SIZES } from "../js/sim/editor/editorIds.js";
import { createEditorCells, mapField, mapPoint, setMapField, clearMapPoints, POINT_FIELDS, syncEntryPoints } from "../js/sim/editor/editorState.js";
import { applyEditorTool, pointAllowed } from "../js/sim/editor/paintApply.js";
import { Terrain, MONUMENT_ROCK, ORE_ROCK, SECOND_ORE_ROCK, THIRD_ORE_ROCK } from "../js/sim/editor/terrainFlags.js";
import { refreshEditorMap, refreshSmoothedLand } from "../js/sim/editor/terrainRefresh.js";
import { smoothElevation } from "../js/sim/editor/terrainTiles.js";
import { isConstructionTool, selectAction, selectMenuRow, submenuOf } from "../js/sim/editor/toolSelect.js";
import { gridIsInside, mapGridGeometry } from "../js/sim/mapGeometry.js";
import { WALKER_UPDATES as RIVER_UPDATES } from "../js/sim/walkerTypes/waterWalkers.js";
import { MapProblem, countFoodKinds, findMapProblem } from "../js/sim/editor/validation.js";

const SIZE = MAP_SIZES[1];
/** Middle map tile of the test map. */
const C = 42;

/** Editor state on an empty map of the second size. */
function editor(climate = 0) {
  const total = MAP_SIDE * MAP_SIDE;
  const grids = {
    images: new Uint32Array(total), terrain: new Uint32Array(total), buildingIds: new Int16Array(total), footprints: new Uint8Array(total),
    edges: new Uint8Array(total), random: new Uint8Array(total), meadow: new Uint8Array(total), fertility: new Uint8Array(total),
    canalWater: new Uint8Array(total), heat: new Int16Array(total), tileDirection: new Uint8Array(total), elevation: new Uint8Array(total),
    variation: new Uint8Array(total).fill(255), orientation: 0,
  };
  const geometry = mapGridGeometry(SIZE.width, SIZE.height);
  for (let i = 0; i < total; i += 1) if (!gridIsInside(geometry, i % MAP_SIDE, Math.trunc(i / MAP_SIDE))) grids.terrain[i] = Terrain.Tree | Terrain.Water | Terrain.OutsideMap;
  const state = {
    grids, gridStart: SIZE.gridStart, mapOrigin: SIZE.gridStart, mapWidth: SIZE.width, mapHeight: SIZE.height, editorActive: 1,
    buildings: [], city: {}, scenarioMetadata: { data: new Uint8Array(1592) },
  };
  for (const name of Object.keys(POINT_FIELDS)) clearMapPoints(state.scenarioMetadata, name);
  setMapField(state.scenarioMetadata, "climate", climate);
  const cells = createEditorCells();
  return { state, cells, grids, at: (x, y) => SIZE.gridStart + y * MAP_SIDE + x };
}

/** Fills a square of terrain. */
function fill(e, x0, y0, x1, y1, flags) {
  for (let y = y0; y <= y1; y += 1) for (let x = x0; x <= x1; x += 1) e.grids.terrain[e.at(x, y)] = flags;
}

/** First inside column of a row, which lies at the map edge. */
function edgeColumn(e, y) {
  let x = 0;
  while (e.grids.terrain[e.at(x, y)] & Terrain.OutsideMap) x += 1;
  return x;
}

test("each ground brush sets its bit and replaces the other ground kinds", () => {
  const cases = [
    [EditorTool.Trees, Terrain.Tree], [EditorTool.Dune, Terrain.Dune], [EditorTool.Marsh, Terrain.Marshland],
    [EditorTool.Meadow, Terrain.Meadow], [EditorTool.Water, Terrain.Water], [EditorTool.Rock, Terrain.Rock],
    [EditorTool.OreRock, ORE_ROCK], [EditorTool.SecondOreRock, SECOND_ORE_ROCK], [EditorTool.ThirdOreRock, THIRD_ORE_ROCK],
    [EditorTool.MonumentRock, MONUMENT_ROCK], [EditorTool.Road, Terrain.Road], [CANAL_BRUSH, Terrain.Canal],
  ];
  for (const [tool, bits] of cases) {
    const e = editor();
    e.cells.brushSize = 0;
    e.grids.terrain[e.at(C, C)] = tool === EditorTool.Trees ? Terrain.Rock : Terrain.Tree;
    applyEditorTool(e.state, e.cells, tool, C, C);
    assert.equal(e.grids.terrain[e.at(C, C)] & ~(Terrain.Groundwater | Terrain.DeepWater), bits, `tool ${tool}`);
    assert.equal(e.grids.terrain[e.at(C + 1, C)], 0, `one tile for tool ${tool}`);
  }
});

test("a rock brush replaces the kind of another rock", () => {
  const e = editor();
  e.cells.brushSize = 0;
  applyEditorTool(e.state, e.cells, EditorTool.OreRock, C, C);
  applyEditorTool(e.state, e.cells, EditorTool.Rock, C, C);
  assert.equal(e.grids.terrain[e.at(C, C)], Terrain.Rock);
  e.cells.paintBlocked = 0;
  applyEditorTool(e.state, e.cells, EditorTool.Rock, C, C);
  assert.equal(e.cells.paintBlocked, 1);
});

test("brush sizes paint 1, 5, 13, 25 and 41 tiles", () => {
  assert.equal(BRUSH_OFFSETS.length, 41);
  BRUSH_TILES.forEach((count, size) => {
    const e = editor();
    e.cells.brushSize = size;
    applyEditorTool(e.state, e.cells, EditorTool.Trees, C, C);
    const painted = e.grids.terrain.filter((flags) => (flags & (Terrain.Tree | Terrain.OutsideMap)) === Terrain.Tree).length;
    assert.equal(painted, count);
  });
});

test("the shrub and access ramp tools change no tile", () => {
  for (const tool of [EditorTool.Shrub, EditorTool.AccessRamp]) {
    const e = editor();
    applyEditorTool(e.state, e.cells, tool, C, C);
    assert.equal(e.grids.terrain[e.at(C, C)], 0);
  }
});

test("clear removes the ground and its marks", () => {
  const e = editor();
  const tile = e.at(C, C);
  e.cells.brushSize = 0;
  e.grids.terrain[tile] = Terrain.Tree;
  e.grids.heat[tile] = 5;
  e.grids.canalWater[tile] = 4;
  e.grids.footprints[tile] = 47;
  applyEditorTool(e.state, e.cells, EditorTool.Clear, C, C);
  assert.deepEqual([e.grids.terrain[tile], e.grids.heat[tile], e.grids.canalWater[tile]], [0, 0, 0]);
  assert.equal(e.cells.paintChanged, 1);
});

test("water needs level ground", () => {
  const e = editor();
  e.cells.brushSize = 0;
  e.grids.elevation[e.at(C, C)] = 1;
  for (const tool of [EditorTool.Water, EditorTool.Floodplain]) {
    applyEditorTool(e.state, e.cells, tool, C, C);
    assert.equal(e.grids.terrain[e.at(C, C)], 0);
  }
});

test("a water change waits for the map refresh without Ctrl and settles at once with it", () => {
  const e = editor();
  applyEditorTool(e.state, e.cells, EditorTool.Water, C, C);
  assert.equal(e.cells.revalidationPending, true);
  assert.equal(e.grids.fertility[e.at(C + 6, C)], 0);
  refreshEditorMap(e.state, e.cells);
  assert.equal(e.cells.revalidationPending, false);
  assert.ok(e.grids.fertility[e.at(C + 6, C)] > 0);
  const now = editor();
  applyEditorTool(now.state, now.cells, EditorTool.Water, C, C, true);
  assert.equal(now.cells.revalidationPending, false);
  assert.ok(now.grids.fertility[now.at(C + 6, C)] > 0);
});

test("floodplain fills notches, and rock removes the floodplain around it", () => {
  const e = editor();
  e.cells.brushSize = 1;
  applyEditorTool(e.state, e.cells, EditorTool.Floodplain, C, C);
  const wet = (x, y) => (e.grids.terrain[e.at(x, y)] & Terrain.Floodplain) !== 0;
  assert.ok(wet(C, C) && wet(C + 1, C));
  e.cells.brushSize = 0;
  applyEditorTool(e.state, e.cells, EditorTool.Rock, C, C);
  assert.equal(e.grids.terrain[e.at(C, C)] & Terrain.Rock, Terrain.Rock);
  assert.ok(!wet(C + 1, C) && !wet(C, C + 1));
});

test("land rises and sinks only on the level the stroke started on", () => {
  const e = editor();
  const tile = e.at(C, C);
  e.cells.brushSize = 0;
  applyEditorTool(e.state, e.cells, EditorTool.RaiseLand, C, C);
  applyEditorTool(e.state, e.cells, EditorTool.RaiseLand, C, C);
  assert.equal(e.grids.elevation[tile], 1);
  e.cells.selectedElevation = 1;
  applyEditorTool(e.state, e.cells, EditorTool.LowerLand, C, C);
  assert.equal(e.grids.elevation[tile], 0);
  e.grids.elevation[tile] = 5;
  e.cells.selectedElevation = 5;
  applyEditorTool(e.state, e.cells, EditorTool.RaiseLand, C, C);
  assert.equal(e.grids.elevation[tile], 5);
  e.grids.elevation[tile] = 0;
  e.grids.terrain[tile] = Terrain.AccessRamp;
  applyEditorTool(e.state, e.cells, EditorTool.LowerLand, C, C);
  assert.equal(e.grids.terrain[tile], 0);
});

test("smoothing brings a peak down to its neighbours", () => {
  const e = editor();
  e.grids.elevation[e.at(C, C)] = 4;
  smoothElevation(e.grids, SIZE.width, SIZE.height);
  assert.equal(e.grids.elevation[e.at(C, C)], 1);
  refreshSmoothedLand(e.state);
});

test("entry, exit and quake points need clear ground, the first two near the edge", () => {
  const e = editor();
  const x = edgeColumn(e, C);
  for (const [tool, name] of [[EditorTool.EntryPoint, "landEntry"], [EditorTool.ExitPoint, "landExit"]]) {
    assert.equal(applyEditorTool(e.state, e.cells, tool, C, C), false);
    assert.equal(applyEditorTool(e.state, e.cells, tool, x, C), true);
    assert.deepEqual(mapPoint(e.state.scenarioMetadata, name), { x, y: C });
  }
  e.grids.terrain[e.at(C, C)] = Terrain.Tree;
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.EarthquakePoint, C, C), false);
  e.grids.terrain[e.at(C, C)] = Terrain.Road;
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.EarthquakePoint, C, C), true);
});

test("invasion points stand on land up to the eighth and on water after it", () => {
  const e = editor();
  const x = edgeColumn(e, C);
  e.cells.invasionPoint = 8;
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.InvasionPoint, x, C), true);
  assert.deepEqual(mapPoint(e.state.scenarioMetadata, "invasion", 7), { x, y: C });
  e.cells.invasionPoint = 9;
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.InvasionPoint, x, C), false);
  e.grids.terrain[e.at(x, C)] = Terrain.Water;
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.InvasionPoint, x, C), true);
  assert.deepEqual(mapPoint(e.state.scenarioMetadata, "invasion", 8), { x, y: C });
});

test("river points need open water at the edge", () => {
  const e = editor();
  const x = edgeColumn(e, C) + 1;
  e.state.walkers = Array.from({ length: 60 }, (_, id) => ({ id, state: 0 }));
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.RiverEntry, x, C), false);
  assert.equal(e.state.walkers.some((walker) => walker.state), false);
  fill(e, x - 1, C - 1, x + 1, C + 1, Terrain.Water);
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.RiverEntry, x, C), true);
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.RiverExit, x, C), true);
  assert.deepEqual(mapPoint(e.state.scenarioMetadata, "riverExit"), { x, y: C });
  // The entry releases twenty boats, and a new entry replaces them; without river traffic they get no picture.
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.RiverEntry, x, C), true);
  const boats = e.state.walkers.filter((walker) => walker.state && walker.type === 37);
  assert.deepEqual([boats.length, boats[0].x, boats[0].y, boats[0].waitTicks], [20, x, C, 10]);
  e.state.city = { riverEntryX: x, riverEntryY: C, riverExitX: x, riverExitY: C };
  boats[19].animationFrame = 0;
  RIVER_UPDATES[37](e.state, boats[19]);
  assert.equal(boats[19].imageId, 0);
});

test("fishing and landing points", () => {
  const e = editor();
  e.cells.fishingPoint = 3;
  e.cells.landingPoint = 2;
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.FishingPoint, C, C), false);
  e.grids.terrain[e.at(C, C)] = Terrain.Water;
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.FishingPoint, C, C), true);
  assert.deepEqual(mapPoint(e.state.scenarioMetadata, "fishing", 2), { x: C, y: C });
  assert.equal(pointAllowed(e.state, e.cells, EditorTool.LandingPoint, C, C), false);
  e.grids.terrain[e.at(C, C)] = Terrain.Water | Terrain.DeepWater;
  assert.equal(applyEditorTool(e.state, e.cells, EditorTool.LandingPoint, C, C), true);
  assert.deepEqual(mapPoint(e.state.scenarioMetadata, "landing", 1), { x: C, y: C });
});

test("a point stands on clear ground only: every bit but the six free ones refuses it", () => {
  const e = editor();
  const allowed = (flags) => {
    e.grids.terrain[e.at(C, C)] = flags;
    return pointAllowed(e.state, e.cells, EditorTool.EarthquakePoint, C, C);
  };
  const WELL_ACCESS = 8192;
  const IRRIGATED = 2 ** 24;
  const MONUMENT_SITE = 2 ** 28;
  const free = Terrain.Groundwater | Terrain.Meadow | WELL_ACCESS | Terrain.Floodplain | IRRIGATED | MONUMENT_SITE;
  assert.equal(allowed(0), true);
  assert.equal(allowed(free), true);
  assert.equal(allowed(Terrain.Road), true, "a road is left out of the test");
  for (let bit = 0; bit < 32; bit += 1) {
    const flag = 2 ** bit;
    if ((free & flag) !== 0 || flag === Terrain.Road) continue;
    assert.equal(allowed(flag), false, `terrain bit ${bit} refuses the point`);
  }
});

test("animal points stand on the ground of their climate", () => {
  const humid = editor(0);
  humid.cells.animalPoint = 1;
  assert.equal(applyEditorTool(humid.state, humid.cells, EditorTool.PredatorPoint, C, C), false);
  humid.grids.terrain[humid.at(C, C)] = Terrain.Marshland;
  assert.equal(applyEditorTool(humid.state, humid.cells, EditorTool.PredatorPoint, C, C), true);
  assert.equal(applyEditorTool(humid.state, humid.cells, EditorTool.HerdPoint, C, C), true);
  assert.deepEqual(mapPoint(humid.state.scenarioMetadata, "predators"), { x: C, y: C });
  assert.deepEqual(mapPoint(humid.state.scenarioMetadata, "prey"), { x: C, y: C });
  assert.equal(humid.state.scenarioEntries.primaryX[0], C);
  const normal = editor(1);
  normal.cells.animalPoint = 4;
  assert.equal(applyEditorTool(normal.state, normal.cells, EditorTool.PredatorPoint, C, C), true);
  normal.grids.terrain[normal.at(C, C)] = Terrain.Tree;
  assert.equal(applyEditorTool(normal.state, normal.cells, EditorTool.PredatorPoint, C, C), false);
});

test("sidebar actions open a menu or choose a tool", () => {
  const cells = createEditorCells();
  assert.equal(submenuOf(EditorAction.Water), BuildMenuGroup.MenuWaterTerrain);
  assert.equal(submenuOf(EditorAction.Clear), null);
  assert.equal(selectAction(cells, EditorAction.Trees, 0), EditorTool.Trees);
  assert.equal(cells.category, EditorAction.Trees);
  assert.equal(selectAction(cells, EditorAction.Road, 0), BuildingType.Road);
  assert.ok(isConstructionTool(BuildingType.Road) && !isConstructionTool(EditorTool.Trees));
});

test("menu rows choose tools, points, the brush and the predators", () => {
  const { state, cells } = editor();
  const row = (menu, selection) => selectMenuRow(state, cells, menu, selection, 77);
  assert.equal(row(BuildMenuGroup.MenuBrushSize, 5), 77);
  assert.equal(cells.brushSize, 4);
  row(BuildMenuGroup.MenuPredatorPoints, 2);
  assert.equal(mapField(state.scenarioMetadata, "predatorVariant"), 1);
  assert.equal(row(BuildMenuGroup.MenuWaterTerrain, 4), BuildingType.IrrigationDitch);
  assert.equal(row(BuildMenuGroup.MenuWaterTerrain, 3), EditorTool.Marsh);
  assert.equal(row(BuildMenuGroup.MenuEntryExit, 2), EditorTool.ExitPoint);
  assert.equal(row(BuildMenuGroup.MenuRiverEntryExit, 1), EditorTool.RiverEntry);
  assert.equal(row(BuildMenuGroup.MenuNatives, 3), BuildingType.NativeCrops);
  assert.equal(row(BuildMenuGroup.MenuElevation, 1), EditorTool.RaiseLand);
  assert.equal(row(BuildMenuGroup.MenuInvasionPoints, 9), EditorTool.InvasionPoint);
  assert.equal(cells.invasionPoint, 9);
  assert.deepEqual([row(BuildMenuGroup.MenuAnimalPoints, 8), cells.fishingPoint], [EditorTool.FishingPoint, 8]);
  assert.deepEqual([row(BuildMenuGroup.MenuAnimalPoints, 9), cells.animalPoint], [EditorTool.HerdPoint, 1]);
  assert.deepEqual([row(BuildMenuGroup.MenuAnimalPoints, 16), cells.animalPoint], [EditorTool.PredatorPoint, 4]);
  assert.deepEqual([row(BuildMenuGroup.MenuAnimalPoints, 17), cells.landingPoint], [EditorTool.LandingPoint, 1]);
  BUILD_MENU_TYPES[BuildMenuGroup.MenuRocks].slice(0, 4).forEach((type, index) => assert.equal(row(BuildMenuGroup.MenuRocks, index + 1), type));
  assert.equal(cells.category, EditorAction.MonumentRock);
});

test("the save checks name the first problem", () => {
  const e = editor(1);
  assert.equal(findMapProblem(e.state, []), null);
  const place = (list, index, flags) => {
    const next = editor(1);
    const view = new DataView(next.state.scenarioMetadata.data.buffer);
    const { x, y, type } = POINT_FIELDS[list];
    if (type === "i16") [x, y].forEach((at) => view.setInt16(at + index * 2, C, true));
    else [x, y].forEach((at) => view.setInt32(at + index * 4, C, true));
    next.grids.terrain[next.at(C, C)] = flags;
    syncEntryPoints(next.state);
    return findMapProblem(next.state, []);
  };
  assert.equal(place("prey", 0, Terrain.Tree), MapProblem.animals);
  assert.equal(place("fishing", 0, 0), MapProblem.fishing);
  assert.equal(place("landEntry", 0, Terrain.Water), MapProblem.landRoute);
  assert.equal(place("riverExit", 0, 0), MapProblem.river);
  assert.equal(place("invasion", 0, Terrain.Water), MapProblem.landInvasion);
  assert.equal(place("invasion", 8, 0), MapProblem.seaInvasion);
  const city = (sold) => ({ inUse: 1, kind: 1, cityType: 0, routeId: 0, sold });
  assert.equal(countFoodKinds([city([1, 2, 3, 9])]), 3);
  assert.equal(findMapProblem(e.state, [city([1, 2, 3, 4, 5])]), MapProblem.food);
});
