/**
 * Neighbour-match tables of the native surface passes (game/map/SurfaceImageTables.c, initial data).
 * Each row is one MapImageContextRecord: the eight neighbour requirements (0 absent, 1 present, 2 any), the four
 * orientation offsets, the value stored with the match, and the frame count. Generated once from the native table.
 *
 * The records with their frame state belong to the program, like the native tables: a record keeps the frame its last
 * cycled match left, whichever pass matched it. The grid reset before a saved game or a map is read clears part of that
 * state (resetMatchTables).
 */
import { createMatchRecords, resetMatchRecords } from "./imageContextMatch.js";

/** Native fault table (17 records). */
export const FAULT_RECORDS = Object.freeze([
  [[1,2,1,2,1,2,1,2], [29,29,29,29], 0, 1],
  [[1,2,1,2,1,2,0,2], [25,28,27,26], 0, 1],
  [[0,2,1,2,1,2,1,2], [26,25,28,27], 0, 1],
  [[1,2,0,2,1,2,1,2], [27,26,25,28], 0, 1],
  [[1,2,1,2,0,2,1,2], [28,27,26,25], 0, 1],
  [[1,2,1,2,0,2,0,2], [8,14,12,10], 0, 2],
  [[0,2,1,2,1,2,0,2], [10,8,14,12], 0, 2],
  [[0,2,0,2,1,2,1,2], [12,10,8,14], 0, 2],
  [[1,2,0,2,0,2,1,2], [14,12,10,8], 0, 2],
  [[1,2,0,2,1,2,0,2], [0,4,0,4], 0, 4],
  [[0,2,1,2,0,2,1,2], [4,0,4,0], 0, 4],
  [[1,2,0,2,0,2,0,2], [16,22,18,20], 0, 2],
  [[0,2,1,2,0,2,0,2], [20,16,22,18], 0, 2],
  [[0,2,0,2,1,2,0,2], [18,20,16,22], 0, 2],
  [[0,2,0,2,0,2,1,2], [22,18,20,16], 0, 2],
  [[0,2,0,2,0,2,0,2], [24,24,24,24], 0, 1],
  [[2,2,2,2,2,2,2,2], [24,24,24,24], 0, 1],
]);

