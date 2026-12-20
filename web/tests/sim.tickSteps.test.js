// Tests for the service visit decay, the tomb material requests and the yearly kingdom group step.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  decayPackedVisits, decayServiceVisits, SERVICE_VISIT_DECAY_DAYS,
} from "../js/sim/serviceDecay.js";
import { updateTombMaterialRequests } from "../js/sim/tombMaterials.js";
import { updateKingdomGroup } from "../js/sim/kingdomGroup.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { CityField, WalkerField } from "../js/sim/cityState.js";

test("decayPackedVisits lowers every nonzero channel by one", () => {
  const packed = 1 + (2 << 3) + (5 << 6);
  assert.equal(decayPackedVisits(packed), 0 + (1 << 3) + (4 << 6));
  assert.equal(decayPackedVisits(0), 0);
});

test("decayServiceVisits decays the grid only on the decay day", () => {
  const grid = new Uint32Array([3, 0, 7]);
  const state = { grids: { serviceVisits: grid } };
  for (let tick = 1; tick < SERVICE_VISIT_DECAY_DAYS; tick += 1) {
    assert.equal(decayServiceVisits(state), false);
  }
  assert.equal(grid[0], 3);
  assert.equal(decayServiceVisits(state), true);
  assert.equal(state.serviceDecayCounter, 0);
  assert.equal(grid[0], 2);
  assert.equal(grid[1], 0);
});

test("tomb requests are cleared when a laborer refers to a tomb", () => {
  const buildings = [{ buildingType: 0 }, { buildingType: BuildingType.LargeRoyalTomb }];
  const walkers = [{ type: 85, actionState: 36, targetBuildingId: 1, entertainmentBuildingId: 0 }];
  const state = { buildings, walkers, tombMaterialRequests: [1, 1, 0, 1] };
  assert.deepEqual(updateTombMaterialRequests(state), [0, 0, 0, 0]);
});

test("the Ra temple complex adds one kingdom rating point a year", () => {
  const buildings = [{ buildingType: 0 }, { buildingType: BuildingType.TempleComplexRa }];
  const state = { buildings, city: { templeComplexPlaced: 1, templeComplexBuildingId: 1, kingdomRating: 40 } };
  updateKingdomGroup(state);
  assert.equal(state.city.kingdomRating, 41);
  state.city.templeComplexPlaced = 0;
  updateKingdomGroup(state);
  assert.equal(state.city.kingdomRating, 41);
});

test("debt and tribute fields are saved with their native offsets", () => {
  assert.equal(CityField.debtMonths.offset, 18476);
  assert.equal(CityField.tributeDue.offset, 17636);
  assert.equal(WalkerField.targetBuildingId.offset, 92);
  assert.equal(WalkerField.entertainmentBuildingId.offset, 94);
});
