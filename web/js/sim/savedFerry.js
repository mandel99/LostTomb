/**
 * Saved ferry tables: the 50 passenger queues (native FerryQueueRecord: a RingQueue and the landing building id) and the
 * 50 boat paths (native GroupChildrenRecord). Original owners: game/core/RingQueue.h and RingQueue.c (ring order, size),
 * game/building/FerryQueues.c. The port keeps the queue as a passenger list, so a save is read by walking the ring from head
 * to tail, and is written as a ring that starts at slot 0 unless the stored ring already holds the same passengers.
 */

/** Records of the two tables (native FerryQueueCount). */
export const FERRY_RECORD_COUNT = 50;
/** Byte size of one queue record and of one boat path record. */
export const FERRY_QUEUE_RECORD_BYTES = 224;
export const FERRY_PATH_RECORD_BYTES = 44;
/** Layout of a queue record: the RingQueue words, its item array and the landing building id. */
const QUEUE = Object.freeze({ state: 0, head: 4, tail: 8, capacity: 12, items: 20, itemCount: 50, buildingId: 220 });
/** Layout of a boat path record: the active byte, the child walker ids and the words behind them (the boat spawn fills both). */
const PATH = Object.freeze({ active: 0, children: 4, childCount: 4, spare: 20, spareCount: 6 });

/**
 * Reads the passengers of one stored ring queue in queue order.
 * @param {DataView} view the table bytes
 * @param {number} base byte offset of the record
 * @returns {number[]} walker ids from head to tail
 */
function ringPassengers(view, base) {
  const capacity = view.getInt32(base + QUEUE.capacity, true);
  const tail = view.getInt32(base + QUEUE.tail, true);
  const passengers = [];
  let index = view.getInt32(base + QUEUE.head, true);
  while (index !== tail && index >= 0 && index < QUEUE.itemCount && passengers.length < QUEUE.itemCount) {
    passengers.push(view.getInt32(base + QUEUE.items + index * 4, true));
    index += 1;
    if (index >= capacity) index = 0;
  }
  return passengers;
}

/**
 * Decodes the saved ferry queues.
 * @param {{data: Uint8Array}|undefined} section the ferryQueues chunk
 * @returns {Array<{state: number, buildingId: number, passengers: number[]}>|null} one entry per slot (state is the
 *   in-use word of the ring queue), or null without the chunk
 */
export function decodeFerryQueues(section) {
  if (!section || section.data.length < FERRY_RECORD_COUNT * FERRY_QUEUE_RECORD_BYTES) return null;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  return Array.from({ length: FERRY_RECORD_COUNT }, (_, slot) => ({
    state: view.getInt32(slot * FERRY_QUEUE_RECORD_BYTES + QUEUE.state, true),
    buildingId: view.getInt32(slot * FERRY_QUEUE_RECORD_BYTES + QUEUE.buildingId, true),
    passengers: ringPassengers(view, slot * FERRY_QUEUE_RECORD_BYTES),
  }));
}

/**
 * Decodes the saved boat paths; slot 0 is null (the port numbers paths from 1).
 * @param {{data: Uint8Array}|undefined} section the ferryPaths chunk
 * @returns {Array<{active: number, children: number[], spare: number[]}|null>|null} one entry per slot, or null without the chunk
 */
export function decodeFerryPaths(section) {
  if (!section || section.data.length < FERRY_RECORD_COUNT * FERRY_PATH_RECORD_BYTES) return null;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  return Array.from({ length: FERRY_RECORD_COUNT }, (_, slot) => {
    if (slot === 0) return null;
    const base = slot * FERRY_PATH_RECORD_BYTES;
    return {
      active: view.getUint8(base + PATH.active),
      children: Array.from({ length: PATH.childCount }, (__, child) => view.getInt32(base + PATH.children + child * 4, true)),
      spare: Array.from({ length: PATH.spareCount }, (__, word) => view.getInt32(base + PATH.spare + word * 4, true)),
    };
  });
}

/**
 * Writes the live ferry queues over the stored bytes: a slot whose stored ring already holds the live passengers and building
 * is kept; any other slot is rewritten as a ring that starts at slot 0 with the native capacity (RingQueueInitialize).
 * @param {Object} ctx writer context with the live state and baseline()
 * @returns {Uint8Array|null} the chunk bytes, or null when the state has no queues
 */
export function encodeFerryQueues(ctx) {
  const queues = ctx.state?.ferryQueues;
  if (!Array.isArray(queues)) return null;
  const bytes = ctx.baseline();
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const stored = decodeFerryQueues({ data: bytes });
  for (let slot = 1; slot < FERRY_RECORD_COUNT; slot += 1) {
    const live = queues[slot];
    if (!live) continue;
    const passengers = live.passengers.slice(0, QUEUE.itemCount - 1);
    const same = stored[slot].state === (live.state ?? 0) && stored[slot].buildingId === live.buildingId
      && stored[slot].passengers.join() === passengers.join();
    if (same) continue;
    const base = slot * FERRY_QUEUE_RECORD_BYTES;
    bytes.fill(0, base + QUEUE.items, base + QUEUE.items + QUEUE.itemCount * 4);
    view.setInt32(base + QUEUE.head, 0, true);
    view.setInt32(base + QUEUE.tail, passengers.length, true);
    view.setInt32(base + QUEUE.capacity, QUEUE.itemCount, true);
    passengers.forEach((walker, index) => view.setInt32(base + QUEUE.items + index * 4, walker, true));
    view.setInt32(base + QUEUE.state, live.state ?? 0, true);
    view.setInt32(base + QUEUE.buildingId, live.buildingId ?? 0, true);
  }
  return bytes;
}

/**
 * Writes the live boat paths over the stored bytes (only paths that differ from the stored record).
 * @param {Object} ctx writer context with the live state and baseline()
 * @returns {Uint8Array|null} the chunk bytes, or null when the state has no paths
 */
export function encodeFerryPaths(ctx) {
  const paths = ctx.state?.ferryPaths;
  if (!Array.isArray(paths)) return null;
  const bytes = ctx.baseline();
  const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const stored = decodeFerryPaths({ data: bytes });
  for (let slot = 1; slot < FERRY_RECORD_COUNT; slot += 1) {
    const live = paths[slot];
    if (!live) continue;
    const spare = live.spare ?? stored[slot].spare;
    if (stored[slot].active === live.active && stored[slot].children.join() === live.children.join()
      && stored[slot].spare.join() === spare.join()) continue;
    const base = slot * FERRY_PATH_RECORD_BYTES;
    view.setUint8(base + PATH.active, live.active);
    live.children.slice(0, PATH.childCount).forEach((id, child) => view.setInt32(base + PATH.children + child * 4, id, true));
    spare.slice(0, PATH.spareCount).forEach((value, word) => view.setInt32(base + PATH.spare + word * 4, value, true));
  }
  return bytes;
}
