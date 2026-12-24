/**
 * Per-trader records of the trade caravans and trade ships (native TraderRecord table of game/commerce/TraderRecords.c).
 * Each caravan leader and trade ship owns one record in a ring of TRADER_RECORD_COUNT entries; the walker keeps the index
 * in traderRecordId. A record counts the goods the trader bought and sold, one count per resource, and the trade
 * information panel of the tile window reads them (BuildingInfoContentLive.c TraderInfo).
 *
 * Original owners: game/commerce/TraderRecords.c (TraderCreate, TraderRecordBoughtResource, TraderRecordSoldResource).
 * The native saved game stores the ring as the trade boats chunk (100 TraderRecord entries) and the next index as the
 * next trade boat chunk; loadTraderTable reads both and the save writer stores them again (saveGameWriter.js).
 */

/** Records in the ring and resource slots per record (native TraderRecordCount and TraderResourceCount). */
export const TRADER_RECORD_COUNT = 100;
export const TRADER_RESOURCE_COUNT = 36;

/** Byte size of one saved TraderRecord (native sizeof(TraderRecord)). */
export const TRADER_RECORD_SIZE = 88;

/** Saved TraderRecord fields: counts, per-resource byte counters and values, little-endian (native struct layout). */
export const TraderRecordField = Object.freeze({
  boughtCount: { offset: 0, type: "i32" },
  soldCount: { offset: 4, type: "i32" },
  boughtResources: { offset: 8, type: "u8", count: TRADER_RESOURCE_COUNT },
  soldResources: { offset: 44, type: "u8", count: TRADER_RESOURCE_COUNT },
  boughtValue: { offset: 80, type: "i32" },
  soldValue: { offset: 84, type: "i32" },
});

/** Byte limit of a per-resource count (native uint8_t counters wrap at 256). */
const BYTE_MASK = 255;

/** Price cells per resource of the trade price table (state.trade.prices: the buy price, then the sell price). */
const PRICE_CELLS = 2;
const SELL_PRICE_CELL = 1;

/**
 * An empty trader record with zero counts for every resource.
 * @returns {{boughtCount: number, soldCount: number, boughtValue: number, soldValue: number, boughtResources: number[], soldResources: number[]}} new record
 */
function emptyRecord() {
  return {
    boughtCount: 0,
    soldCount: 0,
    boughtValue: 0,
    soldValue: 0,
    boughtResources: new Array(TRADER_RESOURCE_COUNT).fill(0),
    soldResources: new Array(TRADER_RESOURCE_COUNT).fill(0),
  };
}

/**
 * Reads one saved TraderRecord at a byte offset of the trade boats chunk, by the TraderRecordField table.
 * @param {DataView} view trade boats chunk
 * @param {number} at record start in bytes
 * @returns {object} the record with the same fields as emptyRecord
 */
function readTraderRecord(view, at) {
  const record = {};
  for (const [name, spec] of Object.entries(TraderRecordField)) {
    const start = at + spec.offset;
    if (spec.count) record[name] = Array.from({ length: spec.count }, (_, i) => view.getUint8(start + i));
    else record[name] = spec.type === "i32" ? view.getInt32(start, true) : view.getUint8(start);
  }
  return record;
}

/**
 * Builds the trader record ring from a saved game (native ChunkTradeBoats and ChunkNextTradeBoat). A missing chunk
 * leaves its records empty; the next index outside the ring starts again at the first entry.
 * @param {Object<string, {data: Uint8Array}>} sections named sections of a parsed saved game
 * @returns {{records: Array<object>, nextIndex: number}} the ring and the index of the next record to create
 */
export function loadTraderTable(sections) {
  const table = { records: Array.from({ length: TRADER_RECORD_COUNT }, emptyRecord), nextIndex: 0 };
  const boats = sections.tradeBoats?.data;
  if (boats) {
    const view = new DataView(boats.buffer, boats.byteOffset, boats.byteLength);
    const count = Math.min(TRADER_RECORD_COUNT, Math.floor(view.byteLength / TRADER_RECORD_SIZE));
    for (let i = 0; i < count; i += 1) table.records[i] = readTraderRecord(view, i * TRADER_RECORD_SIZE);
  }
  const next = sections.nextTradeBoat?.data;
  if (next && next.byteLength >= 4) {
    const value = new DataView(next.buffer, next.byteOffset, next.byteLength).getUint32(0, true);
    table.nextIndex = value < TRADER_RECORD_COUNT ? value : 0;
  }
  return table;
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
 * TraderRecordSoldResource): the count, the counter of the resource and the value, which grows by the buy price of a
 * good the trader bought and by the sell price of a good it sold. The native tests no resource id, so resource 0 is
 * counted too (a native trader that got nothing from its yard); ids past the record's slots do not occur and are left
 * out here.
 * @param {Object} state city state with the optional trade price table (trade.prices)
 * @param {{traderRecordId?: number}} walker trader walker
 * @param {number} resource resource id
 * @param {boolean} bought true for a good the trader bought, false for a good it sold
 * @returns {void}
 */
export function countTraderTrade(state, walker, resource, bought) {
  const record = traderRecordOf(state, walker);
  if (!record || !(resource >= 0 && resource < TRADER_RESOURCE_COUNT)) return;
  const prices = state.trade?.prices;
  if (bought) {
    record.boughtCount += 1;
    record.boughtResources[resource] = (record.boughtResources[resource] + 1) & BYTE_MASK;
    record.boughtValue = ((record.boughtValue ?? 0) + (prices?.[resource * PRICE_CELLS] ?? 0)) | 0;
  } else {
    record.soldCount += 1;
    record.soldResources[resource] = (record.soldResources[resource] + 1) & BYTE_MASK;
    record.soldValue = ((record.soldValue ?? 0) + (prices?.[resource * PRICE_CELLS + SELL_PRICE_CELL] ?? 0)) | 0;
  }
}
