/**
 * Per-trader records of the trade caravans and trade ships (native TraderRecord table of game/commerce/TraderRecords.c).
 * Each caravan leader and trade ship owns one record in a ring of TRADER_RECORD_COUNT entries; the walker keeps the index
 * in traderRecordId. A record counts the goods the trader bought and sold, one count per resource, and the trade
 * information panel of the tile window reads them (BuildingInfoContentLive.c TraderInfo).
 *
 * Original owners: game/commerce/TraderRecords.c (TraderCreate, TraderRecordBoughtResource, TraderRecordSoldResource).
 * The table is kept in memory only: the save file has no trader section, so records start empty after a load.
 */

/** Records in the ring and resource slots per record (native TraderRecordCount and TraderResourceCount). */
export const TRADER_RECORD_COUNT = 100;
export const TRADER_RESOURCE_COUNT = 36;

/** Byte limit of a per-resource count (native uint8_t counters wrap at 256). */
const BYTE_MASK = 255;

/**
 * An empty trader record with zero counts for every resource.
 * @returns {{boughtCount: number, soldCount: number, boughtResources: number[], soldResources: number[]}} new record
 */
function emptyRecord() {
  return {
    boughtCount: 0,
    soldCount: 0,
    boughtResources: new Array(TRADER_RESOURCE_COUNT).fill(0),
    soldResources: new Array(TRADER_RESOURCE_COUNT).fill(0),
  };
}

/**
 * The record table of the state, created on first use.
 * @param {Object} state city state
 * @returns {{records: Array<object>, nextIndex: number}} the ring and the index of the next record to create
 */
function recordTable(state) {
  if (!state.traderTable) {
    state.traderTable = { records: Array.from({ length: TRADER_RECORD_COUNT }, emptyRecord), nextIndex: 0 };
  }
  return state.traderTable;
}

/**
 * Gives a new trader walker its record (native TraderCreate): the next ring entry is cleared, the walker keeps its
 * index, and the ring wraps after the last entry.
 * @param {Object} state city state
 * @param {{traderRecordId?: number}} walker caravan leader or trade ship
 * @returns {void}
 */
export function createTraderRecord(state, walker) {
  const table = recordTable(state);
  const index = table.nextIndex;
  walker.traderRecordId = index;
  table.records[index] = emptyRecord();
  table.nextIndex = index + 1 > TRADER_RECORD_COUNT - 1 ? 0 : index + 1;
}

/**
 * The trader record of a walker.
 * @param {Object} state city state
 * @param {{traderRecordId?: number}} walker trader walker
 * @returns {{boughtCount: number, soldCount: number, boughtResources: number[], soldResources: number[]} | null} the record, or null when the walker has none
 */
export function traderRecordOf(state, walker) {
  if (!state.traderTable) return null;
  return state.traderTable.records[walker.traderRecordId ?? 0] ?? null;
}

/**
 * Counts one good bought or sold by a trader in its record (native TraderRecordBoughtResource and
 * TraderRecordSoldResource). Resources outside 1 to 35 are not counted.
 * @param {Object} state city state
 * @param {{traderRecordId?: number}} walker trader walker
 * @param {number} resource resource id
 * @param {boolean} bought true for a good the trader bought, false for a good it sold
 * @returns {void}
 */
export function countTraderTrade(state, walker, resource, bought) {
  const record = traderRecordOf(state, walker);
  if (!record || resource <= 0 || resource >= TRADER_RESOURCE_COUNT) return;
  if (bought) {
    record.boughtCount += 1;
    record.boughtResources[resource] = (record.boughtResources[resource] + 1) & BYTE_MASK;
  } else {
    record.soldCount += 1;
    record.soldResources[resource] = (record.soldResources[resource] + 1) & BYTE_MASK;
  }
}
