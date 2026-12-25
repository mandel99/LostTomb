/** Tests of details read line by line from the native code: flood routes, canal walk, tax metric, venue undo, route links. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { createFloodHooks } from "../js/sim/floodWorld.js";
import { irrigateCanalsFrom } from "../js/sim/canalIrrigation.js";
import { provideServiceVisit } from "../js/sim/serviceProvision.js";
import { buildVenue, VenueKind } from "../js/sim/venues.js";
import { commitSurfacePaint } from "../js/sim/surfacePaint.js";
import { commitCanal } from "../js/sim/canalPlacement.js";
import { placeWallStrip } from "../js/sim/wallPlacement.js";
import { finishCommitLabel } from "../js/sim/commitFinish.js";
import { createFireHooks } from "../js/sim/destruction.js";
import { undoRecordOf } from "../js/sim/undoArming.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const WATER = 4;
const ROAD = 64;
const CANAL = 256;
const TAX_COLLECTOR = 7;
const MODELS = {
  [BuildingType.Gardens]: { cost: 12 }, [BuildingType.IrrigationDitch]: { cost: 5 }, [BuildingType.MudWall]: { cost: 2 },
};

/** @returns {Object} a funded city on open ground whose citizen routing is built as open everywhere */
function openCity() {
  const grids = {
    images: new Uint32Array(CELLS), buildingIds: new Uint16Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), terrain: new Uint32Array(CELLS), random: new Uint8Array(CELLS), fertility: new Uint8Array(CELLS),
    canalWater: new Uint8Array(CELLS), citizenRouting: new Int8Array(CELLS).fill(99), orientation: 0,
    imageBases: { canal: 1000, floodplainEdge: 2000, floodplainRoad: 3000, plazaRoad: 4000, pavedRoad: 5000, dirtRoad: 6000 },
  };
  return {
    grids, buildings: [{ id: 0, state: 0, buildingType: 0 }], walkers: [null], mapOrigin: 0, gridStart: 0, mapWidth: 160, mapHeight: 160,
    city: { treasury: 1000, constructionCurrentYear: 0, festivalSquareX: -1, festivalSquareY: -1 }, currentCity: 0, onEvent: null,
  };
}

test("only a tile that floods or falls dry updates its routes, and every change redraws its tile at once", () => {
  const { refreshTile } = createFloodHooks();
  const tile = { x: 20, y: 20 };
  for (const [change, cost, animals] of [["dry", 99, 99], ["farm", 99, 99], ["flooded", 4, 0], ["receded", 4, 0]]) {
    const state = openCity();
    state.flood = {};
    state.grids.noncitizenRouting = new Int8Array(CELLS).fill(99);
    const walls = new Int8Array(CELLS);
    state.grids.wallRouting = walls;
    let redrawn = 0;
    state.floodRefresh = (_, tiles) => { redrawn += tiles.length; };
    refreshTile(state, tile, change);
    assert.equal(state.grids.citizenRouting[gridIndex(21, 21)], cost, change);
    assert.equal(state.grids.citizenRouting[gridIndex(22, 22)], 99, `${change}: two tiles away`);
    assert.equal(state.grids.noncitizenRouting[gridIndex(19, 19)], animals, change);
    // The native route refresh of a flood tile takes the water, citizen and noncitizen grids; the wall grid stays.
    assert.equal(state.grids.wallRouting, walls, change);
    assert.equal(redrawn, 1, change);
  }
});

test("the canal walk keeps its waiting tiles in a ring of a thousand entries", () => {
  // A canal snake down and up in columns with a one tile branch at every second tile: the walk prefers north, east and
  // south, so each branch waits while the walk goes on along the snake.
  const comb = (branches) => {
    const { grids } = openCity();
    let left = branches;
    for (let column = 5; left > 0; column += 4) {
      const down = (column - 5) % 8 === 0;
      for (let step = 0; step < 200; step += 1) {
        const y = down ? 1 + step : 200 - step;
        grids.terrain[gridIndex(column, y)] |= CANAL;
        if (step % 2 === 0 && step > 1 && step < 198 && left > 0) {
          grids.terrain[gridIndex(down ? column - 1 : column + 1, y)] |= CANAL;
          left -= 1;
        }
      }
      if (left > 0) for (let across = 1; across < 4; across += 1) grids.terrain[gridIndex(column + across, down ? 200 : 1)] |= CANAL;
    }
    const total = grids.terrain.reduce((sum, flags) => sum + ((flags & CANAL) !== 0 ? 1 : 0), 0);
    const visited = new Uint8Array(CELLS);
    irrigateCanalsFrom(grids, null, gridIndex(5, 1), visited);
    return total - visited.reduce((sum, flag) => sum + flag, 0);
  };
  assert.equal(comb(900), 0);
  assert.equal(comb(1000), 1000, "a full ring looks empty");
  assert.equal(comb(1010), 1000, "after the wrap only the last ten are walked");
});