/** Native water table (48 records). */
export const WATER_RECORDS = Object.freeze([
  [[1,2,1,2,1,2,1,2], [79,79,79,79], 0, 1],
  [[1,2,1,2,1,2,0,2], [47,46,45,44], 0, 1],
  [[0,2,1,2,1,2,1,2], [44,47,46,45], 0, 1],
  [[1,2,0,2,1,2,1,2], [45,44,47,46], 0, 1],
  [[1,2,1,2,0,2,1,2], [46,45,44,47], 0, 1],
  [[1,2,0,2,1,2,0,2], [40,42,40,42], 0, 2],
  [[0,2,1,2,0,2,1,2], [42,40,42,40], 0, 2],
  [[1,2,1,2,0,0,0,2], [32,28,24,36], 0, 4],
  [[0,2,1,2,1,2,0,0], [36,32,28,24], 0, 4],
  [[0,0,0,2,1,2,1,2], [24,36,32,28], 0, 4],
  [[1,2,0,0,0,2,1,2], [28,24,36,32], 0, 4],
  [[1,2,1,2,0,1,0,2], [77,76,75,78], 0, 1],
  [[0,2,1,2,1,2,0,1], [78,77,76,75], 0, 1],
  [[0,1,0,2,1,2,1,2], [75,78,77,76], 0, 1],
  [[1,2,0,1,0,2,1,2], [76,75,78,77], 0, 1],
  [[1,2,0,0,0,0,0,2], [16,12,8,20], 0, 4],
  [[0,2,1,2,0,0,0,0], [20,16,12,8], 0, 4],
  [[0,0,0,2,1,2,0,0], [8,20,16,12], 0, 4],
  [[0,0,0,0,0,2,1,2], [12,8,20,16], 0, 4],
  [[1,2,0,1,0,0,0,2], [69,66,63,72], 0, 1],
  [[0,2,1,2,0,1,0,0], [72,69,66,63], 0, 1],
  [[0,0,0,2,1,2,0,1], [63,72,69,66], 0, 1],
  [[0,1,0,0,0,2,1,2], [66,63,72,69], 0, 1],
  [[1,2,0,0,0,1,0,2], [70,67,64,73], 0, 1],
  [[0,2,1,2,0,0,0,1], [73,70,67,64], 0, 1],
  [[0,1,0,2,1,2,0,0], [64,73,70,67], 0, 1],
  [[0,0,0,1,0,2,1,2], [67,64,73,70], 0, 1],
  [[1,2,0,1,0,1,0,2], [71,68,65,74], 0, 1],
  [[0,2,1,2,0,1,0,1], [74,71,68,65], 0, 1],
  [[0,1,0,2,1,2,0,1], [65,74,71,68], 0, 1],
  [[0,1,0,1,0,2,1,2], [68,65,74,71], 0, 1],
  [[0,1,0,1,0,1,0,1], [62,62,62,62], 0, 1],
  [[0,1,0,1,0,1,0,0], [60,59,58,61], 0, 1],
  [[0,0,0,1,0,1,0,1], [61,60,59,58], 0, 1],
  [[0,1,0,0,0,1,0,1], [58,61,60,59], 0, 1],
  [[0,1,0,1,0,0,0,1], [59,58,61,60], 0, 1],
  [[0,1,0,0,0,1,0,0], [48,49,48,49], 0, 1],
  [[0,0,0,1,0,0,0,1], [49,48,49,48], 0, 1],
  [[0,1,0,1,0,0,0,0], [56,55,54,57], 0, 1],
  [[0,0,0,1,0,1,0,0], [57,56,55,54], 0, 1],
  [[0,0,0,0,0,1,0,1], [54,57,56,55], 0, 1],
  [[0,1,0,0,0,0,0,1], [55,54,57,56], 0, 1],
  [[0,1,0,0,0,0,0,0], [52,51,50,53], 0, 1],
  [[0,0,0,1,0,0,0,0], [53,52,51,50], 0, 1],
  [[0,0,0,0,0,1,0,0], [50,53,52,51], 0, 1],
  [[0,0,0,0,0,0,0,1], [51,50,53,52], 0, 1],
  [[0,0,0,0,0,0,0,0], [0,0,0,0], 0, 6],
  [[0,0,0,0,0,0,0,0], [0,0,0,0], 0, 0],
]);

/** Native floodplain table (26 records). */
export const FLOODPLAIN_EDGE_RECORDS = Object.freeze([
  [[1,2,1,2,1,2,1,2], [14,14,14,14], 0, 6],
  [[1,2,1,2,1,2,0,2], [14,14,14,14], 0, 6],
  [[0,2,1,2,1,2,1,2], [14,14,14,14], 0, 6],
  [[1,2,0,2,1,2,1,2], [14,14,14,14], 0, 6],
  [[1,2,1,2,0,2,1,2], [14,14,14,14], 0, 6],
  [[1,2,0,2,1,2,0,2], [14,14,14,14], 0, 6],
  [[0,2,1,2,0,2,1,2], [14,14,14,14], 0, 6],
  [[1,2,1,2,1,2,0,2], [14,14,14,14], 0, 6],
  [[0,2,1,2,1,2,1,2], [14,14,14,14], 0, 6],
  [[1,2,0,2,1,2,1,2], [14,14,14,14], 0, 6],
  [[1,2,1,2,0,2,1,2], [14,14,14,14], 0, 6],
  [[1,2,1,2,0,0,0,2], [1,7,5,3], 0, 1],
  [[0,2,1,2,1,2,0,0], [3,1,7,5], 0, 1],
  [[0,0,0,2,1,2,1,2], [5,3,1,7], 0, 1],
  [[1,2,0,0,0,2,1,2], [7,5,3,1], 0, 1],
  [[1,2,0,0,0,0,0,2], [0,6,4,2], 0, 1],
  [[0,2,1,2,0,0,0,0], [2,0,6,4], 0, 1],
  [[0,0,0,2,1,2,0,0], [4,2,0,6], 0, 1],
  [[0,0,0,0,0,2,1,2], [6,4,2,0], 0, 1],
  [[0,1,0,0,0,1,0,0], [12,13,12,13], 0, 1],
  [[0,0,0,1,0,0,0,1], [13,12,13,12], 0, 1],
  [[0,1,0,0,0,0,0,0], [8,11,10,9], 0, 1],
  [[0,0,0,1,0,0,0,0], [9,8,11,10], 0, 1],
  [[0,0,0,0,0,1,0,0], [10,9,8,11], 0, 1],
  [[0,0,0,0,0,0,0,1], [11,10,9,8], 0, 1],
  [[0,0,0,0,0,0,0,0], [14,14,14,14], 0, 6],
]);

