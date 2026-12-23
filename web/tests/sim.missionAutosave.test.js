// Tests for the automatic mission save (js/sim/missionAutosave.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { SaveWord, dueMissionSave } from "../js/sim/missionAutosave.js";
import { RunKind } from "../js/sim/missionEnd.js";

const run = (kind, autosave = 0) => ({ kind, autosave, playerName: "Kheops" });

test("a family mission writes its replay save after the first tick, once", () => {
  const city = { cityStateWord: SaveWord.newMission };
  assert.deepEqual(dueMissionSave(city, run(RunKind.family, 1)), { path: "Save/Kheops/autosave_replay.sav", family: true });
  assert.equal(dueMissionSave(city, run(RunKind.family)), null);
});

test("January and July write the history save unless the setting blocks it", () => {
  const city = { cityStateWord: SaveWord.due };
  assert.equal(dueMissionSave(city, run(RunKind.family, 1)), null);
  assert.equal(city.cityStateWord, SaveWord.due);
  assert.equal(dueMissionSave(city, run(RunKind.family)).path, "Save/Kheops/autosave_history.sav");
});

test("other runs write autosave.sav", () => {
  assert.deepEqual(dueMissionSave({ cityStateWord: SaveWord.due }, run(RunKind.single)), { path: "Save/Kheops/autosave.sav", family: false });
});
