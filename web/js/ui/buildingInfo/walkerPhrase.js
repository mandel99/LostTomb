/**
 * Portrait, phrase and speech of the walker shown in the tile window (native InfoWalkerPortraitCode in
 * BuildingInfoInitSupport.c, BuildingInfoWalkerBigImage in WalkerPortrait.c, InfoWalkerSelectionVoice and
 * InfoWalkerVoiceVariant, and the WalkerPhrase text of BuildingInfoContentLive.c). Pure module: no DOM, no I/O.
 */
import { BuildingType } from "../../sim/buildMenu.js";
import { PORTRAIT_CODES, PREY_WALKER_TYPES, VOICE_FOLDER, VOICE_NAMES, SPECIAL_VOICE_NAMES } from "./walkerInfoTables.js";

/** Image groups of the walker portraits (ImageGroups.h: 25, 26, 27 and 711); the native bigPeople bases. */
export const PortraitGroup = Object.freeze({ first: 25, second: 26, third: 27, fourth: 711 });

/** Walker types (walker/WalkerTypeIds.h) that the portrait and phrase rules name. */
export const WalkerKind = Object.freeze({
  DeliveryMan: 4, Warehouseman: 9, Librarian: 30, Priest: 27, Docker: 38, BazaarBuyer: 39, Hunter: 73,
  Birds: 68, Ostrich: 69, Antelope: 70, Shipwreck: 67, FishingBoat: 25, TradeCaravan: 19, TradeShip: 20,
  CaravanDonkey: 21, EnemyArcher: 43, EnemyEliteInfantry: 53, BedouinInfantry: 99, EnemyTransport: 92,
  EnemyWarship: 93, EgyptianWarship: 100, EgyptianTransport: 101, DeliveryBoy: 66, Sled: 86, TombRobber: 24,
  FestivalPriest: 91, Asp: 102, Lion: 103, Scorpion: 104, Zookeeper: 105, Frog: 106, Locust: 107,
  TombArtisan: 108, Mummy: 109,
});

/** Portrait codes with a special meaning (native -1 none, -2 script, -3 building group, -4 resource). */
const CODE_NONE = -1;
const CODE_SCRIPT = -2;
const CODE_BUILDING = -3;
const CODE_RESOURCE = -4;
/** Portrait code of the building group 0 (native 230 + group index, groups 0 to 4). */
const BUILDING_CODE_BASE = 230;
/** Portrait codes of the script case (herd row of birds, ostrich and antelope) and the speech kind of the special voice. */
const SCRIPT_CODES = new Map([[68, 210], [69, 209], [70, 208]]);
const SPECIAL_VOICE_KIND = 108;
/** Speech kind is the portrait code minus this (native image -= 201). */
const VOICE_KIND_OFFSET = 201;
/** Text entry of a phrase: phrase ids from 128 on have no text (native phrase < 128). */
const PHRASE_LIMIT = 128;
/** Phrase lines of the walker window (native WalkerPhrase y): 160 for most kinds, 170 for carriers. */
const PHRASE_TOP = 160;
const CARRIER_PHRASE_TOP = 170;
const CARRIER_KINDS = new Set([WalkerKind.DeliveryMan, WalkerKind.Warehouseman, WalkerKind.Docker]);
const SHIP_KINDS_FROM = WalkerKind.Shipwreck;
const SHIP_KINDS_TO = WalkerKind.Antelope;
const NO_PORTRAIT_KINDS = new Set([WalkerKind.TradeCaravan, WalkerKind.TradeShip, WalkerKind.CaravanDonkey,
  WalkerKind.EnemyTransport, WalkerKind.EnemyWarship, WalkerKind.EgyptianWarship, WalkerKind.EgyptianTransport,
  WalkerKind.BedouinInfantry]);
const ENEMY_KINDS_FROM = WalkerKind.EnemyArcher;
const ENEMY_KINDS_TO = WalkerKind.EnemyEliteInfantry;

/**
 * Temple group of a building (native BuildingGroupIndex): 0 Osiris, 1 Ra, 2 Ptah, 3 Seth, 4 Bast, else -1.
 * @param {Array<object>} buildings building records indexed by id
 * @param {number} buildingId building id of the walker
 * @returns {number} the group index, or -1 for a building that is no temple
 */
