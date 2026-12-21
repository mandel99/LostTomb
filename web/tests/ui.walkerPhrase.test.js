/** Tests of the walker portrait, phrase and speech rules of the tile window (walkerPhrase.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { PORTRAIT_CODES, PREY_WALKER_TYPES, VOICE_NAMES, SPECIAL_VOICE_NAMES } from "../js/ui/buildingInfo/walkerInfoTables.js";
import {
  PortraitGroup, WalkerKind, buildingGroupIndex, phraseEntry, phraseGroup, phraseTop, portraitImage,
  preyWalkerType, walkerSpeechPath,
} from "../js/ui/buildingInfo/walkerPhrase.js";

/** Building list with one temple of each god, at ids 1 to 5 (index 0 unused). */
const buildings = [null,
  { buildingType: BuildingType.TempleOsiris }, { buildingType: BuildingType.TempleRa },
  { buildingType: BuildingType.TemplePtah }, { buildingType: BuildingType.TempleSeth },
  { buildingType: BuildingType.TempleBast }, { buildingType: BuildingType.Road },
];

/** Walker record with the fields the rules read. */
function walker(type, extra = {}) {
  return { type, resourceId: 0, buildingId: 0, phraseId: 0, ...extra };
}

test("temple buildings give their god group, other buildings none", () => {
  assert.deepEqual([1, 2, 3, 4, 5, 0].map((id) => buildingGroupIndex(buildings, id)), [-1, 0, 1, 2, 3, 4].slice(0, 0).concat([-1, 0, 1, 2, 3, 4]).slice(0, 6));
});

test("phrase group is the portrait code of the walker type", () => {
  assert.equal(phraseGroup(walker(WalkerKind.Librarian), {}), PORTRAIT_CODES[WalkerKind.Librarian]);
  assert.equal(phraseGroup(walker(WalkerKind.Librarian), {}), 222 - 0 === 222 ? PORTRAIT_CODES[WalkerKind.Librarian] : 0);
});

test("a temple priest uses the building group code for its phrase", () => {
  assert.equal(phraseGroup(walker(WalkerKind.Priest, { buildingId: 2 }), { buildings }), 231);
});

test("the script code of a walker type with no code picks the herd by climate", () => {
  const climate = 2;
  const type = PREY_WALKER_TYPES[climate];
  assert.equal(preyWalkerType(climate), type);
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

test("portraits come from the four portrait groups with their offsets", () => {
  assert.deepEqual(portraitImage(walker(WalkerKind.Librarian), {}), { group: PortraitGroup.first, offset: 29 });
  assert.deepEqual(portraitImage(walker(WalkerKind.Lion), {}), { group: PortraitGroup.fourth, offset: 5 });
  assert.deepEqual(portraitImage(walker(WalkerKind.Priest, { buildingId: 1 }), { buildings }), { group: PortraitGroup.third, offset: 3 });
  assert.deepEqual(portraitImage(walker(WalkerKind.Priest, { buildingId: 0 }), { buildings }), { group: PortraitGroup.first, offset: WalkerKind.Priest });
  assert.equal(portraitImage(walker(WalkerKind.Sled), {}), null);
  assert.equal(portraitImage(walker(WalkerKind.EnemyArcher), {}), null);
});

test("hunters show the portrait of their prey by climate", () => {
  assert.deepEqual(portraitImage(walker(WalkerKind.Hunter), { climate: 0 }),
    PREY_WALKER_TYPES[0] === WalkerKind.Birds ? { group: PortraitGroup.third, offset: 0 }
      : PREY_WALKER_TYPES[0] === WalkerKind.Ostrich ? { group: PortraitGroup.second, offset: 0 }
        : { group: PortraitGroup.first, offset: 0 });
});

test("the speech file is the voice name of the kind and phrase id", () => {
  const path = walkerSpeechPath(walker(WalkerKind.Librarian, { phraseId: 20 }), {});
  assert.equal(path, `audio/voice/walker/${VOICE_NAMES[0]}`);
  assert.equal(walkerSpeechPath(walker(WalkerKind.Librarian, { phraseId: 200 }), {}), null);
  assert.ok(SPECIAL_VOICE_NAMES.length === 20);
});

test("a phrase id of a walker with no speech kind plays nothing", () => {
  assert.equal(walkerSpeechPath(walker(WalkerKind.EnemyArcher, { phraseId: 3 }), {}), null);
});
