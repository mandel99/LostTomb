// Tests for the Pharaoh_Text.eng and Pharaoh_MM.eng readers against the real game files.
// Tests skip themselves when the game folder is not installed (see tests/gameFiles.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseTextEng } from "../js/assets/textEng.js";
import { parseMessagesEng } from "../js/assets/messagesEng.js";

/** Group of the main menu labels ("Play Pharaoh/Cleopatra", "Quit", ...). */
const MAIN_MENU_GROUP = 30;
/** Group of the top File menu ("File", "New game", "Load game", ...). */
const FILE_MENU_GROUP = 0;
/** Group of the Options menu ("Options", "Display settings", "Sound settings", ...). */
const OPTIONS_GROUP = 2;
/** Group of the campaign / mission selection labels (CampaignMenu.c uses 293). */
const CAMPAIGN_GROUP = 293;
/** Group of the file-operation messages ("Saving your city", "Load ... file" dialogs). */
const FILE_DIALOG_GROUP = 43;

const textBuffer = gameFile("Pharaoh_Text.eng");
const messageBuffer = gameFile("Pharaoh_MM.eng");

test("Pharaoh_Text.eng: exposes 1000 groups", { skip: !textBuffer }, () => {
  assert.equal(parseTextEng(textBuffer).groupCount, 1000);
});

test("Pharaoh_Text.eng: main menu labels", { skip: !textBuffer }, () => {
  const text = parseTextEng(textBuffer);
  assert.equal(text.get(MAIN_MENU_GROUP, 0), "Play Pharaoh/Cleopatra");
  assert.equal(text.get(MAIN_MENU_GROUP, 1), "Play Pharaoh Demo");
  assert.equal(text.get(MAIN_MENU_GROUP, 3), "Mission Editor");
  assert.equal(text.get(MAIN_MENU_GROUP, 4), "Quit ");
});

test("Pharaoh_Text.eng: File, Options, campaign and dialog groups", { skip: !textBuffer }, () => {
  const text = parseTextEng(textBuffer);
  assert.equal(text.get(FILE_MENU_GROUP, 0), "File");
  assert.equal(text.get(FILE_MENU_GROUP, 1), "New game");
  assert.equal(text.get(OPTIONS_GROUP, 0), "Options");
  assert.equal(text.get(OPTIONS_GROUP, 1), "Display settings");
  assert.equal(text.get(CAMPAIGN_GROUP, 1), "Choose a Mission");
  assert.equal(text.get(FILE_DIALOG_GROUP, 0), "Saving your city");
});

test("Pharaoh_Text.eng: group() matches get() entry by entry", { skip: !textBuffer }, () => {
  const text = parseTextEng(textBuffer);
  const list = text.group(OPTIONS_GROUP);
  assert.equal(list.length, 12);
  list.forEach((label, index) => assert.equal(text.get(OPTIONS_GROUP, index), label));
});

test("Pharaoh_Text.eng: missing group or entry gives empty values", { skip: !textBuffer }, () => {
  const text = parseTextEng(textBuffer);
  assert.equal(text.get(MAIN_MENU_GROUP, 999), "");
  assert.equal(text.get(-1, 0), "");
  assert.equal(text.get(5000, 0), "");
  assert.deepEqual(text.group(5000), []);
});

test("Pharaoh_MM.eng: header reports 1000 record slots", { skip: !messageBuffer }, () => {
  assert.equal(parseMessagesEng(messageBuffer).count, 1000);
});

test("Pharaoh_MM.eng: About record has title, subtitle and content", { skip: !messageBuffer }, () => {
  const about = parseMessagesEng(messageBuffer).get(0);
  assert.equal(about.type, 1);
  assert.equal(about.title, "About Pharaoh");
  assert.equal(about.subtitle, "Copyright Sierra On-line 2000. Version 2.1");
  assert.ok(about.content.startsWith("CREDITS: @L@LCleopatra (BreakAway Games)"));
});

test("Pharaoh_MM.eng: help record for Potter", { skip: !messageBuffer }, () => {
  const potter = parseMessagesEng(messageBuffer).get(1);
  assert.equal(potter.type, 0);
  assert.equal(potter.title, "Potter");
  assert.equal(potter.subtitle, "");
  assert.equal(potter.boxWidth, 30);
  assert.equal(potter.boxHeight, 28);
  assert.ok(potter.content.startsWith("Potters need a supply of clay to function."));
});

test("Pharaoh_MM.eng: animation and sound names", { skip: !messageBuffer }, () => {
  const messages = parseMessagesEng(messageBuffer);
  assert.equal(messages.get(102).animation, "@17");
  assert.equal(messages.get(106).sound, "@18");
  assert.equal(messages.get(106).animation, "");
});

test("Pharaoh_MM.eng: unused and out-of-range ids give null", { skip: !messageBuffer }, () => {
  const messages = parseMessagesEng(messageBuffer);
  assert.equal(messages.get(497), null);
  assert.equal(messages.get(-1), null);
  assert.equal(messages.get(1000), null);
});

test("Pharaoh_MM.eng: 497 records are in use", { skip: !messageBuffer }, () => {
  const messages = parseMessagesEng(messageBuffer);
  let used = 0;
  for (let id = 0; id < messages.count; id++) if (messages.get(id)) used++;
  assert.equal(used, 497);
});
