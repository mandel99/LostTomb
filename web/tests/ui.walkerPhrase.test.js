/** Tests of the walker portrait, phrase and speech rules of the tile window (walkerPhrase.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { PREY_WALKER_TYPES, VOICE_NAMES, SPECIAL_VOICE_NAMES } from "../js/ui/buildingInfo/walkerInfoTables.js";
import {
  PortraitGroup, WalkerKind, buildingGroupIndex, phraseEntry, phraseGroup, phraseTop, portraitImage,
  preyWalkerType, walkerSpeechPath,
} from "../js/ui/buildingInfo/walkerPhrase.js";

/** Building list: index 0 unused, then the five gods' temples and a road. */
const buildings = [null,
  { buildingType: BuildingType.TempleOsiris }, { buildingType: BuildingType.TempleRa },
  { buildingType: BuildingType.TemplePtah }, { buildingType: BuildingType.TempleSeth },
  { buildingType: BuildingType.TempleBast }, { buildingType: BuildingType.Road },
];

/** Walker record with the fields the rules read. */
function walker(type, extra = {}) {
  return { type, resourceId: 0, buildingId: 0, phraseId: 0, ...extra };
}

test("temples give their god group and other buildings none", () => {
  assert.deepEqual([1, 2, 3, 4, 5, 6].map((id) => buildingGroupIndex(buildings, id)), [0, 1, 2, 3, 4, -1]);
});

test("phrase group of a librarian is its portrait code", () => {
  assert.equal(phraseGroup(walker(WalkerKind.Librarian), {}), 236);
});

test("a priest of a temple takes the building group code for the phrase", () => {
  assert.equal(phraseGroup(walker(WalkerKind.Priest, { buildingId: 2 }), { buildings }), 231);
});

test("prey row of the climate picks the herd type", () => {
  assert.equal(preyWalkerType(2), PREY_WALKER_TYPES[2]);
  assert.equal(preyWalkerType(99), -1);
});

test("the phrase entry is the phrase id below 128 only", () => {
  assert.equal(phraseEntry(walker(WalkerKind.Librarian, { phraseId: 5 })), 5);
  assert.equal(phraseEntry(walker(WalkerKind.Librarian, { phraseId: 200 })), null);
});

test("phrase lines: carriers at 170, ships and enemies none", () => {
  assert.equal(phraseTop(WalkerKind.Docker), 170);
  assert.equal(phraseTop(WalkerKind.Librarian), 160);
  assert.equal(phraseTop(WalkerKind.FishingBoat), null);
  assert.equal(phraseTop(WalkerKind.Antelope), null);
  assert.equal(phraseTop(WalkerKind.EnemyArcher), null);
});

test("portraits come from the portrait groups with their offsets", () => {
  assert.deepEqual(portraitImage(walker(WalkerKind.Librarian), {}), { group: PortraitGroup.first, offset: 29 });
  assert.deepEqual(portraitImage(walker(WalkerKind.Lion), {}), { group: PortraitGroup.fourth, offset: 5 });
  assert.deepEqual(portraitImage(walker(WalkerKind.Priest, { buildingId: 2 }), { buildings }), { group: PortraitGroup.third, offset: 3 });
  assert.deepEqual(portraitImage(walker(WalkerKind.Priest, { buildingId: 6 }), { buildings }), { group: PortraitGroup.first, offset: WalkerKind.Priest });
  assert.equal(portraitImage(walker(WalkerKind.Sled), {}), null);
  assert.equal(portraitImage(walker(WalkerKind.EnemyArcher), {}), null);
});

test("hunters show the portrait of their prey (birds at climate 0)", () => {
  assert.equal(PREY_WALKER_TYPES[0], WalkerKind.Birds);
  assert.deepEqual(portraitImage(walker(WalkerKind.Hunter), { climate: 0 }), { group: PortraitGroup.third, offset: 0 });
});

test("the speech file is the voice name of the kind and phrase id", () => {
  /* Librarian: portrait code 236 gives kind 35; the variant 20 is the first name of that kind (index 35 * 20). */
  const path = walkerSpeechPath(walker(WalkerKind.Librarian, { phraseId: 20 }), {});
  assert.equal(path, `audio/voice/walker/${VOICE_NAMES[35 * 20]}`);
  assert.equal(walkerSpeechPath(walker(WalkerKind.Librarian, { phraseId: 200 }), {}), null);
});

test("zookeepers use the special voice names", () => {
  assert.equal(walkerSpeechPath(walker(WalkerKind.Zookeeper, { phraseId: 3 }), {}), `audio/voice/walker/${SPECIAL_VOICE_NAMES[3]}`);
});

test("a walker type with no speech kind plays nothing", () => {
  assert.equal(walkerSpeechPath(walker(WalkerKind.EnemyArcher, { phraseId: 3 }), {}), null);
});
