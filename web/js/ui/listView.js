/**
 * Scrollable single-selection list (profiles, maps, saves, high scores).
 * Replaces the original scroll arrows/scrollbar logic with native scrolling;
 * arrow keys, Home/End and Enter work through standard focus handling.
 */
import { el } from "./dom.js";

export class ListView {
  #items = [];
  #selectedIndex = -1;
  #onSelect;
  #onActivate;

  /**
   * `renderItem(item)` returns the row content; `onSelect(item, index)` fires on selection,
   * `onActivate(item, index)` on double click or Enter.
   */
  constructor({ renderItem = (item) => String(item), onSelect = () => {}, onActivate = () => {}, label = "" } = {}) {
    this.renderItem = renderItem;
    this.#onSelect = onSelect;
    this.#onActivate = onActivate;
    this.element = el("ul", { class: "list-view", role: "listbox", tabindex: "0", "aria-label": label });
    this.element.addEventListener("keydown", (event) => this.#handleKey(event));
  }

  /** The currently selected item, or undefined. */
  get selected() {
    return this.#items[this.#selectedIndex];
  }

  /** Index of the selected item (-1 when none). */
  get selectedIndex() {
    return this.#selectedIndex;
  }

  /** Replaces the list contents and keeps the selection index when still valid. */
  setItems(items, selectedIndex = this.#selectedIndex) {
    this.#items = items;
    this.element.replaceChildren(
      ...items.map((item, index) =>
        el(
          "li",
          {
            role: "option",
            onclick: () => this.select(index),
            ondblclick: () => this.#onActivate(item, index),
          },
          this.renderItem(item),
        ),
      ),
    );
    this.#selectedIndex = -1;
    if (selectedIndex >= 0 && selectedIndex < items.length) this.select(selectedIndex, { silent: true });
  }

  /** Selects the row at `index`, scrolls it into view and notifies the owner. */
  select(index, { silent = false } = {}) {
    if (index < 0 || index >= this.#items.length) return;
    this.element.children[this.#selectedIndex]?.removeAttribute("aria-selected");
    this.#selectedIndex = index;
    const row = this.element.children[index];
    row.setAttribute("aria-selected", "true");
    row.scrollIntoView({ block: "nearest" });
    if (!silent) this.#onSelect(this.#items[index], index);
  }

  /** Keyboard navigation: arrows move, Home/End jump, Enter activates. */
  #handleKey(event) {
    const last = this.#items.length - 1;
    const moves = {
      ArrowDown: Math.min(last, this.#selectedIndex + 1),
      ArrowUp: Math.max(0, this.#selectedIndex - 1),
      Home: 0,
      End: last,
    };
    if (event.key in moves) {
      event.preventDefault();
      this.select(moves[event.key]);
    } else if (event.key === "Enter" && this.selected !== undefined) {
      this.#onActivate(this.selected, this.#selectedIndex);
    }
  }
}
