/**
 * Win criteria and monuments of the mission (native OptionButtons.c, MonumentButtons.c and the draw of the monuments
 * window).
 */
import { ResourceId } from "../../buildMenu.js";
import { monumentDefinitionCount, monumentDefinitionOf } from "../../monumentMenu.js";
import { monumentGoalScore } from "../../monumentScore.js";
import { resourceAvailable } from "./resources.js";

/** Rating goal of the monuments. */
const MONUMENT_RATING = 2;
/** Resources that can be demanded for a burial, in the order of the window. */
export const PROVISION_RESOURCES = Object.freeze([
  ResourceId.Grain, ResourceId.GameMeat, ResourceId.Weapons, ResourceId.Pottery, ResourceId.Beer, ResourceId.Linen, ResourceId.Gems,
  ResourceId.LuxuryGoods, ResourceId.Wood, ResourceId.Papyrus, ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Granite,
  ResourceId.Chariots, ResourceId.Sandstone,
]);
/** Most of one resource, and most kinds of resources, a burial can demand. */
const PROVISION_MAXIMUM = 3200;
const PROVISION_KINDS = 5;
/** Popups of a refused provision. */
export const ProvisionPopup = Object.freeze({ TooManyKinds: 26, Unavailable: 28 });

/** Monument kinds, and the subkinds that the rules of the window name. */
const KIND_PYRAMID = 1;
const KIND_OTHER = 2;
const SPHINX = 1;
const OBELISK = 2;
const SUN_TEMPLE = 3;
const MAUSOLEUM = 4;
const FIRST_UNLIMITED = 5;
/** Subkinds (besides the pyramids) with a burial. */
const BURIAL_SUBKINDS = Object.freeze([MAUSOLEUM, 8, 10, 11, 12, 13]);
/** Era subkinds: the later monuments, the royal tombs and Abu Simbel. */
const ERA_SUBKINDS = Object.freeze({ 2: [10, 11, 12, 13], 3: [5, 6, 7], 4: [14] });

const { Limestone, PlainStone, Clay, Bricks, Wood, Sandstone, Granite, Marble, Copper, Paint, Lamps } = ResourceId;
/** Goods a run of monument definitions needs, by the first definition of the run. */
const DEFINITION_GOODS = Object.freeze([
  [0, []], [1, [PlainStone, Limestone, Wood]], [3, [Bricks, Limestone, Wood]], [8, [PlainStone, ResourceId.ResourceNone, Wood]],
  [13, [PlainStone, Limestone, Wood]], [18, [Bricks]], [21, [PlainStone, Wood]], [22, [Granite, Wood]], [24, [Sandstone, Wood]],
  [28, [Marble, Wood]], [29, [Marble, Copper, Wood]], [30, [Marble, Granite, Wood]], [31, [Sandstone, Limestone, Wood]],
  [33, [Paint, Lamps, Clay]], [37, [Wood, Sandstone]],
]);

/**
 * Switches a flag between 0 and 1.
 * @param {Object} fields object or list holding the flag, updated in place
 * @param {string|number} name flag name or index
 * @returns {void}
 */
export function toggleFlag(fields, name) {
  fields[name] = fields[name] === 0 ? 1 : 0;
}

/**
 * Switches the time limit or the survival goal; only one of them can be on (EditorOptionToggleFirst and Second).
 * @param {Object} metadata scenario fields, updated in place
 * @param {"survivalMode"|"deadlineMode"} name goal
 * @returns {void}
 */
export function toggleTimeGoal(metadata, name) {
  if (metadata[name] !== 0) {
    metadata[name] = 0;
    return;
  }
  metadata.survivalMode = 0;
  metadata.deadlineMode = 0;
  metadata[name] = 1;
}

/**
 * Whether the goods of a monument can be had.
 * @param {Object} scenario editor scenario
 * @param {number} definition monument definition id
 * @returns {boolean} true when it can be built
 */
export function monumentGoodsAvailable(scenario, definition) {
  const [, goods] = DEFINITION_GOODS.findLast(([first]) => first <= definition) ?? DEFINITION_GOODS[0];
  return goods.every((resource) => resource === ResourceId.ResourceNone || resourceAvailable(scenario, resource));
}

/**
 * Whether an era has a monument.
 * @param {number} era monument era
 * @param {{kind: number, subkind: number}} definition monument definition
 * @returns {boolean} true when it belongs to the era
 */
export function monumentInEra(era, { kind, subkind }) {
  if (era === 0) return false;
  if (kind === KIND_OTHER && [SPHINX, MAUSOLEUM, OBELISK, SUN_TEMPLE].includes(subkind)) return true;
  if (ERA_SUBKINDS[era]) return kind !== KIND_PYRAMID && ERA_SUBKINDS[era].includes(subkind);
  return era !== 1 || kind === KIND_PYRAMID;
}

