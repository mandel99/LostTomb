/**
 * Upgrades of an older scenario map after its chunks are read (native ScenarioStateRead). Each step runs when the
 * map's file version is older than the version that introduced the current layout.
 */
import { EVENT_COUNT_BYTES, EVENT_RECORD_SIZE } from "../assets/saveFile.js";
import { eventUsesResource } from "./eventFollowup.js";
import { renumberEmpireCities, resetAllowedBuildings, resetEventReasons, resetWalkerRequests, setFloodDefaults } from "./oldSaveUpgrade.js";

/** File versions before which each upgrade runs (the native version checks). */
const Version = Object.freeze({
  AllowedBuildings: 117,
  EmpireObjectStates: 118,
  FloodSettings: 125,
  WalkerFields: 127,
  EventReasons: 144,
  PredatorVariant: 151,
  EventResources: 152,
  EmpireObjectFlags: 153,
  AllowedBuildingsTail: 155,
  Countdowns: 157,
  MummyLimit: 158,
});

/** Fields of the scenario metadata the upgrades write (ScenarioMetadata). */
const Scenario = Object.freeze({
  predatorVariant: 700,
  monumentEra: 996,
  openPlay: 997,
  allowedBuildingsTail: 1122,
  allowedBuildingsTailBytes: 110,
});

/** The empire object record before 36 resources (LegacyEmpireObjectRecord) inside the current one (EmpireObjectRecord). */
const EmpireObject = Object.freeze({
  size: 98,
  count: 200,
  tradeHighResources: 64,
  tradeMediumResources: 68,
  tradeLowResources: 72,
  tradeAmounts: 62,
  maskedResources: 32,
  resourceCount: 36,
  /** Trade level of the resources an old map cannot name (Henna to the last resource). */
  newResourceLevel: 2,
});

/** Fields of one scenario event the resource upgrade rewrites (ScenarioEvent item value). */
const EventItem = Object.freeze({ type: 2, value: 4, fixed: 6, min: 8, max: 10 });

/** First resource id an old file shifts up, and the shift (five resources were inserted). */
const OLD_RESOURCE_LAST = 30;
const INSERTED_RESOURCES = 5;

/** Prices of the five resources the older files lack, as [buy, sell] (native defaultResourcePrices). */
const DEFAULT_RESOURCE_PRICES = Object.freeze([[110, 85], [40, 30], [155, 116], [250, 190], [72, 54]]);
/** Price record where those five resources start (the native resourcePrices binding). */
const FIRST_NEW_PRICE = 31;
/** Mummy limit set for older files. */
const OLD_FILE_MUMMY_LIMIT = 10;

/**
 * Returns a DataView over one chunk.
 * @param {Object<string, Uint8Array>} chunks chunk bytes by name
 * @param {string} name chunk name
 * @returns {DataView} the view
 */
function viewOf(chunks, name) {
  const bytes = chunks[name];
  return new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
}

/**
 * Turns the three resource bitmasks of each old empire object into one trade level per resource
 * (native GameFileUpgradeEmpireObjectFlags).
 * @param {DataView} view empireObjects chunk
 * @returns {void}
 */
export function upgradeEmpireObjectFlags(view) {
  for (let index = 0; index < EmpireObject.count; index += 1) {
    const at = index * EmpireObject.size;
    const high = view.getUint32(at + EmpireObject.tradeHighResources, true);
    const medium = view.getUint32(at + EmpireObject.tradeMediumResources, true);
    const low = view.getUint32(at + EmpireObject.tradeLowResources, true);
    for (let bit = 0; bit < EmpireObject.maskedResources; bit += 1) {
      const mask = (1 << bit) >>> 0;
      const level = (high & mask) !== 0 ? 3 : (medium & mask) !== 0 ? 2 : (low & mask) !== 0 ? 1 : 0;
      view.setUint8(at + EmpireObject.tradeAmounts + bit, level);
    }
    for (let resource = EmpireObject.maskedResources; resource < EmpireObject.resourceCount; resource += 1) {
      view.setUint8(at + EmpireObject.tradeAmounts + resource, EmpireObject.newResourceLevel);
    }
  }
}

/**
 * Moves an old resource id past the five inserted resources (native ExpandedResource).
 * @param {number} value stored resource value
 * @returns {number} the current resource value, as a signed 16-bit number
 */
