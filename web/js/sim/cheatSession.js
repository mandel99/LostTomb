/**
 * Cheat and debug switches that outlive a city, like the cells of the program that hold them.
 *
 * Original owner: game/platform/WindowsCheats.c (the static cheat state). The switches of the "-debug" command line are
 * reached in the browser with the address parameter "debug".
 */

/** The switches; `text` is the buffer of the cheat prompt, which keeps its last text. */
export const cheatSession = {
  /** True once Enter in the prompt switched the cheats on. */
  enabled: false,
  /** True when the program was started with "-debug" (the cheat lock is cleared). */
  debug: false,
  /** Last text of the cheat prompt. */
  text: "",
  /** The "Side Show" cheat: hippos are drawn with the dancing hippo sheet. */
  sideShow: false,
  /** Every building allowed (the debug key Ctrl+A). */
  allowAll: false,
  /** God, unused counter and effect picked with the debug keys Ctrl+G, Ctrl+H and Ctrl+J. */
  debugGod: 0,
  debugUnused: 0,
  debugEffect: 0,
  /** Panels toggled with the debug keys Ctrl+1 to Ctrl+4. */
  panels: { walker: false, city: false, evolution: false, building: false },
  /** Mode of the debug grid (numpad 2), a value of DebugGridMode in render/debugGrid.js. */
  debugGrid: 0,
};

/**
 * Tells whether the page was opened with the debug switch, the browser form of the "-debug" command line.
 * @param {string} search query part of the page address
 * @returns {boolean} true with a "debug" parameter in any letter case
 */
export function debugRequested(search) {
  return [...new URLSearchParams(search).keys()].some((name) => name.toLowerCase() === "debug");
}
