/**
 * Dynamic queue of walker ids (DynamicQueueHeader, game/core/DynamicQueueGrowth.c and game/core/RingQueue.c) and its saved snapshot
 * (SavedHistory, game/scenario/SavedHistory.c). The ten queues are the repair queues of the shipyards (queue id 1 to 10 in
 * building.repairQueueId, state.shipQueues[id]); the saved chunk holds ten snapshots of 820 bytes: count, capacity, head, tail, a flag
 * byte with three reserved bytes, then 200 ring words.
 *
 * The queue is an array of the waiting ids (push at the back, shift from the front) that also keeps the native ring, so the saved
 * snapshot has the native head, tail, capacity and stale ring words. Loading a snapshot restores the metadata only (HistoryImport):
 * the ring words stay what the program holds, zero in a ring it has just made.
 *
 * The ten queues are objects of the program, made when it starts (the first five with a ring of twenty words, the others
 * without one). A loaded game is imported into them, and a new game on a map only clears their flags, so a queue keeps its
 * ring, and on a new map also its head, tail and count, from the game before.
 */

/** Snapshots in the saved chunk. */
export const QUEUE_SNAPSHOT_COUNT = 10;
/** Bytes of one snapshot (SavedHistory). */
export const QUEUE_SNAPSHOT_BYTES = 820;
/** Ring words held by a snapshot. */
export const QUEUE_SNAPSHOT_WORDS = 200;
/** Words by which a full queue grows (DynamicQueuePush). */
const GROW_WORDS = 10;
/** Snapshot field positions (SavedHistory): count, capacity, head, tail words, the flag byte, then the ring words. */
const SNAPSHOT = Object.freeze({ count: 0, capacity: 4, head: 8, tail: 12, flag: 16, values: 20 });
/** Head index of an empty queue (HistoryReserve). */
const EMPTY_HEAD = 1;
/** Queues the program makes with a ring, and the words of that ring (the static constructors of the ten queues). */
const SIZED_QUEUES = 5;
const SIZED_QUEUE_WORDS = 20;

/** Waiting ids of one shipyard repair queue, with the native ring behind them. */
export class DynamicQueueList extends Array {
  /** Derived arrays (map, filter, slice) are plain arrays. */
  static get [Symbol.species]() { return Array; }

  /**
   * Creates an empty queue with the given ring capacity.
   * @param {number} [capacity] ring words (zero before the first push)
   */
  constructor(capacity = 0) {
    super(0);
    this.ring = new Int32Array(QUEUE_SNAPSHOT_WORDS);
    this.ringCapacity = capacity;
    this.ringHead = EMPTY_HEAD;
    this.ringTail = 0;
    this.ringFlag = 0;
  }

  /**
   * Wraps a ring index into the capacity (DynamicQueueWrapIndex); a queue without capacity leaves it.
   * @param {number} index ring index
   * @returns {number} the wrapped index
   */
  wrap(index) {
    if (this.ringCapacity === 0) return index;
    let value = index;
    while (value < 0) value += this.ringCapacity;
    while (value >= this.ringCapacity) value -= this.ringCapacity;
    return value;
  }

  /**
   * Adds an id at the back (DynamicQueuePush): a full queue grows by ten words first.
   * @param {number} value walker id
   * @returns {number} the new length
   */
  push(value) {
    if (this.length === this.ringCapacity) this.grow(this.ringCapacity + GROW_WORDS);
    this.ringTail = this.wrap(this.ringTail + 1);
    this.ring[this.ringTail] = value;
    return super.push(value);
  }

  /**
   * Takes the id at the front (DynamicQueuePop): the ring word stays where it was.
   * @returns {number|undefined} the id, undefined when the queue is empty
   */
  shift() {
    if (this.length === 0) return undefined;
    this.ringHead = this.wrap(this.ringHead + 1);
    return super.shift();
  }

  /**
   * Removes the first occurrence of an id (DynamicQueueRemoveValue): the later ring words move one place forward and
   * the tail steps back.
   * @param {number} value walker id
   * @returns {boolean} true when the id was in the queue
   */
  removeValue(value) {
    const at = this.indexOf(value);
    if (at < 0) return false;
    let index = this.wrap(this.ringHead + at);
    for (let scanned = at; scanned < this.length - 1; scanned += 1) {
      const next = this.wrap(index + 1);
      this.ring[index] = this.ring[next];
      index = this.wrap(index + 1);
    }
    this.ringTail = this.wrap(this.ringTail - 1);
    super.splice(at, 1);
    return true;
  }

  /**
   * Grows the ring (DynamicQueueGrow): the new ring starts zeroed and takes the old words, the head and the tail. The native copy reads
   * the words past the old ring from the heap behind it; those are zero here.
   * @param {number} capacity new ring words
   * @returns {void}
   */
  grow(capacity) {
    if (capacity <= this.ringCapacity) return;
    const old = this.ring.slice(0, this.ringCapacity);
    this.ring.fill(0);
    this.ring.set(old);
    this.ringCapacity = capacity;
  }

  /**
   * Makes room for a ring (HistoryReserve): a ring that is already as large stays as it is, with its words; a larger one
   * replaces it, zeroed and empty.
   * @param {number} capacity ring words asked for
   * @returns {void}
   */
  reserve(capacity) {
    if (capacity <= this.ringCapacity) return;
    this.ring.fill(0);
    this.ringCapacity = capacity;
    this.ringHead = EMPTY_HEAD;
    this.ringTail = 0;
    super.length = 0;
  }