/**
 * Whether another chosen monument excludes one (ChoiceBlocked).
 * @param {{kind: number, subkind: number}} definition monument to choose
 * @param {number} otherId monument in another slot
 * @returns {boolean} true when both cannot be chosen
 */
function choiceBlocked(definition, otherId) {
  const other = monumentDefinitionOf(otherId);
  if (other.kind !== definition.kind) return false;
  const oneKindOnly = other.kind === KIND_PYRAMID || (other.kind === KIND_OTHER && other.subkind < FIRST_UNLIMITED);
  if (oneKindOnly && other.subkind !== definition.subkind) return true;
  return other.kind === KIND_OTHER && (other.subkind === SPHINX || other.subkind === MAUSOLEUM);
}

/**
 * Monuments a slot can take (EditorSelectMonument): none first, then the buildable ones of the era that the other two
 * slots do not exclude.
 * @param {Object} scenario editor scenario
 * @param {number} slot slot 0 to 2
 * @returns {number[]} definition ids
 */
export function monumentChoices(scenario, slot) {
  const { goalDefinitionIds: chosen, monumentEra } = scenario.metadata;
  const others = [0, 1, 2].filter((other) => other !== slot).map((other) => chosen[other]);
  const items = [0];
  for (let id = 1; id < monumentDefinitionCount(); id += 1) {
    const definition = monumentDefinitionOf(id);
    if (!monumentGoodsAvailable(scenario, id) || !monumentInEra(monumentEra, definition)) continue;
    const unlimited = definition.kind === KIND_OTHER && definition.subkind >= FIRST_UNLIMITED;
    if (!unlimited && others.some((other) => choiceBlocked(definition, other))) continue;
    items.push(id);
  }
  return items;
}

/**
 * Whether the chosen monuments have a burial with provisions.
 * @param {Object} scenario editor scenario
 * @returns {boolean} true when the provisions can be set
 */
export function hasBurial(scenario) {
  return [...scenario.metadata.goalDefinitionIds].some((id) => {
    const { kind, subkind } = monumentDefinitionOf(id);
    return kind === KIND_PYRAMID || (kind === KIND_OTHER && BURIAL_SUBKINDS.includes(subkind));
  });
}

/**
 * Settles the monuments as every draw of the window does: monuments that cannot be built leave, the rest sort with the
 * highest first, the monument rating goal follows their score, and the provisions stay within their limits.
 * @param {Object} scenario editor scenario
 * @returns {{score: number, burial: boolean}} the monument rating and whether provisions can be set
 */
export function settleMonuments(scenario) {
  const { metadata } = scenario;
  const slots = metadata.goalDefinitionIds;
  const kept = [...slots].map((id) => (id !== 0 && monumentGoodsAvailable(scenario, id)
    && monumentInEra(metadata.monumentEra, monumentDefinitionOf(id)) ? id : 0));
  kept.sort((a, b) => b - a).forEach((id, slot) => { slots[slot] = id; });
  const score = Math.trunc(monumentGoalScore({ goalDefinitionIds: [...slots], scenarioMetadata: scenario.metadataSection }, true));
  metadata.ratingGoalEnabled[MONUMENT_RATING] = score !== 0 ? 1 : 0;
  metadata.ratingGoals[MONUMENT_RATING] = score;
  const burial = hasBurial(scenario);
  const amounts = metadata.monumentRequiredAmounts;
  if (!burial) {
    for (let resource = 0; resource < amounts.length; resource += 1) amounts[resource] = 0;
  } else {
    for (const resource of PROVISION_RESOURCES) {
      if (!resourceAvailable(scenario, resource)) amounts[resource] = 0;
      else if (amounts[resource] > PROVISION_MAXIMUM) amounts[resource] = PROVISION_MAXIMUM;
    }
  }
  return { score, burial };
}

/**
 * Popup that refuses the edit of a burial provision (EditorEditBurialProvision).
 * @param {Object} scenario editor scenario
 * @param {number} resource resource id
 * @returns {number} popup id, 0 when the amount can be typed
 */
export function provisionRefusal(scenario, resource) {
  if (!resourceAvailable(scenario, resource)) return ProvisionPopup.Unavailable;
  const kinds = [...scenario.metadata.monumentRequiredAmounts].filter((amount, other) => other !== resource && amount > 0).length;
  return kinds >= PROVISION_KINDS ? ProvisionPopup.TooManyKinds : 0;
}
