import { test } from "node:test";
import assert from "node:assert/strict";
import { mausoleumStatusEntry } from "../js/ui/buildingInfo/pages/monumentsPage.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";

/** City with the given in-use buildings and a sandstone stock. */
function city(types, sandstone = 0) {
  const resourcesStored = new Array(36).fill(0);
  resourcesStored[ResourceId.Sandstone] = sandstone;
  return {
    currentCity: 0,
    buildings: types.map((buildingType) => ({ buildingType, state: BuildingState.InUse, player: 0 })),
    activeBuildings: [],
    city: { resourcesStored, resourceStockpiled: new Array(36).fill(0) },
  };
}

const base = { unfinishedParts: 0, stonemasons: 0, stonemasonsWaiting: 0, laborers: 0, material: 0, percent: 0, blocksLeft: 0 };

test("phase 1 without a work camp asks for one", () => {
  assert.equal(mausoleumStatusEntry(city([]), { ...base, status: 1 }), 13);
});

test("phase 1 with laborers begins", () => {
  assert.equal(mausoleumStatusEntry(city([BuildingType.WorkCamp]), { ...base, status: 1, laborers: 1 }), 58);
});

test("phase 2 without stonemasons says they are not coming", () => {
  const s = city([BuildingType.WorkCamp, BuildingType.StonemasonsGuild], 1000);
  assert.equal(mausoleumStatusEntry(s, { ...base, status: 2, stonemasons: 0, stonemasonsWaiting: 0 }), 24);
});

test("phase 3 with carpenter steps left asks for the carpenter", () => {
  const s = city([BuildingType.WorkCamp, BuildingType.StonemasonsGuild]);
  assert.equal(mausoleumStatusEntry(s, { ...base, status: 3, material: 400, blocksLeft: 2 }), 97);
});

test("finished mausoleum is complete", () => {
  assert.equal(mausoleumStatusEntry(city([]), { ...base, status: 3, percent: 100 }), 60);
});
