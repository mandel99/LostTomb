// Tests for the native ResourceSupply port (js/sim/resourceSupply.js): the produce rules, the lists of the house
// info page, and the known flags that keep a listed resource.
import { test } from "node:test";
import assert from "node:assert/strict";
import { canProducePotentially, canProduceResource, determineAvailable, supplyFromState } from "../js/sim/resourceSupply.js";
import { EmpireCityType, EmpireObjectKind, RESOURCE_COUNT } from "../js/sim/empire.js";
import { ResourceId } from "../js/sim/buildMenu.js";

/**
 * Supply with the given cities and import gates, no permissions.
 * @param {{ours?: number[], importable?: number[], potential?: number[], allowed?: number[]}} parts lists of resources
 * @returns {object} supply
 */
function supply({ ours = [], importable = [], potential = [], allowed = [] } = {}) {
  return {
    cities: ours.length ? [{ kind: EmpireObjectKind.City, cityType: EmpireCityType.Ours, sold: ours }] : [],
    allowedBuildings: allowed,
    giftResources: new Set(),
    canImport: (resource) => importable.includes(resource),
    canImportPotentially: (resource) => potential.includes(resource),
  };
}

/**
 * Known flags of a player with nothing known yet.
 * @returns {{resourceKnown: number[], foodKnown: number[]}} empty flags
 */
function emptyKnown() {
  return { resourceKnown: new Array(RESOURCE_COUNT).fill(0), foodKnown: new Array(RESOURCE_COUNT).fill(0) };
}

test("a city of ours produces the goods it sells", () => {
  assert.equal(canProduceResource(supply({ ours: [ResourceId.Grain] }), ResourceId.Grain), true);
  assert.equal(canProduceResource(supply({ ours: [ResourceId.Grain] }), ResourceId.Lettuce), false);
});

test("beer is produced when barley can be imported later, pottery needs clay", () => {
  assert.equal(canProducePotentially(supply({ potential: [ResourceId.Barley] }), ResourceId.Beer), true);
  assert.equal(canProduceResource(supply({ potential: [ResourceId.Clay] }), ResourceId.Pottery), true);
  assert.equal(canProduceResource(supply({ importable: [ResourceId.Clay] }), ResourceId.Pottery), false);
  assert.equal(canProducePotentially(supply({ potential: [ResourceId.Clay] }), ResourceId.Pottery), true);
  assert.equal(canProducePotentially(supply(), ResourceId.Pottery), false);
});

test("weapons need the weaponsmith permission", () => {
  const potential = [ResourceId.Copper];
  assert.equal(canProduceResource(supply({ potential }), ResourceId.Weapons), false);
  const allowed = [];
  allowed[41] = 1;
  assert.equal(canProduceResource(supply({ potential, allowed }), ResourceId.Weapons), true);
});

test("the determined lists keep the foods below the food end and the goods up to the storable end", () => {
  const known = emptyKnown();
  const { resources, foods } = determineAvailable(supply({ ours: [ResourceId.Grain, ResourceId.Gold] }), known);
  assert.deepEqual(foods, [ResourceId.Grain]);
  // Straw is listed too: the native straw recipe needs only grain.
  assert.deepEqual(resources, [ResourceId.Grain, ResourceId.Straw, ResourceId.Gold]);
});

test("a listed resource stays listed through the known flags once its source is gone", () => {
  const known = emptyKnown();
  determineAvailable(supply({ ours: [ResourceId.Fish] }), known);
  assert.equal(known.foodKnown[ResourceId.Fish], 1);
  const later = determineAvailable(supply(), known);
  assert.deepEqual(later.foods, [ResourceId.Fish]);
  assert.deepEqual(later.resources, [ResourceId.Fish]);
});

test("the supply view of a state reads the open trading city for the import gates", () => {
  const limits = [];
  limits[1] = new Array(RESOURCE_COUNT).fill(0);
  limits[1][ResourceId.Clay] = 5;
  const state = {
    city: { tradeStatus: new Array(RESOURCE_COUNT).fill(0) },
    empire: {
      objects: [
        { index: 0, kind: EmpireObjectKind.Ornament },
        { index: 1, kind: EmpireObjectKind.City, cityType: EmpireCityType.ForeignTrade, isOpen: true, routeId: 1,
          sold: [ResourceId.Clay], bought: [] },
      ],
      limits,
    },
  };
  const view = supplyFromState(state);
  assert.equal(view.canImport(ResourceId.Clay), true);
  assert.equal(view.canImport(ResourceId.Gold), false);
  assert.equal(canProduceResource(view, ResourceId.Pottery), true);
});

test("a gift event lists its resource and the goods made from it", () => {
  const events = [{ type: 23, itemValue: ResourceId.Clay, itemMin: 0, itemMax: 0 }];
  const view = { ...supply(), events };
  const known = emptyKnown();
  const { resources } = determineAvailable(view, known);
  assert.ok(resources.includes(ResourceId.Clay), "the gift itself");
  assert.ok(resources.includes(ResourceId.Pottery), "pottery follows from the gifted clay");
  assert.ok(!resources.includes(ResourceId.Beer), "beer has no gifted barley");
});
