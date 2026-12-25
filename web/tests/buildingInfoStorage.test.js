/** Tests of the bazaar, granary and storage yard pages, their orders view, and the building and walkers a tile click shows. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { installDomStub, stubContext, drawnTexts } from "./domStub.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { WalkerState } from "../js/sim/cityState.js";
import { storagePage, bazaarStock, cartTextEntry, yardStock } from "../js/ui/buildingInfo/pages/storagePage.js";
import { StorageOrder, adjustOrderLimit, orderStateEntries, ordersPanelBlocks, limitFirstRow } from "../js/ui/buildingInfo/storageOrdersWindow.js";
import { shownBuilding } from "../js/ui/buildingInfo/buildingInfoWindow.js";
import { isSelectableWalker, selectedMilitary } from "../js/ui/buildingInfo/walkerInfo.js";
import { terrainKindOf, TerrainInfo, TERRAIN_BUILDING } from "../js/ui/buildingInfo/terrainKind.js";
import { housePage } from "../js/ui/buildingInfo/pages/housePage.js";
import { buyerGoods, walkerDetailNodes, walkerKindText } from "../js/ui/buildingInfo/walkerDetails.js";
import { relatedAdvisors } from "../js/ui/buildingInfo/advisorButtons.js";

installDomStub();

/** Text y offset between the native text line and the placed node, taken from a drawn line of known height. */
const near = (texts, fragment) => texts.find((entry) => entry.text.includes(fragment));

/**
 * Yard of eight bays with a storage record.
 * @param {Array<[number, number]>} bays resource and amount of each bay
 * @returns {object} city state; the yard root is building 1
 */
function yardState(bays) {
  const buildings = [{ state: 0 }, { state: 1, buildingType: BuildingType.StorageYard, x: 5, y: 5, size: 1, numWorkers: 2, housesCovered: 60, storageId: 1, nextPartBuildingId: 2, hasRoadAccess: 1 }];
  for (let bay = 0; bay < 8; bay += 1) {
    const [subtype, storedAmount] = bays[bay] ?? [0, 0];
    buildings.push({ state: 1, buildingType: BuildingType.StorageRoom, subtype, storedAmount, prevPartBuildingId: bay + 1, nextPartBuildingId: bay < 7 ? bay + 3 : 0 });
  }
  return { buildings, walkers: [], city: {}, empire: { objects: [], limits: [] },
    storages: [null, { resourceState: new Array(36).fill(StorageOrder.Refuse), acceptAmount: new Array(36).fill(3200), getAmount: new Array(36).fill(3200) }] };
}

/** Page view of the yard or another building of a state. */
const viewOf = (state, type, building) => ({ state, building, buildingId: 1, type, heightBlocks: 22, laborers: 2, cityPopulation: 100, allocated: true });

test("the storage yard lists its goods in id order with counted units", async () => {
  const state = yardState([[ResourceId.PlainStone, 300], [ResourceId.Weapons, 200], [ResourceId.Beer, 400]]);
  const { resources, partsUsed } = yardStock(state, 1);
  assert.equal(partsUsed, 3);
  assert.deepEqual(resources, [ResourceId.Weapons, ResourceId.PlainStone, ResourceId.Beer].sort((a, b) => a - b));
  const view = viewOf(state, BuildingType.StorageYard, state.buildings[1]);
  const texts = drawnTexts(await storagePage(stubContext(), view));
  assert.equal(view.helpId, 4);
  assert.ok(near(texts, `23/${ResourceId.Weapons + 54}`), "plural weapon name");
  assert.ok(near(texts, "99/24"), "blocks word");
  assert.equal(near(texts, `23/${ResourceId.PlainStone}`).y - near(texts, "99/24").y, 15);
  assert.ok(near(texts, "99/15"), "waiting cart");
});

test("an empty storage yard and a road less one show their messages", async () => {
  const state = yardState([]);
  const view = viewOf(state, BuildingType.StorageYard, state.buildings[1]);
  assert.ok(near(drawnTexts(await storagePage(stubContext(), view)), "99/22"));
  view.building = { ...state.buildings[1], hasRoadAccess: 0 };
  assert.ok(near(drawnTexts(await storagePage(stubContext(), view)), "69/25"));
});

test("a bazaar reads its stock by inventory slot", () => {
  const building = { farmProgress: 7, resourceStock: [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12] };
  assert.equal(bazaarStock(building, ResourceId.Grain), 1);
  assert.equal(bazaarStock(building, ResourceId.Beer), 9);
  assert.equal(bazaarStock(building, ResourceId.Pottery), 10);
  assert.equal(bazaarStock(building, ResourceId.LuxuryGoods), 12);
  assert.equal(bazaarStock(building, ResourceId.Wood), 7);
});