  /**
   * Restores the queue from a snapshot (HistoryImport): the ring is replaced only when the snapshot's is larger, then the
   * count, flag, head and tail are taken over. The ring words of the snapshot are not read, so the waiting ids are the words
   * the ring holds: zero in a ring the program has just made. The original reads a ring it does not have at a null
   * address; such a word is zero here.
   * @param {DataView} view bytes of the snapshot chunk
   * @param {number} at start of this queue's snapshot
   * @returns {void}
   */
  restore(view, at) {
    this.reserve(view.getInt32(at + SNAPSHOT.capacity, true));
    this.ringFlag = view.getUint8(at + SNAPSHOT.flag);
    this.ringHead = view.getInt32(at + SNAPSHOT.head, true);
    this.ringTail = view.getInt32(at + SNAPSHOT.tail, true);
    super.length = 0;
    const count = view.getInt32(at + SNAPSHOT.count, true);
    for (let i = 0; i < count; i += 1) super.push(this.ring[this.wrap(this.ringHead + i)] ?? 0);
  }

  /**
   * Writes the snapshot (HistoryExport): the count, ring size (at most 200), head, tail, flag and the ring words of the ring size.
   * The original first wraps the live head, tail and also the count into the ring size, so a queue as long as its ring is
   * emptied by a save.
   * @param {DataView} view bytes of the snapshot chunk
   * @param {number} at start of this queue's snapshot
   * @returns {void}
   */
  snapshot(view, at) {
    const capacity = Math.min(this.ringCapacity, QUEUE_SNAPSHOT_WORDS);
    this.ringCapacity = capacity;
    this.ringHead = this.wrap(this.ringHead);
    this.ringTail = this.wrap(this.ringTail);
    super.length = this.wrap(this.length);
    view.setInt32(at + SNAPSHOT.count, this.length, true);
    view.setInt32(at + SNAPSHOT.capacity, capacity, true);
    view.setInt32(at + SNAPSHOT.head, this.ringHead, true);
    view.setInt32(at + SNAPSHOT.tail, this.ringTail, true);
    view.setUint8(at + SNAPSHOT.flag, this.ringFlag);
    for (let i = 0; i < QUEUE_SNAPSHOT_WORDS; i += 1) view.setInt32(at + SNAPSHOT.values + i * 4, i < capacity ? this.ring[i] : 0, true);
  }
}

/**
 * Makes the ten repair queues as the program has them when it starts (the static constructors: the first five get a ring,
 * the others none). Index 0 of the result is unused, slot i is queue id i plus one.
 * @returns {Array<DynamicQueueList|undefined>} the queues by repair queue id
 */
export function createProgramShipQueues() {
  const queues = [undefined];
  for (let index = 0; index < QUEUE_SNAPSHOT_COUNT; index += 1) {
    queues.push(new DynamicQueueList(index < SIZED_QUEUES ? SIZED_QUEUE_WORDS : 0));
  }
  return queues;
}

/**
 * Imports the saved queue snapshots into the queues of the program (SavedHistoriesTransfer on a load). A chunk that is
 * missing or too short leaves the queues it does not hold.
 * @param {Array<DynamicQueueList|undefined>} queues the queues by repair queue id
 * @param {{data: Uint8Array}|undefined} section the saved history chunk
 * @returns {Array<DynamicQueueList|undefined>} the same queues
 */
export function importShipQueues(queues, section) {
  const data = section?.data;
  if (!data) return queues;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  for (let index = 0; index < QUEUE_SNAPSHOT_COUNT; index += 1) {
    if (view.byteLength >= (index + 1) * QUEUE_SNAPSHOT_BYTES) queues[index + 1].restore(view, index * QUEUE_SNAPSHOT_BYTES);
  }
  return queues;
}

/**
 * Clears the flags of the repair queues for a new game on a map (NativeShipRecordsReset, a step of the new game setup): no
 * shipyard holds a queue, and the rings, heads, tails and counts stay what the program has.
 * @param {Array<DynamicQueueList|undefined>} queues the queues by repair queue id
 * @returns {void}
 */
export function resetShipQueueFlags(queues) {
  for (let index = 0; index < QUEUE_SNAPSHOT_COUNT; index += 1) queues[index + 1].ringFlag = 0;
}

/**
 * Decodes the saved queue snapshots into the repair queues of a program that has just started.
 * @param {{data: Uint8Array}|undefined} section the saved history chunk
 * @returns {Array<DynamicQueueList|undefined>} the queues by repair queue id
 */
export function loadShipQueues(section) {
  return importShipQueues(createProgramShipQueues(), section);
}

/**
 * Writes the repair queues over the snapshot chunk bytes (a queue the port never created keeps the loaded bytes).
 * @param {Uint8Array} bytes baseline chunk bytes (modified in place)
 * @param {Array<DynamicQueueList|Array<number>|undefined>} queues repair queues by id
 * @returns {Uint8Array} the same bytes
 */
export function encodeShipQueues(bytes, queues) {
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  for (let index = 0; index < QUEUE_SNAPSHOT_COUNT; index += 1) {
    const queue = queues[index + 1];
    if (queue instanceof DynamicQueueList) queue.snapshot(view, index * QUEUE_SNAPSHOT_BYTES);
  }
  return bytes;
}
