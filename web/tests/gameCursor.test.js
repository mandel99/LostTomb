/** Tests of the cursor resources of Pharaoh.exe (assets/cursorResources.js) and the frame cursor choice (ui/gameCursor.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { readExeCursors } from "../js/assets/cursorResources.js";
import { CursorSelector, CursorWindow, frameCursorSelector } from "../js/ui/gameCursor.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const exe = gameFile("Pharaoh.exe");

test("the executable holds every cursor group that the window loads (ApplicationWindowCreate)", { skip: !exe }, () => {
  const cursors = readExeCursors(exe);
  for (const id of [102, 130, 136, 142, 144, 145, 146, 147, 148, 149, 150, 152, 153, 154, 155, 156, 157, 159, 160]) {
    assert.ok(cursors.has(id), `cursor ${id}`);
  }
  const normal = cursors.get(102);
  assert.deepEqual([normal.width, normal.height, normal.hotX, normal.hotY], [32, 32, 0, 0]);
  // The arrow tip: a black outline pixel at the hot spot, a transparent pixel beside it.
  assert.deepEqual([...normal.pixels.slice(0, 4)], [0, 0, 0, 255]);
  assert.equal(normal.pixels[7], 0);
  // The clear land cursor keeps its own hot spot.
  assert.deepEqual([cursors.get(130).hotX, cursors.get(130).hotY], [8, 31]);
});

test("the city frame shows the clear land cursor only with that tool (GameFrameUpdateCursor)", () => {
  assert.equal(frameCursorSelector({ window: CursorWindow.city, tool: BuildingType.ClearLand }), CursorSelector.clearLand);
  assert.equal(frameCursorSelector({ window: CursorWindow.city, tool: BuildingType.Road }), CursorSelector.normal);
  assert.equal(frameCursorSelector({ window: CursorWindow.other, tool: BuildingType.ClearLand }), CursorSelector.normal);
});

test("the legion command shows the weapon over a fighter and the layout cursor elsewhere (GameFrameUpdateCursor)", () => {
  const infantry = { walkerType: SOLDIER_TYPES.infantry, layout: FormationLayout.Charge };
  const archers = { walkerType: SOLDIER_TYPES.archer, layout: FormationLayout.Column };
  assert.equal(frameCursorSelector({ window: CursorWindow.legionCommand, formation: infantry, fighterId: 5 }), CursorSelector.sword);
  assert.equal(frameCursorSelector({ window: CursorWindow.legionCommand, formation: archers, fighterId: 5 }), CursorSelector.bow);
  assert.equal(frameCursorSelector({ window: CursorWindow.legionCommand, formation: infantry, fighterId: 0 }), CursorSelector.combat);
  assert.equal(frameCursorSelector({ window: CursorWindow.legionCommand, formation: archers, fighterId: 0 }), CursorSelector.personDirection);
  assert.equal(frameCursorSelector({ window: CursorWindow.fortLegionCommand }), CursorSelector.cart);
});
