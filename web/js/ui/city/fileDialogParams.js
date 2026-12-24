/**
 * Parameters of the saved-game dialog that a running city opens. The dialog is a screen of its own: the city screen is left
 * and releases its map grids, so the game is serialized once before that, and both the saved file and the return to the
 * city use these bytes.
 */

/**
 * Takes the picture of the running game and builds the dialog parameters.
 * @param {string} mode dialog mode: "load", "save" or "delete"
 * @param {() => ArrayBuffer} serialize serializes the live game; called at once, while the city still holds its grids
 * @param {(path: string, bytes: ArrayBuffer) => Promise<unknown>} write writes a file of the game folder
 * @returns {{mode: string, returnTo: string, save: (path: string) => Promise<unknown>, returnParams: {saveBytes: ArrayBuffer}}}
 *   parameters of the file-dialog screen
 */
export function fileDialogParams(mode, serialize, write) {
  const saveBytes = serialize();
  return { mode, returnTo: "city", save: (path) => write(path, saveBytes), returnParams: { saveBytes } };
}
