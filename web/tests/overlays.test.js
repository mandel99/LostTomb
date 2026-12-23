/** Tests of the city overlay metrics, column pieces, column rules and the walker-pass draw. */
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  OVERLAYS, OverlayStyle, OverlayBuildingType, COLUMN_GROUP, TileGroup, columnFor, columnPieces, columnSpriteOffset,
  crimeHeight, desirabilityHeight, drawOverlayTopTile, fertilityHeight, foodStockHeight, goodsShadeLevel, malariaHeight,
  overlayTileImage, goodsBuildingLevel, taxCoinPieces,
} from "../js/render/overlays.js";
import { pickedRowOverlay, submenuItems } from "../js/ui/city/overlayMenu.js";

test("overlay ids keep the native numbering used by the menus", () => {
  assert.equal(OVERLAYS.Religion, 4);
  assert.equal(OVERLAYS.Fire, 8);
  assert.equal(OVERLAYS.Physician, 22);
  assert.equal(OVERLAYS.HideCliffs, 51);
});

test("fertility and desirability bands step one level each", () => {
  assert.equal(fertilityHeight(0), 0);
  assert.equal(fertilityHeight(5), 1);
  assert.equal(fertilityHeight(10), 2);
  assert.equal(fertilityHeight(79), 8);
  assert.equal(fertilityHeight(80), 9);
  assert.equal(desirabilityHeight(0, false), 0);
  assert.equal(desirabilityHeight(0, true), 3);
  assert.equal(desirabilityHeight(-11, true), 0);
  assert.equal(desirabilityHeight(-6, true), 1);
  assert.equal(desirabilityHeight(25, true), 9);
});

test("risk metrics scale hundredths to levels and skip non-house buildings", () => {
  assert.equal(malariaHeight({ houseSize: 0, houseMalariaRisk: 250 }), 0);
  assert.equal(malariaHeight({ houseSize: 1, houseMalariaRisk: 250 }), 2);
  assert.equal(crimeHeight({ buildingType: OverlayBuildingType.PoliceStation, houseSize: 1, houseCrimeRisk: 900 }), 0);
  assert.equal(crimeHeight({ buildingType: 1, houseSize: 1, houseCrimeRisk: 900 }), 9);
});

test("food stock shows 1 when the stock covers the population, 10 when none is held", () => {
  const houseModels = [{ foodTypes: 1 }];
  const food = (stock) => [{ buildingType: 0, houseSize: 1, subtype: 0, housePopulation: 10, houseFood: [stock, 0, 0, 0, 0, 0, 0, 0] }];
  assert.equal(foodStockHeight(food(10), houseModels, 0, true), 1);
  assert.equal(foodStockHeight(food(0), houseModels, 0, true), 10);
  assert.equal(foodStockHeight(food(0), houseModels, 0, false), 0);
});

test("column pieces stack one middle piece per level under the base", () => {
  assert.deepEqual(columnPieces(0), [{ piece: "cap", dx: 9, dy: -8 }]);
  assert.equal(columnPieces(1).length, 2);
  const three = columnPieces(3);
  assert.equal(three.length, 2 + 2);
  assert.equal(three.filter((p) => p.piece === "middle").length, 2);
  assert.equal(columnPieces(14).length, 2 + 9, "heights above the cap draw ten levels");
});

test("column sprite offsets follow the height band of the risk style", () => {
  assert.equal(columnSpriteOffset(9, OverlayStyle.Risk), 9);
  assert.equal(columnSpriteOffset(6, OverlayStyle.Risk), 3);
  assert.equal(columnSpriteOffset(2, OverlayStyle.Risk), 0);
  assert.equal(columnSpriteOffset(9, OverlayStyle.Service), 0);
  assert.equal(columnSpriteOffset(1, OverlayStyle.Water), 12);
});

test("column rules show the access of houses and nothing for other buildings", () => {
  assert.deepEqual(columnFor(OVERLAYS.Physician, { houseSize: 1, housePhysicianAccess: 50 }),
    { height: 5, style: OverlayStyle.Service });
  assert.equal(columnFor(OVERLAYS.Physician, { houseSize: 0, housePhysicianAccess: 50 }), null);
  assert.equal(columnFor(OVERLAYS.Education, { houseSize: 1 }), null, "undecoded fields show nothing");
  assert.deepEqual(columnFor(OVERLAYS.Education, { houseSize: 1, houseEducationLevel: 2 }), { height: 5, style: OverlayStyle.Service });
  assert.deepEqual(columnFor(OVERLAYS.Fire, { prevPartBuildingId: 0, fireRisk: 250 }), { height: 2, style: OverlayStyle.Risk });
  assert.equal(columnFor(OVERLAYS.Fire, { prevPartBuildingId: 3, fireRisk: 250 }), null);
  assert.deepEqual(columnFor(OVERLAYS.Labor, { houseSize: 0, housesCovered: 150 }), { height: 50, style: OverlayStyle.Service });
});