test("the tax collector keeps the highest multiplier and stores its low byte", () => {
  const state = openCity();
  const house = (id, subtype, x) => ({ id, state: BuildingState.InUse, buildingType: 10 + subtype, houseSize: 1, housePopulation: 5, size: 1, subtype, x, y: 20 });
  state.buildings.push(house(1, 0, 19), house(2, 1, 21));
  state.houseModels = [{ taxMultiplier: 300 }, { taxMultiplier: 200 }];
  for (const { id, x, y } of state.buildings.slice(1)) {
    state.grids.buildingIds[gridIndex(x, y)] = id;
    state.grids.terrain[gridIndex(x, y)] = 8;
  }
  const walker = { type: TAX_COLLECTOR, x: 20, y: 20, gridOffset: gridIndex(20, 20), buildingId: 0 };
  provideServiceVisit(state, walker);
  assert.ok(state.buildings[1].taxCollectorService > 0 && state.buildings[2].taxCollectorService > 0);
  assert.equal(walker.serviceMetric, 300 & 255);
});

test("the undo copy of every venue part holds the site of the venue", () => {
  for (const kind of [VenueKind.bandstand, VenueKind.pavilion]) {
    let built = 0;
    for (let y = 16; y <= 20 && !built; y += 1) for (let x = 16; x <= 20 && !built; x += 1) {
      const state = openCity();
      for (let i = 5; i < 40; i += 1) {
        state.grids.terrain[gridIndex(i, 20)] = ROAD;
        state.grids.terrain[gridIndex(20, i)] = ROAD;
      }
      built = buildVenue(state, null, kind, x, y);
      if (!built) continue;
      const copies = undoRecordOf(state).snapshot.filter(Boolean);
      assert.equal(copies.length, kind === VenueKind.bandstand ? 3 : 4);
      for (const copy of copies) assert.equal(copy.venueGridOffset, gridIndex(x, y));
    }
    assert.ok(built > 0);
  }
});

test("a commit and a destruction drop the road flag of water without a bridge", () => {
  const near = { x: 31, y: 30 };
  // The finish label of a commit builds the citizen routing again over the whole map, as the city screen runs it.
  const finished = (commit) => (state) => {
    commit(state);
    finishCommitLabel(state, { x: 32, y: 31 });
  };
  const commits = {
    garden: finished((state) => commitSurfacePaint(state.grids, state, null, BuildingType.Gardens, { x: 30, y: 30 }, { x: 32, y: 30 }, MODELS)),
    canal: finished((state) => commitCanal(state.grids, state, null, { x: 30, y: 31 }, { x: 32, y: 31 }, MODELS)),
    wall: finished((state) => placeWallStrip(state.grids, state, BuildingType.MudWall, 30, 31, 32, 31, MODELS)),
    destruction: (state) => createFireHooks().refreshRouting(state),
  };
  for (const [name, commit] of Object.entries(commits)) {
    const state = openCity();
    state.grids.terrain[gridIndex(near.x, near.y)] = WATER | ROAD;
    commit(state);
    assert.equal(state.grids.terrain[gridIndex(near.x, near.y)] & (WATER | ROAD), WATER, name);
  }
});

test("a wall strip alone updates the routing of its own tiles; the tiles beside it wait for the finish label", () => {
  const state = openCity();
  const beside = gridIndex(31, 30);
  state.grids.terrain[beside] = WATER | ROAD;
  placeWallStrip(state.grids, state, BuildingType.MudWall, 30, 31, 32, 31, MODELS);
  assert.equal(state.grids.terrain[beside] & (WATER | ROAD), WATER | ROAD);
});