test("the cart line follows the action, and at a ferry the action before the wait", () => {
  assert.equal(cartTextEntry({ actionState: 11 }), 17);
  assert.equal(cartTextEntry({ actionState: 15 }), 33);
  assert.equal(cartTextEntry({ actionState: 9 }), 16);
  assert.equal(cartTextEntry({ actionState: 6, actionStateBeforeWait: 14 }), 17);
});

test("the state text names the share of the limit and its place", () => {
  assert.deepEqual(orderStateEntries(StorageOrder.Accept, 3200, 0, 29), [18, 28]);
  assert.deepEqual(orderStateEntries(StorageOrder.Accept, 800, 0, 29), [32, 25, 29]);
  assert.deepEqual(orderStateEntries(StorageOrder.Get, 0, 2400, 30), [19, 27, 30]);
  assert.deepEqual(orderStateEntries(StorageOrder.Get, 0, 3200, 30), [19, 31]);
  assert.deepEqual(orderStateEntries(StorageOrder.Empty, 0, 0, 30), [20]);
  assert.deepEqual(orderStateEntries(StorageOrder.Empty, 0, 0, 29), [21]);
  assert.deepEqual(orderStateEntries(StorageOrder.Refuse, 0, 0, 29), [8]);
});

test("the limit buttons step by 800 between 800 and 3200 on the limit of the policy", () => {
  const record = { resourceState: [0, 2, 1], acceptAmount: [3200, 3200, 3200], getAmount: [3200, 1600, 3200] };
  adjustOrderLimit(record, 0, 1);
  adjustOrderLimit(record, 1, -1);
  adjustOrderLimit(record, 1, -1);
  adjustOrderLimit(record, 2, -1);
  assert.deepEqual(record.acceptAmount, [3200, 3200, 3200]);
  assert.deepEqual(record.getAmount, [3200, 800, 3200]);
  assert.equal(limitFirstRow(0, 15, 30), 1);
  assert.equal(limitFirstRow(16, 15, 30), 16);
  assert.equal(limitFirstRow(9, 15, 30), 9);
});

test("the orders view draws its rows and sets the window layout", async () => {
  const state = yardState([]);
  state.buildings[1].buildingType = BuildingType.Granary;
  const view = { ...viewOf(state, BuildingType.Granary, state.buildings[1]), ordersShown: true };
  const nodes = await storagePage(stubContext(), view);
  assert.equal(view.helpId, 3);
  assert.equal(view.ordersLayout.top, 32);
  assert.equal(ordersPanelBlocks(15), 27);
  assert.ok(near(drawnTexts(nodes), "98/6"));
});

test("a click on a part shows the building it belongs to", () => {
  const buildings = [{}, { buildingType: BuildingType.StorageYard, prevPartBuildingId: 0 }, { buildingType: BuildingType.StorageRoom, prevPartBuildingId: 1 },
    { buildingType: BuildingType.Fort }, { buildingType: BuildingType.FortGround, prevPartBuildingId: 3 },
    { buildingType: BuildingType.PyramidEntryTile, subtype: 6 }, { buildingType: BuildingType.Pyramid }];
  assert.equal(shownBuilding({ buildings }, 2), 1);
  assert.equal(shownBuilding({ buildings }, 4), 3);
  assert.equal(shownBuilding({ buildings }, 5), 6);
  assert.equal(shownBuilding({ buildings }, 1), 1);
});

test("the window lists living people and leaves out scenery and units on a kingdom request", () => {
  const state = { formations: [{ requestEventId: -1 }, { requestEventId: 4 }] };
  const walker = (fields) => ({ state: WalkerState.Alive, actionState: 1, type: 5, ...fields });
  assert.equal(isSelectableWalker(state, walker({})), true);
  assert.equal(isSelectableWalker(state, walker({ actionState: 4 })), false);
  assert.equal(isSelectableWalker(state, walker({ type: 65 })), false);
  assert.equal(isSelectableWalker(state, walker({ type: 11, formationIndex: 0 })), true);
  assert.equal(isSelectableWalker(state, walker({ type: 11, formationIndex: 1 })), false);
  assert.equal(isSelectableWalker(state, walker({ type: 78, requestEventId: -1, actionState: 17 })), false);
  assert.deepEqual(selectedMilitary([walker({}), walker({ type: 13, formationIndex: 2 })]), { formationId: 2 });
  assert.equal(selectedMilitary([walker({})]), null);
});

