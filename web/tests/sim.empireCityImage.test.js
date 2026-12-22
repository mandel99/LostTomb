// Tests of the empire city image (empireCityImage.js) and the called-off invasion (invasionLaunch.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { empireCityImage } from "../js/sim/empireCityImage.js";
import { EmpireCityType } from "../js/sim/empire.js";
import { callOffInvasion } from "../js/sim/military/invasionLaunch.js";
import { EventFlag } from "../js/sim/events.js";

test("a city image adds the fixed Egyptian offsets and the culture offset of a foreign city", () => {
  assert.equal(empireCityImage(null, { cityType: EmpireCityType.EgyptianTrade, nameId: 0 }, 0), 6);
  assert.equal(empireCityImage(null, { cityType: EmpireCityType.Egyptian, nameId: 0 }, 0), 7);
  assert.equal(empireCityImage(null, { cityType: EmpireCityType.Foreign, nameId: 2 }, 0), 14);
  assert.equal(empireCityImage(null, { cityType: EmpireCityType.ForeignTrade, nameId: 7 }, 0), 15);
  assert.equal(empireCityImage(null, { cityType: 9, nameId: 0 }, 0), 0);
});

test("a called-off invasion stops and counts as fired", () => {
  const event = { isActive: 1, flags: 0 };
  callOffInvasion(event);
  assert.equal(event.isActive, 0);
  assert.equal(event.flags & EventFlag.fired, EventFlag.fired);
});
