/**
 * Writable overlay on top of a read-only directory tree. Reads fall back to the base tree,
 * writes go to a writable directory handle (the Origin Private File System) that is created lazily.
 * It implements the same directory-handle interface that GameFolder uses.
 */

/** Creates the error a missing entry produces in the File System Access API. */
function notFound(name) {
  return new DOMException(`Entry not found: ${name}`, "NotFoundError");
}

/** Looks a name up in a directory handle, ignoring case; returns the child handle or null. */
async function findChild(dir, name) {
  if (!dir) return null;
  const lower = name.toLowerCase();
  for await (const [childName, handle] of dir.entries()) {
    if (childName.toLowerCase() === lower) return handle;
  }
  return null;
}

/** A file that reads from the writable layer when present, otherwise from the base, and writes to the layer. */
class OverlayFile {
  #base;
  #parentWritable;

  /** `parentWritable(create)` resolves the writable parent directory handle (or null). */
  constructor(name, base, parentWritable) {
    this.kind = "file";
    this.name = name;
    this.#base = base;
    this.#parentWritable = parentWritable;
  }

  /** Returns the writable layer's file when it exists, otherwise the base file. */
  async getFile() {
    const layer = await findChild(await this.#parentWritable(false), this.name);
    if (layer?.kind === "file") return layer.getFile();
    return this.#base.getFile();
  }

  /** Opens a writer on the writable layer, creating the file and missing parents. */
  async createWritable() {
    const parent = await this.#parentWritable(true);
    const layer = await parent.getFileHandle(this.name, { create: true });
    return layer.createWritable();
  }
}

/** A directory merging a read-only base directory with a writable directory. */
export class OverlayDirectory {
  #base;
  #writable;

  /**
   * `base` is a read-only directory handle or null; `writable(create)` resolves the writable
   * directory handle for this folder, or null when it does not exist yet and `create` is false.
   */
  constructor(name, base, writable) {
    this.kind = "directory";
    this.name = name;
    this.#base = base;
    this.#writable = writable;
  }

  /** Wraps a child of the base and/or the writable layer into an overlay handle. */
  #wrap(name, baseChild, layerChild) {
    const kind = (layerChild ?? baseChild).kind;
    if (kind === "file") return new OverlayFile(name, baseChild?.kind === "file" ? baseChild : layerChild, this.#writable);
    return new OverlayDirectory(
      name,
      baseChild?.kind === "directory" ? baseChild : null,
      async (create) => {
        const parent = await this.#writable(create);
        if (!parent) return null;
        try {
          return await parent.getDirectoryHandle(name, { create });
        } catch (error) {
          if (error.name === "NotFoundError" || error.name === "TypeMismatchError") return null;
          throw error;
        }
      },
    );
  }

  /** Yields [name, handle] for the union of both layers; the writable layer wins on equal names. */
  async *entries() {
    const merged = new Map();
    if (this.#base) for await (const [name, handle] of this.#base.entries()) merged.set(name.toLowerCase(), { name, base: handle });
    const layer = await this.#writable(false);
    if (layer) {
      for await (const [name, handle] of layer.entries()) {
        const key = name.toLowerCase();
        merged.set(key, { name: merged.get(key)?.name ?? name, base: merged.get(key)?.base, layer: handle });
      }
    }
    for (const { name, base, layer: layerChild } of merged.values()) yield [name, this.#wrap(name, base, layerChild)];
  }

  /** Finds a child by case-insensitive name in either layer. */
  async #find(name) {
    const baseChild = await findChild(this.#base, name);
    const layerChild = await findChild(await this.#writable(false), name);
    if (!baseChild && !layerChild) return null;
    return this.#wrap(layerChild?.name ?? baseChild.name, baseChild, layerChild);
  }

  /** Returns a file handle; with `create` a not-yet-existing file is created when written to. */
  async getFileHandle(name, options = {}) {
    const found = await this.#find(name);
    if (found?.kind === "file") return found;
    if (!options.create) throw notFound(name);
    return new OverlayFile(name, null, this.#writable);
  }

  /** Returns a directory handle; with `create` a missing folder is created in the writable layer. */
  async getDirectoryHandle(name, options = {}) {
    const found = await this.#find(name);
    if (found?.kind === "directory") return found;
    if (!options.create) throw notFound(name);
    await (await this.#writable(true)).getDirectoryHandle(name, { create: true });
    return (await this.#find(name)) ?? this.#wrap(name, null, { kind: "directory" });
  }

  /** Removes an entry from the writable layer (entries of the read-only base cannot be removed). */
  async removeEntry(name) {
    const layer = await this.#writable(false);
    const child = await findChild(layer, name);
    if (child) await layer.removeEntry(child.name, { recursive: true });
  }
}

/** Creates the root overlay of a read-only tree with a lazily created writable directory. */
export function createOverlayRoot(base, getWritableRoot) {
  return new OverlayDirectory(base.name, base, getWritableRoot);
}
