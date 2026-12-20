/**
 * Formation morale of the legions and the enemy companies: the monthly morale of the deployed formations
 * (FormationUpdateMonthlyMoraleDeployed, LegionOrders.c) and the live morale of the legions at the fort or in the
 * field (FormationUpdateMoraleLive, FormationMoraleLive.c). Both use applyFormationMorale (combat.js) for the bounded
 * change. Original owners: game/military/LegionOrders.c, game/military/FormationMoraleLive.c.
 * The walker-kind bounds of the change are in combat.js; this module only chooses who changes and by how much.
 */
import { applyFormationMorale } from "./combat.js";
import { FormationLayout } from "./formationIds.js";
import { BuildingState } from "../cityState.js";

/** Number of formation records that the morale passes visit (NativeLegionCount). */
const MORALE_RECORD_COUNT = 49;
/** Morale at or below which a deployed formation loses or gains morale with its group (monthly pass). */
const LOW_MORALE_LIMIT = 20;
/** Morale at or below which the formation counts as very low (monthly pass). */
const VERY_LOW_MORALE_LIMIT = 10;
/** Monthly morale change that the ally and the enemy group receive from a low-morale formation. */
const GROUP_MORALE_STEP = 10;
/** Morale change of a legion for each month away from its fort without a fight. */
const AWAY_MORALE_LOSS = 5;
/** Months from home after which a legion loses morale (monthsFromHome above this value). */
const MONTHS_FROM_HOME_GRACE = 3;
/** Largest value of the months-from-home counter that is kept (the native clamp). */
const MONTHS_FROM_HOME_CAP = 100;
/** Morale gain of a legion that is back at its fort. */
const FORT_MORALE_GAIN = 5;

/**
 * Applies a morale change to every in-use formation of the given kind, skipping herds (native
 * FormationsChangeMoraleByKind over records 1 to 49).
 * @param {Object[]} formations formation records, index 0 unused
 * @param {number} delta morale change
 * @param {boolean} legions true to change the player legions, false to change the enemy companies
 */
export function changeMoraleByKind(formations, delta, legions) {
  for (let id = 1; id <= MORALE_RECORD_COUNT; id += 1) {
    const f = formations[id];
    if (!f || f.state !== BuildingState.InUse || f.herdKind !== 0) continue;
    if ((f.isLegion !== 0) === legions) applyFormationMorale(f, delta);
  }
}

/**
 * Runs the monthly morale pass over the formations (FormationUpdateMonthlyMoraleDeployed). A formation of the
 * enemy side lowers the legions and raises the companies; a deployed legion lowers the companies and raises the
 * legions. Low morale counts the months spent at low or very low morale.
 * @param {Object[]} formations formation records, index 0 unused, updated in place
 */
export function updateMonthlyMoraleDeployed(formations) {
  for (let id = 1; id <= MORALE_RECORD_COUNT; id += 1) {
    const f = formations[id];
    if (!f || f.state !== BuildingState.InUse || f.herdKind !== 0) continue;
    let ally;
    let enemy;
    if (f.isLegion === 0) {
      ally = GROUP_MORALE_STEP;
      enemy = -GROUP_MORALE_STEP;
    } else {
      if (f.isAtFort !== 0 || f.requestEventId >= 0) continue;
      ally = -GROUP_MORALE_STEP;
      enemy = GROUP_MORALE_STEP;
    }
    if (f.morale <= LOW_MORALE_LIMIT && f.monthsLowMorale === 0 && f.monthsVeryLowMorale === 0) {
      changeMoraleByKind(formations, ally, true);
      changeMoraleByKind(formations, enemy, false);
    }
    if (f.morale <= VERY_LOW_MORALE_LIMIT) f.monthsVeryLowMorale += 1;
    else if (f.morale <= LOW_MORALE_LIMIT) f.monthsLowMorale += 1;
  }
}

/**
 * Runs the live morale pass (FormationUpdateMoraleLive): a legion away from its fort loses morale once it has been
 * away more than three months without a fight, and a legion at its fort recovers and returns from mop-up.
 * An enemy company is only clamped to the maximum of its kind.
 * @param {Object[]} formations formation records, index 0 unused, updated in place
 */
export function updateMoraleLive(formations) {
  for (let id = 1; id <= MORALE_RECORD_COUNT; id += 1) {
    const f = formations[id];
    if (!f || f.state !== BuildingState.InUse || f.herdKind !== 0) continue;
    if (f.isLegion === 0) {
      applyFormationMorale(f, 0);
    } else if (f.isAtFort === 0) {
      if (f.recentFight === 0) {
        const count = (f.monthsFromHome + 1) % 256;
        f.monthsFromHome = count;
        if (count > MONTHS_FROM_HOME_GRACE) {
          if (count > MONTHS_FROM_HOME_CAP) f.monthsFromHome = MONTHS_FROM_HOME_CAP;
          applyFormationMorale(f, -AWAY_MORALE_LOSS);
        }
      }
    } else {
      f.monthsFromHome = 0;
      f.monthsVeryLowMorale = 0;
      f.monthsLowMorale = 0;
      applyFormationMorale(f, FORT_MORALE_GAIN);
      if (f.layout === FormationLayout.MopUp) f.layout = f.previousLayout;
    }
  }
}
