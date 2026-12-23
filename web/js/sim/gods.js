/**
 * Gods: blessings, wrath, festivals and the monthly festival outcome.
 * Original owners: game/religion/GodDispatch.c (ReligionManagerCheckBlessingWrathTrigger, the major and minor
 * blessing and wrath handlers, ReligionManagerFestivalMonthlyUpdate, ReligionManagerUpdateDeityMood) and
 * game/religion/GodIds.h. The curses and pyramid helpers in game/religion/GodCurses.c and GodEffects.c are host
 * effects here (see state.godEffects).
 *
 * Inputs: state.city (godHappyAnkhs, godWrathBolts, godMonthsSinceFestival, godDisplayedMoods, kingdomRating,
 * festivalSize, festivalMonthsLeft, festivalWaitA, festivalWaitB, festivalGod, monthsSinceFestival), state.godConfig
 * .godStatus (which gods are enabled), state.rng and state.cityMessages.
 * Host effects (state.godEffects, optional; a missing effect does nothing and returns 0): floodQualityAdd(state,
 * delta) (clamped 0..100 by the host), osirisDoubleFarmYield(state, value), raExportsBonusMonths(state, months),
 * raTradeBonusMonths(state, months), raTradePenaltyMonths(state, months), raNoTradeMonths(state, months),
 * raTradeMinorPenaltyMonths(state, months), enemiesToLeave(state, count), forceRequestResolution(state, count),
 * osirisFloodDestroysFarms(state, value), ptahMajorCurse(state) (returns 1 when industries were destroyed),
 * ptahMinorCurse(state, destroy), ptahMinorBlessing(state), sethStorageCurse(state) (returns 1 when a storage
 * yard had room), sethDestroyStrongestFort(state) (returns 1 when a fort was destroyed), storageYardCount(state),
 * frogPlague(state, strength), hailstorm(state), sinkAllShips(state), destroyBestHouses(state),
 * cityLocustsStart(state), cityStartPlague(state, force), bastMajorBlessing(state), pyramidProgressBand(state),
 * monumentHurryWork(state, months), adjustHouseSentiment(state, amount), spawnCelebrants(state, total).
 */
import { publish } from "./cityMessages.js";
import { clampRating } from "./ratings.js";
import { createCrtRandom, crtRandomNext } from "./random.js";

/** God ids (game/religion/GodIds.h). */
export const God = Object.freeze({ osiris: 0, ra: 1, ptah: 2, seth: 3, bast: 4 });
/** Number of gods. */
export const GOD_COUNT = 5;
/** A god is named the angriest without wrath bolts only when its displayed mood is below this. */
const ANGRY_MOOD_LIMIT = 40;

/**
 * God the religion advisor names (native CityGodsSelectAngriest): the known god with the most wrath bolts, else the one
 * with the lowest displayed mood below 40.
 * @param {ArrayLike<number>} statuses status per god, 0 for an unknown one
 * @param {ArrayLike<number>} wrath wrath bolts per god
 * @param {ArrayLike<number>} moods displayed mood per god
 * @returns {number} god number 1 to 5, 0 for none
 */
export function selectAngriestGod(statuses, wrath, moods) {
  let selected = 0;
  let best = 0;
  for (let god = 0; god < GOD_COUNT; god += 1) {
    if (statuses[god] && (wrath[god] ?? 0) > best) {
      best = wrath[god];
      selected = god + 1;
    }
  }
  if (selected !== 0) return selected;
  best = ANGRY_MOOD_LIMIT;
  for (let god = 0; god < GOD_COUNT; god += 1) {
    if (statuses[god] && (moods[god] ?? 0) < best) {
      best = moods[god] ?? 0;
      selected = god + 1;
    }
  }
  return selected;
}

/** Festival sizes (game/religion/GodIds.h). */
export const Festival = Object.freeze({ none: 0, common: 1, lavish: 2, grand: 3, ofBast: 4 });

