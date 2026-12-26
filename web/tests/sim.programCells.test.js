/** What a new game on a map takes over from the game the program ran before (newGame.js, PROGRAM_CHUNKS). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { SAVED_CHUNK_TABLE } from "../js/assets/savedChunkTable.js";
import { captureMap, resetMap } from "../js/sim/editor/mapDocument.js";
import { MESSAGE_PHRASES_AT, MESSAGE_RECORD_SIZE, MessageRecordField } from "../js/sim/cityMessages.js";
import { newGameFromMap, PROGRAM_CHUNKS } from "../js/sim/newGame.js";

/** Value of the bytes the game before left. */
const LEFT_OVER = 7;

/** An empty map of the first size. */
function emptyMap() {
  const sections = {};
  for (const [name, , size, count] of SAVED_CHUNK_TABLE) sections[name] = { name, data: new Uint8Array(size * count) };
  const parsed = { format: "save", sections };
  return resetMap(captureMap({ parsed, state: {}, grids: {}, cameraCell: () => ({ row: 0, column: 0 }) }), 0);
}

/** The program chunks of a game that filled every byte of them. */
function leftOver() {
  return Object.fromEntries(SAVED_CHUNK_TABLE.filter(([name]) => PROGRAM_CHUNKS.includes(name))
    .map(([name, , size, count]) => [name, new Uint8Array(size * count).fill(LEFT_OVER)]));
}

test("every program chunk is a chunk of the saved game", () => {
  const names = SAVED_CHUNK_TABLE.map(([name]) => name);
  assert.deepEqual(PROGRAM_CHUNKS.filter((name) => !names.includes(name)), []);
});

test("a new game keeps the counters and lists the setup leaves alone", () => {
  const { sections } = newGameFromMap(emptyMap(), { difficulty: 2, carried: leftOver() });
  for (const name of ["walkerSequence", "burningList", "wellList", "serviceVisits", "industryTotal", "invasionSequence"]) {
    assert.ok(sections[name].data.every((byte) => byte === LEFT_OVER), name);
  }
  const first = newGameFromMap(emptyMap(), { difficulty: 2 }).sections;
  assert.ok(first.serviceVisits.data.every((byte) => byte === 0));
});

test("the message reset clears the type and unsets the phrase of an old record, its other fields stay", () => {
  const { data } = newGameFromMap(emptyMap(), { difficulty: 2, carried: leftOver() }).sections.messages;
  const view = new DataView(data.buffer, data.byteOffset + MESSAGE_RECORD_SIZE);
  assert.equal(view.getInt16(MessageRecordField.type.offset, true), 0);
  assert.equal(view.getInt16(MESSAGE_PHRASES_AT, true), -1);
  assert.equal(view.getUint8(MessageRecordField.month.offset), LEFT_OVER);
});
