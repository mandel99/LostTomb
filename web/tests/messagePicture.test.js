/** Tests of the picture window of a city message (ui/messages/messagePicture.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { installDomStub, stubContext, drawnTexts } from "./domStub.js";
import { MessageSubtype } from "../js/sim/cityMessages.js";
import { ResourceId } from "../js/sim/buildMenu.js";
import { playMessageMovie } from "../js/ui/binkPlayer.js";
import {
  pictureNumber, picturePlace, pictureTextLines, pictureWindowNodes, rememberDialogBody, usesPictureWindow,
} from "../js/ui/messages/messagePicture.js";

installDomStub();

/** Render context with glyph measures for the body. */
const context = () => {
  const base = stubContext({ playerName: "Khufu" });
  base.fonts.measurer = async () => (run) => run.length * 10;
  return base;
};
/** A request record: 5 of the given goods within 6 months. */
const requestRecord = (resource) => ({ type: 40, year: -2500, month: 3, parameter1: 0, phrases: [-1, -1, -1, -1, 5, resource, 6] });

test("only a message with a medium that the queue shows has the picture window", () => {
  assert.equal(usesPictureWindow({ animation: "@17" }, true), true);
  assert.equal(usesPictureWindow({ animation: "@17" }, false), false);
  assert.equal(usesPictureWindow({ animation: null }, true), false);
  assert.equal(pictureNumber("@17"), 17);
  assert.equal(pictureNumber("smk/fire.smk"), null);
});

test("a picture is centred in the black field", () => {
  assert.deepEqual(picturePlace(466, 239), { x: 8, y: 36 });
  assert.deepEqual(picturePlace(401, 200), { x: 40, y: 55 });
});

test("the text lines follow the body place of the last ordinary dialog", () => {
  assert.equal(pictureTextLines(20), 19);
  rememberDialogBody(28 + 48, 32);
  assert.equal(pictureTextLines(20), 13);
  rememberDialogBody(400, 32);
  assert.equal(pictureTextLines(20), 0);
  rememberDialogBody(0, 0);
});

test("a request shows its goods, and the months only while it is unanswered", async () => {
  const layout = { type: 2, subtype: MessageSubtype.Request, animation: "@1", boxHeight: 20 };
  const draw = async (state, resource) => drawnTexts(await pictureWindowNodes(context(), { scenarioEvents: [{ state }] }, layout, requestRecord(resource), { title: "Title", body: "Body text" }));
  const open = await draw(0, ResourceId.Beer);
  assert.ok(open.some(({ text }) => text === "Body"));
  assert.ok(open.some(({ text }) => text === "Khufu"));
  assert.ok(open.some(({ text }) => text === "500"));
  assert.ok(open.some(({ text, x }) => text === `23/${ResourceId.Beer}` && Number(x) === 100));
  assert.ok(open.some(({ text }) => text.startsWith("12/2")));
  const answered = await draw(2, ResourceId.Weapons);
  assert.ok(answered.some(({ text }) => text === "5"));
  assert.ok(answered.some(({ text }) => text === `23/${ResourceId.Weapons + 54}`));
  assert.ok(!answered.some(({ text }) => text.startsWith("12/2")));
});

test("a movie that the game folder does not hold leaves the field black", async () => {
  const asked = [];
  const gameFolder = { tryReadBytes: async (path) => { asked.push(path); return null; } };
  const field = { isConnected: true };
  assert.equal(await playMessageMovie(field, { gameFolder }, "smk\\Quake.smk"), false);
  assert.deepEqual(asked, ["smk\\Quake.smk"]);
});

test("the addressee follows the width of the year alone, with the title of the scenario", async () => {
  const layout = { type: 2, subtype: MessageSubtype.Request, animation: "@1", boxHeight: 20 };
  const game = { ...context(), game: { info: { playerTitle: 14 } } };
  const drawn = drawnTexts(await pictureWindowNodes(game, { scenarioEvents: [] }, layout, requestRecord(ResourceId.Beer), { title: "Title", body: "Body" }));
  const year = drawn.find(({ text }) => text.trimStart().startsWith("2500"));
  const to = drawn.find(({ text }) => text.startsWith("63/5"));
  assert.equal(Number(to.x), 90 + year.text.length * 10 + 10);
  assert.ok(drawn.some(({ text }) => text.startsWith("Khufu 152/14")));
});
