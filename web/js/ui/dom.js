/**
 * Small DOM helpers so screens can build markup declaratively without a framework.
 */
import { whenPainted } from "./paintGate.js";

/** Class of freshly rendered parts that wait for their pictures. */
const RENDERING = "rendering";

/**
 * Creates an element: `el("button", { class: "x", onclick }, "Label", child...)`.
 * Attributes starting with "on" become event listeners; `dataset` and `hidden`/`disabled` are supported.
 */
export function el(tag, attributes = {}, ...children) {
  const node = document.createElement(tag);
  for (const [key, value] of Object.entries(attributes)) {
    if (value === undefined || value === null || value === false) continue;
    if (key.startsWith("on")) node.addEventListener(key.slice(2), value);
    else if (key === "dataset") Object.assign(node.dataset, value);
    else if (key === "class") node.className = value;
    else if (value === true) node.setAttribute(key, "");
    else node.setAttribute(key, value);
  }
  node.append(...children.flat(Infinity).filter((c) => c !== null && c !== undefined && c !== false));
  return node;
}

/** Replaces all children of `parent` with the given nodes. */
export function render(parent, ...children) {
  const nodes = children.flat().filter(Boolean);
  // New parts stay invisible until all their game pictures are drawn, then appear together.
  const parts = nodes.filter((node) => node instanceof Element);
  for (const part of parts) part.classList.add(RENDERING);
  parent.replaceChildren(...nodes);
  if (parts.length) whenPainted(parent).then(() => parts.forEach((part) => part.classList.remove(RENDERING)));
}

/** Creates a standard menu button. */
export function button(label, onclick, { disabled = false, hidden = false, className = "" } = {}) {
  return el("button", { type: "button", class: className || null, onclick, disabled, hidden }, label);
}

/**
 * Places an element in a `.native-frame` (the 640 x 480 area the original draws its menus in).
 * `x`, `y`, `width` and `height` are game pixels; the frame scales them with the menu picture.
 */
export function place(element, x, y, width, height) {
  element.style.setProperty("--x", x);
  element.style.setProperty("--y", y);
  if (width !== undefined) element.style.setProperty("--w", width);
  if (height !== undefined) element.style.setProperty("--h", height);
  return element;
}
