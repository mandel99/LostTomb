/**
 * Switches between screens. Each screen owns one <section data-screen="name">;
 * sections not present in index.html are created on first use.
 * A screen module exports `{ name, className?, mount(root, context, params), unmount?() }`.
 */
export class ScreenManager {
  #screens = new Map();
  #current = null;
  #context;

  /** `context` is passed to every screen (game folder, texts, sprites, profile...). */
  constructor(context) {
    this.#context = context;
  }

  /** Name of the visible screen. */
  get current() {
    return this.#current?.name ?? null;
  }

  /** Registers screen modules. */
  register(...screens) {
    for (const screen of screens) this.#screens.set(screen.name, screen);
  }

  /** Hides the current screen and shows the named one with optional parameters. */
  async show(name, params = {}) {
    const next = this.#screens.get(name);
    if (!next) throw new Error(`Unknown screen: ${name}`);
    if (this.#current) {
      this.#current.unmount?.();
      this.#sectionOf(this.#current).hidden = true;
    }
    this.#current = next;
    const root = this.#sectionOf(next);
    root.hidden = false;
    await next.mount(root, this.#context, params);
  }

  /** Finds or creates the <section> element of a screen. */
  #sectionOf(screen) {
    let section = document.querySelector(`[data-screen="${screen.name}"]`);
    if (!section) {
      section = document.createElement("section");
      section.dataset.screen = screen.name;
      section.className = `screen ${screen.className ?? "menu-screen"}`;
      section.hidden = true;
      document.body.append(section);
    }
    return section;
  }
}
