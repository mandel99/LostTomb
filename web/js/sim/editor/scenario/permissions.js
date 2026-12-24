/**
 * Allowed buildings of the mission: the toggles of the window and the withdrawals of buildings whose goods or
 * conditions are missing (native EditorToggleBuildingPermission, the draw of the window and EmpireValidateResources).
 */
import { AllowedBuilding as Allowed, ResourceId } from "../../buildMenu.js";
import { resourceAvailable } from "./resources.js";

/** First building of the window and how many it shows. */
export const FIRST_PERMISSION = Allowed.AllowedGoldMine;
export const PERMISSION_COUNT = 44;

/** Good a building needs before it can be allowed, and the popup that refuses it. */
const TOGGLE_GOODS = new Map([
  [Allowed.AllowedMortuary, [ResourceId.Linen, 48]], [Allowed.AllowedSenetHouse, [ResourceId.Beer, 50]],
  [Allowed.AllowedScribalSchool, [ResourceId.Papyrus, 52]], [Allowed.AllowedLibrary, [ResourceId.Papyrus, 52]],
  [Allowed.AllowedWeaponsmith, [ResourceId.Copper, 62]], [Allowed.AllowedChariotMaker, [ResourceId.Wood, 66]],
]);
/** Workshop or good that arms a fort, and the popup that refuses it. */
const FORT_ARMS = new Map([
  [Allowed.AllowedInfantryFort, [Allowed.AllowedWeaponsmith, ResourceId.Weapons, 84]],
  [Allowed.AllowedCharioteersFort, [Allowed.AllowedChariotMaker, ResourceId.Chariots, 86]],
]);
const NO_RECRUITER_POPUP = 70;

/**
 * Conditions checked in order: the building, whether it must go, its popup in the buildings window and its warning in
 * the empire editor.
 */
const WITHDRAWALS = Object.freeze([
  { building: Allowed.AllowedMortuary, goods: [ResourceId.Linen], popup: 54, warning: 178 },
  { building: Allowed.AllowedSenetHouse, goods: [ResourceId.Beer], popup: 56, warning: 179 },
  { building: Allowed.AllowedZoo, goods: [ResourceId.GameMeat, ResourceId.Straw], popup: 139, warning: 236 },
  { building: Allowed.AllowedScribalSchool, goods: [ResourceId.Papyrus], popup: 58, warning: 180 },
  { building: Allowed.AllowedLibrary, goods: [ResourceId.Papyrus], popup: 60, warning: 181 },
  { building: Allowed.AllowedWeaponsmith, goods: [ResourceId.Copper], popup: 64, warning: 182 },
]);

/** Fort conditions: the popup and warning without a recruiter and without arms. */
const FORT_WITHDRAWALS = Object.freeze([
  { building: Allowed.AllowedInfantryFort, popups: [72, 84], warnings: [184, 188] },
  { building: Allowed.AllowedArchersFort, popups: [74], warnings: [185] },
  { building: Allowed.AllowedCharioteersFort, popups: [76, 86], warnings: [186, 189] },
  { building: Allowed.AllowedMilitaryAcademy, popups: [78], warnings: [187] },
]);

/** Good and messages of the chariot maker: the window asks for chariots, the empire editor for wood. */
const CHARIOT_MAKER = Object.freeze({ popupGood: ResourceId.Chariots, popup: 68, warningGood: ResourceId.Wood, warning: 183 });

/**
 * Whether a fort has neither its workshop nor its arms.
 * @param {Object} scenario editor scenario
 * @param {number} building fort
 * @returns {boolean} true when it cannot be armed
 */
function lacksArms(scenario, building) {
  const arms = FORT_ARMS.get(building);
  return arms !== undefined && scenario.metadata.allowedBuildings[arms[0]] === 0 && !resourceAvailable(scenario, arms[1]);
}

/**
 * Popup that refuses a building, or 0.
 * @param {Object} scenario editor scenario
 * @param {number} building building of the window
 * @returns {number} popup id
 */
function refusal(scenario, building) {
  const goods = TOGGLE_GOODS.get(building);
  if (goods) return resourceAvailable(scenario, goods[0]) ? 0 : goods[1];
  if (building < Allowed.AllowedInfantryFort || building > Allowed.AllowedMilitaryAcademy) return 0;
  if (scenario.metadata.allowedBuildings[Allowed.AllowedRecruiter] === 0) return NO_RECRUITER_POPUP;
  return lacksArms(scenario, building) ? FORT_ARMS.get(building)[2] : 0;
}

/**
 * Allows or forbids a building (EditorToggleBuildingPermission). A building without its goods is forbidden.
 * @param {Object} scenario editor scenario
 * @param {number} building building of the window
 * @returns {number} popup that explains a refusal, 0 when the building was toggled
 */
export function togglePermission(scenario, building) {
  const allowed = scenario.metadata.allowedBuildings;
  const popup = refusal(scenario, building);
  allowed[building] = popup === 0 && allowed[building] === 0 ? 1 : 0;
  return popup;
}

/**
 * Forbids the first building that lost its goods or conditions, as every draw of the buildings window does.
 * @param {Object} scenario editor scenario
 * @returns {number} popup that explains it, 0 when all buildings may stay
 */
export function withdrawForPopup(scenario) {
  const allowed = scenario.metadata.allowedBuildings;
  const withdraw = (building, popup) => {
    allowed[building] = 0;
    return popup;
  };
  for (const { building, goods, popup } of WITHDRAWALS) {
    if (allowed[building] !== 0 && goods.some((good) => !resourceAvailable(scenario, good))) return withdraw(building, popup);
  }
  if (allowed[Allowed.AllowedChariotMaker] !== 0 && !resourceAvailable(scenario, CHARIOT_MAKER.popupGood)) {
    return withdraw(Allowed.AllowedChariotMaker, CHARIOT_MAKER.popup);
  }
  for (const { building, popups } of FORT_WITHDRAWALS) {
    if (allowed[building] === 0) continue;
    if (allowed[Allowed.AllowedRecruiter] === 0) return withdraw(building, popups[0]);
    if (lacksArms(scenario, building)) return withdraw(building, popups[1]);
  }
  return 0;
}

/**
 * Forbids the buildings of one empire editor check (the end of EmpireValidateResources). It stops after a building was
 * withdrawn; the last warning of that building is shown.
 * @param {Object} scenario editor scenario
 * @returns {number} warning text, 0 when all buildings may stay
 */
export function withdrawForWarning(scenario) {
  const allowed = scenario.metadata.allowedBuildings;
  for (const { building, goods, warning } of WITHDRAWALS) {
    if (allowed[building] === 0 || !goods.some((good) => !resourceAvailable(scenario, good))) continue;
    allowed[building] = 0;
    return warning;
  }
  if (allowed[Allowed.AllowedChariotMaker] !== 0 && !resourceAvailable(scenario, CHARIOT_MAKER.warningGood)) {
    allowed[Allowed.AllowedChariotMaker] = 0;
    return CHARIOT_MAKER.warning;
  }
  for (const { building, warnings } of FORT_WITHDRAWALS) {
    if (allowed[building] === 0) continue;
    const unarmed = lacksArms(scenario, building);
    if (allowed[Allowed.AllowedRecruiter] !== 0 && !unarmed) continue;
    allowed[building] = 0;
    return unarmed ? warnings[1] : warnings[0];
  }
  return 0;
}
