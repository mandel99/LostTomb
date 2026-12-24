// A second load over a city that still loads: the abandoned mount must not start its city, and it must not reveal the
// half-built screen of the load that replaced it.
import { test } from "node:test";
import assert from "node:assert/strict";
import { installDomStub } from "./domStub.js";
import { GAME_DIR, gameFile } from "./gameFiles.js";

installDomStub();
const MISSION_PACK = "mission1.pak";

/** A promise with its resolver. */
function deferred() {
  let resolve;
  const promise = new Promise((done) => { resolve = done; });
  return { promise, resolve };
}

test("a city left while its file is still read ends its mount without a running game", { skip: !GAME_DIR || !gameFile(MISSION_PACK) }, async () => {
  const { cityScreen } = await import("../js/ui/screens/cityScreen.js");
  const file = deferred();
  const context = { gameFolder: { readBytes: () => file.promise }, settings: { difficulty: 2 }, ambient: { stop() {} } };
  const mounting = cityScreen.mount({}, context, { missionIndex: 1 });
  cityScreen.unmount();
  file.resolve(gameFile(MISSION_PACK));
  await mounting;
  assert.equal(context.game, undefined);
  assert.equal(context.state, undefined);
});

test("every mount can be left from its first moment", async () => {
  const { cityScreen } = await import("../js/ui/screens/cityScreen.js");
  const context = { gameFolder: { readBytes: () => new Promise(() => {}) }, ambient: { stop() {} } };
  void cityScreen.mount({}, context, { savePath: "Save/a.sav" });
  const first = cityScreen.controller;
  assert.equal(first.signal.aborted, false);
  cityScreen.unmount();
  assert.equal(first.signal.aborted, true);
  void cityScreen.mount({}, context, { savePath: "Save/b.sav" });
  assert.notEqual(cityScreen.controller, first);
  assert.equal(cityScreen.controller.signal.aborted, false);
});

test("the older of two requests for one screen reveals nothing", async () => {
  const saved = { ...globalThis };
  const root = { dataset: { screen: "slow" }, hidden: true, classes: new Set() };
  root.classList = { add: (name) => root.classes.add(name), remove: (name) => root.classes.delete(name) };
  root.querySelectorAll = () => [];
  root.querySelector = () => null;
  root.contains = () => false;
  globalThis.addEventListener = () => {};
  globalThis.requestAnimationFrame = (step) => setTimeout(() => step(0), 1);
  globalThis.ResizeObserver = class { constructor(run) { this.run = run; } observe() { setTimeout(this.run, 1); } disconnect() {} };
  const { querySelector, querySelectorAll } = document;
  document.querySelector = () => root;
  document.querySelectorAll = () => [root];
  try {
    const { ScreenManager } = await import("../js/ui/screenManager.js");
    const waits = [deferred(), deferred()];
    let turn = 0;
    const screens = new ScreenManager({});
    screens.register({ name: "slow", revealWhenMounted: true, mount: () => waits[turn++].promise });
    const first = screens.show("slow");
    const second = screens.show("slow");
    waits[0].resolve();
    await first;
    assert.ok(root.classes.has("preparing"), "the screen still loads for the second request");
    waits[1].resolve();
    await second;
    assert.ok(!root.classes.has("preparing"));
  } finally {
    Object.assign(document, { querySelector, querySelectorAll });
    for (const name of ["addEventListener", "requestAnimationFrame", "ResizeObserver"]) globalThis[name] = saved[name];
  }
});
