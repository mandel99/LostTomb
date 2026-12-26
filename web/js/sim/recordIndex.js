/**
 * Building and walker ids by type for the searches of a simulation tick (not in the original, which scans its whole
 * record tables): a search visits only the records of the types it looks for, in the same record order.
 * The index lives for one tick and is dropped as soon as a record is created or changes its type, so it never misses a
 * record. The searches still test every record themselves (state, type, network): the index may name a record that no
 * longer fits. Outside a tick (placing, undo, loading) the lists are made from the tables on every call.
 */

/** Type ids an index tells apart; the building and walker types all lie below. */
const TYPE_COUNT = 256;

/**
 * Group of record types a search looks for.
 * @typedef {Object} TypeGroup
 * @property {(type: number) => boolean} accepts whether the group has a type
 * @property {?number[]} types the types of the group, listed on its first use
 */

/**
 * Makes the group of the types a test accepts. The test runs on the first search, not here.
 * @param {(type: number) => boolean} accepts whether the group has a type; the answer must never change
 * @returns {TypeGroup} the group
 */
export function typeGroup(accepts) {
  return { accepts, types: null };
}

/**
 * The types of a group.
 * @param {TypeGroup} group the group
 * @returns {number[]} its types in ascending order
 */
function typesOf(group) {
  if (!group.types) {
    group.types = [];
    for (let type = 0; type < TYPE_COUNT; type += 1) if (group.accepts(type)) group.types.push(type);
  }
  return group.types;
}

/** Ids of one record table by type: a chain of ids for every type, and the lists of the groups asked for. */
class TableIndex {
  /** @param {string} typeField name of the type field of the records */
  constructor(typeField) {
    this.typeField = typeField;
    this.records = null;
    this.chained = false;
    this.first = new Int32Array(TYPE_COUNT);
    this.next = new Int32Array(0);
    this.lists = new Map();
  }

  /**
   * Starts the index of a table for one tick.
   * @param {?Array<Object>} records the record table
   * @returns {void}
   */
  open(records) {
    this.records = records ?? null;
    this.drop();
  }

  /**
   * Forgets the ids; the next search reads the table again. A list already handed out stays as it is.
   * @returns {void}
   */
  drop() {
    if (this.lists.size > 0) this.lists.clear();
    this.chained = false;
  }

  /**
   * Chains the ids of the table by type, from the last record back, so that every chain ascends.
   * @returns {void}
   */
  chain() {
    const { records, first, typeField } = this;
    if (this.next.length < records.length) this.next = new Int32Array(records.length);
    const { next } = this;
    first.fill(0);
    for (let id = records.length - 1; id > 0; id -= 1) {
      const type = records[id]?.[typeField];
      if (!(type >= 0 && type < TYPE_COUNT)) continue;
      next[id] = first[type];
      first[type] = id;
    }
    this.chained = true;
  }

  /**
   * Ids of the records whose type is in a group.
   * @param {?Array<Object>} records the record table of the search
   * @param {TypeGroup} group the wanted types
   * @returns {number[]} the ids in ascending order, without record zero; not to be changed
   */
  ids(records, group) {
    if (!records) return [];
    if (records !== this.records) return scanTable(records, this.typeField, group);
    let list = this.lists.get(group);
    if (list) return list;
    if (!this.chained) this.chain();
    list = [];
    let filled = 0;
    for (const type of typesOf(group)) {
      if (this.first[type] !== 0) filled += 1;
      for (let id = this.first[type]; id !== 0; id = this.next[id]) list.push(id);
    }
    if (filled > 1) list.sort((a, b) => a - b);
    this.lists.set(group, list);
    return list;
  }
}

/**
 * Lists the ids of a group straight from a record table.
 * @param {Array<Object>} records the record table
 * @param {string} typeField name of the type field of the records
 * @param {TypeGroup} group the wanted types
 * @returns {number[]} the ids in ascending order, without record zero
 */
function scanTable(records, typeField, group) {
  const types = typesOf(group);
  const list = [];
  for (let id = 1; id < records.length; id += 1) {
    if (records[id] && types.includes(records[id][typeField])) list.push(id);
  }
  return list;
}

const buildingIndex = new TableIndex("buildingType");
const walkerIndex = new TableIndex("type");

/**
 * Runs a simulation tick with the index of its city.
 * @param {Object} state city state with buildings and walkers
 * @param {(state: Object) => void} tick the tick
 * @returns {void}
 */
export function withRecordIndex(state, tick) {
  buildingIndex.open(state.buildings);
  walkerIndex.open(state.walkers);
  try {
    tick(state);
  } finally {
    buildingIndex.open(null);
    walkerIndex.open(null);
  }
}

/**
 * Tells the index that a building was created or changed its type. Every writer of a building type calls it.
 * @returns {void}
 */
export function buildingTypesChanged() {
  buildingIndex.drop();
}

/**
 * Tells the index that a walker was created or changed its type. Every writer of a walker type calls it.
 * @returns {void}
 */
export function walkerTypesChanged() {
  walkerIndex.drop();
}

/**
 * Ids of the buildings whose type is in a group; the caller tests the state of the records.
 * @param {Object} state city state
 * @param {TypeGroup} group the wanted building types
 * @returns {number[]} the ids in ascending order; not to be changed
 */
export function buildingIdsOf(state, group) {
  return buildingIndex.ids(state.buildings, group);
}

/**
 * Ids of the walkers whose type is in a group; the caller tests the state of the records.
 * @param {Object} state city state
 * @param {TypeGroup} group the wanted walker types
 * @returns {number[]} the ids in ascending order; not to be changed
 */
export function walkerIdsOf(state, group) {
  return walkerIndex.ids(state.walkers, group);
}
