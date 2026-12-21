/**
 * Fallback for browsers (or folders, such as "Program Files" in Chrome) that the directory picker
 * cannot open: the folder comes from a file input or a drop, is read-only, and everything the game
 * writes goes to the browser's private file system.
 */
import { openValidated } from "./gameFolder.js";
import { createOverlayRoot } from "./overlayFolder.js";
import { buildFromFileList, buildFromDropItems } from "./virtualFolder.js";
import { isBrowserStorageSupported, overlayResolver, openStoredGameCopy } from "./browserStorage.js";

/** Wraps a virtual (read-only) tree with the writable browser-storage overlay when available. */
function withOverlay(virtualRoot) {
  return isBrowserStorageSupported() ? createOverlayRoot(virtualRoot, overlayResolver()) : virtualRoot;
}

/** Opens the folder chosen with `<input webkitdirectory>`; returns {folder, source}. */
export async function openFromFileList(files) {
  if (!files || files.length === 0) throw new Error("No files were selected.");
  const source = buildFromFileList(files);
  return { folder: await openValidated(withOverlay(source)), source };
}

/** Opens a folder dropped onto the page; returns {folder, source}. */
export async function openFromDrop(items) {
  const source = await buildFromDropItems(items);
  if (!source) throw new Error("Please drop the game folder, not single files.");
  return { folder: await openValidated(withOverlay(source)), source };
}

/** Opens the game copy stored in the browser; null when there is none. */
export async function openStoredCopy() {
  if (!isBrowserStorageSupported()) return null;
  const copy = await openStoredGameCopy();
  return copy ? openValidated(copy) : null;
}

/** Returns true when a usable stored game copy exists. */
export async function hasStoredCopy() {
  try {
    return (await openStoredCopy()) !== null;
  } catch {
    return false;
  }
}
