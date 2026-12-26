// Tests for the event phrases of the city messages (js/ui/messages/messageText.js) with the installed EVENTMSG.TXT.
import { test } from "node:test";
import assert from "node:assert/strict";
import { parseEventMessages } from "../js/assets/eventMessages.js";
import { EVENT_PHRASE_KEYS } from "../js/assets/eventPhraseKeys.js";
import { createMessageQueue, publish, MessageId } from "../js/sim/cityMessages.js";
import { eventPhrase, formatEventPhrase, messageTexts, titledPlayerName } from "../js/ui/messages/messageText.js";
import { gameFile } from "./gameFiles.js";

const bytes = gameFile("eventmsg.txt");

/** Builds a context with the installed phrases and texts that name their group and entry. @returns {Object} context */
function phraseContext() {
  return { eventMessages: parseEventMessages(bytes), playerName: "Khu", texts: { get: (group, entry) => `<${group}:${entry}>` }, game: { info: { playerTitle: 0, currentPharaoh: 3 } } };
}

test("every event phrase id has its text", { skip: !bytes && "no game files" }, () => {
  const context = phraseContext();
  assert.equal(EVENT_PHRASE_KEYS.length, 601);
  for (let id = 0; id < EVENT_PHRASE_KEYS.length; id += 1) assert.equal(typeof eventPhrase(context, id), "string", EVENT_PHRASE_KEYS[id]);
  assert.equal(eventPhrase(context, 601), null);
});

test("every phrase of the game expands with the tokens of a record", { skip: !bytes && "no game files" }, () => {
  const context = phraseContext();
  const state = { city: { initialRank: 2 }, enemyKind: 1, empire: { cities: [{ nameId: 7 }] } };
  const record = { phrases: [0, 1, -1, 0, 3, 1, 4, 5, -1, 0, 0, 0, 2, 2, 0] };
  for (let id = 0; id < EVENT_PHRASE_KEYS.length; id += 1) {
    const text = formatEventPhrase(context, state, record, id);
    if (eventPhrase(context, id) !== "") assert.ok(text !== "" && !text.includes("[") && !text.includes("undefined"), EVENT_PHRASE_KEYS[id]);
  }
  const texts = messageTexts(context, state, { title: "T", subtitle: "S", content: "[raw]" }, record);
  assert.equal(texts.subtitle, "S");
  assert.notEqual(texts.body, "[raw]");
  assert.equal(messageTexts(context, state, { title: "T", subtitle: "S", content: "[raw]" }, null).body, "[raw]");
});

test("a message posted while a dialog is open waits in the queue", () => {
  const state = { year: 0, month: 0, cityMessages: createMessageQueue({}) };
  const shown = [];
  state.cityMessages.onDialog = (entry) => {
    shown.push(entry.message);
    state.cityMessages.dialogPending = true;
  };
  publish(state, MessageId.Gift, { forcePopup: true, phrases: [1] });
  publish(state, MessageId.Gift, { forcePopup: true, phrases: [2] });
  assert.equal(shown.length, 1);
  assert.equal(state.cityMessages.queue.filter((sequence) => sequence !== 0).length, 1);
});

test("the addressee of a message carries the title of the scenario", () => {
  const context = { playerName: "Khu", texts: { get: (group, entry) => `<${group}:${entry}>` }, game: { info: { playerTitle: 14 } } };
  assert.equal(titledPlayerName(context), "Khu <152:14>");
  context.game.info.playerTitle = 0;
  assert.equal(titledPlayerName(context), "Khu");
});
