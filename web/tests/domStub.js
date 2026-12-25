/** A minimal document for tests that draw interface pages without a browser: elements keep their attributes, styles and children. */

/** Element of the stub document. */
class StubElement {
  /** @param {string} tag element name */
  constructor(tag) {
    this.tag = tag;
    this.attributes = {};
    this.dataset = {};
    this.children = [];
    this.listeners = {};
    this.className = "";
    const values = {};
    this.style = { values, setProperty: (key, value) => { values[key] = value; }, getPropertyValue: (key) => values[key] ?? "" };
    this.classList = { add: (name) => { this.className += ` ${name}`; }, remove: () => {}, toggle: () => {}, contains: (name) => this.className.split(" ").includes(name) };
  }

  setAttribute(key, value) { this.attributes[key] = value; }

  getAttribute(key) { return this.attributes[key] ?? null; }

  append(...nodes) { this.children.push(...nodes); }

  replaceChildren(...nodes) { this.children = nodes; }

  addEventListener(name, handler) { (this.listeners[name] ??= []).push(handler); }

  removeEventListener() {}

  /** Runs the click handlers. */
  click() { for (const handler of this.listeners.click ?? []) handler({}); }

  /** @returns {string} the text of the element and its children */
  get textContent() { return this.children.map((child) => (typeof child === "string" ? child : child.textContent)).join(""); }

  /** Replaces the children with one text. */
  set textContent(value) { this.children = [String(value)]; }
}

/** Installs the stub document as the global one. */
export function installDomStub() {
  globalThis.HTMLElement ??= StubElement;
  globalThis.document ??= { createElement: (tag) => new StubElement(tag), documentElement: new StubElement("html") };
}

/**
 * Render context whose texts read "group/entry" and whose glyphs are 10 pixels wide.
 * @param {object} [extra] further context fields
 * @returns {object} the context
 */
export function stubContext(extra = {}) {
  const advance = async (run) => String(run).length * 10;
  return {
    texts: { get: (group, entry) => `${group}/${entry}`, getUntrimmed: (group, entry) => `${group}/${entry} ` },
    fonts: { advance, penAdvance: async (run) => String(run).length * 10 + 10, spaceWidth: async () => 10, centringWidth: advance },
    imageTags: [], runtimeImages: [], sprites: { imageUrl: async () => "", decode: async () => null }, settings: { displayMode: 3 }, ...extra,
  };
}

/**
 * Texts drawn by nodes with their window position.
 * @param {object[]} nodes page nodes
 * @returns {{text: string, x: number, y: number, font: string}[]} the text nodes
 */
export function drawnTexts(nodes) {
  return nodes.filter((node) => node.attributes?.["data-font"] !== undefined && node.textContent)
    .map((node) => ({ text: node.textContent, x: node.style.values["--x"], y: node.style.values["--y"], font: node.attributes["data-font"] }));
}
