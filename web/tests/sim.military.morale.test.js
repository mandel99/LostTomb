// Tests for the formation morale passes (js/sim/military/formationMorale.js) and the fort recruiting
// (js/sim/military/recruitment.js) on synthetic records.
import { test } from "node:test";
import assert from "node:assert/strict";
import { updateMonthlyMoraleDeployed, updateMoraleLive, changeMoraleByKind } from "../js/sim/military/formationMorale.js";
import {
  updateRecruitType, chooseRecruitLegion, consumeRecruitWeapon, updateStrengthAfterRecruit, divideRoundUp, LegionRecruit,
} from "../js/sim/military/recruitment.js";
import { SOLDIER_TYPES, SoldierAction } from "../js/sim/military/soldiers.js";
import { FormationLayout } from "../js/sim/military/formationIds.js";
import { BuildingState } from "../js/sim/cityState.js";

/**
 * Builds a formation record with the fields the morale and recruit passes read.
 * @param {Object} over field overrides
 * @returns {Object} formation record
 */
function legion(over = {}) {
  return {
    state: BuildingState.InUse, herdKind: 0, isLegion: 1, isAtFort: 0, requestEventId: -1, morale: 50,
    monthsLowMorale: 0, monthsVeryLowMorale: 0, monthsFromHome: 0, recentFight: 0, layout: FormationLayout.Column,
    previousLayout: FormationLayout.TightLine, walkerType: SOLDIER_TYPES.infantry, enemyType: 0,
    hasMilitaryTraining: 0, memberCount: 3, maximumWalkers: 6, memberIds: [1, 2, 3], strength: 50, buildingId: 1,
    recruitType: 0, shipWalkerId: 0, cursedBySeth: 0, ...over,
  };
}

test("monthly pass: a low-morale legion lowers the legions and raises the enemy companies", () => {
  const formations = [null, legion({ morale: 15 }), legion({ morale: 40, isLegion: 0, walkerType: 0, enemyType: 0 })];
  updateMonthlyMoraleDeployed(formations);
  assert.equal(formations[1].morale, 5);
  assert.equal(formations[1].monthsVeryLowMorale, 1);
  assert.equal(formations[2].morale, 50);
});

test("monthly pass: very low morale counts the very low months", () => {
  const formations = [null, legion({ morale: 5, monthsVeryLowMorale: 2 })];
  updateMonthlyMoraleDeployed(formations);
  assert.equal(formations[1].monthsVeryLowMorale, 3);
});

test("live pass: a legion away from its fort loses morale after more than three months", () => {
  const away = legion({ morale: 50, monthsFromHome: 3 });
  updateMoraleLive([null, away]);
  assert.equal(away.monthsFromHome, 4);
  assert.equal(away.morale, 45);
});

test("live pass: a legion at its fort recovers and leaves mop-up", () => {
  const fort = legion({ morale: 50, isAtFort: 1, monthsLowMorale: 2, layout: FormationLayout.MopUp, previousLayout: 3 });
  updateMoraleLive([null, fort]);
  assert.equal(fort.morale, 55);
  assert.equal(fort.monthsLowMorale, 0);
  assert.equal(fort.layout, 3);
});

test("changeMoraleByKind skips herds and the other kind", () => {
  const formations = [null, legion({ morale: 50 }), legion({ morale: 50, isLegion: 0 }), legion({ morale: 50, herdKind: 1 })];
  changeMoraleByKind(formations, -10, true);
  assert.equal(formations[1].morale, 40);
  assert.equal(formations[2].morale, 50);
  assert.equal(formations[3].morale, 50);
});

test("recruit type follows the fort while the legion is below its maximum", () => {
  const walkers = [];
  const f = legion({ isAtFort: 1, memberCount: 2, maximumWalkers: 6 });
  updateRecruitType(f, { subtype: SOLDIER_TYPES.archer }, walkers);
  assert.equal(f.recruitType, LegionRecruit.Archers);
});

test("recruit type is none for a full or away legion", () => {
  const f = legion({ isAtFort: 0, memberCount: 2, maximumWalkers: 6, recruitType: 3 });
  updateRecruitType(f, { subtype: SOLDIER_TYPES.archer }, []);
  assert.equal(f.recruitType, LegionRecruit.None);
});

test("an over-full legion dismisses its last members and recounts", () => {
  const walkers = [null, {}, {}, {}, {}];
  const f = legion({ isAtFort: 1, memberCount: 3, maximumWalkers: 2, memberIds: [1, 2, 3] });
  let counted = 0;
  updateRecruitType(f, { subtype: SOLDIER_TYPES.infantry }, walkers, () => { counted += 1; });
  assert.equal(walkers[3].actionState, SoldierAction.dismissed);
  assert.equal(walkers[2].actionState, undefined);
  assert.equal(counted, 1);
});

test("recruit choice prefers the higher type, then the nearer fort, and needs weapon stock", () => {
  const buildings = [null, { x: 0, y: 0 }, { x: 20, y: 0 }, { x: 5, y: 0 }];
  const formations = [null,
    legion({ recruitType: LegionRecruit.Archers, buildingId: 1 }),
    legion({ recruitType: LegionRecruit.Archers, buildingId: 2 }),
    legion({ recruitType: LegionRecruit.Infantry, buildingId: 2 }),
  ];
  const fortAt = { x: 6, y: 0, storedAmount: 0, secondaryInputStock: 0 };
  assert.equal(chooseRecruitLegion(formations, fortAt, buildings), 1);
  const stocked = { ...fortAt, storedAmount: 200 };
  assert.equal(chooseRecruitLegion(formations, stocked, buildings), 3);
  formations[3].recruitType = LegionRecruit.Charioteers;
  assert.equal(chooseRecruitLegion(formations, stocked, buildings), 1);
});

test("a recruit uses the matching weapon stock only while above zero", () => {
  const fort = { storedAmount: 150, secondaryInputStock: 50 };
  consumeRecruitWeapon(fort, SOLDIER_TYPES.infantry);
  assert.equal(fort.storedAmount, 50);
  consumeRecruitWeapon(fort, SOLDIER_TYPES.charioteer);
  assert.equal(fort.secondaryInputStock, -50);
  consumeRecruitWeapon(fort, SOLDIER_TYPES.charioteer);
  assert.equal(fort.secondaryInputStock, -50);
});

test("strength after a recruit averages with the bonus and caps at 100", () => {
  const f = legion({ strength: 20, memberCount: 4 });
  updateStrengthAfterRecruit(f, 25);
  assert.equal(f.strength, divideRoundUp(3 * 20 + 25, 4));
  const high = legion({ strength: 100, memberCount: 2 });
  updateStrengthAfterRecruit(high, 25);
  assert.equal(high.strength, divideRoundUp(3 * 100 + 25, 4));
  assert.ok(high.strength <= 100);
});

test("divideRoundUp truncates toward zero and adds one for a remainder", () => {
  assert.equal(divideRoundUp(7, 2), 4);
  assert.equal(divideRoundUp(-7, 2), -2);
  assert.equal(divideRoundUp(8, 0), 0);
});