function expandedResource(value) {
  return value > OLD_RESOURCE_LAST ? ((value + INSERTED_RESOURCES) << 16) >> 16 : value;
}

/**
 * Renumbers the resources of the scenario events and resets the prices of the inserted resources
 * (native SavedEventsUpgradeResources).
 * @param {DataView} events events chunk (count, then records)
 * @param {DataView} prices resourcePrices chunk
 * @returns {void}
 */
export function upgradeEventResources(events, prices) {
  const count = events.getInt16(0, true);
  for (let i = 0; i < count; i += 1) {
    const at = EVENT_COUNT_BYTES + i * EVENT_RECORD_SIZE;
    if (!eventUsesResource({ type: events.getUint8(at + EventItem.type) })) continue;
    events.setInt16(at + EventItem.value, expandedResource(events.getInt16(at + EventItem.value, true)), true);
    let fixed = expandedResource(events.getInt16(at + EventItem.fixed, true));
    let minimum = expandedResource(events.getInt16(at + EventItem.min, true));
    let maximum = expandedResource(events.getInt16(at + EventItem.max, true));
    let last = maximum;
    // The native branch order: a missing fixed value takes the minimum, else the maximum; a missing minimum takes the maximum.
    if (fixed < 0 && minimum >= 0) {
      fixed = minimum;
      minimum = -1;
      last = maximum;
      if (maximum >= 0) { last = -1; minimum = maximum; }
    } else {
      if (fixed < 0 && maximum >= 0) { last = -1; fixed = maximum; }
      maximum = last;
      if (minimum < 0) {
        last = maximum;
        if (maximum >= 0) { last = -1; minimum = maximum; }
      }
    }
    events.setInt16(at + EventItem.fixed, fixed, true);
    events.setInt16(at + EventItem.min, minimum, true);
    events.setInt16(at + EventItem.max, last, true);
  }
  DEFAULT_RESOURCE_PRICES.forEach(([buy, sell], i) => {
    const at = (FIRST_NEW_PRICE + i) * 8;
    prices.setInt32(at, buy, true);
    prices.setInt32(at + 4, sell, true);
  });
}

/**
 * Applies the upgrades of an older map to the chunks read from it (the tail of native ScenarioStateRead).
 * The native zoo, square and workshop steps have nothing to change here: they rewrite building and player records, which a
 * map does not carry and the new game has just cleared.
 * @param {Object<string, Uint8Array>} chunks chunk bytes by name, after the map's own chunks were copied in
 * @param {number} version the map's file version
 * @returns {void}
 */
export function upgradeMapChunks(chunks, version) {
  const scenario = viewOf(chunks, "scenario");
  if (version < Version.AllowedBuildings) resetAllowedBuildings(scenario);
  if (version < Version.PredatorVariant) scenario.setInt16(Scenario.predatorVariant, 0, true);
  if (version < Version.EmpireObjectStates) renumberEmpireCities(viewOf(chunks, "empireObjects"));
  if (version < Version.FloodSettings) setFloodDefaults(viewOf(chunks, "floodplain"));
  if (version < Version.WalkerFields) resetWalkerRequests(viewOf(chunks, "walkers"));
  if (version < Version.EventReasons) resetEventReasons(viewOf(chunks, "events"));
  if (version < Version.EventResources) upgradeEventResources(viewOf(chunks, "events"), viewOf(chunks, "resourcePrices"));
  if (version < Version.EmpireObjectFlags) upgradeEmpireObjectFlags(viewOf(chunks, "empireObjects"));
  if (version < Version.AllowedBuildingsTail) {
    chunks.scenario.fill(0, Scenario.allowedBuildingsTail, Scenario.allowedBuildingsTail + Scenario.allowedBuildingsTailBytes);
  }
  if (version < Version.Countdowns) {
    for (const name of ["sweepCountdown", "frogsCountdown", "pyramidSpeedupCountdown"]) viewOf(chunks, name).setInt32(0, 0, true);
    scenario.setUint8(Scenario.monumentEra, 1);
  }
  if (version < Version.MummyLimit) {
    viewOf(chunks, "sweepTotal").setInt32(0, 0, true);
    scenario.setUint8(Scenario.openPlay, 0);
    viewOf(chunks, "mummyLimit").setInt32(0, OLD_FILE_MUMMY_LIMIT, true);
    viewOf(chunks, "hailstormCountdown").setInt32(0, 0, true);
  }
}
