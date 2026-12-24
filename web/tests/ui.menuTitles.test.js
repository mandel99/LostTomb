/** Tests of texts the campaign menu and the saved game dialog draw: the period rows and the "file missing" title. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { CampaignMenuMode, PERIOD_COUNT } from "../js/sim/campaign.js";
import { campaignMenuScreen } from "../js/ui/screens/campaignMenuScreen.js";
import { fileDialogScreen } from "../js/ui/screens/fileDialogScreen.js";

/** Element stand-in that keeps its children, classes, font and listeners. */
class FakeElement {
  constructor(tag) {
    this.tag = tag;
    this.attributes = {};
    this.dataset = {};
    this.children = [];
    this.listeners = {};
    this.className = "";
    this.value = "";
    this.style = { setProperty() {} };
    this.classList = { add() {}, remove() {}, toggle() {}, contains: () => false };
  }

  setAttribute(key, value) { this.attributes[key] = value; }
  getAttribute(key) { return this.attributes[key] ?? null; }
  removeAttribute(key) { delete this.attributes[key]; }
  append(...nodes) { this.children.push(...nodes); }
  replaceChildren(...nodes) { this.children = nodes; }
  addEventListener(name, handler) { (this.listeners[name] ??= []).push(handler); }
  removeEventListener() {}
  querySelectorAll() { return []; }
  focus() {}
  setSelectionRange() {}
  get textContent() { return this.children.map((child) => (typeof child === "string" ? child : child.textContent)).join(""); }
  set textContent(value) { this.children = [value]; }

  /** @returns {FakeElement[]} every element below this one that `test` accepts */
  all(test) {
    return this.children.filter((child) => child instanceof FakeElement).flatMap((child) => [...(test(child) ? [child] : []), ...child.all(test)]);
  }
}

/** Animation frame callbacks that wait for the next frame of the test. */
let frames = [];
globalThis.Element = FakeElement;
globalThis.document = { createElement: (tag) => new FakeElement(tag), documentElement: new FakeElement("html"), addEventListener() {} };
globalThis.requestAnimationFrame = (done) => frames.push(done);
globalThis.ResizeObserver = class { constructor(done) { this.done = done; } observe() { queueMicrotask(this.done); } disconnect() {} };
globalThis.addEventListener ??= () => {};
globalThis.MutationObserver = class { observe() {} disconnect() {} };

/** Runs `count` animation frames. */
function runFrames(count) {
  for (let i = 0; i < count; i += 1) {
    const due = frames;
    frames = [];
    for (const done of due) done();
  }
}

/** @returns {object} a menu context whose texts read "group/entry" */
function menuContext(extra = {}) {
  const advance = async (run) => String(run).length;
  return {
    texts: { get: (group, entry) => `${group}/${entry}` }, playerName: "Test", imageTags: [], runtimeImages: [],
    fonts: { advance, penAdvance: advance, spaceWidth: async () => 1, centringWidth: advance },
    sprites: { groupUrl: async () => "", imageUrl: async () => "", decode: async () => null },
    screens: { setBack() {}, show() {} }, music: { stop() {} }, ...extra,
  };
}

test("the campaign rows carry the period names of text group 27, red and unlit when the family cannot start them", async () => {
  const root = new FakeElement("section");
  await campaignMenuScreen.mount(root, menuContext({ campaignMenu: { mode: CampaignMenuMode.Family, latestPeriod: 1 } }));
  const rows = root.all((node) => node.dataset.period !== undefined);
  assert.deepEqual(rows.map((row) => row.textContent), Array.from({ length: PERIOD_COUNT }, (_, period) => `27/${period}`));
  assert.deepEqual(rows.map((row) => row.className === "label locked"), rows.map((_, period) => period !== 1));
  assert.deepEqual(rows.map((row) => row.children[0].attributes["data-font"]), rows.map((_, period) => (period === 1 ? "Black" : "Red")));
});

test("a second missing file starts the 100 frames of the notice again and the title keeps its font", async () => {
  const root = new FakeElement("section");
  const gameFolder = { has: async () => false, list: async () => [], listFiles: async () => [] };
  await fileDialogScreen.mount(root, menuContext({ gameFolder, lastSaveName: "Lost" }), { mode: "load" });
  const [title] = root.all((node) => node.tag === "h1");
  const [form] = root.all((node) => node.tag === "form");
  const submit = async () => { form.listeners.submit[0]({ preventDefault() {} }); await new Promise((done) => setTimeout(done, 0)); };
  assert.equal(title.textContent, "43/1");
  frames = [];
  await submit();
  assert.equal(title.textContent, "43/2");
  assert.equal(title.dataset.font, undefined);
  runFrames(60);
  await submit();
  runFrames(60);
  assert.equal(title.textContent, "43/2");
  runFrames(41);
  assert.equal(title.textContent, "43/1");
});
