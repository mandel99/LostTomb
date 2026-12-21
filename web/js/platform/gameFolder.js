/**
 * Access to the player's installed game through the File System Access API.
 * Game data is read from it and saves/profiles are written back into its folders.
 * Original files never leave the browser and are never part of this repository.
 */
import { saveFolderHandle, loadFolderHandle } from "./handleStore.js";

/** A file that must exist for a folder to count as a game installation. */
const MARKER_FILE = "Pharaoh_Text.eng";

/** Wraps a directory handle with case-insensitive file lookup (Windows file names). */
export class GameFolder {
  #root;
  /** Directory handle -> Map(lowercase name -> handle), filled on first visit. */
  #listings = new WeakMap();

  constructor(rootHandle) {
    this.#root = rootHandle;
  }

  /** Name of the selected folder, for display. */
  get name() {
    return this.#root.name;
  }

  /** Returns the cached lowercase listing of one directory. */
  async #listing(dir) {
    let entries = this.#listings.get(dir);
    if (!entries) {
      entries = new Map();
      for await (const [name, handle] of dir.entries()) entries.set(name.toLowerCase(), handle);
      this.#listings.set(dir, entries);
    }
    return entries;
  }

  /** Resolves a relative "/"-separated path case-insensitively; null when missing. */
  async #resolve(path) {
    let handle = this.#root;
    for (const part of path.split(/[\\/]/).filter(Boolean)) {
      if (handle.kind !== "directory") return null;
      handle = (await this.#listing(handle)).get(part.toLowerCase());
      if (!handle) return null;
    }
    return handle;
  }

  /** Returns true when the file exists (path relative to the game folder). */
  async has(path) {
    return (await this.#resolve(path))?.kind === "file";
  }

  /** Reads a file as an ArrayBuffer; throws when it is missing. */
  async readBytes(path) {
    const handle = await this.#resolve(path);
    if (handle?.kind !== "file") throw new Error(`Game file not found: ${path}`);
    return (await handle.getFile()).arrayBuffer();
  }

  /** Reads a file as an ArrayBuffer, or returns null when it is missing. */
  async tryReadBytes(path) {
    return (await this.has(path)) ? this.readBytes(path) : null;
  }

  /** Returns a File (for media URLs), or null when missing. */
  async getFile(path) {
    const handle = await this.#resolve(path);
    return handle?.kind === "file" ? handle.getFile() : null;
  }

  /** Returns the directory handle of `folder`, creating missing levels. */
  async #directory(folder) {
    let dir = this.#root;
    for (const part of folder.split(/[\\/]/).filter(Boolean)) {
      const listing = await this.#listing(dir);
      let next = listing.get(part.toLowerCase());
      if (!next) {
        next = await dir.getDirectoryHandle(part, { create: true });
        listing.set(part.toLowerCase(), next);
      }
      dir = next;
    }
    return dir;
  }

  /** Splits "Save/Name.dat" into its folder and file name. */
  static #split(path) {
    const parts = path.split(/[\\/]/).filter(Boolean);
    return { folder: parts.slice(0, -1).join("/"), fileName: parts.at(-1) };
  }

  /** Writes bytes to a file in the game folder, replacing it (keeps the existing name's case). */
  async writeBytes(path, data) {
    const { folder, fileName } = GameFolder.#split(path);
    const dir = await this.#directory(folder);
    const listing = await this.#listing(dir);
    const existing = listing.get(fileName.toLowerCase());
    const file = existing ?? (await dir.getFileHandle(fileName, { create: true }));
    const writable = await file.createWritable();
    await writable.write(data);
    await writable.close();
    listing.set(fileName.toLowerCase(), file);
  }

  /** Deletes a file from the game folder; missing files are ignored. */
  async deleteFile(path) {
    const { folder, fileName } = GameFolder.#split(path);
    const dir = await this.#resolve(folder);
    const listing = dir?.kind === "directory" ? await this.#listing(dir) : null;
    const file = listing?.get(fileName.toLowerCase());
    if (!file) return;
    await dir.removeEntry(file.name);
    listing.delete(fileName.toLowerCase());
  }

  /** Creates a folder (and missing parents) if it does not exist. */
  async ensureFolder(path) {
    await this.#directory(path);
  }

  /** Removes an empty folder; missing folders are ignored. */
  async deleteFolder(path) {
    const { folder, fileName } = GameFolder.#split(path);
    const parent = await this.#resolve(folder);
    const listing = parent?.kind === "directory" ? await this.#listing(parent) : null;
    const target = listing?.get(fileName.toLowerCase());
    if (target?.kind !== "directory") return;
    await parent.removeEntry(target.name);
    listing.delete(fileName.toLowerCase());
    this.#listings.delete(target);
  }

  /** Lists file names (original case) in a subfolder, optionally filtered by extension. */
  async list(folder = "", extension = "") {
    const dir = await this.#resolve(folder);
    if (dir?.kind !== "directory") return [];
    const ext = extension.toLowerCase();
    return [...(await this.#listing(dir)).values()]
      .filter((h) => h.kind === "file" && h.name.toLowerCase().endsWith(ext))
      .map((h) => h.name);
  }
}

/** Returns true when this browser supports picking a directory. */
export function isFolderAccessSupported() {
  return typeof window !== "undefined" && "showDirectoryPicker" in window;
}

/** Checks that the folder contains the game, then wraps it. */
export async function openValidated(handle) {
  const folder = new GameFolder(handle);
  if (!(await folder.has(MARKER_FILE))) {
    throw new Error(`Folder “${handle.name}” does not contain ${MARKER_FILE}. Pick the game installation folder.`);
  }
  return folder;
}

/** Asks the player to pick the game folder and remembers the choice. */
export async function pickGameFolder() {
  const handle = await window.showDirectoryPicker({ id: "losttomb-game", mode: "readwrite" });
  const folder = await openValidated(handle);
  await saveFolderHandle(handle);
  return folder;
}

/** Returns the remembered folder handle without asking for permission yet, or null. */
export async function getRememberedFolderHandle() {
  return (await loadFolderHandle()) ?? null;
}

/** Re-grants read permission for a remembered handle (needs a user click) and opens it. */
export async function reopenGameFolder(handle) {
  const permission = await handle.requestPermission({ mode: "readwrite" });
  if (permission !== "granted") throw new Error("Access to the folder was not granted.");
  return openValidated(handle);
}
