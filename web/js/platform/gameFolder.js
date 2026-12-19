/**
 * Read-only access to the player's installed game through the File System Access API.
 * Original files never leave the browser and are never part of this repository.
 */
import { saveFolderHandle, loadFolderHandle } from "./handleStore.js";

/** A file that must exist for a folder to count as a game installation. */
const MARKER_FILE = "Pharaoh_Text.eng";

/** Wraps a directory handle with case-insensitive file lookup (Windows file names). */
export class GameFolder {
  #root;
  #index = null;

  constructor(rootHandle) {
    this.#root = rootHandle;
  }

  /** Name of the selected folder, for display. */
  get name() {
    return this.#root.name;
  }

  /** Builds a lowercase path -> handle index of the folder tree (once). */
  async #buildIndex() {
    if (this.#index) return this.#index;
    this.#index = new Map();
    const walk = async (dir, prefix) => {
      for await (const [name, handle] of dir.entries()) {
        const path = prefix + name;
        if (handle.kind === "directory") await walk(handle, path + "/");
        else this.#index.set(path.toLowerCase(), handle);
      }
    };
    await walk(this.#root, "");
    return this.#index;
  }

  /** Returns true when the file exists (path relative to the game folder, "/" separators). */
  async has(path) {
    return (await this.#buildIndex()).has(path.toLowerCase());
  }

  /** Reads a file as an ArrayBuffer; throws when it is missing. */
  async readBytes(path) {
    const handle = (await this.#buildIndex()).get(path.toLowerCase());
    if (!handle) throw new Error(`Game file not found: ${path}`);
    return (await handle.getFile()).arrayBuffer();
  }

  /** Lists file paths whose lowercase path ends with the given extension (e.g. ".map"). */
  async list(extension) {
    const ext = extension.toLowerCase();
    return [...(await this.#buildIndex()).keys()].filter((p) => p.endsWith(ext));
  }
}

/** Returns true when this browser supports picking a directory. */
export function isFolderAccessSupported() {
  return typeof window !== "undefined" && "showDirectoryPicker" in window;
}

/** Checks that the folder contains the game, then wraps it. */
async function openValidated(handle) {
  const folder = new GameFolder(handle);
  if (!(await folder.has(MARKER_FILE))) {
    throw new Error(`Složka „${handle.name}“ neobsahuje ${MARKER_FILE}.`);
  }
  return folder;
}

/** Asks the player to pick the game folder and remembers the choice. */
export async function pickGameFolder() {
  const handle = await window.showDirectoryPicker({ id: "losttomb-game", mode: "read" });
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
  const permission = await handle.requestPermission({ mode: "read" });
  if (permission !== "granted") throw new Error("Přístup ke složce nebyl povolen.");
  return openValidated(handle);
}
