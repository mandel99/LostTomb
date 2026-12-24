/**
 * First screen: the player selects the installed game folder.
 * Shown before any game text is available, so its strings are English.
 * The File System Access picker is primary; when it fails or is missing, a read-only upload / drop
 * fallback is offered, with writes going to the browser's private file system.
 */
import {
  isFolderAccessSupported,
  pickGameFolder,
  getRememberedFolderHandle,
  reopenGameFolder,
} from "../../platform/gameFolder.js";
import { installPhoneMode } from "../../platform/phoneMode.js";
import { openFromFileList, openFromDrop, openStoredCopy, hasStoredCopy } from "../../platform/fallbackFolder.js";
import {
  isBrowserStorageSupported,
  copyGameToStorage,
  requestPersistence,
  listOverlaySaves,
  importOverlayFile,
} from "../../platform/browserStorage.js";

/** Separator that stands for "/" in exported save file names (restored on import). */
const SAVE_PATH_SEPARATOR = "~";

/** Starts a browser download of `file` under its own name. */
function downloadFile(name, blob) {
  const url = URL.createObjectURL(blob);
  const link = document.createElement("a");
  link.href = url;
  link.download = name;
  link.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
}

export const folderScreen = {
  name: "folder",

  /** Wires the pick/reuse buttons and the fallback; on success hands over to the loading screen. */
  async mount(root, context) {
    const part = (role) => root.querySelector(`[data-role="${role}"]`);
    const status = part("folder-status");
    const pickButton = root.querySelector('[data-action="pick-folder"]');
    const reuseButton = root.querySelector('[data-action="reuse-folder"]');
    const fallback = part("folder-fallback");
    const reason = part("fallback-reason");
    const folderInput = part("folder-input");
    const dropZone = part("drop-zone");
    const keepCopy = part("keep-copy");
    const progress = part("copy-progress");
    const storedBox = part("stored-copy");
    const saveInput = part("save-input");

    /** Reveals the fallback with an explanation of why it is offered. */
    const showFallback = (why) => {
      reason.textContent = why;
      fallback.hidden = false;
    };

    /** Continues to the loading screen with the opened folder; a touch device turns to fullscreen landscape from here on. */
    const proceed = (folder) => {
      context.gameFolder = folder;
      installPhoneMode();
      context.screens.show("loading");
    };

    /** Opens a folder through `open()` and moves on, or shows the error. */
    const tryOpen = async (open, onFail) => {
      try {
        proceed(await open());
      } catch (error) {
        status.textContent = error.name === "AbortError" ? "" : error.message;
        onFail?.(error);
      }
    };

    /** Optionally copies the chosen tree into browser storage, then opens the result. */
    const openFallback = async (result) => {
      if (keepCopy.checked && isBrowserStorageSupported()) {
        progress.hidden = false;
        await requestPersistence();
        await copyGameToStorage(result.source, (done, total) => {
          progress.max = Math.max(total, 1);
          progress.value = done;
          status.textContent = `Copying game files: ${done} / ${total}`;
        });
        progress.hidden = true;
        status.textContent = "";
        return (await openStoredCopy()) ?? result.folder;
      }
      return result.folder;
    };

    const pickerBlocked = "Chrome does not allow selecting this folder (for example it is inside Program Files). "
      + "Choose it with the upload button or drop it here instead; the game files stay read-only and saves are kept in this browser.";
    if (isFolderAccessSupported()) {
      showFallback("If the folder picker refuses your folder (for example inside Program Files), choose it with the upload button or drop it anywhere on this page; the game files stay read-only and saves are kept in this browser.");
      const remembered = await getRememberedFolderHandle();
      reuseButton.hidden = !remembered;
      if (remembered) reuseButton.textContent = `Use folder “${remembered.name}”`;
      pickButton.onclick = () => tryOpen(pickGameFolder, () => showFallback(pickerBlocked));
      reuseButton.onclick = () => tryOpen(() => reopenGameFolder(remembered));
    } else {
      status.textContent = "This browser cannot open local folders directly.";
      pickButton.disabled = true;
      showFallback("Choose the game folder with the upload button or drop it here; files stay read-only and saves are kept in this browser.");
    }

    if (await hasStoredCopy()) {
      storedBox.hidden = false;
      storedBox.querySelector("button").onclick = () => tryOpen(openStoredCopy);
    }

    root.querySelector('[data-action="upload-folder"]').onclick = () => folderInput.click();
    folderInput.onchange = () => tryOpen(async () => openFallback(await openFromFileList(folderInput.files)));
    root.ondragover = (event) => {
      event.preventDefault();
      dropZone.classList.add("over");
    };
    root.ondragleave = () => dropZone.classList.remove("over");
    root.ondrop = (event) => {
      event.preventDefault();
      dropZone.classList.remove("over");
      // The item list is only valid during the event, so the entries are read synchronously first.
      const items = [...event.dataTransfer.items];
      tryOpen(async () => openFallback(await openFromDrop(items)));
    };

    root.querySelector('[data-action="import-save"]').onclick = () => saveInput.click();
    saveInput.onchange = async () => {
      try {
        if (!isBrowserStorageSupported()) throw new Error("Browser storage is not available.");
        await importOverlayFile(saveInput.files[0], SAVE_PATH_SEPARATOR);
        status.textContent = `Imported ${saveInput.files[0].name}.`;
      } catch (error) {
        status.textContent = error.message;
      }
    };
    root.querySelector('[data-action="export-saves"]').onclick = async () => {
      try {
        const saves = isBrowserStorageSupported() ? await listOverlaySaves() : [];
        if (saves.length === 0) {
          status.textContent = "There are no saves in this browser to export.";
          return;
        }
        for (const { path, handle } of saves) downloadFile(path.replace(/\//g, SAVE_PATH_SEPARATOR), await handle.getFile());
      } catch (error) {
        status.textContent = error.message;
      }
    };
  },
};
