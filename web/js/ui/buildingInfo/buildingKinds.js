/**
 * Which building info page a building type opens (the dispatch of ui/BuildingInfoLive.c and the
 * per-kind files: houses, services, industry, storage and the monuments page). Pure module.
 */
import { BuildingType } from "../../sim/buildMenu.js";
import { isContentType } from "./pages/contentPage.js";
import { isHarborType } from "./pages/harborPage.js";

/** Kinds of building info page. */
export const BuildingKind = Object.freeze({
  House: "house",
  Service: "service",
  Industry: "industry",
  Storage: "storage",
  Monument: "monument",
  Temple: "temple",
  Content: "content",
  Harbor: "harbor",
  Generic: "generic",
});

/** Building window heights in blocks (BuildingInfoLive PositionWindow); the default is 22 blocks. */
export const HeightBlocks = Object.freeze({ Default: 22, Shrine: 16, Mid: 16, Two: 18, Three: 19, Four: 14, Farm: 24 });

const SHRINE_TYPES = new Set([
  BuildingType.ShrineOsiris, BuildingType.ShrineRa, BuildingType.ShrinePtah, BuildingType.ShrineSeth,
  BuildingType.ShrineBast, BuildingType.ShrineGod5, BuildingType.ShrineGod6, BuildingType.ShrineGod7,
  BuildingType.ShrineGod8, BuildingType.ShrineGod9, BuildingType.TempleOsiris,
]);

/** Types whose window is 16 blocks high (height class 1 of BuildingInfoLiveHeightClass). */
const CLASS_ONE_TYPES = new Set([
  BuildingType.TempleRa, BuildingType.TemplePtah, BuildingType.TempleSeth, BuildingType.TempleBast,
  BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah,
  BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast, BuildingType.SmallStatue,
  BuildingType.MediumStatue, BuildingType.LargeStatue, BuildingType.Conservatory, BuildingType.DanceSchool,
  BuildingType.JugglerSchool, BuildingType.BullfightSchool, BuildingType.FestivalSquare, BuildingType.Apothecary,
  BuildingType.Mortuary, BuildingType.Physician, BuildingType.Dentist, BuildingType.Oracle,
  BuildingType.BurningRuin, BuildingType.WaterLift, BuildingType.WaterSupply, BuildingType.NativeHut,
  BuildingType.NativeMeeting, BuildingType.NativeCrops, BuildingType.MissionPost, BuildingType.PoliceStation,
  BuildingType.ArchitectPost, BuildingType.ScribalSchool, BuildingType.Library, BuildingType.MudGatehouse,
  BuildingType.BrickGatehouse, BuildingType.Gatehouse, BuildingType.MudGatehouseUp, BuildingType.BrickGatehouseUp,
  BuildingType.GatehouseUp, BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Fort,
  BuildingType.MilitaryAcademy, BuildingType.MilitaryAcademy2, BuildingType.MilitaryAcademy3,
  BuildingType.Recruiter, BuildingType.Bazaar, BuildingType.BazaarUp, BuildingType.Shipwright, BuildingType.Dock,
  BuildingType.DockUp, BuildingType.FishingWharf, BuildingType.TransportWharf, BuildingType.WarshipWharf,
  BuildingType.PersonalMansion, BuildingType.FamilyMansion, BuildingType.DynastyMansion,
  BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.TaxCollector,
  BuildingType.TaxCollectorUp, BuildingType.Brewery, BuildingType.Weaver, BuildingType.Weaponsmith,
  BuildingType.Jeweler, BuildingType.Potter, BuildingType.PapyrusMaker, BuildingType.Brickworks,
  BuildingType.LampMaker, BuildingType.PaintMaker, BuildingType.ChariotMaker, BuildingType.CarpentersGuild,
  BuildingType.BricklayersGuild, BuildingType.StonemasonsGuild, BuildingType.ArtisansGuild,
]);

/** Types whose window is 18, 19 or 14 blocks high (height classes 2, 3 and 4). */
const CLASS_TWO_TYPES = new Set([
  BuildingType.Booth, BuildingType.SenetHouse, BuildingType.Zoo, BuildingType.Pavilion,
  BuildingType.Granary, BuildingType.GranaryUp, BuildingType.VillagePalace, BuildingType.TownPalace,
]);

/** Service kinds shown by the services page (their text group and help id are in servicePage.js). */
const SERVICE_TYPES = new Set([
  BuildingType.Bandstand, BuildingType.Booth, BuildingType.SenetHouse, BuildingType.Pavilion,
  BuildingType.Conservatory, BuildingType.DanceSchool, BuildingType.JugglerSchool, BuildingType.Apothecary,
  BuildingType.Mortuary, BuildingType.Physician, BuildingType.Dentist, BuildingType.PoliceStation,
  BuildingType.Firehouse, BuildingType.ArchitectPost, BuildingType.ScribalSchool, BuildingType.Library,
  BuildingType.MissionPost, BuildingType.Zoo, BuildingType.Courthouse, BuildingType.TaxCollector, BuildingType.TaxCollectorUp,
  BuildingType.PersonalMansion, BuildingType.FamilyMansion, BuildingType.DynastyMansion, BuildingType.VillagePalaceUp,
  BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.NativeHut, BuildingType.NativeMeeting, BuildingType.NativeCrops,
  BuildingType.VillagePalace, BuildingType.TownPalace, BuildingType.Oracle, BuildingType.FestivalSquare,
]);

