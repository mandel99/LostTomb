// Tests of the burial provisions logic (js/sim/burialGoods.js) on a synthetic scenario metadata section.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  BurialPopup, burialDelivered, burialResourceAt, backBurialGoods, consumeBurialGoods, countProvisionKinds,
  decreaseBurialGoods, increaseBurialGoods, openBurialGoods, selectAllBurialGoods,
} from "../js/sim/burialGoods.js";
import { ResourceId } from "../js/sim/buildMenu.js";

const REQUIRED_OFFSET = 1296;
const DELIVERED_OFFSET = 1440;

/**
 * Builds a state whose scenario metadata requires grain 5, pottery 3 and plain stone 4 and holds the given stock.
 * @param {Object} stored resourcesStored amounts by resource
 * @returns {Object} city state
 */
function makeState(stored = {}) {
  const data = new Uint8Array(2000);
  const view = new DataView(data.buffer);
  view.setInt32(REQUIRED_OFFSET + ResourceId.Grain * 4, 5, true);
  view.setInt32(REQUIRED_OFFSET + ResourceId.Pottery * 4, 3, true);
  view.setInt32(REQUIRED_OFFSET + ResourceId.PlainStone * 4, 4, true);
  const resourcesStored = new Array(40).fill(0);
  for (const [resource, amount] of Object.entries(stored)) resourcesStored[resource] = amount;
  return { scenarioMetadata: { data }, city: { resourcesStored, burialGoodsResource: 0, burialGoodsDelivered: 0, burialGoodsAmount: 0 },
    buildings: [undefined], highestBuildingId: 0 };
}

test("the provision rows are the required kinds in resource order", () => {
  const state = makeState();
  assert.equal(countProvisionKinds(state, 0), 3);
  assert.equal(burialResourceAt(state, 1), ResourceId.Grain);
  assert.equal(burialResourceAt(state, 2), ResourceId.Pottery);
  assert.equal(burialResourceAt(state, 3), ResourceId.PlainStone);
  assert.equal(burialResourceAt(state, 4), 0);
});

test("opening needs a full load of grain but a single unit of stone, else a popup shows", () => {
  const state = makeState({ [ResourceId.Grain]: 99, [ResourceId.PlainStone]: 1 });
  assert.deepEqual(openBurialGoods(state, 0), { opened: false, popup: BurialPopup.notEnough, popupMode: 1 });
  const stone = openBurialGoods(state, 2);
  assert.equal(stone.opened, true);
  assert.equal(state.city.burialGoodsResource, ResourceId.PlainStone);
  assert.equal(state.city.burialGoodsAmount, 0);
  assert.equal(openBurialGoods(state, 5).opened, false);
});

test("a fully delivered provision shows the delivered popup", () => {
  const state = makeState({ [ResourceId.Grain]: 500 });
  new DataView(state.scenarioMetadata.data.buffer).setInt32(DELIVERED_OFFSET + ResourceId.Grain * 4, 5, true);
  assert.deepEqual(openBurialGoods(state, 0), { opened: false, popup: BurialPopup.allDelivered, popupMode: 0 });
});

test("increase stops at the stored loads, select all takes the smaller of loads and missing amount", () => {
  const state = makeState({ [ResourceId.Grain]: 250 });
  openBurialGoods(state, 0);
  increaseBurialGoods(state);
  increaseBurialGoods(state);
  increaseBurialGoods(state);
  assert.equal(state.city.burialGoodsAmount, 2, "two loads are stored");
  decreaseBurialGoods(state, false);
  assert.equal(state.city.burialGoodsAmount, 2);
  decreaseBurialGoods(state, true);
  assert.equal(state.city.burialGoodsAmount, 1);
  selectAllBurialGoods(state);
  assert.equal(state.city.burialGoodsAmount, 2);
});

test("going back restores the delivered amount of the opening", () => {
  const state = makeState({ [ResourceId.Grain]: 500 });
  openBurialGoods(state, 0);
  new DataView(state.scenarioMetadata.data.buffer).setInt32(DELIVERED_OFFSET + ResourceId.Grain * 4, 4, true);
  backBurialGoods(state);
  assert.equal(burialDelivered(state, ResourceId.Grain), 0);
});

test("sending raises the delivered amount and refreshes the map once every provision is complete", () => {
  const state = makeState({ [ResourceId.Grain]: 500 });
  const view = new DataView(state.scenarioMetadata.data.buffer);
  view.setInt32(DELIVERED_OFFSET + ResourceId.Pottery * 4, 3, true);
  view.setInt32(DELIVERED_OFFSET + ResourceId.PlainStone * 4, 4, true);
  openBurialGoods(state, 0);
  state.city.burialGoodsAmount = 5;
  let refreshed = 0;
  consumeBurialGoods(state, { mapRefresh: () => { refreshed += 1; } });
  assert.equal(burialDelivered(state, ResourceId.Grain), 5);
  assert.equal(refreshed, 1, "every required provision is delivered");
  assert.equal(state.city.resourcesStored[ResourceId.Grain], 500, "no storage yard exists to take the goods from");
});

test("the last delivery refreshes the surface of the city when the window gives no map hook", () => {
  const state = makeState({ [ResourceId.Grain]: 500 });
  const view = new DataView(state.scenarioMetadata.data.buffer);
  view.setInt32(DELIVERED_OFFSET + ResourceId.Pottery * 4, 3, true);
  view.setInt32(DELIVERED_OFFSET + ResourceId.PlainStone * 4, 4, true);
  let refreshed = 0;
  state.surfaceRefresh = (city) => { assert.equal(city, state); refreshed += 1; };
  openBurialGoods(state, 0);
  state.city.burialGoodsAmount = 5;
  consumeBurialGoods(state, { mapRefresh: undefined });
  assert.equal(refreshed, 1);
});

test("sending without a complete list leaves the map alone", () => {
  const state = makeState({ [ResourceId.Grain]: 500 });
  openBurialGoods(state, 0);
  state.city.burialGoodsAmount = 2;
  let refreshed = 0;
  consumeBurialGoods(state, { mapRefresh: () => { refreshed += 1; } });
  assert.equal(burialDelivered(state, ResourceId.Grain), 2);
  assert.equal(refreshed, 0);
});
