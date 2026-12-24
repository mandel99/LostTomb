/**
 * Still picture of a screen, for a window that the original draws over the screen without redrawing it.
 */

/**
 * Copies a screen section with the pixels of its canvases; the copy takes no input.
 * @param {HTMLElement} root section of the screen
 * @returns {HTMLElement} element that shows the screen as it is now
 */
export function screenPicture(root) {
  const copy = root.cloneNode(true);
  const canvases = root.querySelectorAll("canvas");
  copy.querySelectorAll("canvas").forEach((canvas, index) => {
    if (canvas.width > 0 && canvas.height > 0) canvas.getContext("2d").drawImage(canvases[index], 0, 0);
  });
  copy.removeAttribute("data-screen");
  copy.inert = true;
  const holder = document.createElement("div");
  holder.className = "city-backdrop";
  holder.append(copy);
  return holder;
}
