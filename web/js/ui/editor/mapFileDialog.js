/**
 * File dialog of the maps (native UiFileListWithoutExtensionDrawLive and FileDialogConfirm in the map file window): the panel
 * of the saved games with its own titles, over the maps of the game folder.
 */
import { openCityFileDialog } from "../screens/fileDialogScreen.js";
import { compareFileNames } from "../../core/profiles.js";

/** Folder and extension of the maps. */
export const MAPS_FOLDER = "Maps";
export const MAP_EXTENSION = ".map";
/** Dialog titles and the left edge of the title. */
const TITLES = Object.freeze({ save: [43, 3], load: [43, 4] });
const TITLE_X = 128;

/**
 * Opens the map dialog over the editor.
 * @param {object} context game context
 * @param {HTMLElement} root section of the editor screen
 * @param {{mode: "load"|"save", name: string, save?: (path: string, name: string) => Promise<unknown>,
 *   open?: (path: string) => Promise<unknown>}} options dialog mode, name of the current map, and what saves or opens a map
 * @returns {Promise<void>} resolves when the dialog closes
 */
export function openMapFileDialog(context, root, { mode, name, save, open }) {
  const files = {
    folder: MAPS_FOLDER, extension: MAP_EXTENSION, titles: TITLES, titleX: TITLE_X,
    list: async () => (await context.gameFolder.list(MAPS_FOLDER, MAP_EXTENSION))
      .map((file) => file.slice(0, -MAP_EXTENSION.length)).sort(compareFileNames),
    name: () => name,
    remember: () => {},
  };
  return openCityFileDialog(context, root, { mode, files, save, open });
}