/** Message ids of the god outcomes (game/ui/MessageIds.h). */
export const GodMessage = Object.freeze({
  textTemplate: 131, commonFestival: 137, lavishFestival: 138, grandFestival: 139,
  wrathOfOsirisNoFlood: 140, wrathOfPtahNoIndustries: 141, wrathOfPtahIndustriesDestroyed: 142,
  wrathOfSethNoMilitary: 143, wrathOfBast: 144, blessingFromPtahNoRoom: 145, wrathOfOsirisLocusts: 147,
  wrathOfPtahFrogs: 148, wrathOfSethHailstorm: 149, wrathOfRaReputation: 280, wrathOfSethShips: 281,
  osirisIsUpset: 290, raIsUpsetReputation: 291, ptahIsUpset: 292, sethIsUpset: 293, bastIsUpset: 294,
  blessingFromOsiris: 295, blessingFromRaTrade: 296, blessingFromPtahStorageYard: 297, blessingFromSeth: 298,
  blessingFromBast: 299, minorBlessingFromRaReputation: 322, minorBlessingFromPtah: 323,
  minorBlessingFromSeth: 324, smallBlessingFromBast: 325, smallBlessingFromOsiris: 321,
  blessingFromRaReputation: 329, minorBlessingFromRaTrade: 331, wrathOfRaLessTrade: 332, wrathOfRaNoTrade: 333,
  raIsUpsetTrade: 334, wrathOfOsirisPoorerFlood: 341, osirisBlessesYou: 340,
});

/** Text template parameters of the monument hurry messages (ReligionManagerPostMonumentHurry). */
const HURRY_KIND_MAJOR = 594;
const HURRY_KIND_MINOR = 595;
const HURRY_TITLE = 593;
const GOD_NAME_FIRST = 596;
/** Mood and counter limits of the blessing and wrath triggers. */
const MAJOR_BLESSING_ANKHS = 50;
const MONTHS_FOR_MAJOR_BLESSING = 15;
const MINOR_BLESSING_ANKHS = 20;
const MONTHS_FOR_MINOR_BLESSING = 14;
const MAJOR_WRATH_BOLTS = 50;
const MINOR_WRATH_BOLTS = 19;
const MONTHS_FOR_WRATH = 3;
const PARAMETER_COUNT = 15;
const TRADE_MONTHS = 12;
/** Mood changes (ReligionManagerUpdateDeityMood deltas). */
const MOOD_MAJOR_BLESSING = -30;
const MOOD_MINOR_BLESSING = -12;
const MOOD_MAJOR_WRATH = 30;
const MOOD_MINOR_WRATH = 12;
/** Kingdom rating changes of the blessing and wrath effects. */
const KINGDOM_MAJOR_BLESSING = 15;
const KINGDOM_MINOR_BLESSING = 5;
const KINGDOM_MAJOR_WRATH = -15;
const KINGDOM_MINOR_WRATH = -5;

/**
 * Wraps a value into a signed byte (the native int8 store).
 * @param {number} value value to wrap
 * @returns {number} value in -128..127
 */
function i8(value) {
  return (value << 24) >> 24;
}

/**
 * Next value of the CRT random generator used by the god rolls (CrtRandomNext on the shared state.crtRandom).
 * @param {Object} state city state; state.crtRandom is created from state.crtSeed when absent
 * @returns {number} 15-bit random value
 */
export function crtRandom(state) {
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  return crtRandomNext(state.crtRandom);
}

/**
 * Counts down the months of the Ra effects (native CityGodsDecreaseEffectTimers): each timer at zero or above loses one
 * month, so an ended effect rests at -1.
 * @param {Object} city the active city record
 * @returns {void}
 */
export function decreaseGodEffectTimers(city) {
  for (const name of ["raTradeBonusMonths", "raTradePenaltyMonths", "raTradeMinorPenaltyMonths", "raExportsBonusMonths",
    "raNoTradeMonths"]) {
    if (city[name] >= 0) city[name] -= 1;
  }
}

/**
 * Coin flip of the god effects (Coin): an even CRT roll.
 * @param {Object} state city state with rng
 * @returns {boolean} true on heads
 */
function coin(state) {
  return crtRandom(state) % 2 === 0;
}

/**
 * Calls a host effect by name; a missing effect returns 0.
 * @param {Object} state city state with optional godEffects
 * @param {string} name effect name
 * @param {...*} args effect arguments
 * @returns {number} effect result, 0 when missing
 */
function effect(state, name, ...args) {
  return state.godEffects?.[name]?.(state, ...args) ?? 0;
}

/**
 * Posts a god message to the city message table.
 * @param {Object} state city state
 * @param {number} type message id
 * @param {{phrases?: number[]}} [params] message values
 * @returns {void}
 */
function post(state, type, params = {}) {
  if (state.cityMessages) publish(state, type, params);
}

/**
 * Adds a mood delta to a god's displayed mood, wrapping as a byte (ReligionManagerUpdateDeityMood).
 * @param {Object} city city record
 * @param {number} god god id
 * @param {number} delta mood change
 * @returns {void}
 */