test("bazaar access counts the stock of the foods the city can supply", () => {
  const building = { houseSize: 1, subtype: 0, housePopulation: 10, houseInventory: [20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0] };
  const context = { houseModels: [{ foodTypes: 1 }], canProduce: (resource) => resource === 1 };
  assert.deepEqual(columnFor(OVERLAYS.BazaarAccess, building, context), { height: 2, style: OverlayStyle.Service });
});

/** Fake renderer: groups map to runtime ids, and drawRuntimeImage records each picture it draws. */
function fakeRenderer(extra = {}) {
  const calls = [];
  const groups = { [COLUMN_GROUP]: 1000, [TileGroup.levelShades]: 2000, [TileGroup.problem]: 3000,
    [TileGroup.desirability]: 4000, [TileGroup.desirabilityHouse]: 5000 };
  return {
    calls,
    tileCentre: (x, y) => ({ sx: x * 10, sy: y * 10 }),
    groupRuntimeId: (group) => groups[group] ?? null,
    imageHeight: () => 0,
    drawRuntimeImage: (image, x, y) => calls.push({ image, x, y }),
    drawPlainImage: (image, x, y) => calls.push({ image, x, y }),
    drawIsometricLayer: (image, x, y, layer) => calls.push({ image, x, y, layer }),
    ...extra,
  };
}

test("the overlay top draws the native column pictures on flagged building tiles only", () => {
  const renderer = fakeRenderer({ edges: [64, 0, 64], terrain: [8, 8, 64], images: [5, 5, 6], buildingIds: [1, 1, 0], footprints: [0, 0, 0] });
  const state = { buildings: [null, { houseSize: 1, houseMalariaRisk: 700 }] };
  drawOverlayTopTile(renderer, state, OVERLAYS.Malaria, 0, 0, 0);
  // Height 7 uses the risk band 6: the cap is the picture two on from the base, then base and seven middles.
  assert.equal(renderer.calls[0].image, 1000 + 6 + 2);
  assert.equal(renderer.calls.length, 2 + 6, "cap, base and one middle per level below the top");
  const before = renderer.calls.length;
  drawOverlayTopTile(renderer, state, OVERLAYS.Malaria, 1, 0, 0);
  assert.equal(renderer.calls.length, before, "a tile without the draw bit has no column");
  drawOverlayTopTile(renderer, state, OVERLAYS.Malaria, 2, 10, 20);
  assert.deepEqual(renderer.calls.at(-1), { image: 6, x: 10, y: 20, layer: "top" }, "open ground keeps its top");
});

test("the overlay top follows the native ground, wall and settlement rules", () => {
  const renderer = fakeRenderer({ edges: [64, 64, 0], terrain: [16384, 1, 1], images: [5, 6, 6], buildingIds: [0, 0, 0], footprints: [0, 1, 1] });
  const state = { buildings: [null] };
  drawOverlayTopTile(renderer, state, OVERLAYS.Fire, 0, 0, 0);
  assert.equal(renderer.calls.length, 0, "a wall has no top");
  drawOverlayTopTile(renderer, state, OVERLAYS.CityDefenses, 0, 0, 0);
  assert.equal(renderer.calls.length, 1, "except under the defenses overlay");
  drawOverlayTopTile(renderer, state, OVERLAYS.Native, 1, 0, 0);
  assert.equal(renderer.calls.length, 1, "the settlement overlay draws nothing");
  drawOverlayTopTile(renderer, state, OVERLAYS.Grain, 1, 0, 0);
  assert.deepEqual(renderer.calls.at(-1), { image: 6, x: 30, y: -15, layer: "body" }, "goods overlays repeat the ground picture");
  drawOverlayTopTile(renderer, state, OVERLAYS.Grain, 2, 0, 0);
  assert.equal(renderer.calls.length, 2);
  drawOverlayTopTile(renderer, state, OVERLAYS.Fire, 1, 0, 0);
  assert.deepEqual(renderer.calls.at(-1), { image: 6, x: 30, y: -15, layer: "top" });
});

test("the problems overlay stacks an icon per flag over the building", () => {
  const renderer = fakeRenderer({ edges: [64], terrain: [8], images: [9], buildingIds: [1], footprints: [1] });
  const group = renderer.groupRuntimeId;
  renderer.groupRuntimeId = (id) => (id === 275 ? 7000 : group(id));
  const state = { buildings: [null, { buildingType: 1, houseSize: 0, prevPartBuildingId: 0, problemOverlayFlags: 1 | 4096 }] };
  drawOverlayTopTile(renderer, state, OVERLAYS.Problems, 0, 100, 200);
  assert.deepEqual(renderer.calls, [
    { image: 9, x: 130, y: 185, layer: "top" }, { image: 7000, x: 147, y: 213 }, { image: 7009, x: 147, y: 199 },
  ]);
});

test("tax coins stack four to a picture", () => {
  assert.deepEqual(taxCoinPieces(0), []);
  assert.deepEqual(taxCoinPieces(1), [{ index: 0, dx: 15, dy: 10 }]);
  assert.deepEqual(taxCoinPieces(21), [{ index: 3, dx: 15, dy: 10 }, { index: 2, dx: 15, dy: -2 }]);
  assert.equal(taxCoinPieces(5000).length, 17);
});

