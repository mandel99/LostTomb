// Tests for the config and save-file readers against the real game files (skipped when the game is not installed).
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseCampaign } from "../js/assets/campaignFile.js";
import { CHOICE_ONLY_MISSION, periodStartScreen } from "../js/sim/campaign.js";
import { parseEventMessages, parseReasonPhrases, REASON_ROW_COUNT, REASON_COLUMN_COUNT } from "../js/assets/eventMessages.js";
import { parseMusic } from "../js/assets/musicFile.js";
import { parseFigureModel, parseBuildingModel } from "../js/assets/modelFiles.js";
import { parseMapDescription } from "../js/assets/mapDescription.js";
import { parseInf } from "../js/assets/iniFiles.js";
import { parseProfile, serializeProfile, createProfile, PROFILE_BYTES } from "../js/assets/profileFile.js";
import { parseHighScores, serializeHighScores, HIGH_SCORE_SLOTS } from "../js/assets/highScores.js";
import { parseSettings, serializeSettings } from "../js/assets/settingsFile.js";

/** Asserts that two byte sequences are identical. */
function assertSameBytes(actual, expected) {
  assert.deepEqual(Buffer.from(actual), Buffer.from(expected));
}

test("campaign.txt: mission names, periods, missions and choices", { skip: !gameFile("campaign.txt") && "no game files" }, () => {
  const campaign = parseCampaign(gameFile("campaign.txt"));
  assert.equal(campaign.missionNames.length, 53);
  assert.equal(campaign.periods.length, 9);
  assert.equal(campaign.periods[0].name, "PREDYNASTIC_PERIOD");
  const missions = campaign.periods.flatMap((period) => period.missions);
  const standalone = missions.filter((mission) => mission.missionId === null);
  assert.equal(missions.length - standalone.length, 53);
  assert.equal(standalone.length, 3);
  assert.equal(missions[0].name, campaign.missionNames[0]);
  assert.equal(missions[0].introMovieId, 200);
  const choices = missions.flatMap((mission) => mission.choices);
  assert.equal(choices.length, 36);
});

test("eventmsg.txt: keyed phrases", { skip: !gameFile("eventmsg.txt") && "no game files" }, () => {
  const phrases = parseEventMessages(gameFile("eventmsg.txt"));
  assert.equal(phrases.size, 601);
  assert.equal(phrases.get("PHRASE_egyptian_city_attacked_title_P"), "Egyptian City Under Attack");
});

test("auto reason phrases.txt: 54 rows of 36 values", { skip: !gameFile("auto reason phrases.txt") && "no game files" }, () => {
  const rows = parseReasonPhrases(gameFile("auto reason phrases.txt"));
  assert.equal(rows.length, REASON_ROW_COUNT);
  assert.ok(rows.every((row) => row.length === REASON_COLUMN_COUNT));
});

test("music.txt: tracks with mission, delay and population ranges", { skip: !gameFile("music.txt") && "no game files" }, () => {
  const tracks = parseMusic(gameFile("music.txt"));
  assert.equal(tracks.length, 1181);
  assert.deepEqual(tracks[0], {
    file: "agbj.mp3",
    tuneKind: "M",
    missionId: 0,
    postTuneDelay: 20,
    minPopulation: 0,
    maxPopulation: 100000,
    ambientAfter: true,
  });
});

test("Figure_model.txt: 110 figure rows and 60 enemy rows", { skip: !gameFile("Figure_model.txt") && "no game files" }, () => {
  const model = parseFigureModel(gameFile("Figure_model.txt"));
  assert.equal(model.figures.length, 110);
  assert.equal(model.enemies.length, 60);
  assert.equal(model.enemies[0].name, "Hyksos Swordsmen");
});

test("Pharaoh_Model_Normal.txt: 237 building rows and 20 house rows", { skip: !gameFile("Pharaoh_Model_Normal.txt") && "no game files" }, () => {
  const model = parseBuildingModel(gameFile("Pharaoh_Model_Normal.txt"));
  assert.equal(model.buildings.length, 237);
  assert.equal(model.houses.length, 20);
  assert.equal(model.houses[0].name, "House 1 - Small Hut");
  assert.equal(model.houses[0].fields.length, 22);
});

test("Maps/Bridges.txt: title and description", { skip: !gameFile("Maps/Bridges.txt") && "no game files" }, () => {
  const map = parseMapDescription(gameFile("Maps/Bridges.txt"));
  assert.equal(map.title, "Bridges");
  assert.ok(map.description.startsWith("Keep an eye on the clock"));
});

test("Language.inf and Pharaoh.ini: key/value sections", { skip: !gameFile("Language.inf") && "no game files" }, () => {
  assert.equal(parseInf(gameFile("Language.inf")).Ident.Title, "Pharaoh");
  assert.equal(parseInf(gameFile("Pharaoh.ini")).Config.CPU, "2810");
});

test("Pharaoh.inf: settings fields and byte-identical round trip", { skip: !gameFile("Pharaoh.inf") && "no game files" }, () => {
  const file = gameFile("Pharaoh.inf");
  const settings = parseSettings(file);
  assert.equal(settings.playerName, "Ptahshepses");
  assert.equal(settings.cdDriveLetter, "D");
  assert.equal(settings.difficulty, 2);
  assert.equal(settings.checkCd, 1);
  assertSameBytes(serializeSettings(settings), file);
  const changed = serializeSettings({ ...settings, difficulty: 3 });
  const diff = [...changed].map((byte, index) => (byte !== new Uint8Array(file)[index] ? index : -1)).filter((i) => i >= 0);
  assert.deepEqual(diff, [552]);
});

test("Save/Khensthoth.dat: profile fields and byte-identical round trip", { skip: !gameFile("Save/Khensthoth.dat") && "no game files" }, () => {
  const file = gameFile("Save/Khensthoth.dat");
  assert.equal(file.byteLength, PROFILE_BYTES);
  const profile = parseProfile(file);
  assert.equal(profile.missionRecords.length, 100);
  assert.equal(profile.missionRecords[0].playerName, "Khensthoth");
  assert.equal(profile.missionRecords[0].score, 72600);
  assert.equal(profile.suffix.length, 12);
  assertSameBytes(serializeProfile(profile), file);
});

test("createProfile: new profile serializes to a full-size profile", () => {
  const profile = createProfile("Tester");
  const bytes = serializeProfile(profile);
  assert.equal(bytes.byteLength, PROFILE_BYTES);
  assertSameBytes(serializeProfile(parseProfile(bytes)), bytes);
});

test("Save/highscore.jas: 100 slots and byte-identical round trip", { skip: !gameFile("Save/highscore.jas") && "no game files" }, () => {
  const file = gameFile("Save/highscore.jas");
  const records = parseHighScores(file);
  assert.equal(records.length, HIGH_SCORE_SLOTS);
  const valid = records.filter((record) => record.valid);
  assert.equal(valid.length, 1);
  assert.equal(valid[0].score, 1302);
  assert.equal(valid[0].name, "Khensthoth");
  assertSameBytes(serializeHighScores(records), file);
});

test("a period that begins with a choice of cities opens the choice screen, the others the briefing", () => {
  assert.equal(periodStartScreen({ missionId: CHOICE_ONLY_MISSION }), "mission-choice");
  assert.equal(periodStartScreen({ missionId: 0 }), "briefing");
});
