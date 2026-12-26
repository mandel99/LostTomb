/**
 * What the running program keeps from one game to the next. The original holds these values in memory that no new game
 * clears, so a game finds what the game before left, and the first game finds the values of the program start:
 *
 *  - the game generator: a game file brings its two seeds, the pool and the last drawn values stay (random.js);
 *  - the ten repair queues of the shipyards: a game file is imported into them, a new game on a map only clears their
 *    flags (dynamicQueue.js);
 *  - the records carried between missions (missionRecords.js) and the count of the building list (buildingList.js), which
 *    the application context holds itself;
 *  - the chunks a new game on a map does not fill (newGame.js PROGRAM_CHUNKS: the work spots of the monuments, the
 *    vegetation rates and the map name);
 *  - the flag of the pyramid speedup: a game file sets it from its countdown, a new map leaves it;
 *  - the match state of the surface pictures: the selection of the last match, which nothing clears, and the frame state
 *    of the match tables, of which the grid reset before a game or a map is read clears a part (imageContextMatch.js,
 *    surfaceMatchTables.js). Both live in their modules, as the program has one of each.
 */
import { adoptProgramGenerator, createProgramGenerator } from "./random.js";
import { createProgramShipQueues, importShipQueues, resetShipQueueFlags } from "./dynamicQueue.js";
import { PROGRAM_CHUNKS } from "./newGame.js";
import { encodeChunks } from "./saveGameWriter.js";
import { loadMissionRecords } from "./missionRecords.js";

/**
 * Returns the program's cells, created on first use as a program that has just started holds them.
 * @param {{program?: Object}} context application context
 * @returns {{gameRandom: Object, shipQueues: Array, chunks: Object<string, Uint8Array>, pyramidSpeedupActive: number}} the cells
 */
export function programCellsOf(context) {
  return (context.program ??= {
    gameRandom: createProgramGenerator(),
    shipQueues: createProgramShipQueues(),
    chunks: {},
    pyramidSpeedupActive: 0,
  });
}

/**
 * Hands the program's cells to a city whose game was just read: the generator, the repair queues and, for a game file, the
 * carried records it holds; a new game on a map takes the flag of the pyramid speedup as the game before left it.
 * @param {Object} context application context
 * @param {Object} state city state after attachHostConfig (rng holds the seeds of the game)
 * @param {{parsed: Object, newMap: boolean}} game the game as read, and whether it is a new game on a map
 * @returns {void}
 */
export function adoptProgramCells(context, state, { parsed, newMap }) {
  const program = programCellsOf(context);
  adoptProgramGenerator(state.rng, program.gameRandom, { newGame: newMap });
  program.gameRandom = state.rng;
  if (newMap) {
    resetShipQueueFlags(program.shipQueues);
    state.pyramidSpeedupActive = program.pyramidSpeedupActive;
  } else {
    importShipQueues(program.shipQueues, parsed.sections?.history);
    loadMissionRecords(context, state, parsed);
  }
  state.shipQueues = program.shipQueues;
}

/**
 * Keeps what a city leaves to the next game when it ends: the chunks a new map does not fill and the pyramid speedup flag.
 * @param {Object} context application context
 * @param {{parsed?: Object, state: Object, grids?: Object}} source the live city (see buildSavedChunks)
 * @returns {void}
 */
export function keepProgramCells(context, source) {
  const program = programCellsOf(context);
  program.chunks = encodeChunks(source, PROGRAM_CHUNKS);
  program.pyramidSpeedupActive = source.state.pyramidSpeedupActive ?? 0;
}