/** Industry kinds: quarries, mines, workshops, guilds and the crop farms. */
const INDUSTRY_TYPES = new Set([
  BuildingType.StoneQuarry, BuildingType.ClayPit, BuildingType.GoldMine, BuildingType.GemstoneMine,
  BuildingType.Brewery, BuildingType.Weaver, BuildingType.Weaponsmith, BuildingType.CarpentersGuild,
  BuildingType.BricklayersGuild, BuildingType.StonemasonsGuild, BuildingType.BarleyFarm, BuildingType.GrainFarm,
  BuildingType.LettuceFarm, BuildingType.FlaxFarm, BuildingType.WaterSupply, BuildingType.HennaFarm,
  BuildingType.LimestoneQuarry, BuildingType.GraniteQuarry, BuildingType.SandstoneQuarry, BuildingType.CopperMine,
  BuildingType.HuntingLodge, BuildingType.CattleRanch, BuildingType.ReedGatherer, BuildingType.WorkCamp,
  BuildingType.ArtisansGuild, BuildingType.WaterLift, BuildingType.Well,
]);

/** Storage kinds: bazaars, granaries and storage yards (orders windows). */
const STORAGE_TYPES = new Set([
  BuildingType.Bazaar, BuildingType.BazaarUp, BuildingType.Granary, BuildingType.GranaryUp,
  BuildingType.StorageYard, BuildingType.StorageYardUp,
]);

/** Monument-page kinds (BuildingInfoMonumentsLive dispatch). */
const MONUMENT_TYPES = new Set([
  BuildingType.Pyramid, BuildingType.BullfightSchool, BuildingType.FigFarm, BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm,
  BuildingType.WoodCutter, BuildingType.PapyrusMaker, BuildingType.LampMaker, BuildingType.PaintMaker,
  BuildingType.ChariotMaker, BuildingType.Brickworks, BuildingType.Jeweler, BuildingType.Potter,
  BuildingType.Fort, BuildingType.FortArchers, BuildingType.FortInfantry, BuildingType.FortGround,
  BuildingType.FortCharioteers, BuildingType.MudGatehouse, BuildingType.BrickGatehouse, BuildingType.Gatehouse,
  BuildingType.MudGatehouseUp, BuildingType.BrickGatehouseUp, BuildingType.GatehouseUp, BuildingType.Roadblock,
  BuildingType.MudTower, BuildingType.BrickTower, BuildingType.Tower, BuildingType.Mausoleum,
  BuildingType.AbuSimbel, BuildingType.Caesareum, BuildingType.AlexandriaLibrary, BuildingType.Lighthouse,
  BuildingType.Sphinx, BuildingType.SunTemple, BuildingType.SmallObelisk, BuildingType.LargeObelisk,
  BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb,
  BuildingType.TransportWharf, BuildingType.WarshipWharf,
]);

/**
 * Whether a building type is a temple, temple complex or shrine, shown by the god page (pages/templePage.js).
 * @param {number} type BuildingType value
 * @returns {boolean} true for temples, temple complexes and shrines
 */
function isGodBuildingType(type) {
  return (type >= BuildingType.ShrineOsiris && type <= BuildingType.ShrineGod9) || (type >= BuildingType.TempleOsiris && type <= BuildingType.TempleComplexBast);
}

/**
 * Page kind of a building type.
 * @param {number} type BuildingType value
 * @returns {string} one of BuildingKind
 */
export function buildingKind(type) {
  if (type >= BuildingType.HouseCrudeHut && type <= BuildingType.HousePalatialEstate) return BuildingKind.House;
  if (isContentType(type)) return BuildingKind.Content;
  if (isHarborType(type)) return BuildingKind.Harbor;
  if (MONUMENT_TYPES.has(type)) return BuildingKind.Monument;
  if (isGodBuildingType(type)) return BuildingKind.Temple;
  if (SERVICE_TYPES.has(type)) return BuildingKind.Service;
  if (INDUSTRY_TYPES.has(type)) return BuildingKind.Industry;
  if (STORAGE_TYPES.has(type)) return BuildingKind.Storage;
  return BuildingKind.Generic;
}

/**
 * Window height in blocks of a building (PositionWindow): shrines and temple Osiris 16, farms 24, the
 * height classes 1 to 4 and 22 for everything else.
 * @param {number} type BuildingType value
 * @returns {number} height in blocks
 */
export function windowHeightBlocks(type) {
  if (SHRINE_TYPES.has(type)) return HeightBlocks.Shrine;
  if (FARM_TYPES.has(type)) return HeightBlocks.Farm;
  if (CLASS_ONE_TYPES.has(type)) return HeightBlocks.Mid;
  if (CLASS_TWO_TYPES.has(type)) return HeightBlocks.Two;
  if (type === BuildingType.Bandstand) return HeightBlocks.Three;
  if (type === BuildingType.Well) return HeightBlocks.Four;
  return HeightBlocks.Default;
}

/** Farm types (BuildingTypeIsFarm), whose window takes height class 5. */
export const FARM_TYPES = new Set([
  BuildingType.BarleyFarm, BuildingType.FlaxFarm, BuildingType.GrainFarm, BuildingType.LettuceFarm, BuildingType.PomegranatesFarm,
  BuildingType.ChickpeasFarm, BuildingType.FigFarm, BuildingType.HennaFarm,
]);
