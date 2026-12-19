/**
 * First screen: the player selects the installed game folder.
 */
import {
  isFolderAccessSupported,
  pickGameFolder,
  getRememberedFolderHandle,
  reopenGameFolder,
} from "../../platform/gameFolder.js";

export const folderScreen = {
  name: "folder",

  /** Wires the pick/reuse buttons; on success stores the folder and opens the main menu. */
  async mount(root, context) {
    const status = root.querySelector('[data-role="folder-status"]');
    const pickButton = root.querySelector('[data-action="pick-folder"]');
    const reuseButton = root.querySelector('[data-action="reuse-folder"]');

    if (!isFolderAccessSupported()) {
      status.textContent = "Tento prohlížeč neumí vybrat složku. Použijte Chrome nebo Edge.";
      pickButton.disabled = true;
      return;
    }

    /** Opens a folder through `open()` and moves on, or shows the error. */
    const tryOpen = async (open) => {
      try {
        status.textContent = "Načítám…";
        context.gameFolder = await open();
        context.screens.show("main-menu");
      } catch (error) {
        if (error.name !== "AbortError") status.textContent = error.message;
        else status.textContent = "";
      }
    };

    const remembered = await getRememberedFolderHandle();
    reuseButton.hidden = !remembered;
    if (remembered) reuseButton.textContent = `Použít složku „${remembered.name}“`;

    pickButton.onclick = () => tryOpen(pickGameFolder);
    reuseButton.onclick = () => tryOpen(() => reopenGameFolder(remembered));
  },
};
