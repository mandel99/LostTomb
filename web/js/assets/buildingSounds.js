/**
 * Sounds of the building types: the sound that opens the info window and the sounds that a tile of the building may make on
 * the city map. Files are names inside audio/wavs, without the extension.
 *
 * Original owner: game/runtime/BuildingSoundFiles.c (BuildingSoundFilesInitialize: mode 0 sets the info sound, the last one
 * wins; mode 1 adds a map sound, at most three).
 */
import { BuildingType } from "../sim/buildMenu.js";
import { SOLDIER_TYPES } from "../sim/military/soldiers.js";

/** Folder and extension of the sound files. */
const SOUND_FOLDER = "audio/wavs/";
const SOUND_EXTENSION = ".wav";
/** Building type whose sounds a fort takes, by its subtype (the walker type of its soldiers). */
const FORT_SOUND_TYPES = Object.freeze({
  [SOLDIER_TYPES.charioteer]: BuildingType.FortCharioteers,
  [SOLDIER_TYPES.archer]: BuildingType.FortArchers,
  [SOLDIER_TYPES.infantry]: BuildingType.FortInfantry,
});

/** Sounds per building type: `info` opens the info window, `map` lists the sounds of its tiles. */
const BUILDING_SOUNDS = Object.freeze({
  [BuildingType.Plaza]: { info: "plaza1_r", map: ["plaza1"] },
  [BuildingType.Gardens]: { info: "park_r", map: ["park1", "park2", "park3"] },
  [BuildingType.SmallStatue]: { info: "statue1_r", map: ["statue1"] },
  [BuildingType.MediumStatue]: { info: "statue2_r", map: ["statue2"] },
  [BuildingType.LargeStatue]: { info: "statue3_r", map: ["statue3"] },
  [BuildingType.Irrigation]: { info: "irrigation_r", map: ["irrigation"] },
  [BuildingType.WaterLift]: { info: "waterwheel_r", map: ["waterwheel"] },
  [BuildingType.Well]: { info: "well_r", map: ["well"] },
  [BuildingType.WaterSupply]: { info: "cistern_r", map: ["well"] },
  [BuildingType.PoliceStation]: { info: "police_r", map: ["police"] },
  [BuildingType.Firehouse]: { info: "fireman_r", map: ["fireman"] },
  [BuildingType.ArchitectPost]: { info: "eng_r", map: ["eng"] },
  [BuildingType.MudWall]: { info: "wall1_r", map: ["wall1"] },
  [BuildingType.BrickWall]: { info: "wall2_r", map: ["wall2"] },
  [BuildingType.Wall]: { info: "wall3_r", map: ["wall3"] },
  [BuildingType.MudGatehouse]: { info: "gate1_r", map: ["gate1"] },
  [BuildingType.BrickGatehouse]: { info: "gate1_r", map: ["gate1"] },
  [BuildingType.Gatehouse]: { info: "gate1_r", map: ["gate1"] },
  [BuildingType.MudTower]: { info: "tower1_r", map: ["tower1"] },
  [BuildingType.Tower]: { info: "tower2_r", map: ["tower2"] },
  [BuildingType.BrickTower]: { info: "tower3_r", map: ["tower3"] },
  [BuildingType.Recruiter]: { info: "barrack_r", map: ["barrack"] },
  [BuildingType.MilitaryAcademy]: { info: "academy1_r", map: ["academy1"] },
  [BuildingType.FortInfantry]: { info: "f_infantry_r", map: ["f_infantry"] },
  [BuildingType.FortArchers]: { info: "f_archer_r", map: ["f_archer"] },
  [BuildingType.FortCharioteers]: { info: "f_chariot_r", map: ["f_chariot"] },
  [BuildingType.Bandstand]: { info: "music_r", map: ["music"] },
  [BuildingType.Booth]: { info: "juggler_r", map: ["juggler"] },
  [BuildingType.SenetHouse]: { info: "bullfight_r", map: ["bullfight"] },
  [BuildingType.Zoo]: { info: "zoo_r", map: ["bullfight", "zoo_r"] },
  [BuildingType.Pavilion]: { info: "dance_r", map: ["dance"] },
  [BuildingType.Conservatory]: { info: "music_school_r", map: ["music_school"] },
  [BuildingType.JugglerSchool]: { info: "juggler_school_r", map: ["juggler_school"] },
  [BuildingType.BullfightSchool]: { info: "bullfight_school_r", map: ["bullfight_school"] },
  [BuildingType.DanceSchool]: { info: "dance_school_r", map: ["dance_school"] },
  [BuildingType.Mortuary]: { info: "embalm_r", map: ["embalm"] },
  [BuildingType.Physician]: { info: "doctor_r", map: ["doctor"] },
  [BuildingType.Apothecary]: { info: "apothecary_r", map: ["apothecary"] },
  [BuildingType.Dentist]: { info: "dentist_r", map: ["dentist"] },
  [BuildingType.ScribalSchool]: { info: "school_scribe_r", map: ["school_scribe"] },
  [BuildingType.Library]: { info: "school_scholar_r", map: ["school_scholar"] },
  [BuildingType.ShrineOsiris]: { info: "tem_osiris_r", map: ["shr_osiris"] },
  [BuildingType.ShrineRa]: { info: "tem_ra_r", map: ["shr_ra"] },
  [BuildingType.ShrinePtah]: { info: "tem_ptah_r", map: ["shr_ptah"] },
  [BuildingType.ShrineSeth]: { info: "tem_seth_r", map: ["shr_seth"] },
  [BuildingType.ShrineBast]: { info: "tem_bast_r", map: ["shr_bast"] },
  [BuildingType.TempleOsiris]: { info: "tem_osiris_r", map: ["tem_osiris_s"] },
  [BuildingType.TempleRa]: { info: "tem_ra_r", map: ["tem_ra_s"] },
  [BuildingType.TemplePtah]: { info: "tem_ptah_r", map: ["tem_ptah_s"] },
  [BuildingType.TempleSeth]: { info: "tem_seth_r", map: ["tem_seth_s"] },
  [BuildingType.TempleBast]: { info: "tem_bast_r", map: ["tem_bast_s"] },
  [BuildingType.TempleComplexOsiris]: { info: "tem_osiris_r", map: ["tem_osirus_l"] },
  [BuildingType.TempleComplexRa]: { info: "tem_ra_r", map: ["tem_ra_l"] },
  [BuildingType.TempleComplexPtah]: { info: "tem_ptah_r", map: ["tem_ptah_l"] },
  [BuildingType.TempleComplexSeth]: { info: "tem_seth_r", map: ["tem_seth_l"] },
  [BuildingType.TempleComplexBast]: { info: "tem_bast_r", map: ["tem_bast_l"] },
  [BuildingType.Bazaar]: { info: "market_r", map: ["market1"] },
  [BuildingType.BazaarUp]: { info: "market_r", map: ["market2"] },
  [BuildingType.PersonalMansion]: { info: "gov_man1_r", map: ["gov_man1"] },
  [BuildingType.FamilyMansion]: { info: "gov_man2_r", map: ["gov_man2"] },
  [BuildingType.DynastyMansion]: { info: "gov_man3_r", map: ["gov_man3"] },
  [BuildingType.Courthouse]: { info: "court_r", map: ["court"] },
  [BuildingType.CarpentersGuild]: { info: "lo_carpenter_r", map: ["lo_carpenter"] },
  [BuildingType.BricklayersGuild]: { info: "lo_brick_r", map: ["lo_brick"] },
  [BuildingType.StonemasonsGuild]: { info: "lo_stone_r", map: ["lo_stone", "lo_stone", "lo_stone"] },
  [BuildingType.ArtisansGuild]: { info: "artisans_r", map: ["artisans_r"] },
  [BuildingType.LampMaker]: { info: "lampmaker_r", map: ["lampmaker_r"] },
  [BuildingType.PaintMaker]: { info: "paintmaker_r", map: ["paintmaker_r"] },
  [BuildingType.HuntingLodge]: { info: "lo_hunt_r", map: ["lo_hunt"] },
  [BuildingType.Shipwright]: { info: "shipyrd_r", map: ["shipyrd"] },
  [BuildingType.FishingWharf]: { info: "fishwharf_r", map: ["fishwharf"] },
  [BuildingType.TransportWharf]: { info: "transwharf_r", map: ["transwharf"] },
  [BuildingType.WarshipWharf]: { info: "warwharf_r", map: ["warwharf"] },
  [BuildingType.Dock]: { info: "dock1_r", map: ["dock1"] },
  [BuildingType.FerryLanding]: { info: "ferry_land_r", map: ["ferry_land"] },
  [BuildingType.Granary]: { info: "granary1_r", map: ["granary1"] },
  [BuildingType.StorageYard]: { info: "warehouse1_r", map: ["warehouse1"] },
  [BuildingType.StorageRoom]: { info: "storage_r", map: ["storage"] },
  [BuildingType.ClayPit]: { info: "clay_r", map: ["clay", "clay"] },
  [BuildingType.GoldMine]: { info: "gold_r", map: ["gold"] },
  [BuildingType.CopperMine]: { info: "gold_r", map: ["gold"] },
  [BuildingType.GemstoneMine]: { info: "gem_r", map: ["gem"] },
  [BuildingType.StoneQuarry]: { info: "stone_r", map: ["stone"] },
  [BuildingType.SandstoneQuarry]: { info: "stone_r", map: ["stone"] },
  [BuildingType.LimestoneQuarry]: { info: "marble_r", map: ["marble"] },
  [BuildingType.GraniteQuarry]: { info: "granite_r", map: ["granite"] },
  [BuildingType.WoodCutter]: { info: "lumber_r", map: ["lumber"] },
  [BuildingType.Brewery]: { info: "brewery_r", map: ["brewery"] },
  [BuildingType.Potter]: { info: "pottery_r", map: ["pottery"] },
  [BuildingType.Weaver]: { info: "weaver_r", map: ["weaver"] },
  [BuildingType.Jeweler]: { info: "jewelry_r", map: ["jewelry"] },
  [BuildingType.PapyrusMaker]: { info: "paper_r", map: ["paper"] },
  [BuildingType.Weaponsmith]: { info: "weapon_r", map: ["weapon"] },
  [BuildingType.ChariotMaker]: { info: "chariot_r", map: ["chariot"] },
  [BuildingType.Brickworks]: { info: "brick_r", map: ["brick"] },
  [BuildingType.TaxCollector]: { info: "taxfarm_r", map: ["taxfarm"] },
  [BuildingType.TaxCollectorUp]: { info: "taxfarm_r", map: ["taxfarm"] },
  [BuildingType.GrainFarm]: { info: "wheatfarm_r", map: ["wheatfarm"] },
  [BuildingType.BarleyFarm]: { info: "barleyfarm_r", map: ["barleyfarm"] },
  [BuildingType.PomegranatesFarm]: { info: "pomfarm_r", map: ["pomfarm"] },
  [BuildingType.FlaxFarm]: { info: "flaxfarm_r", map: ["flaxfarm"] },
  [BuildingType.HennaFarm]: { info: "flaxfarm_r", map: ["flaxfarm"] },
  [BuildingType.LettuceFarm]: { info: "lettucefarm_r", map: ["lettucefarm"] },
  [BuildingType.ChickpeasFarm]: { info: "chickfarm_r", map: ["chickfarm"] },
  [BuildingType.ReedGatherer]: { info: "reedfarm_r", map: ["reedfarm"] },
  [BuildingType.WorkCamp]: { info: "peasant_r", map: ["peasant"] },
  [BuildingType.FigFarm]: { info: "figfarm_r", map: ["figfarm"] },
  [BuildingType.CattleRanch]: { info: "cowfarm_r", map: ["cowfarm"] },
  [BuildingType.VillagePalaceUp]: { info: "palace1_r", map: ["palace1"] },
  [BuildingType.TownPalaceUp]: { info: "palace2_r", map: ["palace2"] },
  [BuildingType.CityPalace]: { info: "palace3_r", map: ["palace3"] },
});
/** Sound of every house level (the types from the crude hut to the palatial estate); houses have no info sound. */
const HOUSE_SOUNDS = Object.freeze({ info: null, map: ["housing"] });
/** A type without sounds. */
const NO_SOUNDS = Object.freeze({ info: null, map: [] });