export function updateDeityMood(city, god, delta) {
  city.godDisplayedMoods[god] = i8(city.godDisplayedMoods[god] + delta);
}

/**
 * Adds a delta to the flood quality, clamped 0..100 (Int32AddClamped0_100) through the host.
 * @param {Object} state city state
 * @param {number} delta change
 * @returns {void}
 */
function floodQualityAdd(state, delta) {
  effect(state, "floodQualityAdd", delta);
}

/**
 * Posts the monument hurry message for a god: a title, a kind and the god name (ReligionManagerPostMonumentHurry).
 * @param {Object} state city state
 * @param {number} god god id
 * @param {number} kind hurry kind text id
 * @returns {void}
 */
function postMonumentHurry(state, god, kind) {
  const phrases = new Array(PARAMETER_COUNT).fill(0);
  phrases[0] = kind;
  phrases[1] = HURRY_TITLE;
  phrases[8] = GOD_NAME_FIRST + god;
  state.eventPopup = 1;
  post(state, GodMessage.textTemplate, { phrases });
}

/**
 * Festival monthly update (ReligionManagerFestivalMonthlyUpdate): counts the festival waits down, applies the
 * festival sentiment and mood when its wait ends, posts the festival message and resets the festival.
 * @param {Object} state city state
 * @returns {void}
 */
export function festivalMonthlyUpdate(state) {
  const city = state.city;
  if (city.festivalWaitA !== 0) city.festivalWaitA -= 1;
  if (city.festivalWaitB !== 0) city.festivalWaitB -= 1;
  if (city.festivalSize < Festival.common) return;
  city.festivalMonthsLeft -= 1;
  if (city.festivalMonthsLeft > 0) return;
  const god = city.festivalGod;
  if (city.festivalWaitA < 1) {
    switch (city.festivalSize) {
      case Festival.common: effect(state, "adjustHouseSentiment", 6); updateDeityMood(city, god, 1); break;
      case Festival.lavish: effect(state, "adjustHouseSentiment", 10); updateDeityMood(city, god, 2); break;
      case Festival.grand: effect(state, "adjustHouseSentiment", 15); updateDeityMood(city, god, 3); break;
      case Festival.ofBast:
        effect(state, "adjustHouseSentiment", 15);
        for (let other = God.osiris; other < GOD_COUNT; other += 1) {
          if (other !== God.bast) updateDeityMood(city, other, 3);
        }
        break;
      default: break;
    }
  } else if (city.festivalWaitB < 1) {
    let delta = 0;
    switch (city.festivalSize) {
      case Festival.common: delta = 2; updateDeityMood(city, god, 1); break;
      case Festival.lavish: delta = 3; updateDeityMood(city, god, 2); break;
      case Festival.grand: delta = 5; updateDeityMood(city, god, 5); break;
      default: break;
    }
    if (delta !== 0) effect(state, "adjustHouseSentiment", delta);
  }
  state.eventPopup = 1;
  city.monthsSinceFestival = 1;
  city.godMonthsSinceFestival[god] = 0;
  let message = 0;
  if (city.festivalSize === Festival.common) message = GodMessage.commonFestival;
  else if (city.festivalSize === Festival.lavish) message = GodMessage.lavishFestival;
  else if (city.festivalSize === Festival.grand) message = GodMessage.grandFestival;
  if (message !== 0) post(state, message);
  effect(state, "spawnCelebrants", city.festivalSize * 10);
  city.festivalSize = Festival.none;
  city.festivalMonthsLeft = 0;
}

/**
 * Major blessing of a god (ReligionManagerMajorBlessing).
 * @param {Object} state city state
 * @param {number} god god id
 * @returns {void}
 */
function majorBlessing(state, god) {
  const city = state.city;
  switch (god) {
    case God.osiris:
      if (!coin(state)) {
        post(state, GodMessage.osirisBlessesYou);
        floodQualityAdd(state, ((crtRandom(state) % 3) * 5 + 10) * 2);
        return;
      }
      post(state, GodMessage.blessingFromOsiris);
      effect(state, "osirisDoubleFarmYield", 1);
      return;
    case God.ra:
      if (!coin(state)) {
        post(state, GodMessage.blessingFromRaReputation);
        city.kingdomRating = clampRating(city.kingdomRating + KINGDOM_MAJOR_BLESSING);
        return;
      }
      post(state, GodMessage.blessingFromRaTrade);
      effect(state, "raExportsBonusMonths", TRADE_MONTHS);
      return;
    case God.ptah:
      post(state, effect(state, "sethStorageCurse") === 0
        ? GodMessage.blessingFromPtahNoRoom : GodMessage.blessingFromPtahStorageYard);
      return;
    case God.seth:
      post(state, GodMessage.blessingFromSeth);
      effect(state, "enemiesToLeave", 10);
      return;
    default:
      post(state, GodMessage.blessingFromBast);
      effect(state, "bastMajorBlessing");
  }
}

