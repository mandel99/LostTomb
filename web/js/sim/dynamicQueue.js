/**
 * Dynamic queue of walker ids (DynamicQueueHeader, game/core/DynamicQueueGrowth.c and game/core/RingQueue.c) and its saved snapshot
 * (SavedHistory, game/scenario/SavedHistory.c). The ten queues are the repair queues of the shipyards (queue id 1 to 10 in
 * building.repairQueueId, state.shipQueues[id]); the saved chunk holds ten snapshots of 820 bytes: count, capacity, head, tail, a flag
 * byte with three reserved bytes, then 200 ring words.
 *
 * The queue is an array of the waiting ids (push at the back, shift from the front) that also keeps the native ring, so the saved
 * snapshot has the native head, tail, capacity and stale ring words. Loading a snapshot restores the metadata only (HistoryImport),
 * the ring words are zero, as in the native loader.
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
   * Restores the queue from a snapshot (HistoryImport): the ring size, head, tail, flag and the count of waiting ids; the ring words
   * are not restored, so the waiting ids read as zero.
   * @param {DataView} view bytes of the snapshot chunk
   * @param {number} at start of this queue's snapshot
   * @returns {void}
   */
  restore(view, at) {
    this.ringCapacity = view.getInt32(at + SNAPSHOT.capacity, true);
    this.ring.fill(0);
    this.ringHead = view.getInt32(at + SNAPSHOT.head, true);
    this.ringTail = view.getInt32(at + SNAPSHOT.tail, true);
    this.ringFlag = view.getUint8(at + SNAPSHOT.flag);
    super.length = 0;
    const count = view.getInt32(at + SNAPSHOT.count, true);
    for (let i = 0; i < count; i += 1) super.push(0);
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
 * Decodes the saved queue snapshots into the repair queues (slot i is queue id i plus one; index 0 of the result is unused).
 * @param {{data: Uint8Array}|undefined} section the saved history chunk
 * @returns {Array<DynamicQueueList|undefined>} the queues by repair queue id
 */
export function loadShipQueues(section) {
  const queues = [undefined];
  const data = section?.data;
  const view = data ? new DataView(data.buffer, data.byteOffset, data.byteLength) : null;
  for (let index = 0; index < QUEUE_SNAPSHOT_COUNT; index += 1) {
    const queue = new DynamicQueueList();
    if (view && view.byteLength >= (index + 1) * QUEUE_SNAPSHOT_BYTES) queue.restore(view, index * QUEUE_SNAPSHOT_BYTES);
    queues.push(queue);
  }
  return queues;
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
