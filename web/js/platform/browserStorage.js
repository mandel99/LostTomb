/**
 * Origin Private File System helpers for the fallback mode: a "Pharaoh" folder holds the writable
 * overlay (saves, profiles, high scores) and, optionally, a full copy of the game files.
 */

const ROOT_NAME = "Pharaoh";
const OVERLAY_NAME = "Overlay";
const GAME_NAME = "Game";

/** Returns true when the Origin Private File System is available. */
export function isBrowserStorageSupported() {
  return typeof navigator !== "undefined" && typeof navigator.storage?.getDirectory === "function";
}

/** Returns the directory `Pharaoh/<name>` of the origin's private file system. */
async function storageDirectory(name, create, storage = navigator.storage) {
  const root = await storage.getDirectory();
  try {
    const top = await root.getDirectoryHandle(ROOT_NAME, { create });
    return await top.getDirectoryHandle(name, { create });
  } catch (error) {
    if (!create && error.name === "NotFoundError") return null;
    throw error;
  }
}

/** Returns a resolver `(create) => handle|null` for the writable overlay directory. */
export function overlayResolver(storage = navigator.storage) {
  return (create) => storageDirectory(OVERLAY_NAME, create, storage);
}

/** Returns the stored copy of the game files, or null. */
export function openStoredGameCopy(storage = navigator.storage) {
  return storageDirectory(GAME_NAME, false, storage);
}

/** Asks the browser not to evict the origin's storage; returns whether it is persistent. */
export async function requestPersistence() {
  try {
    return (await navigator.storage?.persist?.()) ?? false;
  } catch {
    return false;
  }
}

/** Counts the files of a directory tree (for progress). */
export async function countFiles(dir) {
  let total = 0;
  for await (const [, child] of dir.entries()) total += child.kind === "file" ? 1 : await countFiles(child);
  return total;
}

/** Copies every file of `source` into `target`, calling `onFile(count)` after each one. */
async function copyTree(source, target, state, onFile) {
  for await (const [name, child] of source.entries()) {
    if (child.kind === "directory") {
      await copyTree(child, await target.getDirectoryHandle(name, { create: true }), state, onFile);
      continue;
    }
    const file = await child.getFile();
    const out = await (await target.getFileHandle(name, { create: true })).createWritable();
    try {
      await file.stream().pipeTo(out);
    } catch (error) {
      await out.abort?.();
      throw error;
    }
    state.done += 1;
    onFile(state.done);
  }
}

/** Copies the whole game tree into browser storage; `onProgress(done, total)` reports the file count. */
export async function copyGameToStorage(source, onProgress, storage = navigator.storage) {
  const total = await countFiles(source);
  const root = await storage.getDirectory();
  const top = await root.getDirectoryHandle(ROOT_NAME, { create: true });
  await top.removeEntry(GAME_NAME, { recursive: true }).catch(() => {});
  const target = await top.getDirectoryHandle(GAME_NAME, { create: true });
  onProgress(0, total);
  await copyTree(source, target, { done: 0 }, (done) => onProgress(done, total));
  return total;
}

/** Lists the files below `Save` of the overlay and of the stored game copy (overlay wins on equal paths). */
export async function listOverlaySaves(storage = navigator.storage) {
  const found = new Map();
  /** Collects files recursively below `dir`. */
  const walk = async (dir, prefix) => {
    for await (const [name, child] of dir.entries()) {
      if (child.kind === "directory") await walk(child, `${prefix}${name}/`);
      else found.set(`${prefix}${name}`.toLowerCase(), { path: `${prefix}${name}`, handle: child });
    }
  };
  for (const name of [GAME_NAME, OVERLAY_NAME]) {
    const top = await storageDirectory(name, false, storage);
    const save = top && (await top.getDirectoryHandle("Save", { create: false }).catch(() => null));
    if (save) await walk(save, "Save/");
  }
  return [...found.values()];
}

/**
 * Writes an imported save file into the overlay. A name like "Save~Player~City.sav" (as exported)
 * restores its folders using `separator`; any other name goes directly into `Save`.
 */
export async function importOverlayFile(file, separator = "~", storage = navigator.storage) {
  const parts = file.name.split(separator).filter(Boolean);
  if (parts[0]?.toLowerCase() !== "save") parts.unshift("Save");
  // With a stored game copy the game reads its saves from the copy, otherwise from the overlay.
  let dir = (await storageDirectory(GAME_NAME, false, storage)) ?? (await storageDirectory(OVERLAY_NAME, true, storage));
  for (const folder of parts.slice(0, -1)) dir = await dir.getDirectoryHandle(folder, { create: true });
  const out = await (await dir.getFileHandle(parts.at(-1), { create: true })).createWritable();
  await out.write(await file.arrayBuffer());
  await out.close();
}
