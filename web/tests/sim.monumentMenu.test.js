// Tests for the monuments menu tool choice (js/sim/monumentMenu.js, native CityIngameDispatch case MenuMonuments).
import { test } from "node:test";
import assert from "node:assert/strict";
import { monumentMenuTool } from "../js/sim/monumentMenu.js";
import { BuildingType } from "../js/sim/buildMenu.js";

test("the sphinx definition starts the sphinx tool and asks for its first stage pictures", () => {
  assert.deepEqual(monumentMenuTool(21), { tool: BuildingType.Sphinx, sphinx: true });
});

test("pyramid, obelisk and tomb definitions start their tools", () => {
  assert.equal(monumentMenuTool(3).tool, BuildingType.Pyramid);
  assert.equal(monumentMenuTool(18).pyramidSize, 0, "the small mastaba is size variant 0");
  assert.equal(monumentMenuTool(7).pyramidSize, 4);
  assert.equal(monumentMenuTool(22).tool, BuildingType.SmallObelisk);
  assert.equal(monumentMenuTool(23).tool, BuildingType.LargeObelisk);
  assert.equal(monumentMenuTool(33).tool, BuildingType.SmallRoyalTomb);
  assert.equal(monumentMenuTool(37).tool, BuildingType.AbuSimbel);
});

test("colossi, the temple of luxor and unknown definitions start no tool", () => {
  assert.equal(monumentMenuTool(31), null);
  assert.equal(monumentMenuTool(32), null);
  assert.equal(monumentMenuTool(99), null);
});