export function buildingGroupIndex(buildings, buildingId) {
  switch (buildings?.[buildingId]?.buildingType) {
    case BuildingType.TempleOsiris: case BuildingType.TempleComplexOsiris: return 0;
    case BuildingType.TempleRa: case BuildingType.TempleComplexRa: return 1;
    case BuildingType.TemplePtah: case BuildingType.TempleComplexPtah: return 2;
    case BuildingType.TempleSeth: case BuildingType.TempleComplexSeth: return 3;
    case BuildingType.TempleBast: case BuildingType.TempleComplexBast: return 4;
    default: return -1;
  }
}

/**
 * Walker type of the herd row of the scenario climate (native climate prey rows of the portrait code).
 * @param {number} climate scenario climate (low byte of the climate field)
 * @returns {number} the walker type of the row, or -1 when the climate has no row
 */
export function preyWalkerType(climate) {
  return PREY_WALKER_TYPES[(climate ?? 0) & 255] ?? -1;
}

/**
 * Raw portrait code of a walker type (native infoPortraitCodes entry), -1 for an unknown type.
 * @param {number} type walker type
 * @returns {number} the portrait code
 */
function rawCode(type) {
  return PORTRAIT_CODES[type] ?? CODE_NONE;
}

/**
 * Text group of the phrase of a walker (native InfoWalkerPortraitCode): the portrait code, which is also the text
 * group of the phrase. -1 when the walker has no phrase text.
 * @param {{type: number, resourceId: number, buildingId: number}} walker walker record
 * @param {{buildings?: Array<object>, climate?: number}} ctx buildings and scenario climate
 * @returns {number} the text group, or -1
 */
export function phraseGroup(walker, ctx = {}) {
  let code = rawCode(walker.type);
  if (code > 0) return code;
  if (code === CODE_RESOURCE) {
    code = rawCode(walker.resourceId);
    if (code >= 0 || code < CODE_RESOURCE) return code;
    if (code !== CODE_BUILDING) return CODE_NONE;
  } else if (code === CODE_SCRIPT) {
    const script = preyWalkerType(ctx.climate);
    return SCRIPT_CODES.get(script) ?? CODE_NONE;
  } else if (code !== CODE_BUILDING) {
    return CODE_NONE;
  }
  const group = buildingGroupIndex(ctx.buildings, walker.buildingId);
  return group >= 0 ? BUILDING_CODE_BASE + group : CODE_NONE;
}

/**
 * Text entry of the phrase of a walker (native WalkerPhrase): the phrase id, when it is below 128.
 * @param {{phraseId?: number}} walker walker record
 * @returns {number | null} the entry, or null when the walker has no phrase text
 */
export function phraseEntry(walker) {
  const phrase = walker.phraseId ?? PHRASE_LIMIT;
  return phrase < PHRASE_LIMIT ? phrase : null;
}

/**
 * Top of the phrase line of a walker kind in the walker window, or null when the native window draws no phrase for
 * the kind (ships and enemies, which have their own panels).
 * @param {number} type walker type
 * @returns {number | null} the window y of the phrase line
 */
export function phraseTop(type) {
  if (NO_PORTRAIT_KINDS.has(type) || (type >= ENEMY_KINDS_FROM && type <= ENEMY_KINDS_TO)) return null;
  if ((type >= SHIP_KINDS_FROM && type <= SHIP_KINDS_TO) || type === WalkerKind.FishingBoat) return null;
  if (CARRIER_KINDS.has(type)) return CARRIER_PHRASE_TOP;
  return PHRASE_TOP;
}

/**
 * Portrait image of a walker kind (native BuildingInfoWalkerBigImage) as a group and offset in that group, or null when
 * the window draws no portrait for the kind (the enemy and trade panels and the sled).
 * @param {{type: number, resourceId: number, buildingId: number}} walker walker record
 * @param {{buildings?: Array<object>, climate?: number}} ctx buildings and scenario climate
 * @returns {{group: number, offset: number} | null} the portrait image
 */