/**
 * Minor blessing of a god (ReligionManagerMinorBlessing). Bast starts a one-month festival.
 * @param {Object} state city state
 * @param {number} god god id
 * @returns {void}
 */
function minorBlessing(state, god) {
  const city = state.city;
  switch (god) {
    case God.osiris:
      post(state, GodMessage.smallBlessingFromOsiris);
      floodQualityAdd(state, (crtRandom(state) % 4) * 5 + 5);
      return;
    case God.ra:
      if (!coin(state)) {
        post(state, GodMessage.minorBlessingFromRaReputation);
        city.kingdomRating = clampRating(city.kingdomRating + KINGDOM_MINOR_BLESSING);
        return;
      }
      post(state, GodMessage.minorBlessingFromRaTrade);
      effect(state, "raTradeBonusMonths", TRADE_MONTHS);
      return;
    case God.ptah:
      post(state, GodMessage.minorBlessingFromPtah);
      effect(state, "ptahMinorBlessing");
      return;
    case God.seth:
      post(state, GodMessage.minorBlessingFromSeth);
      effect(state, "forceRequestResolution", 10);
      return;
    default:
      post(state, GodMessage.smallBlessingFromBast);
      city.festivalSize = Festival.ofBast;
      city.festivalMonthsLeft = 1;
      city.festivalWaitA = 1;
      city.festivalGod = God.osiris;
      festivalMonthlyUpdate(state);
      city.godMonthsSinceFestival[God.ra] = 0;
      city.godMonthsSinceFestival[God.ptah] = 0;
      city.godMonthsSinceFestival[God.seth] = 0;
  }
}

/**
 * Major wrath of a god (ReligionManagerMajorWrath).
 * @param {Object} state city state
 * @param {number} god god id
 * @returns {void}
 */
function majorWrath(state, god) {
  const city = state.city;
  switch (god) {
    case God.osiris:
      if (!coin(state)) {
        post(state, GodMessage.wrathOfOsirisLocusts);
        effect(state, "cityLocustsStart");
        return;
      }
      post(state, GodMessage.wrathOfOsirisNoFlood);
      floodQualityAdd(state, (-2 - (crtRandom(state) % 3)) * 10);
      return;
    case God.ra: {
      const roll = crtRandom(state) % 3;
      if (roll === 0) {
        post(state, GodMessage.wrathOfRaLessTrade);
        effect(state, "raTradePenaltyMonths", TRADE_MONTHS);
        return;
      }
      if (crtRandom(state) % 3 !== 1) {
        post(state, GodMessage.wrathOfRaNoTrade);
        effect(state, "raNoTradeMonths", TRADE_MONTHS);
        return;
      }
      post(state, GodMessage.wrathOfRaReputation);
      city.kingdomRating = clampRating(city.kingdomRating + KINGDOM_MAJOR_WRATH);
      return;
    }
    case God.ptah:
      if (!coin(state)) {
        post(state, GodMessage.wrathOfPtahFrogs);
        effect(state, "frogPlague", 6);
        return;
      }
      post(state, effect(state, "ptahMajorCurse") !== 0
        ? GodMessage.wrathOfPtahIndustriesDestroyed : GodMessage.wrathOfPtahNoIndustries);
      return;
    case God.seth:
      if (!coin(state)) {
        post(state, GodMessage.wrathOfSethHailstorm);
        effect(state, "hailstorm");
        return;
      }
      post(state, GodMessage.wrathOfSethShips);
      effect(state, "sinkAllShips");
      return;
    default:
      post(state, GodMessage.wrathOfBast);
      effect(state, "destroyBestHouses");
  }
}

/**
 * Minor wrath of a god (ReligionManagerMinorWrath).
 * @param {Object} state city state
 * @param {number} god god id
 * @returns {void}
 */