/**
 * Sounds of a building type.
 * @param {number} type building type
 * @returns {{info: ?string, map: string[]}} its sounds
 */
function soundsOf(type) {
  if (type >= BuildingType.HouseCrudeHut && type <= BuildingType.HousePalatialEstate) return HOUSE_SOUNDS;
  return BUILDING_SOUNDS[type] ?? NO_SOUNDS;
}

/**
 * Full path of a sound name.
 * @param {string} name file name without folder and extension
 * @returns {string} path inside the game folder
 */
export function wavPath(name) {
  return `${SOUND_FOLDER}${name}${SOUND_EXTENSION}`;
}

/**
 * Sound that opens the info window of a building (BuildingInfoLiveDrawBackground): a fort takes the sound of its soldiers.
 * @param {{buildingType: number, subtype?: number}} building building record
 * @returns {?string} path of the sound, or null when the building has none
 */
export function buildingInfoSound(building) {
  const type = building.buildingType === BuildingType.Fort
    ? FORT_SOUND_TYPES[building.subtype] ?? BuildingType.Fort : building.buildingType;
  const { info } = soundsOf(type);
  return info === null ? null : wavPath(info);
}

/**
 * Sounds a map tile of a building may make (AmbientTilePlayLive): every fort but the charioteer and archer ones takes the
 * infantry sounds.
 * @param {{buildingType: number, subtype?: number}} building building record
 * @returns {string[]} paths of the sounds
 */
export function buildingMapSounds(building) {
  const type = building.buildingType === BuildingType.Fort
    ? FORT_SOUND_TYPES[building.subtype] ?? BuildingType.FortInfantry : building.buildingType;
  return soundsOf(type).map.map(wavPath);
}