test("a tile with a building shows the building unless its terrain has a page", () => {
  const grids = (terrain, id) => ({ terrain: [terrain], buildingIds: [id], footprints: [0], tileDirection: [0] });
  assert.equal(terrainKindOf(grids(8, 3), 0), TERRAIN_BUILDING);
  assert.equal(terrainKindOf(grids(0, 0), 0), TerrainInfo.EmptyLand);
});

test("every farm relates to the population advisor", () => {
  const related = relatedAdvisors({ building: { numWorkers: 0 }, type: BuildingType.FigFarm, state: {}, laborers: 10, buildingId: 1 });
  assert.equal(related[7], true);
  assert.equal(related[1], true);
});

/** Walker panel context: buildings of a carrier's route. */
const ROUTE_CTX = { buildings: [null, { buildingType: 40 }, { buildingType: 41 }], state: { walkers: [], formations: [] } };

test("a carrier shows its workplace, load and route", async () => {
  const walker = { type: 4, actionState: 15, buildingId: 1, entertainmentBuildingId: 2, resourceId: ResourceId.PlainStone, carriedAmount: 200, phraseId: 200 };
  const texts = drawnTexts(await walkerDetailNodes(stubContext(), walker, ROUTE_CTX));
  assert.ok(near(texts, "41/40") && near(texts, "64/4") && near(texts, "99/24"));
  const line = texts.filter((entry) => entry.y === 197).map((entry) => entry.text.trim());
  assert.deepEqual(line, ["129/16", "41/40", "129/14", "41/41"]);
});

test("a buyer on its way home shows only what it bought", () => {
  const walker = { carriedGoods: [0, 8, -1, 9], buyerAmounts: [100, 0, 0, 50] };
  assert.deepEqual(buyerGoods(walker, false), [ResourceId.Grain, ResourceId.Beer, ResourceId.Pottery]);
  assert.deepEqual(buyerGoods(walker, true), [ResourceId.Grain, ResourceId.Pottery]);
});

test("the kind line names a sled puller and the festival priest's kind", () => {
  assert.deepEqual(walkerKindText({ type: 85, leadingWalkerId: 3 }, []), { group: 64, entry: 96 });
  assert.deepEqual(walkerKindText({ type: 85, leadingWalkerId: 0 }, []), { group: 64, entry: 85 });
  assert.deepEqual(walkerKindText({ type: 91, resourceId: 14 }, []), { group: 64, entry: 14 });
  assert.deepEqual(walkerKindText({ type: 27, buildingId: 1 }, [null, { buildingType: BuildingType.TempleBast }]), { group: 59, entry: 38 });
});

test("the tax line of a house places its closing text after the label and the amount", async () => {
  // InfoDrawHouseTaxes: the amount draw restarts the text width and the saved label width is added back for the last text.
  const state = { buildings: [null, {}], grids: null, city: {} };
  const building = { buildingType: 10, housePopulation: 5, subtype: 0, houseEvolveText: 5, taxCollectorService: 40, houseTaxIncome: 80000 };
  const texts = drawnTexts(await housePage(stubContext(), { state, building, buildingId: 1, type: 10, heightBlocks: 22 }));
  const line = texts.filter((entry) => entry.y === near(texts, "127/24").y).sort((a, b) => a.x - b.x);
  assert.deepEqual(line.map((entry) => entry.text.trim()), ["127/24", "8", "8/1", "127/25"]);
  // The stub pen advance is ten per character and ten more: the label takes 80, the number run 30 and its word 50.
  const left = line[0].x;
  assert.deepEqual(line.map((entry) => entry.x - left), [0, 90, 110, 160]);
});

test("a sick house shows its disease and days instead of the evolve text", async () => {
  const state = { buildings: [null, {}], grids: null, city: {} };
  const building = { buildingType: 10, housePopulation: 5, houseDiseaseState: 1, houseDiseaseCountdown: 3, subtype: 0, houseEvolveText: 5 };
  const fonts = { ...stubContext().fonts, wrapEnd: async (run) => ({ lines: 1, pen: run.length * 10 }) };
  const view = { state, building, buildingId: 1, type: 10, heightBlocks: 22 };
  const texts = drawnTexts(await housePage(stubContext({ fonts }), view));
  assert.equal(view.helpId, 56);
  assert.ok(near(texts, "127/107") && near(texts, "8/5"));
  assert.equal(near(texts, "127/45"), undefined);
});