/**
 * Native bank table, the first of its eight groups of 24 records. The groups hold the same neighbour requirements and
 * differ only in the orientation offsets, which the floodplain pass clears after every match, so one group serves every
 * match of the pass.
 */
export const BANK_RECORDS = Object.freeze([
  [[1,2,1,2,1,2,1,2], [0,0,0,0], 0, 1],
  [[1,2,1,2,1,2,0,2], [0,0,0,0], 0, 1],
  [[0,2,1,2,1,2,1,2], [0,0,0,0], 0, 1],
  [[1,2,0,2,1,2,1,2], [0,0,0,0], 0, 1],
  [[1,2,1,2,0,2,1,2], [0,0,0,0], 0, 1],
  [[1,2,0,2,1,2,0,2], [0,0,0,0], 0, 1],
  [[0,2,1,2,0,2,1,2], [0,0,0,0], 0, 1],
  [[1,2,1,2,1,2,0,2], [0,0,0,0], 0, 1],
  [[0,2,1,2,1,2,1,2], [0,0,0,0], 0, 1],
  [[1,2,0,2,1,2,1,2], [0,0,0,0], 0, 1],
  [[1,2,1,2,0,2,1,2], [0,0,0,0], 0, 1],
  [[1,2,1,2,0,0,0,2], [58,57,56,59], 0, 1],
  [[0,2,1,2,1,2,0,0], [59,58,57,56], 0, 1],
  [[0,0,0,2,1,2,1,2], [56,59,58,57], 0, 1],
  [[1,2,0,0,0,2,1,2], [57,56,59,58], 0, 1],
  [[1,2,0,0,0,0,0,2], [52,50,48,54], 0, 1],
  [[0,2,1,2,0,0,0,0], [54,52,50,48], 0, 1],
  [[0,0,0,2,1,2,0,0], [48,54,52,50], 0, 1],
  [[0,0,0,0,0,2,1,2], [50,48,54,52], 0, 1],
  [[0,1,0,0,0,0,0,0], [53,51,49,55], 0, 1],
  [[0,0,0,1,0,0,0,0], [55,53,51,49], 0, 1],
  [[0,0,0,0,0,1,0,0], [49,55,53,51], 0, 1],
  [[0,0,0,0,0,0,0,1], [51,49,55,53], 0, 1],
  [[0,0,0,0,0,0,0,0], [0,0,0,0], 0, 1],
]);

/** The records of the fault table with their frame state (native faultContext). */
export const FAULT_MATCH = createMatchRecords(FAULT_RECORDS);
/** The records of the water table (native waterContext), matched by the water shore and the marsh passes. */
export const WATER_MATCH = createMatchRecords(WATER_RECORDS);
/**
 * The records of the floodplain edge table with their frame state (native floodplainEdges): the groundwater beside
 * floodplain, the fertility rebuild and the deep-water edge match the same records.
 */
export const FLOODPLAIN_EDGE_MATCH = createMatchRecords(FLOODPLAIN_EDGE_RECORDS);
/** The records of the bank table (native bankContext), matched by the floodplain pass. */
export const BANK_MATCH = createMatchRecords(BANK_RECORDS);

/** Records of the floodplain edge table that the grid reset clears (the native count, of the 26 records). */
const FLOODPLAIN_EDGE_RESET_COUNT = 17;

/**
 * Clears the frame state of the match tables, the table part of the native grid reset that runs before a saved game or
 * a map is read (MapGridsClearAll). The native clears eleven tables there; only the two cleared here can hold a frame
 * other than 0, since the road, wall, channel and bank records have one frame and the water records are never cycled.
 * The selection of the program is not cleared.
 * @returns {void}
 */
export function resetMatchTables() {
  resetMatchRecords(FAULT_MATCH);
  resetMatchRecords(FLOODPLAIN_EDGE_MATCH.slice(0, FLOODPLAIN_EDGE_RESET_COUNT));
}