function minorWrath(state, god) {
  const city = state.city;
  switch (god) {
    case God.osiris:
      if (!coin(state)) {
        post(state, GodMessage.wrathOfOsirisPoorerFlood);
        floodQualityAdd(state, (-1 - (crtRandom(state) % 4)) * 5);
        return;
      }
      post(state, GodMessage.osirisIsUpset);
      effect(state, "osirisFloodDestroysFarms", 1);
      return;
    case God.ra:
      if (!coin(state)) {
        post(state, GodMessage.raIsUpsetReputation);
        city.kingdomRating = clampRating(city.kingdomRating + KINGDOM_MINOR_WRATH);
        return;
      }
      post(state, GodMessage.raIsUpsetTrade);
      effect(state, "raTradeMinorPenaltyMonths", TRADE_MONTHS);
      return;
    case God.ptah:
      if (effect(state, "storageYardCount") !== 0) {
        post(state, GodMessage.ptahIsUpset);
        effect(state, "ptahMinorCurse", 1);
        return;
      }
      post(state, GodMessage.wrathOfPtahNoIndustries);
      return;
    case God.seth:
      post(state, effect(state, "sethDestroyStrongestFort") === 0
        ? GodMessage.wrathOfSethNoMilitary : GodMessage.sethIsUpset);
      return;
    default:
      post(state, GodMessage.bastIsUpset);
      effect(state, "cityStartPlague", 1);
  }
}

/**
 * Pyramid-hurry branch of a blessing: a monument hurry replaces the blessing when the pyramid is in progress and
 * the coin comes up.
 * @param {Object} state city state
 * @param {number} god god id
 * @param {boolean} major true for a major blessing
 * @returns {boolean} true when the hurry replaced the blessing
 */
function pyramidHurry(state, god, major) {
  const band = effect(state, "pyramidProgressBand");
  if (major) {
    if (band === 0 || !coin(state)) return false;
    postMonumentHurry(state, god, HURRY_KIND_MAJOR);
    effect(state, "monumentHurryWork", band !== 2 ? 1 : 2);
    return true;
  }
  if (band !== 2 || !coin(state)) return false;
  postMonumentHurry(state, god, HURRY_KIND_MINOR);
  effect(state, "monumentHurryWork", 1);
  return true;
}

/**
 * Applies a god's blessing or wrath when its counters allow it (ReligionManagerCheckBlessingWrathTrigger).
 * The forced value overrides the counters: 1 major blessing, 2 minor blessing, 3 major wrath, 4 minor wrath;
 * -1 evaluates the counters.
 * @param {Object} state city state with godConfig.godStatus, rng, city and cityMessages
 * @param {number} god god id (0..4)
 * @param {number} [forced=-1] forced outcome or -1
 * @returns {void}
 */
export function checkBlessingWrathTrigger(state, god, forced = -1) {
  if (god < 0 || god >= GOD_COUNT || !state.godConfig?.godStatus?.[god]) return;
  const city = state.city;
  const blessing = city.godHappyAnkhs[god];
  const months = city.godMonthsSinceFestival[god];
  if ((blessing === MAJOR_BLESSING_ANKHS && months < MONTHS_FOR_MAJOR_BLESSING && forced === -1) || forced === 1) {
    city.godHappyAnkhs[god] = 0;
    state.eventPopup = 1;
    updateDeityMood(city, god, MOOD_MAJOR_BLESSING);
    if (pyramidHurry(state, god, true)) return;
    majorBlessing(state, god);
    return;
  }
  if ((blessing >= MINOR_BLESSING_ANKHS && months <= MONTHS_FOR_MINOR_BLESSING && forced === -1) || forced === 2) {
    city.godHappyAnkhs[god] = 0;
    state.eventPopup = 1;
    updateDeityMood(city, god, MOOD_MINOR_BLESSING);
    if (pyramidHurry(state, god, false)) return;
    minorBlessing(state, god);
    return;
  }
  if ((city.godWrathBolts[god] === MAJOR_WRATH_BOLTS && months > MONTHS_FOR_WRATH && forced === -1) || forced === 3) {
    city.godWrathBolts[god] = 0;
    state.eventPopup = 1;
    updateDeityMood(city, god, MOOD_MAJOR_WRATH);
    majorWrath(state, god);
    return;
  }
  if ((city.godWrathBolts[god] > MINOR_WRATH_BOLTS && months > MONTHS_FOR_WRATH && forced === -1) || forced === 4) {
    city.godWrathBolts[god] = 0;
    state.eventPopup = 1;
    updateDeityMood(city, god, MOOD_MINOR_WRATH);
    minorWrath(state, god);
  }
}
