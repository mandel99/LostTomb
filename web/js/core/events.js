/**
 * Minimal publish/subscribe bus used to decouple simulation, UI and rendering.
 */
export class EventBus {
  #listeners = new Map();

  /** Registers a handler for an event name; returns a function that removes it. */
  on(name, handler) {
    if (!this.#listeners.has(name)) this.#listeners.set(name, new Set());
    this.#listeners.get(name).add(handler);
    return () => this.#listeners.get(name)?.delete(handler);
  }

  /** Calls every handler registered for the event name with the payload. */
  emit(name, payload) {
    for (const handler of this.#listeners.get(name) ?? []) handler(payload);
  }
}
