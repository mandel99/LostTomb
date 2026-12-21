import test from "node:test";
import assert from "node:assert/strict";
import { buildFromFileList, VirtualDirectory } from "../js/platform/virtualFolder.js";
import { createOverlayRoot } from "../js/platform/overlayFolder.js";
import { GameFolder } from "../js/platform/gameFolder.js";
import { copyGameToStorage, importOverlayFile, listOverlaySaves } from "../js/platform/browserStorage.js";

/** Fake File with the fields the virtual folder reads. */
function fakeFile(path, text) {
  const bytes = new TextEncoder().encode(text);
  return {
    name: path.split("/").at(-1),
    webkitRelativePath: path,
    size: bytes.length,
    arrayBuffer: async () => bytes.buffer.slice(0),
    stream: () => new Blob([bytes]).stream(),
  };
}

/** Minimal in-memory FileSystem directory handle (OPFS mock). */
function memDir(name = "") {
  const kids = new Map();
  const dir = {
    kind: "directory",
    name,
    kids,
    async *entries() {
      for (const [n, h] of kids) yield [n, h];
    },
    async getDirectoryHandle(n, o = {}) {
      const k = kids.get(n);
      if (k?.kind === "directory") return k;
      if (!o.create) throw new DOMException("nf", "NotFoundError");
      const d = memDir(n);
      kids.set(n, d);
      return d;
    },
    async getFileHandle(n, o = {}) {
      let k = kids.get(n);
      if (k?.kind === "file") return k;
      if (!o.create) throw new DOMException("nf", "NotFoundError");
      k = { kind: "file", name: n, data: new Uint8Array(0),
        async getFile() { return new Blob([this.data]); },
        async createWritable() {
          const self = this;
          self.data = new Uint8Array(0);
          const push = (chunk) => {
            const piece = chunk instanceof ArrayBuffer ? new Uint8Array(chunk) : new Uint8Array(chunk.buffer ?? chunk);
            self.data = new Uint8Array([...self.data, ...piece]);
          };
          const stream = new WritableStream({ write: push });
          // Direct write()/close() like a real writable; pipeTo uses the stream internals instead.
          stream.write = async (chunk) => push(chunk);
          stream.close = async () => {};
          return stream;
        } };
      kids.set(n, k);
      return k;
    },
    async removeEntry(n) {
      if (!kids.delete(n)) throw new DOMException("nf", "NotFoundError");
    },
  };
  return dir;
}

test("virtual folder resolves case-insensitively and reads lazily", async () => {
  const root = buildFromFileList([
    fakeFile("Pharaoh/Pharaoh_Text.eng", "text"),
    fakeFile("Pharaoh/Data/A.sg3", "sprites"),
  ]);
  assert.ok(root instanceof VirtualDirectory);
  const folder = new GameFolder(root);
  assert.equal(folder.name, "Pharaoh");
  assert.equal(await folder.has("pharaoh_text.ENG"), true);
  assert.equal(new TextDecoder().decode(await folder.readBytes("data/a.SG3")), "sprites");
  assert.deepEqual(await folder.list("Data", ".sg3"), ["A.sg3"]);
  assert.equal(await folder.tryReadBytes("missing.bin"), null);
  await assert.rejects(folder.writeBytes("Save/x.dat", new Uint8Array(1)));
});

test("overlay writes go to the writable layer and shadow the base", async () => {
  const base = buildFromFileList([fakeFile("G/Pharaoh_Text.eng", "t"), fakeFile("G/Save/old.dat", "old")]);
  const opfs = memDir();
  const folder = new GameFolder(createOverlayRoot(base, async (create) => (create ? opfs : opfs)));
  assert.equal(new TextDecoder().decode(await folder.readBytes("Save/old.dat")), "old");
  await folder.writeBytes("Save/old.dat", new TextEncoder().encode("new"));
  await folder.writeBytes("Save/Player/city.sav", new TextEncoder().encode("city"));
  assert.equal(new TextDecoder().decode(await folder.readBytes("save/OLD.dat")), "new");
  assert.equal(new TextDecoder().decode(await folder.readBytes("Save/Player/city.sav")), "city");
  assert.deepEqual((await folder.list("Save", ".dat")).sort(), ["old.dat"]);
  assert.equal(new TextDecoder().decode(await base.getDirectoryHandle("Save").then((d) => d.getFileHandle("old.dat")).then((f) => f.getFile()).then((f) => f.arrayBuffer())), "old");
});

test("copy and import use the storage mock", async () => {
  const root = memDir();
  const storage = { getDirectory: async () => root };
  const base = buildFromFileList([fakeFile("G/Pharaoh_Text.eng", "t"), fakeFile("G/Data/a.sg3", "abc")]);
  const steps = [];
  const total = await copyGameToStorage(base, (d, t) => steps.push([d, t]), storage);
  assert.equal(total, 2);
  assert.deepEqual(steps.at(-1), [2, 2]);
  const copy = await (await root.getDirectoryHandle("Pharaoh")).getDirectoryHandle("Game");
  assert.ok(copy.kids.has("Pharaoh_Text.eng"));
  await importOverlayFile({ name: "Save~Bob~city.sav", arrayBuffer: async () => new Uint8Array([1, 2]).buffer }, "~", storage);
  const saves = await listOverlaySaves(storage);
  assert.deepEqual(saves.map((s) => s.path), ["Save/Bob/city.sav"]);
});
