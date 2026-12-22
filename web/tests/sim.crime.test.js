import test from "node:test";
import assert from "node:assert/strict";
import { thiefRob, tombRob, updateCriminal, updateTombRobber, CriminalAction } from "../js/sim/walkerTypes/crime.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";

/** Builds a small city with one building record at id 1. */
function city(building, cityFields = {}) {
  return {
    difficulty: 2,
    buildings: [null, { id: 1, state: BuildingState.InUse, houseSize: 0, ...building }],
    highestBuildingId: 1,
    city: { treasury: 1000, personalSavings: 500, kingdomRating: 50, ...cityFields },
  };
}

test("a thief takes the difficulty share of the personal savings from a mansion", () => {
  const state = city({ buildingType: BuildingType.PersonalMansion });
  thiefRob(state, 1);
  assert.equal(state.city.personalSavings, 455);
  assert.equal(state.city.savingsLost, 45);
  assert.equal(state.city.crimeLevel, 1);
  assert.equal(state.cityWarnings[0].warningId, 103);
});

test("a thief takes the share of a palace's money from the treasury", () => {
  const state = city({ buildingType: BuildingType.VillagePalace, moneyValue: 200 });
  thiefRob(state, 1);
  assert.equal(state.city.treasury, 982);
  assert.equal(state.city.robberyCount, 1);
  assert.equal(state.city.stolenAmountTotal, 18);
  assert.equal(state.eventPopup, 1);
  assert.equal(state.cityWarnings[0].warningId, 197);
});

test("an unseen theft counts one hundred without touching the treasury", () => {
  const state = city({ buildingType: BuildingType.House });
  const thief = { id: 1, state: WalkerState.Alive, type: 23, actionState: CriminalAction.unseenTheft, waitTicks: 10,
    animationFrame: 0, direction: 0, previousDirection: 0 };
  updateCriminal(state, thief);
  assert.equal(thief.state, WalkerState.Dead);
  assert.equal(state.city.stolenAmountTotal, 100);
  assert.equal(state.city.treasury, 1000);
});

test("a robbed finished royal tomb costs the full kingdom penalty", () => {
  const state = city({ buildingType: BuildingType.SmallRoyalTomb, serialNumber: -1 });
  tombRob(state, 1);
  assert.equal(state.city.kingdomRating, 44);
  assert.equal(state.cityWarnings[0].warningId, 251);
});

test("a caught tomb robber raises the kingdom rating", () => {
  const state = city({ buildingType: BuildingType.House });
  const robber = { id: 1, state: WalkerState.Alive, type: 24, actionState: 4, waitTicks: 200, opponentId: 3,
    animationFrame: 0, direction: 0, previousDirection: 0 };
  updateTombRobber(state, robber);
  assert.equal(robber.state, WalkerState.Dead);
  assert.equal(state.city.kingdomRating, 51);
  assert.equal(state.cityWarnings[0].warningId, 254);
});
