/**
 * Persists the chosen game-folder handle in IndexedDB so the player does not
 * have to pick the folder again on every visit.
 */

const DB_NAME = "losttomb-web";
const STORE = "handles";
const KEY = "gameFolder";

/** Opens (and on first use creates) the IndexedDB database. */
function openDb() {
  return new Promise((resolve, reject) => {
    const request = indexedDB.open(DB_NAME, 1);
    request.onupgradeneeded = () => request.result.createObjectStore(STORE);
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error);
  });
}

/** Runs one request against the handle store and resolves with its result. */
async function withStore(mode, makeRequest) {
  const db = await openDb();
  return new Promise((resolve, reject) => {
    const request = makeRequest(db.transaction(STORE, mode).objectStore(STORE));
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error);
  });
}

/** Saves the directory handle of the game folder. */
export function saveFolderHandle(handle) {
  return withStore("readwrite", (store) => store.put(handle, KEY));
}

/** Loads the saved directory handle, or undefined when none was saved. */
export function loadFolderHandle() {
  return withStore("readonly", (store) => store.get(KEY));
}
