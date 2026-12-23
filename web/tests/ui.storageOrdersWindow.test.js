/** Tests of the storage orders window: the visible row count, the scroll column arithmetic and the row mapping. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { storageVisibleResourceCount, storageOrdersVisibleRows } from "../js/sim/storage.js";
import {
  orderResources, scrollStorageOrders, drawnFirstRow, toggleFirstRow, thumbPercent, trackFirstRow, nextStorageOrder, StorageOrder, OrdersKind, storageOrdersKey,
} from "../js/ui/buildingInfo/storageOrdersWindow.js";

/** Display mode ids of the native DisplayMode values. */
const MODE_640 = 1;
const MODE_800 = 2;
const MODE_1024 = 3;

test("visible orders rows follow the display mode, other modes get 10", () => {
  assert.equal(storageOrdersVisibleRows(MODE_640), 15);
  assert.equal(storageOrdersVisibleRows(MODE_800), 21);
  assert.equal(storageOrdersVisibleRows(MODE_1024), 24);
  assert.equal(storageOrdersVisibleRows(0), 10);
});

test("a storage yard shows the visible rows, fewer when it has fewer resources", () => {
  const buildings = [{ buildingType: BuildingType.StorageYard }];
  const rows = (displayMode, resourceCount) => storageVisibleResourceCount({
    buildings, selectedBuilding: 0, displayMode, resourceCount, resources: [], otherCount: 0,
  });
  assert.equal(rows(MODE_800, 30), 21);
  assert.equal(rows(MODE_800, 12), 12);
  assert.equal(rows(MODE_1024, 24), 24);
});

test("a granary lists its food count, not a scrolled row count", () => {
  const buildings = [{ buildingType: BuildingType.Granary }];
  const food = orderResources(OrdersKind.Granary, { resources: [], foods: [1, 2, 3, 4, 5, 6, 7, 8] });
  const rows = storageVisibleResourceCount({
    buildings, selectedBuilding: 0, displayMode: MODE_640, resourceCount: food.length, resources: food, otherCount: food.length,
  });
  assert.equal(rows, food.length);
  assert.equal(food.length, 8);
});

test("the views list the available foods or resources", () => {
  const lists = { resources: [1, 4, 9, 12], foods: [1, 4] };
  assert.deepEqual(orderResources(OrdersKind.Yard, lists), [1, 4, 9, 12]);
  assert.deepEqual(orderResources(OrdersKind.Granary, lists), [1, 4]);
  assert.deepEqual(orderResources(OrdersKind.Bazaar, lists), [1, 4]);
});

test("the policy cycle goes Accept, Get, Empty and Don't Accept as the native cycle", () => {
  assert.equal(nextStorageOrder(StorageOrder.Accept), StorageOrder.Get);
  assert.equal(nextStorageOrder(StorageOrder.Refuse), StorageOrder.Accept);
  assert.equal(nextStorageOrder(StorageOrder.Get), StorageOrder.Empty);
  assert.equal(nextStorageOrder(StorageOrder.Empty), StorageOrder.Refuse);
  assert.equal(nextStorageOrder(StorageOrder.Accept, true), StorageOrder.Refuse);
});

test("the scroll stops at row 1 going up and at the last full page going down", () => {
  assert.equal(scrollStorageOrders(1, true, 15, 30), 1);
  assert.equal(scrollStorageOrders(3, true, 15, 30), 2);
  assert.equal(scrollStorageOrders(1, false, 15, 30), 2);
  // 30 resources, 15 visible: the last page starts at row 16.
  assert.equal(scrollStorageOrders(15, false, 15, 30), 16);
  assert.equal(scrollStorageOrders(16, false, 15, 30), 16);
});

test("an unset first row draws row 1 and a past-the-end row is pulled back", () => {
  assert.equal(drawnFirstRow(0, 15, 30), 1);
  assert.equal(drawnFirstRow(5, 15, 30), 5);
  // count <= first: count - visible - 1 when visible + 1 < count (native draw rule).
  assert.equal(drawnFirstRow(30, 15, 30), 14);
  assert.equal(drawnFirstRow(20, 15, 12), 1);
});

test("an order button maps an unset row to 1 and a row above 14 to count - 13", () => {
  assert.equal(toggleFirstRow(0, 30), 1);
  assert.equal(toggleFirstRow(9, 30), 9);
  assert.equal(toggleFirstRow(16, 30), 17);
});

test("the thumb moves from the first row over the hidden resources", () => {
  assert.equal(thumbPercent(1, 15, 30), 0);
  assert.equal(thumbPercent(8, 15, 30), 46);
  assert.equal(thumbPercent(16, 15, 30), 100);
});

test("a track press sets the first row by its share of the span", () => {
  // 15 rows: span (20 - 6) * 16 = 224; a press at the middle gives 15 hidden resources' half plus one.
  assert.equal(trackFirstRow(0, 15, 30), 1);
  assert.equal(trackFirstRow(112, 15, 30), 8);
  assert.equal(trackFirstRow(1000, 15, 30), 16);
});

test("the scroll keys move the first order row, and an arrow over the stock view swaps rows 1 and 16", () => {
  const yard = { firstResourceRow: 1 };
  const stock = { ordersShown: false, visible: 10, count: 30 };
  assert.equal(storageOrdersKey(yard, "ArrowDown", stock), true);
  assert.equal(yard.firstResourceRow, 16);
  storageOrdersKey(yard, "ArrowUp", stock);
  assert.equal(yard.firstResourceRow, 1);
  storageOrdersKey(yard, "PageDown", stock);
  assert.equal(yard.firstResourceRow, 11);
  storageOrdersKey(yard, "ArrowDown", stock);
  assert.equal(yard.firstResourceRow, 11);
  storageOrdersKey(yard, "ArrowDown", { ...stock, ordersShown: true });
  assert.equal(yard.firstResourceRow, 12);
  assert.equal(storageOrdersKey(yard, "x", stock), false);
});
