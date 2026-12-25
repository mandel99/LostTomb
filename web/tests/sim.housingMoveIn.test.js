/**
 * End-to-end test of the first mission: roads and houses placed through the construction code fill with immigrants
 * (the immigrant walks over the citizen routing grid, which every placement must refresh in map tiles).
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { parseMissionPak } from "../js/assets/missionPak.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createCityState } from "../js/sim/cityState.js";
import { advanceTick } from "../js/sim/simulationTick.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { ensureRoutingGrids } from "../js/sim/routingGrids.js";
import { canPlace, placeBuilding } from "../js/sim/construction.js";
import { commitRoad } from "../js/sim/roadPlacement.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, mapTileOfGrid, gridTileOfMap } from "../js/render/cityGeometry.js";

/** Days the city runs after the placement. */
const RUN_DAYS = 30;
/** Houses placed beside the road, as grid offsets from the kingdom entry tile (column, row). */
const HOUSE_OFFSETS = Object.freeze([[1, -4], [-1, -2], [1, -2]]);
/** Length of the road laid from the entry tile, in tiles. */
const ROAD_LENGTH = 6;

/**
 * Starts the first mission as the city screen does (without the renderer), or null without the game files.
 * @returns {Object | null} the city state of mission 1 with plain typed grids
 */
function startMissionOne() {
  const pak = gameFile("mission1.pak");
  const building = gameFile("Pharaoh_Model_Normal.txt");
  const figure = gameFile("Figure_model_Normal.txt");
  const sentiment = gameFile("Tax_Sentiment_Model_Normal.txt");
  if (!pak || !building || !figure || !sentiment) return null;
  const parsed = parseSaveGame(parseMissionPak(pak).getScenario(0));
  const info = scenarioInfo(parsed);
  const models = { building: parseBuildingModel(building), figure: parseFigureModel(figure), taxSentiment: parseBraceRows(sentiment) };
  const state = createCityState(parsed);
  if (parsed.crtRandom) state.crtRandom = parsed.crtRandom;
  attachHostConfig(state, { parsed, info, models });
  const section = (name, Kind) => {
    const data = parsed.sections[name].data;
    return new Kind(data.buffer.slice(data.byteOffset, data.byteOffset + data.byteLength));
  };
  state.grids = {
    terrain: section("terrain", Uint32Array), images: section("images", Uint32Array),
    buildingIds: section("buildingIds", Uint16Array), footprints: section("footprints", Uint8Array),
    edges: section("edges", Uint8Array), random: section("random", Uint8Array),
  };
  state.costModels = [];
  for (const row of models.building.buildings ?? []) if (row.typeId !== null) state.costModels[row.typeId] = { cost: row.fields[0] };
  return state;
}

test("mission 1: houses beside a new road fill with immigrants", (t) => {
  const state = startMissionOne();
  if (!state) return void t.skip("game files not available");
  ensureRoutingGrids(state);
  const city = state.city;
  const entry = gridTileOfMap(city.kingdomEntryX, city.kingdomEntryY, state.gridStart);
  const models = state.costModels;
  const house = BuildingType.HouseCrudeHut;
  // The scenario road ends at the entry; the new road continues it, so the houses join the entry road network.
  commitRoad(state.grids, state, null, entry, { x: entry.x, y: entry.y - ROAD_LENGTH }, models);
  let placed = 0;
  for (const [dx, dy] of HOUSE_OFFSETS) {
    const x = entry.x + dx;
    const y = entry.y + dy;
    if (!canPlace(state.grids, house, x, y, state, models).ok) continue;
    placeBuilding(state.grids, state, house, x, y, { ...models, [house]: { ...models[house], image: 1 } });
    placed += 1;
  }
  assert.ok(placed >= 2, "the test site holds at least two houses");
  // The refresh covers the placed tiles in map tiles: the new house tile is blocked for walkers.
  const tile = mapTileOfGrid(entry.x + HOUSE_OFFSETS[2][0], entry.y + HOUSE_OFFSETS[2][1], state.gridStart);
  assert.equal(state.grids.citizenRouting[state.mapOrigin + tile.y * MAP_SIDE + tile.x], -1);
  const startDay = state.totalDays;
  for (let guard = 0; state.totalDays - startDay < RUN_DAYS && guard < 400000; guard += 1) advanceTick(state);
  const houses = state.buildings.filter((b) => b && b.state === 1 && b.houseSize);
  assert.equal(houses.length, placed, "no house is removed");
  for (const h of houses) assert.ok(h.housePopulation > 0, `house at ${h.x},${h.y} is occupied`);
  assert.equal(city.population, houses.reduce((sum, h) => sum + h.housePopulation, 0));
  assert.equal(state.walkers.filter((w) => w && w.state === 1 && w.type === 1).length, 0, "no immigrant is left walking");
});
