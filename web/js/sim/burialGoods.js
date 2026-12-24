/**
 * Burial provisions of a monument (the burial goods dialog of the monuments overseer): which provision kinds a monument
 * needs, opening the dialog on one of them, choosing an amount of loads and sending them from the storage yards.
 * Original owners: game/monuments/BurialGoods.c (MonumentsOverseerBurialGoodsResourceAt, Open, Back, SelectAll,
 * Increase, Decrease, ConsumeGoods), game/monuments/ProvisionKinds.c (MonumentCountProvisionKinds) and
 * game/platform/WindowsAdvisors.c (the Burial* callbacks that bind the dialog to the city).
 *
 * The required and delivered amounts are the scenario metadata tables (state.scenarioMetadata, 36 int32 each), so the saved
 * file keeps the delivered amounts. The dialog state is on the city record: burialGoodsResource, burialGoodsDelivered,
 * burialGoodsAmount. The functions return what the window layer needs (whether the dialog opened, the popup to show).
 *
 * The dialog window is ui/advisors/burialDialog.js and the rows that open it are on the monuments page
 * (ui/advisors/pages/monumentsPage.js).
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { METADATA_DELIVERED, METADATA_REQUIRED, metadataValue } from "./exportKeep.js";
import { withdrawFromYards } from "./storage.js";
import { tombGoodsComplete } from "./royalTombWorkers.js";
import { royalTombPercent } from "./monumentCompletion.js";
import { royalTombUpdateMap } from "./royalTombImages.js";

/** Number of provision kinds of the metadata tables (BurialGoodsKindCount). */
export const BURIAL_GOODS_KIND_COUNT = 36;
/** Units of one stored load (the storage counts goods, a load is a hundred of them). */
const UNITS_PER_LOAD = 100;
/** Popup of an opener that finds nothing to send (BurialGoodsPopupNotEnough) and one that finds everything delivered (BurialGoodsPopupAllDelivered). */
export const BurialPopup = Object.freeze({ notEnough: 30, allDelivered: 32 });
/** Goods that are counted one by one: one stored unit is enough to open the dialog (the other goods need a full load). */
const SINGLE_UNIT_GOODS = new Set([
  ResourceId.Weapons, ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Granite, ResourceId.Chariots,
  ResourceId.Sandstone, ResourceId.Marble, ResourceId.Deben,
]);
/** Royal tomb building types and their size index for the progress percent (small, medium, large, grand). */
const TOMB_SIZE_INDEX = new Map([
  [BuildingType.SmallRoyalTomb, 0], [BuildingType.MediumRoyalTomb, 1], [BuildingType.LargeRoyalTomb, 2], [BuildingType.GrandRoyalTomb, 3],
]);
/** Percent at which a tomb is finished. */
const FULL_PERCENT = 100;
/** Monument stage of a finished royal tomb. */
const TOMB_FINISHED_STAGE = 1;

/**
 * Amount of provisions a monument needs of a resource.
 * @param {Object} state city state with scenarioMetadata
 * @param {number} resource resource id
 * @returns {number} the required amount, 0 without the metadata
 */
export function burialRequired(state, resource) {
  return metadataValue(state.scenarioMetadata, METADATA_REQUIRED, resource, true);
}

/**
 * Amount of provisions already delivered of a resource.
 * @param {Object} state city state with scenarioMetadata
 * @param {number} resource resource id
 * @returns {number} the delivered amount, 0 without the metadata
 */
export function burialDelivered(state, resource) {
  return metadataValue(state.scenarioMetadata, METADATA_DELIVERED, resource, true);
}

/**
 * Sets the delivered amount of a resource in the scenario metadata.
 * @param {Object} state city state with scenarioMetadata
 * @param {number} resource resource id
 * @param {number} value the new delivered amount
 * @returns {void}
 */
export function setBurialDelivered(state, resource, value) {
  const section = state.scenarioMetadata;
  if (!section) return;
  const { data } = section;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  view.setInt32(METADATA_DELIVERED + resource * 4, value | 0, true);
}

/**
 * Counts the provision kinds with a positive amount (MonumentCountProvisionKinds).
 * @param {Object} state city state with scenarioMetadata
 * @param {number} excludedResource resource that is not counted
 * @returns {number} the number of kinds
 */
export function countProvisionKinds(state, excludedResource) {
  let count = 0;
  for (let resource = 0; resource < BURIAL_GOODS_KIND_COUNT; resource += 1) {
    if (resource !== excludedResource && burialRequired(state, resource) > 0) count += 1;
  }
  return count;
}

/**
 * Resource of the n-th required provision (MonumentsOverseerBurialGoodsResourceAt).
 * @param {Object} state city state with scenarioMetadata
 * @param {number} n 1-based position among the required provisions
 * @returns {number} the resource id, 0 when there is none
 */
export function burialResourceAt(state, n) {
  if (countProvisionKinds(state, 0) === 0) return 0;
  let count = 0;
  for (let resource = ResourceId.Grain; resource < BURIAL_GOODS_KIND_COUNT; resource += 1) {
    if (burialRequired(state, resource) > 0) count += 1;
    if (count === n) return resource;
  }
  return 0;
}

/**
 * Whole loads of a resource in the storage yards.
 * @param {Object} state city state with city.resourcesStored
 * @param {number} resource resource id
 * @returns {number} the stored amount divided by the load size
 */
