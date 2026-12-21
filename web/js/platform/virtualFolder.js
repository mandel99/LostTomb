/**
 * Read-only virtual game folder backed by File objects, used when the browser cannot open the
 * installation folder directly (for example Chrome refuses folders under "Program Files").
 * It implements the part of the directory-handle interface that GameFolder relies on:
 * kind, name, entries(), getFileHandle(), getDirectoryHandle() and getFile(). Files are read lazily.
 */

/** Creates the error a missing entry produces in the File System Access API. */
function notFound(name) {
  return new DOMException(`Entry not found: ${name}`, "NotFoundError");
}

/** A file entry whose File is produced on demand. */
export class VirtualFile {
  #source;

  /** `source` is a File or a function returning a File (or a promise of one). */
  constructor(name, source) {
    this.kind = "file";
    this.name = name;
    this.#source = source;
  }

  /** Returns the File. */
  async getFile() {
    return typeof this.#source === "function" ? this.#source() : this.#source;
  }
}

/** A read-only directory entry holding named child handles. */
export class VirtualDirectory {
  /** Lowercase name -> child handle. */
  #children = new Map();

  constructor(name) {
    this.kind = "directory";
    this.name = name;
  }

  /** Adds (or replaces) a child entry. */
  add(child) {
    this.#children.set(child.name.toLowerCase(), child);
    return child;
  }

  /** Returns the child directory with this name, creating it when missing. */
  ensureDirectory(name) {
    const existing = this.#children.get(name.toLowerCase());
    return existing?.kind === "directory" ? existing : this.add(new VirtualDirectory(name));
  }

  /** Yields [name, handle] for every child. */
  async *entries() {
    for (const child of this.#children.values()) yield [child.name, child];
  }

  /** Returns a child file handle; creation is not allowed here. */
  async getFileHandle(name, options = {}) {
    const child = this.#children.get(name.toLowerCase());
    if (child?.kind === "file") return child;
    if (options.create) throw new DOMException("Folder is read-only", "NotAllowedError");
    throw notFound(name);
  }

  /** Returns a child directory handle; creation is not allowed here. */
  async getDirectoryHandle(name, options = {}) {
    const child = this.#children.get(name.toLowerCase());
    if (child?.kind === "directory") return child;
    if (options.create) throw new DOMException("Folder is read-only", "NotAllowedError");
    throw notFound(name);
  }
}

/**
 * Builds the tree from the files of an `<input webkitdirectory>` selection.
 * The first segment of each webkitRelativePath is the selected folder's name.
 */
export function buildFromFileList(files) {
  const list = [...files];
  const rootName = list[0]?.webkitRelativePath?.split("/")[0] ?? "";
  const root = new VirtualDirectory(rootName);
  for (const file of list) {
    const parts = (file.webkitRelativePath || file.name).split("/").slice(1);
    if (parts.length === 0) continue;
    let dir = root;
    for (const part of parts.slice(0, -1)) dir = dir.ensureDirectory(part);
    dir.add(new VirtualFile(parts.at(-1), file));
  }
  return root;
}

/** Reads every entry of a FileSystemDirectoryEntry (the reader returns them in batches). */
async function readAllEntries(directoryEntry) {
  const reader = directoryEntry.createReader();
  const all = [];
  for (;;) {
    const batch = await new Promise((resolve, reject) => reader.readEntries(resolve, reject));
    if (batch.length === 0) return all;
    all.push(...batch);
  }
}

/** Recursively mirrors a FileSystemDirectoryEntry into `target`. */
async function walkEntry(directoryEntry, target) {
  for (const entry of await readAllEntries(directoryEntry)) {
    if (entry.isDirectory) await walkEntry(entry, target.ensureDirectory(entry.name));
    else target.add(new VirtualFile(entry.name, () => new Promise((resolve, reject) => entry.file(resolve, reject))));
  }
}

/**
 * Builds the tree from drag-and-dropped items (DataTransferItemList).
 * Returns null when no dropped item is a folder.
 */
export async function buildFromDropItems(items) {
  const entries = [...items].map((item) => item.webkitGetAsEntry?.()).filter(Boolean);
  const folder = entries.find((entry) => entry.isDirectory);
  if (!folder) return null;
  const root = new VirtualDirectory(folder.name);
  await walkEntry(folder, root);
  return root;
}