export function portraitImage(walker, ctx = {}) {
  const type = walker.type;
  if (NO_PORTRAIT_KINDS.has(type) || (type >= ENEMY_KINDS_FROM && type <= ENEMY_KINDS_TO)) return null;
  if (type === WalkerKind.Sled) return null;
  const first = (offset) => ({ group: PortraitGroup.first, offset });
  switch (type) {
    case WalkerKind.TombRobber: return { group: PortraitGroup.fourth, offset: 3 };
    case WalkerKind.Priest: return priestPortrait(ctx.buildings, walker.buildingId, type);
    case WalkerKind.Librarian: return first(29);
    case WalkerKind.Hunter: {
      const prey = preyWalkerType(ctx.climate);
      if (prey === WalkerKind.Birds) return { group: PortraitGroup.third, offset: 0 };
      if (prey === WalkerKind.Ostrich) return { group: PortraitGroup.second, offset: 0 };
      if (prey === WalkerKind.Antelope) return first(type);
      return first(0);
    }
    case WalkerKind.FestivalPriest: {
      const fallback = walker.resourceId;
      if (fallback !== WalkerKind.Priest) return first(fallback);
      return priestPortrait(ctx.buildings, walker.buildingId, fallback);
    }
    case WalkerKind.Asp: return { group: PortraitGroup.fourth, offset: 4 };
    case WalkerKind.Lion: return { group: PortraitGroup.fourth, offset: 5 };
    case WalkerKind.Scorpion: return { group: PortraitGroup.fourth, offset: 2 };
    case WalkerKind.Zookeeper: return { group: PortraitGroup.fourth, offset: 0 };
    case WalkerKind.Frog: return { group: PortraitGroup.fourth, offset: 6 };
    case WalkerKind.Locust: return { group: PortraitGroup.fourth, offset: 7 };
    case WalkerKind.TombArtisan: return { group: PortraitGroup.fourth, offset: 1 };
    case WalkerKind.Mummy: return { group: PortraitGroup.fourth, offset: 8 };
    default: return first(type);
  }
}

/**
 * Portrait of a priest by the temple it serves (native PriestPortrait): the god's image, or the plain priest image.
 * @param {Array<object>} buildings building records indexed by id
 * @param {number} buildingId temple of the priest
 * @param {number} fallback walker type of the plain priest image
 * @returns {{group: number, offset: number}} the portrait image
 */
function priestPortrait(buildings, buildingId, fallback) {
  switch (buildingGroupIndex(buildings, buildingId)) {
    case 1: return { group: PortraitGroup.third, offset: 3 };
    case 2: return { group: PortraitGroup.third, offset: 2 };
    case 3: return { group: PortraitGroup.third, offset: 4 };
    case 4: return { group: PortraitGroup.third, offset: 1 };
    default: return { group: PortraitGroup.first, offset: fallback };
  }
}

/**
 * Speech file of the walker shown (native InfoWalkerSelectionVoice with InfoWalkerVoiceVariant): the speech kind comes
 * from the portrait code and the variant from the phrase id (a signed byte). No speech gives null.
 * @param {{type: number, resourceId: number, buildingId: number, phraseId?: number}} walker walker record
 * @param {{buildings?: Array<object>, climate?: number}} ctx buildings and scenario climate
 * @returns {string | null} the file path under the game folder, or null when the walker says nothing
 */
export function walkerSpeechPath(walker, ctx = {}) {
  let image = rawCode(walker.type);
  let portraitState = image;
  if (image === CODE_SCRIPT) {
    image = SCRIPT_CODES.get(preyWalkerType(ctx.climate)) ?? image;
  } else {
    if (image === CODE_BUILDING) image = buildingCodeOr(walker, ctx, portraitState);
    if (image === CODE_RESOURCE) {
      image = rawCode(walker.resourceId);
      portraitState = image;
      if (image === CODE_BUILDING) image = buildingCodeOr(walker, ctx, portraitState);
    }
    if (image === CODE_NONE) return null;
  }
  const kind = image - VOICE_KIND_OFFSET;
  const variant = signedByte(walker.phraseId ?? 0);
  if (kind <= 0 || variant < 0) return null;
  const name = kind === SPECIAL_VOICE_KIND ? SPECIAL_VOICE_NAMES[variant] : VOICE_NAMES[variant - 20 + kind * 20];
  return name ? `${VOICE_FOLDER}/${name}` : null;
}

/**
 * Building group code of a walker in the speech lookup: the temple's code, or the given fallback when the walker has
 * no temple group (native `kind<=4 ? 230+kind : walkerPortrait`).
 * @param {{buildingId: number}} walker walker record
 * @param {{buildings?: Array<object>}} ctx buildings
 * @param {number} fallback portrait state to keep
 * @returns {number} the portrait code
 */
function buildingCodeOr(walker, ctx, fallback) {
  const group = buildingGroupIndex(ctx.buildings, walker.buildingId);
  return group >= 0 && group <= 4 ? BUILDING_CODE_BASE + group : fallback;
}

/**
 * Reads a byte as a signed value (native int8_t phrase id).
 * @param {number} value unsigned byte
 * @returns {number} the value from -128 to 127
 */
function signedByte(value) {
  return value > 127 ? value - 256 : value;
}