function storedLoads(state, resource) {
  return Math.trunc((state.city.resourcesStored?.[resource] ?? 0) / UNITS_PER_LOAD);
}

/**
 * Amount the dialog shows for a chosen number of loads (MonumentsOverseerBurialGoodsDrawForeground): goods counted one by
 * one show the number itself, the other goods a hundred per load.
 * @param {number} resource resource id
 * @param {number} loads chosen amount
 * @returns {number} the displayed amount
 */
export function burialDisplayAmount(resource, loads) {
  return SINGLE_UNIT_GOODS.has(resource) ? loads : Math.imul(loads, UNITS_PER_LOAD);
}

/**
 * Opens the dialog on the provision of a button (MonumentsOverseerBurialGoodsOpen). Nothing opens for a button without a
 * provision; a fully delivered provision or a missing stock shows a popup instead.
 * @param {Object} state city state with scenarioMetadata and city
 * @param {number} buttonIndex 0-based index of the provision row
 * @returns {{opened: boolean, popup: number|null, popupMode: number|null}} whether the dialog opens, else the popup
 */
export function openBurialGoods(state, buttonIndex) {
  const resource = burialResourceAt(state, buttonIndex + 1);
  if (resource === ResourceId.ResourceNone) return { opened: false, popup: null, popupMode: null };
  const delivered = burialDelivered(state, resource);
  const unit = SINGLE_UNIT_GOODS.has(resource) ? 1 : UNITS_PER_LOAD;
  if (burialRequired(state, resource) - delivered <= 0) return { opened: false, popup: BurialPopup.allDelivered, popupMode: 0 };
  if ((state.city.resourcesStored?.[resource] ?? 0) < unit) return { opened: false, popup: BurialPopup.notEnough, popupMode: 1 };
  state.city.burialGoodsResource = resource;
  state.city.burialGoodsDelivered = delivered;
  state.city.burialGoodsAmount = 0;
  return { opened: true, popup: null, popupMode: null };
}

/**
 * Leaves the dialog without sending: the delivered amount returns to the value at opening (MonumentsOverseerBurialGoodsBack).
 * @param {Object} state city state
 * @returns {void}
 */
export function backBurialGoods(state) {
  setBurialDelivered(state, state.city.burialGoodsResource, state.city.burialGoodsDelivered);
}

/**
 * Chooses the largest amount that can be sent (MonumentsOverseerBurialGoodsSelectAll): the missing amount or the stored
 * loads, whichever is smaller.
 * @param {Object} state city state
 * @returns {void}
 */
export function selectAllBurialGoods(state) {
  const resource = state.city.burialGoodsResource;
  const remaining = burialRequired(state, resource) - burialDelivered(state, resource);
  const loads = storedLoads(state, resource);
  state.city.burialGoodsAmount = remaining < loads ? remaining : loads;
}

/**
 * Raises the chosen amount by one load, up to the stored loads and the missing amount (MonumentsOverseerBurialGoodsIncrease).
 * @param {Object} state city state
 * @returns {void}
 */
export function increaseBurialGoods(state) {
  const resource = state.city.burialGoodsResource;
  const amount = state.city.burialGoodsAmount + 1;
  const remaining = burialRequired(state, resource) - burialDelivered(state, resource);
  const loads = storedLoads(state, resource);
  const limit = loads < remaining ? loads : remaining;
  state.city.burialGoodsAmount = amount < limit ? amount : limit;
}

/**
 * Lowers the chosen amount by one load while the left mouse button is pressed (MonumentsOverseerBurialGoodsDecrease).
 * @param {Object} state city state
 * @param {boolean} leftPressed whether the left mouse button is down
 * @returns {void}
 */
export function decreaseBurialGoods(state, leftPressed) {
  if (leftPressed && state.city.burialGoodsAmount > 0) state.city.burialGoodsAmount -= 1;
}

/**
 * Sends the chosen amount (MonumentsOverseerBurialGoodsConsumeGoods): the delivered amount grows by the chosen loads, the
 * goods leave the storage yards, and once every provision is delivered the finished royal tombs are marked complete and
 * their map images redrawn.
 * @param {Object} state city state with buildings, highestBuildingId, scenarioMetadata and storage yards
 * @param {{tombUpdateMap?: (id: number) => void, mapRefresh?: () => void}} [hooks] map image hooks (default: the tomb map update and the surface refresh of the state)
 * @returns {void}
 */
export function consumeBurialGoods(state, hooks = {}) {
  const resource = state.city.burialGoodsResource;
  const amount = state.city.burialGoodsAmount;
  setBurialDelivered(state, resource, burialDelivered(state, resource) + amount);
  withdrawFromYards(state, resource, amount * UNITS_PER_LOAD);
  if (!tombGoodsComplete(state)) return;
  const update = hooks.tombUpdateMap ?? ((id) => royalTombUpdateMap(state, id));
  const last = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= last; id += 1) {
    const building = state.buildings[id];
    const size = building ? TOMB_SIZE_INDEX.get(building.buildingType) : undefined;
    if (size === undefined) continue;
    if ((building.subtype ?? 0) !== 0) {
      update(id);
    } else if (royalTombPercent(state.buildings, id, size) === FULL_PERCENT) {
      building.monumentStage = TOMB_FINISHED_STAGE;
      update(id);
    }
  }
  if (hooks.mapRefresh) hooks.mapRefresh();
  else state.surfaceRefresh?.(state);
}