test("goods shade levels follow the native scale from four downwards", () => {
  assert.equal(goodsShadeLevel(0), 4);
  assert.equal(goodsShadeLevel(1000), 6);
  assert.equal(goodsShadeLevel(1000000), 9, "capped at the top level");
});

test("tile overlays replace building tiles with flat pictures and keep roads and water", () => {
  const renderer = fakeRenderer({ terrain: [8, 8, 64, 8, 8], footprints: [0, 0, 0, 1, 0], buildingIds: [0, 7, 0, 8, 9] });
  const state = {
    buildings: [],
    grids: { fertility: [0, 0, 0, 0, 45] },
  };
  state.buildings[7] = { buildingType: 1, houseSize: 0, prevPartBuildingId: 0 };
  state.buildings[8] = { buildingType: 1, houseSize: 1, prevPartBuildingId: 0 };
  state.buildings[9] = { buildingType: OverlayBuildingType.Sphinx, houseSize: 0, prevPartBuildingId: 0 };
  assert.equal(overlayTileImage(renderer, state, OVERLAYS.Fire, 1), 3000, "non-house buildings use the first problem picture");
  assert.ok(Array.isArray(overlayTileImage(renderer, state, OVERLAYS.Fire, 3)), "a footprint tile draws its problem parts");
  assert.equal(overlayTileImage(renderer, state, OVERLAYS.Fire, 2), null, "roads keep their image");
  assert.deepEqual(overlayTileImage(renderer, state, OVERLAYS.Native, 0), [], "the settlement overlay draws no ground");
  assert.deepEqual(overlayTileImage(renderer, state, OVERLAYS.Fire, 0), [], "building terrain without a building draws nothing");
  assert.equal(overlayTileImage(renderer, state, OVERLAYS.Fertility, 4), 2000 + fertilityHeight(45));
  assert.deepEqual(overlayTileImage(renderer, state, OVERLAYS.Fertility, 0), [{ image: 0, dx: 0, dy: 0 }], "no fertility draws the tile's own picture at the origin");
  state.buildings[7].houseSize = 1;
  assert.equal(overlayTileImage(renderer, state, OVERLAYS.Fire, 1), 3000 + 4, "houses use the house problem picture");
  assert.ok(Array.isArray(overlayTileImage(renderer, state, OVERLAYS.Fire, 3)), "multi-tile parts draw their problem parts");
  assert.equal(overlayTileImage(renderer, state, OVERLAYS.Desirability, 1), null, "no desirability grid keeps the image");
});

test("the overlay menu picks overlays as the native rows do", () => {
  assert.equal(pickedRowOverlay(OVERLAYS.None), OVERLAYS.None, "None clears the overlay");
  assert.equal(pickedRowOverlay(OVERLAYS.Water), OVERLAYS.Water);
  assert.equal(pickedRowOverlay(OVERLAYS.RisksMenu), null, "menu rows only open their submenu");
  assert.equal(submenuItems(1).length, 5);
  assert.deepEqual(submenuItems(0), []);
});

test("a storage yard and its storage room shade by the stored loads of the resource", () => {
  const buildings = [null, { buildingType: 72, nextPartBuildingId: 2 }];
  for (let id = 2; id <= 9; id += 1) {
    buildings[id] = { buildingType: 73, nextPartBuildingId: id + 1, prevPartBuildingId: id - 1, subtype: id === 3 ? 1 : 0, storedAmount: id === 3 ? 1600 : 0 };
  }
  const state = { buildings };
  assert.equal(goodsBuildingLevel(state, 1, buildings[1], 1, 0), goodsShadeLevel(1600));
  assert.equal(goodsBuildingLevel(state, 1, buildings[1], 2, 0), goodsShadeLevel(0));
});

test("the cliff overlay draws the first water tile picture on cliff tiles and keeps the other tiles", () => {
  const cliff = 2 | 536870912;
  const renderer = {
    terrain: [cliff, 2, cliff, 0], footprints: [0, 0, 1, 0], buildingIds: [0, 0, 0, 0], edges: [64, 64, 64, 64],
    groupRuntimeId: (group) => (group === TileGroup.waterTile ? 9000 : null),
  };
  const state = { buildings: [{}] };
  assert.equal(overlayTileImage(renderer, state, OVERLAYS.HideCliffs, 0), 9000);
  assert.equal(overlayTileImage(renderer, state, OVERLAYS.HideCliffs, 1), null, "plain rock keeps its picture");
  const parts = overlayTileImage(renderer, state, OVERLAYS.HideCliffs, 2);
  assert.equal(parts.length, 4, "a 2x2 footprint draws four tiles");
  assert.ok(parts.every((part) => part.image === 9000));
  assert.equal(overlayTileImage(renderer, state, OVERLAYS.HideCliffs, 3), null);
});
