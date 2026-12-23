/**
 * Quicksort of the game's C runtime (native CrtQsort in game/core/CrtQsort.c with MemorySelectionSort): the order of equal
 * elements differs from the stable JavaScript sort, and the game shows that order.
 */

/** Spans of up to this many elements are sorted by selection (native Cutoff). */
const SELECTION_CUTOFF = 8;

/**
 * Exchanges two elements.
 * @param {Array} list the array
 * @param {number} a first index
 * @param {number} b second index
 * @returns {void}
 */
function swap(list, a, b) {
  [list[a], list[b]] = [list[b], list[a]];
}

/**
 * Selection sort of a span, moving the largest element to the end (native MemorySelectionSort).
 * @param {Array} list the array
 * @param {number} begin first index
 * @param {number} end last index
 * @param {function(*, *): number} compare comparison like Array.sort
 * @returns {void}
 */
function selectionSort(list, begin, end, compare) {
  for (let last = end; begin < last; last -= 1) {
    let selected = begin;
    for (let candidate = begin + 1; candidate <= last; candidate += 1) {
      if (compare(list[candidate], list[selected]) > 0) selected = candidate;
    }
    swap(list, selected, last);
  }
}

/**
 * Sorts an array in place in the order the native CrtQsort leaves it.
 * @template T
 * @param {T[]} list the array
 * @param {function(T, T): number} compare comparison like Array.sort
 * @returns {T[]} the same array
 */
export function crtQsort(list, compare) {
  const spans = list.length < 2 ? [] : [[0, list.length - 1]];
  while (spans.length > 0) {
    const [lo, hi] = spans.pop();
    const size = hi - lo + 1;
    if (size <= SELECTION_CUTOFF) {
      selectionSort(list, lo, hi, compare);
      continue;
    }
    let low = lo;
    let high = hi + 1;
    swap(list, lo + (size >> 1), lo);
    for (;;) {
      do low += 1; while (low <= hi && compare(list[low], list[lo]) <= 0);
      do high -= 1; while (high > lo && compare(list[high], list[lo]) >= 0);
      if (high < low) break;
      swap(list, low, high);
    }
    swap(list, lo, high);
    // The two parts are independent, so the native choice of the smaller one first does not change the result.
    if (low < hi) spans.push([low, hi]);
    if (lo + 1 < high) spans.push([lo, high - 1]);
  }
  return list;
}
