/**
 * First screen: the player selects the installed game folder.
 * Shown before any game text is available, so its strings are English.
 */
import {
  isFolderAccessSupported,
  pickGameFolder,
  getRememberedFolderHandle,
  reopenGameFolder,
} from "../../platform/gameFolder.js";

export const folderScreen = {
  name: "folder",

  /** Wires the pick/reuse buttons; on success hands over to the loading screen. */
  async mount(root, context) {
    const status = root.querySelector('[data-role="folder-status"]');
    const pickButton = root.querySelector('[data-action="pick-folder"]');
    const reuseButton = root.querySelector('[data-action="reuse-folder"]');

    if (!isFolderAccessSupported()) {
      status.textContent = "This browser cannot open local folders. Please use Chrome or Edge.";
      pickButton.disabled = true;
      return;
    }

    /** Opens a folder through `open()` and moves on, or shows the error. */
    const tryOpen = async (open) => {
      try {
        context.gameFolder = await open();
        context.screens.show("loading");
      } catch (error) {
        status.textContent = error.name === "AbortError" ? "" : error.message;
      }
    };

    const remembered = await getRememberedFolderHandle();
    reuseButton.hidden = !remembered;
    if (remembered) reuseButton.textContent = `Use folder “${remembered.name}”`;

    pickButton.onclick = () => tryOpen(pickGameFolder);
    reuseButton.onclick = () => tryOpen(() => reopenGameFolder(remembered));
  },
};
