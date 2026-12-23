// Tests for the native resource queries: the our-city and trade-city sell rules of EmpireOurCityCanGetResource and
// EmpireTradeCitySellsResource (js/sim/empireTrade.js), and the storage orders row count of StorageVisibleResourceCount
// and StorageOrdersVisibleRows (js/sim/storage.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { ourCityCanGetResource, tradeCitySellsResource } from "../js/sim/empireTrade.js";
import { nativeResourceIsFood, storageOrdersVisibleRows, storageVisibleResourceCount } from "../js/sim/storage.js";
import { EmpireCityType, EmpireObjectKind } from "../js/sim/empire.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";

/**
 * Empire city object with the given type and sold resources.
 * @param {number} cityType EmpireCityType value
 * @param {number[]} sold resources the city sells
 * @returns {{kind: number, cityType: number, sold: number[]}} object
 */
function city(cityType, sold) {
  return { kind: EmpireObjectKind.City, cityType, sold };
}

test("our city gets a resource it sells, and a made good through its raw material", () => {
  assert.equal(ourCityCanGetResource([city(EmpireCityType.Ours, [ResourceId.Grain])], ResourceId.Grain), true);
  assert.equal(ourCityCanGetResource([city(EmpireCityType.Ours, [ResourceId.Barley])], ResourceId.Beer), true);
  assert.equal(ourCityCanGetResource([city(EmpireCityType.Ours, [ResourceId.Grain])], ResourceId.Beer), false);
});

test("a trade city selling the raw material counts only for a made good of our city", () => {
  const objects = [city(EmpireCityType.ForeignTrade, [ResourceId.Barley]), city(EmpireCityType.Ours, [])];
  assert.equal(ourCityCanGetResource(objects, ResourceId.Beer), true);
  assert.equal(ourCityCanGetResource(objects, ResourceId.Barley), false);
  assert.equal(ourCityCanGetResource([city(EmpireCityType.ForeignTrade, [ResourceId.Grain]), city(EmpireCityType.Ours, [])],
    ResourceId.Grain), false);
});

test("a made good is only remapped for our cities, and the Pharaoh city is not a trade city", () => {
  assert.equal(ourCityCanGetResource([city(EmpireCityType.Pharaoh, [ResourceId.Clay])], ResourceId.Pottery), false);
  assert.equal(ourCityCanGetResource([city(EmpireCityType.Ours, [])], ResourceId.Pottery), false);
  assert.equal(tradeCitySellsResource([city(EmpireCityType.Pharaoh, [ResourceId.Clay])], ResourceId.Clay), false);
  assert.equal(tradeCitySellsResource([city(EmpireCityType.EgyptianTrade, [ResourceId.Clay])], ResourceId.Clay), true);
});

test("the raw material stays selected for the cities after the remapping city", () => {
  const objects = [city(EmpireCityType.Ours, []), city(EmpireCityType.Ours, [ResourceId.Clay])];
  assert.equal(ourCityCanGetResource(objects, ResourceId.Pottery), true);
  assert.equal(ourCityCanGetResource([city(EmpireCityType.Ours, [ResourceId.Clay]), city(EmpireCityType.Ours, [])],
    ResourceId.Pottery), true);
});

test("non-city objects and non-our cities are ignored", () => {
  const label = { kind: EmpireObjectKind.Label, cityType: EmpireCityType.Ours, sold: [ResourceId.Grain] };
  assert.equal(ourCityCanGetResource([label, city(EmpireCityType.Foreign, [ResourceId.Grain])], ResourceId.Grain), false);
});

test("storage orders rows follow the display mode", () => {
  assert.equal(storageOrdersVisibleRows(1), 15);
  assert.equal(storageOrdersVisibleRows(2), 21);
  assert.equal(storageOrdersVisibleRows(3), 24);
  assert.equal(storageOrdersVisibleRows(0), 10);
});

test("storage yard rows are the visible rows, or the resource count when smaller", () => {
  const base = { buildings: [{ buildingType: BuildingType.StorageYard }], selectedBuilding: 0, displayMode: 1,
    resources: [], otherCount: 99 };
  assert.equal(storageVisibleResourceCount({ ...base, resourceCount: 4 }), 4);
  assert.equal(storageVisibleResourceCount({ ...base, resourceCount: 20 }), 15);
  const up = { ...base, buildings: [{ buildingType: BuildingType.StorageYardUp }], displayMode: 0, resourceCount: 20 };
  assert.equal(storageVisibleResourceCount(up), 10);
});

test("bazaar rows count the foods among its resources", () => {
  const c = { buildings: [{ buildingType: BuildingType.BazaarUp }], selectedBuilding: 0, displayMode: 1,
    resources: [ResourceId.Grain, ResourceId.Meat, ResourceId.Straw, ResourceId.Pottery, ResourceId.Beer, ResourceId.Gold],
    resourceCount: 6, otherCount: 99 };
  assert.equal(storageVisibleResourceCount(c), 4);
  assert.equal(storageVisibleResourceCount({ ...c, resourceCount: 2 }), 2);
});

test("other buildings give the stored food count", () => {
  const c = { buildings: [{ buildingType: BuildingType.Granary }], selectedBuilding: 0, displayMode: 1,
    resources: [], resourceCount: 0, otherCount: 7 };
  assert.equal(storageVisibleResourceCount(c), 7);
});

test("native food ids are the foods, pottery, beer, linen and luxury goods", () => {
  for (const id of [1, 8, 13, 15, 17, 19]) assert.equal(nativeResourceIsFood(id), true, `id ${id}`);
  for (const id of [0, 9, 14, 21]) assert.equal(nativeResourceIsFood(id), false, `id ${id}`);
});
