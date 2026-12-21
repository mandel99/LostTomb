/**
 * Tests of the pile images of the storage bays (storage.js setBayImage, native CityUndoStorageDeliver, StorageWithdraw and
 * StorageRemoveLoads tileImages writes): the pile of the resource at the level of the stock, the empty space image
 * for an emptied bay, and the late group from oil on.
 */
import { test } from "node:test";
import assert from "node:assert/strict";
import { storageDeliver, storageWithdraw, storageImageLevel } from "../js/sim/storage.js";
import { BuildingState } from "../js/sim/cityState.js";
import { ResourceId } from "../js/sim/buildMenu.js";
import { addNativeYard } from "./storageFixture.js";

const SIZE = 228;
/** Runtime id of the first image of the fixture library (the space group is its first image). */
const SPACE_FIRST = 1000;

/** City with one yard (root 2, bays 3 to 10) and an image context whose tags map the three groups. */
function makeCity() {
  const tags = [];
  tags[352 - 1] = { library: "yard", imageIndex: 0 };
  tags[353 - 1] = { library: "yard", imageIndex: 100 };
  tags[714 - 1] = { library: "yard", imageIndex: 200 };
  const runtimeImages = [{ name: "yard", count: 300, skip: 0, first: SPACE_FIRST }];
  const state = {
    buildings: [null, { id: 1, state: BuildingState.InUse }], storages: [null, {
      id: 1, buildingId: 2, inUse: 1, resourceState: new Array(40).fill(0), acceptAmount: new Array(40).fill(3200),
      getAmount: new Array(40).fill(3200),
    }],
    grids: { images: new Uint32Array(SIZE * SIZE) }, gridStart: 0, laborConfig: { laborersOf: () => 1 },
    evolveContext: { imageContext: { imageTags: tags, runtimeImages } },
  };
  addNativeYard(state, 2, { x: 12, y: 5 });
  state.buildings.slice(3, 11).forEach((bay, k) => { bay.x = 20 + k; bay.y = 7; });
  return state;
}

test("the pile level steps at 200, 300 and 400 goods", () => {
  assert.deepEqual([0, 199, 200, 299, 300, 399, 400].map(storageImageLevel), [0, 0, 1, 1, 2, 2, 3]);
});

test("a delivery writes the pile image of the resource and level, a withdraw the empty space image", () => {
  const state = makeCity();
  assert.equal(storageDeliver(state, 2, ResourceId.Grain, 250), 250);
  const bay = state.buildings[3];
  const index = 7 * SIZE + 20;
  /* The goods group starts at library index 100, so the runtime id is the first of the library plus 100; grain is the
   * first resource (pile row 0) and 250 goods are level 1. */
  assert.equal(state.grids.images[index], SPACE_FIRST + 100 + 0 * 4 + 1);
  assert.equal(bay.storedAmount, 250);
  storageWithdraw(state, 2, ResourceId.Grain, 250);
  assert.equal(state.grids.images[index], SPACE_FIRST);
});

test("oil and later resources use the late group", () => {
  const state = makeCity();
  state.storages[1].resourceState[ResourceId.Oil] = 0;
  storageDeliver(state, 2, ResourceId.Oil, 100);
  assert.equal(state.grids.images[7 * SIZE + 20], SPACE_FIRST + 200 + 0 * 4);
});
