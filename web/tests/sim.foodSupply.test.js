/** Trade part of the city's food supply (CityFoodSupplyQuery). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { ResourceId } from "../js/sim/buildMenu.js";
import { EmpireObjectKind } from "../js/sim/empire.js";
import { cityFoodSupply } from "../js/sim/foodSupply.js";

/** Trade status that lets the city import a resource. */
const IMPORT = 1;

/** A city without farms whose only open trade route sells grain. */
function tradingState({ limit, traded }) {
  const row = (amount) => { const amounts = new Array(36).fill(0); amounts[ResourceId.Grain] = amount; return amounts; };
  const tradeStatus = new Array(36).fill(0);
  tradeStatus[ResourceId.Grain] = IMPORT;
  const city = { kind: EmpireObjectKind.City, cityType: 3, isOpen: true, routeId: 0, cityId: 0 };
  return {
    city: { tradeStatus }, buildings: [],
    empire: { objects: [city], cities: [{ sells: row(1) }], limits: [row(limit)], traded: [row(traded)] },
    foodConfig: { laborersOf: () => 0, consumptionRate: () => 25 },
  };
}

test("imported food counts with the yearly limit of the route, not with what was traded so far", () => {
  // 40 loads a year are 333 units a month, which feed 1332 people at a rate of 25.
  assert.equal(cityFoodSupply(tradingState({ limit: 40, traded: 10 })), 1332);
  assert.equal(cityFoodSupply(tradingState({ limit: 40, traded: 0 })), 1332);
});
