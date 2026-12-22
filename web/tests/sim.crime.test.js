import test from "node:test";
import assert from "node:assert/strict";
import { thiefRob, tombRob, updateCriminal, updateTombRobber, updateConstable, CriminalAction } from "../js/sim/walkerTypes/crime.js";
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

test("a constable chases an enemy soldier nearby while the city has a law breach", () => {
  const cells = 228 * 228;
  const state = city({ buildingType: BuildingType.PoliceStation, x: 5, y: 5, size: 1, walkerId: 1 }, { lawBreach: 3 });
  state.grids = { terrain: new Uint32Array(cells), citizenRouting: new Int8Array(cells), buildingIds: new Uint16Array(cells) };
  const constable = { id: 1, state: WalkerState.Alive, type: 88, buildingId: 1, actionState: 10, animationFrame: 11,
    waitTicksNextTarget: 9, x: 10, y: 10, gridOffset: 10 * 228 + 10, direction: 0, previousDirection: 0, roamLength: 0 };
  const enemy = { id: 2, state: WalkerState.Alive, type: 44, x: 12, y: 10, gridOffset: 10 * 228 + 12, createdSequence: 7 };
  state.walkers = [null, constable, enemy];
  updateConstable(state, constable);
  assert.equal(constable.actionState, 14);
  assert.equal(constable.targetWalkerId, 2);
  assert.equal(enemy.targetedByWalkerId, 1);
  assert.equal(constable.targetWalkerCreatedSequence, 7);
});

test("a fighting constable asks for the police attack sound in its step and its image (LawWalkersLive playSound 10, 2)", () => {
  const cells = 228 * 228;
  const state = city({ buildingType: BuildingType.PoliceStation, x: 5, y: 5, size: 1, walkerId: 1 });
  state.grids = { terrain: new Uint32Array(cells), citizenRouting: new Int8Array(cells), buildingIds: new Uint16Array(cells) };
  const constable = { id: 1, state: WalkerState.Alive, type: 88, buildingId: 1, actionState: 5, animationFrame: 0,
    x: 10, y: 10, gridOffset: 10 * 228 + 10, direction: 0, previousDirection: 0, attackDirection: 0, combatDelay: 0 };
  state.walkers = [null, constable];
  updateConstable(state, constable);
  const sounds = (state.walkerSoundRequests ?? []).filter((r) => r.sound === 10 && r.variant === 2);
  // Still fighting after the melee step: one request from the action step and one from the image.
  assert.equal(constable.actionState, 5);
  assert.equal(sounds.length, 2);
});
