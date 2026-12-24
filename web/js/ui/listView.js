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
  #visibleRows;
  #exclusiveFocus;
  /** Row under the pointer (-1 when none). */
  #focusedIndex = -1;
  /** True while a button that belongs to the list's window is under the pointer. */
  #buttonFocused = false;

  /**
   * `renderItem(item)` returns the row content; `onSelect(item, index)` fires on selection,
   * `onActivate(item, index)` on double click or Enter. Only `visibleRows` rows from the first visible one are drawn.
   * With `exclusiveFocus` the selected row is drawn white only while no row or button is under the pointer
   * (MapSelectionListDraw); without it the row under the pointer turns white beside it (UiProfileRowsDrawLive).
   */
  constructor({ renderItem = (item) => String(item), onSelect = () => {}, onActivate = () => {}, label = "", visibleRows = Infinity, exclusiveFocus = false } = {}) {
    this.#visibleRows = visibleRows;
    this.#exclusiveFocus = exclusiveFocus;
    this.renderItem = renderItem;
    this.#onSelect = onSelect;
    this.#onActivate = onActivate;
    this.element = el("ul", { class: "list-view", role: "listbox", tabindex: "0", "aria-label": label });
    this.element.addEventListener("keydown", (event) => this.#handleKey(event));
    this.element.addEventListener("scroll", () => this.#hideOutsideRows());
  }

  /** Tells the list that a button of its window is (or is no longer) under the pointer. */
  setButtonFocused(focused) {
    this.#buttonFocused = focused;
    this.#updateFonts();
  }

  /** Writes each row in the white font when it is highlighted, else in the list font. */
  #updateFonts() {
    const focused = this.#focusedIndex >= 0 || this.#buttonFocused;
    [...this.element.children].forEach((row, index) => {
      const selected = index === this.#selectedIndex && !(this.#exclusiveFocus && focused);
      const font = selected || index === this.#focusedIndex ? "White" : "Green";
      if (row.dataset.font !== font) row.dataset.font = font;
    });
  }

  /** Keeps the rows before the first and after the last visible one out of the frame's margins. */
  #hideOutsideRows() {
    const rows = [...this.element.children];
    if (rows.length === 0 || this.#visibleRows === Infinity) return;
    const height = rows[0].getBoundingClientRect().height;
    const first = height > 0 ? Math.round(this.element.scrollTop / height) : 0;
    rows.forEach((row, index) => row.classList.toggle("outside", index < first || index >= first + this.#visibleRows));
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
            onpointerenter: () => this.#focusRow(index),
            onpointerleave: () => this.#focusRow(-1),
          },
          this.renderItem(item),
        ),
      ),
    );
    this.#selectedIndex = -1;
    this.#focusedIndex = -1;
    if (selectedIndex >= 0 && selectedIndex < items.length) this.select(selectedIndex, { silent: true });
    this.#updateFonts();
    this.#hideOutsideRows();
  }

  /** Marks the row under the pointer (-1 for none). */
  #focusRow(index) {
    this.#focusedIndex = index;
    this.#updateFonts();
  }

  /** Selects the row at `index`, scrolls it into view and notifies the owner. */
  select(index, { silent = false } = {}) {
    if (index < 0 || index >= this.#items.length) return;
    this.element.children[this.#selectedIndex]?.removeAttribute("aria-selected");
    this.#selectedIndex = index;
    const row = this.element.children[index];
    row.setAttribute("aria-selected", "true");
    this.#updateFonts();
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
