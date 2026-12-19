/**
 * Modal message boxes built on the native <dialog> element.
 * Original owners: game/ui/MenuDialog.c, MessageBox.c, FileDialogConfirm.c.
 */
import { el } from "./dom.js";

/** Shows a modal dialog with the given buttons; resolves with the chosen button's value. */
function showModal({ title, body, buttons }) {
  return new Promise((resolve) => {
    const dialog = el(
      "dialog",
      { class: "message-box" },
      title ? el("h2", {}, title) : null,
      body ? el("p", {}, body) : null,
      el(
        "div",
        { class: "dialog-buttons" },
        buttons.map(({ label, value }) =>
          el("button", { type: "button", onclick: () => dialog.close(String(value)) }, label),
        ),
      ),
    );
    // Escape closes with an empty return value, which maps to the cancel button.
    dialog.addEventListener("close", () => {
      dialog.remove();
      const chosen = buttons.find((b) => String(b.value) === dialog.returnValue);
      resolve(chosen ? chosen.value : buttons.at(-1).value);
    });
    document.body.append(dialog);
    dialog.showModal();
  });
}

/** Asks a yes/no question; resolves true for yes. `labels` come from the game texts. */
export function confirmDialog(title, body, labels = { yes: "Yes", no: "No" }) {
  return showModal({
    title,
    body,
    buttons: [
      { label: labels.yes, value: true },
      { label: labels.no, value: false },
    ],
  });
}

/** Shows an information message with a single OK button. */
export function messageDialog(title, body, okLabel = "OK") {
  return showModal({ title, body, buttons: [{ label: okLabel, value: true }] });
}
