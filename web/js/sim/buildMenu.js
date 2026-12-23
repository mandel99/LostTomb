/**
 * Build menu rules ported from the C reconstruction: ui/BuildMenu.c (BuildMenuUpdate, BuildMenuCountItems,
 * SidebarUpdateBuildButtons), ui/CityIngameDispatch.c (CityBuildMenuNextItem and the submenu mapping) and
 * ui/CityPendingActions.c (CityBuildPopupDrawForeground). Pure module: no DOM, no I/O.
 *
 * Slots are addressed as `group * BUILD_MENU_ITEMS + row`, the layout of the native menuTypes table.
 *
 * `env` is a plain object. Every field is optional; the default is given in brackets:
 *  - missionId [0]: settings mission id.
 *  - finalMissionId [-1]: final mission id. With the default every mission counts as unlocked.
 *  - isCustomScenario [false], editorActive [false], cheatAllowAll [false]: editor or cheat mode enables every slot.
 *  - allowedBuildings [[]]: scenario permissions indexed by AllowedBuilding slot (non-zero = allowed).
 *  - tutorialFlags [[]]: tutorial flags indexed by rule number. Index 13 is the mission unlock flag.
 *  - godStatus [[0,0,0,0,0]]: GodStatus per god in the order Osiris, Ra, Ptah, Seth, Bast.
 *  - complexesAllowed [[]]: temple complex permission per god (truthy = allowed).
 *  - goalTextIds [[0,0,0]], goalDefinitionIds [[0,0,0]]: scenario monument goals.
 *  - player [{}]: active player with initialRank [0], monumentDefinitionIds [[0,0,0]],
 *    templeComplexPlaced [false] and templeComplexBuildingId [0].
 *  - buildings [[]]: building records by id, each { buildingType, templeUpgrade }. Missing templeUpgrade counts as 0.
 *  - models [[]]: building model rows by building type, each { cost }.
 *  - climate [0]: scenario climate (0, 1 or 2) for the predator popup labels.
 *  - empire {}: callbacks canProduce(resource), canProducePotentially(resource), canImport(resource).
 *    The city screen supplies them from the empire; without them each defaults to () => true.
 *  - monuments {}: callback guildRequired(buildingType) (MonumentGuildIsRequired; monumentDemand.js monumentGuildRequired). Default () => false.
 */

export const BuildingType = Object.freeze({
  BuildingNone: 0,
  Road: 5,
  MudWall: 6,
  IrrigationDitch: 8,
  ClearLand: 9,
  HouseCrudeHut: 10,
  HouseSturdyHut: 11,
  HouseMeagerShanty: 12,
  HouseCommonShanty: 13,
  HouseRoughCottage: 14,
  HouseOrdinaryCottage: 15,
  HouseModestHomestead: 16,
  HouseSpaciousHomestead: 17,
  HouseModestApartment: 18,
  HouseSpaciousApartment: 19,
  HouseCommonResidence: 20,
  HouseSpaciousResidence: 21,
  HouseElegantResidence: 22,
  HouseFancyResidence: 23,
  HouseCommonManor: 24,
  HouseSpaciousManor: 25,
  HouseElegantManor: 26,
  HouseStatelyManor: 27,
  HouseModestEstate: 28,
  HousePalatialEstate: 29,
  Bandstand: 30,
  Booth: 31,
  SenetHouse: 32,
  Pavilion: 33,
  Conservatory: 34,
  DanceSchool: 35,
  JugglerSchool: 36,
  BullfightSchool: 37,
  Plaza: 38,
  Gardens: 39,
  FortCharioteers: 40,
  SmallStatue: 41,
  MediumStatue: 42,
  LargeStatue: 43,
  FortArchers: 44,
  FortInfantry: 45,
  Apothecary: 46,
  Mortuary: 47,
  Monuments: 48,
  Dentist: 49,
  DistributionCenter: 50,
  ScribalSchool: 51,
  WaterCrossings: 52,
  Library: 53,
  FortGround: 54,
  PoliceStation: 55,
  TriumphalArch: 56,
  Fort: 57,
  MudGatehouse: 58,
  MudTower: 59,
  TempleOsiris: 60,
  TempleRa: 61,
  TemplePtah: 62,
  TempleSeth: 63,
  TempleBast: 64,
  TempleComplexOsiris: 65,
  TempleComplexRa: 66,
  TempleComplexPtah: 67,
  TempleComplexSeth: 68,
  TempleComplexBast: 69,
  Bazaar: 70,
  Granary: 71,
  StorageYard: 72,
  StorageRoom: 73,
  Shipwright: 74,
  Dock: 75,
  FishingWharf: 76,
  PersonalMansion: 77,
  FamilyMansion: 78,
  DynastyMansion: 79,
  MissionPost: 80,
  ArchitectPost: 81,
  SmallBridge: 82,
  LargeBridge: 83,
  VillagePalace: 84,
  TownPalace: 85,
  TaxCollector: 86,
  TaxCollectorUp: 87,
  NativeHut: 88,
  NativeMeeting: 89,
  WaterLift: 90,
  Well: 92,
  NativeCrops: 93,
  MilitaryAcademy: 94,
  Recruiter: 95,
  Oracle: 98,
  BurningRuin: 99,
  BarleyFarm: 100,
  FlaxFarm: 101,
  GrainFarm: 102,
  LettuceFarm: 103,
  PomegranatesFarm: 104,
  ChickpeasFarm: 105,
  StoneQuarry: 106,
  LimestoneQuarry: 107,
  WoodCutter: 108,
  ClayPit: 109,
  Brewery: 110,
  Weaver: 111,
  Weaponsmith: 112,
  Jeweler: 113,
  Potter: 114,
  HuntingLodge: 115,
  Irrigation: 135,
  FerryLanding: 136,
  Roadblock: 138,
  ShrineOsiris: 140,
  ShrineRa: 141,
  ShrinePtah: 142,
  ShrineSeth: 143,
  ShrineBast: 144,
  ShrineGod5: 145,
  ShrineGod6: 146,
  ShrineGod7: 147,
  ShrineGod8: 148,
  ShrineGod9: 149,
  TempleGod5: 151,
  TempleGod6: 152,
  TempleGod7: 153,
  TempleGod8: 154,
  TempleGod9: 155,
  TempleComplexGod5: 156,
  TempleComplexGod6: 157,
  TempleComplexGod7: 158,
  TempleComplexGod8: 159,
  TempleComplexGod9: 160,
  GoldMine: 161,
  GemstoneMine: 162,
  Firehouse: 167,
  BrickWall: 168,
  Wall: 169,
  BrickGatehouse: 170,
  Gatehouse: 171,
  BrickTower: 172,
  Tower: 173,
  CarpentersGuild: 177,
  BricklayersGuild: 178,
  StonemasonsGuild: 179,
  WaterSupply: 180,
  TransportWharf: 181,
  WarshipWharf: 182,
  Pyramid: 183,
  Courthouse: 184,
  MilitaryAcademy2: 185,
  MilitaryAcademy3: 186,
  VillagePalaceUp: 187,
  TownPalaceUp: 188,
  CityPalace: 189,
  BazaarUp: 190,
  GranaryUp: 191,
  DockUp: 192,
  StorageYardUp: 193,
  CattleRanch: 194,
  ReedGatherer: 195,
  FigFarm: 196,
  WorkCamp: 199,
  MudGatehouseUp: 200,
  BrickGatehouseUp: 201,
  GatehouseUp: 202,
  PapyrusMaker: 203,
  Brickworks: 204,
  ChariotMaker: 205,
  Physician: 206,
  SmallObelisk: 207,
  LargeObelisk: 208,
  FestivalSquare: 209,
  Sphinx: 210,
  TempleComplexAltar: 211,
  TempleComplexOracle: 212,
  SunTemple: 213,
  PyramidEntryTile: 215,
  GraniteQuarry: 216,
  CopperMine: 217,
  MortuaryTemple: 218,
  Causeway: 219,
  ValleyTemple: 220,
  SandstoneQuarry: 221,
  Mausoleum: 222,
  HennaFarm: 224,
  AlexandriaLibrary: 225,
  Zoo: 226,
  Caesareum: 227,
  Lighthouse: 228,
  SmallRoyalTomb: 229,
  AbuSimbel: 230,
  ArtisansGuild: 231,
  LampMaker: 232,
  PaintMaker: 233,
  MediumRoyalTomb: 234,
  LargeRoyalTomb: 235,
  GrandRoyalTomb: 236,
});

export const BuildMenuGroup = Object.freeze({
  MenuRocks: 0,
  MenuHousing: 1,
  MenuClearLand: 2,
  MenuRoads: 3,
  MenuFood: 4,
  MenuWaterAndHealth: 5,
  MenuReligion: 6,
  MenuEducation: 7,
  MenuEntertainment: 8,
  MenuMunicipal: 9,
  MenuIndustry: 10,
  MenuMilitary: 11,
  MenuStorage: 12,
  MenuEditorHouses: 13,
  MenuBrushSize: 14,
  MenuEntryExit: 15,
  MenuElevation: 16,
  MenuInvasionPoints: 17,
  MenuRiverEntryExit: 18,
  MenuNatives: 19,
  MenuFarms: 20,
  MenuRawMaterials: 21,
  MenuGuilds: 22,
  MenuTemples: 23,
  MenuTempleComplexes: 24,
  MenuForts: 25,
  MenuAnimalPoints: 26,
  MenuWaterTerrain: 27,
  MenuMonuments: 28,
  MenuShrines: 29,
  MenuMudDefenses: 30,
  MenuBrickDefenses: 31,
  MenuStoneDefenses: 32,
  MenuWaterCrossings: 34,
  MenuBeautification: 35,
  MenuComplexUpgrades: 36,
  MenuPredatorPoints: 37,
});

export const BuildMenuRow = Object.freeze({
  SubmenuFarms: 2,
  SubmenuRawMaterials: 3,
  SubmenuGuilds: 4,
  WaterLiftTool: 7,
  SubmenuBeautification: 91,
  SubmenuTemples: 96,
  SubmenuTempleComplexes: 97,
  SubmenuReserved137: 137,
  SubmenuShrines: 150,
  SubmenuMudDefenses: 174,
  SubmenuBrickDefenses: 175,
  SubmenuStoneDefenses: 176,
});

export const EditorTool = Object.freeze({
  Clear: 116,
  Trees: 117,
  Water: 118,
  EarthquakePoint: 119,
  Shrub: 120,
  Meadow: 122,
  RaiseLand: 123,
  LowerLand: 124,
  Road: 125,
  InvasionPoint: 126,
  EntryPoint: 127,
  ExitPoint: 128,
  AccessRamp: 129,
  RiverEntry: 130,
  RiverExit: 131,
  FishingPoint: 132,
  HerdPoint: 133,
  Floodplain: 134,
  Canal: 135,
  PredatorPoint: 139,
  Rock: 163,
  OreRock: 164,
  SecondOreRock: 165,
  ThirdOreRock: 166,
  Marsh: 197,
  Dune: 198,
  LandingPoint: 214,
  MonumentRock: 223,
});

export const AllowedBuilding = Object.freeze({
  AllowedGoldMine: 2,
  AllowedWaterLift: 3,
  AllowedIrrigationDitch: 4,
  AllowedShipyardIndustry: 5,
  AllowedWorkCamp: 6,
  AllowedGranary: 7,
  AllowedBazaar: 8,
  AllowedStorageYard: 9,
  AllowedDock: 10,
  AllowedBoothAndJugglerSchool: 11,
  AllowedBandstandAndConservatory: 12,
  AllowedPavilionAndDanceSchool: 13,
  AllowedSenetHouse: 14,
  AllowedFestivalSquare: 15,
  AllowedScribalSchool: 16,
  AllowedLibrary: 17,
  AllowedWaterSupply: 18,
  AllowedDentist: 19,
  AllowedApothecary: 20,
  AllowedPhysician: 21,
  AllowedMortuary: 22,
  AllowedTaxCollector: 23,
  AllowedCourthouse: 24,
  AllowedPalaces: 25,
  AllowedMansions: 26,
  AllowedRoadblock: 27,
  AllowedSmallBridge: 28,
  AllowedFerryLanding: 29,
  AllowedGardens: 30,
  AllowedPlaza: 31,
  AllowedStatues: 32,
  AllowedWalls: 33,
  AllowedTowers: 34,
  AllowedGatehouses: 35,
  AllowedRecruiter: 36,
  AllowedInfantryFort: 37,
  AllowedArchersFort: 38,
  AllowedCharioteersFort: 39,
  AllowedMilitaryAcademy: 40,
  AllowedWeaponsmith: 41,
  AllowedChariotMaker: 42,
  AllowedWarshipWharf: 43,
  AllowedTransportWharf: 44,
  AllowedZoo: 45,
});

export const ResourceId = Object.freeze({
  ResourceNone: 0,
  Grain: 1,
  Meat: 2,
  Lettuce: 3,
  Chickpeas: 4,
  Pomegranates: 5,
  Figs: 6,
  Fish: 7,
  GameMeat: 8,
  Straw: 9,
  Weapons: 10,
  Clay: 11,
  Bricks: 12,
  Pottery: 13,
  Barley: 14,
  Beer: 15,
  Flax: 16,
  Linen: 17,
  Gems: 18,
  LuxuryGoods: 19,
  Wood: 20,
  Gold: 21,
  Reeds: 22,
  Papyrus: 23,
  PlainStone: 24,
  Limestone: 25,
  Granite: 26,
  UnusedResource: 27,
  Chariots: 28,
  Copper: 29,
  Sandstone: 30,
  Oil: 31,
  Henna: 32,
  Paint: 33,
  Lamps: 34,
  Marble: 35,
  Deben: 36,
  Troops: 37,
  ResourceFoodEnd: 9,
  ResourceStorableEnd: 36,
});

export const GodStatus = Object.freeze({
  GodStatusUnknown: 0,
  GodStatusLocal: 1,
  GodStatusPatron: 2,
});

/** Menu slots per group (native BuildMenuItems). */
export const BUILD_MENU_ITEMS = 30;
/** Menu groups (native BuildMenuGroups). */
export const BUILD_MENU_GROUPS = 38;
/** Last mission with tutorial menu rules (native TutorialLastMission). */
export const TUTORIAL_LAST_MISSION = 10;
/** Mission whose monuments and guilds wait for the bricks tutorial (native finalMissionId of the menu tables). */
export const MONUMENT_TUTORIAL_MISSION = 4;
/** Index of the flag that unlocks the final mission (native tutorialFlags[13]). */
export const TUTORIAL_UNLOCK_FLAG = 13;

/** Category order of the sidebar buttons: twelve groups, read in this order by sidebarCategoryEnabled. */
export const SIDEBAR_CATEGORY_ORDER = Object.freeze([
  BuildMenuGroup.MenuHousing, BuildMenuGroup.MenuRoads, BuildMenuGroup.MenuClearLand, BuildMenuGroup.MenuFood,
  BuildMenuGroup.MenuIndustry, BuildMenuGroup.MenuStorage, BuildMenuGroup.MenuEntertainment,
  BuildMenuGroup.MenuReligion, BuildMenuGroup.MenuEducation, BuildMenuGroup.MenuWaterAndHealth,
  BuildMenuGroup.MenuMunicipal, BuildMenuGroup.MenuMilitary,
]);

/**
 * Pads a list of slot types to BUILD_MENU_ITEMS entries with empty slots (0).
 * @param {number[]} types slot types from the first slot
 * @returns {Readonly<number[]>} frozen row of 30 types
 */
const row = (types) => Object.freeze(Array.from({ length: BUILD_MENU_ITEMS }, (_, i) => types[i] ?? 0));

/**
 * Building type (or submenu, editor tool, literal) in each menu slot, from the native menuTypes table.
 * BUILD_MENU_TYPES[group][slot] is 0 for an empty slot. Numbers that are not names are editor literals.
 */
export const BUILD_MENU_TYPES = Object.freeze([
  row([EditorTool.Rock, EditorTool.OreRock, EditorTool.Dune, EditorTool.MonumentRock]), // 0
  row([BuildingType.HouseCrudeHut]), // 1
  row([BuildingType.ClearLand]), // 2
  row([BuildingType.Road]), // 3
  row([BuildMenuRow.SubmenuFarms, BuildMenuRow.WaterLiftTool, BuildingType.IrrigationDitch, BuildingType.CattleRanch, BuildingType.HuntingLodge, BuildingType.FishingWharf, BuildingType.WorkCamp]), // 4
  row([BuildingType.Well, BuildingType.WaterSupply, BuildingType.Dentist, BuildingType.Apothecary, BuildingType.Physician, BuildingType.Mortuary]), // 5
  row([BuildMenuRow.SubmenuShrines, BuildMenuRow.SubmenuTemples, BuildMenuRow.SubmenuTempleComplexes, BuildingType.Monuments, BuildingType.FestivalSquare]), // 6
  row([BuildingType.ScribalSchool, BuildingType.Library]), // 7
  row([BuildingType.Booth, BuildingType.Bandstand, BuildingType.Pavilion, BuildingType.SenetHouse, BuildingType.JugglerSchool, BuildingType.Conservatory, BuildingType.DanceSchool, BuildingType.Zoo]), // 8
  row([BuildingType.Firehouse, BuildingType.ArchitectPost, BuildingType.PoliceStation, BuildingType.TaxCollector, BuildingType.Courthouse, BuildingType.VillagePalaceUp, BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.PersonalMansion, BuildingType.FamilyMansion, BuildingType.DynastyMansion, BuildingType.Roadblock, BuildingType.WaterCrossings, BuildMenuRow.SubmenuBeautification]), // 9
  row([BuildMenuRow.SubmenuRawMaterials, BuildingType.Jeweler, BuildingType.Potter, BuildingType.Brewery, BuildingType.Weaver, BuildingType.PapyrusMaker, BuildingType.Brickworks, BuildingType.Shipwright, BuildingType.LampMaker, BuildingType.PaintMaker, BuildMenuRow.SubmenuGuilds]), // 10
  row([BuildMenuRow.SubmenuStoneDefenses, BuildingType.Recruiter, BuildingType.Fort, BuildingType.MilitaryAcademy, BuildingType.Weaponsmith, BuildingType.ChariotMaker, BuildingType.WarshipWharf, BuildingType.TransportWharf]), // 11
  row([BuildingType.Granary, BuildingType.Bazaar, BuildingType.StorageYard, BuildingType.Dock]), // 12
  row([BuildingType.HouseCrudeHut, BuildingType.HouseSturdyHut, BuildingType.HouseMeagerShanty, BuildingType.HouseCommonShanty, BuildingType.HouseRoughCottage, BuildingType.HouseOrdinaryCottage, BuildingType.HouseModestHomestead, BuildingType.HouseSpaciousHomestead, BuildingType.HouseModestApartment, BuildingType.HouseSpaciousApartment, BuildingType.HouseCommonResidence, BuildingType.HouseSpaciousResidence, BuildingType.HouseElegantResidence, BuildingType.HouseFancyResidence, BuildingType.HouseCommonManor, BuildingType.HouseSpaciousManor, BuildingType.HouseElegantManor, BuildingType.HouseStatelyManor, BuildingType.HouseModestEstate, BuildingType.HousePalatialEstate]), // 13
  row([1, 2, 3, 4, 5]), // 14
  row([1, 2]), // 15
  row([1, 2, 3]), // 16
  row([1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16]), // 17
  row([1, 2]), // 18
  row([1, BuildMenuRow.SubmenuFarms, BuildMenuRow.SubmenuRawMaterials]), // 19
  row([BuildingType.GrainFarm, BuildingType.LettuceFarm, BuildingType.ChickpeasFarm, BuildingType.PomegranatesFarm, BuildingType.FigFarm, BuildingType.BarleyFarm, BuildingType.FlaxFarm, BuildingType.HennaFarm]), // 20
  row([BuildingType.WoodCutter, BuildingType.ClayPit, BuildingType.StoneQuarry, BuildingType.LimestoneQuarry, BuildingType.GraniteQuarry, BuildingType.SandstoneQuarry, BuildingType.ReedGatherer, BuildingType.GemstoneMine, BuildingType.GoldMine, BuildingType.CopperMine]), // 21
  row([BuildingType.CarpentersGuild, BuildingType.StonemasonsGuild, BuildingType.BricklayersGuild, BuildingType.ArtisansGuild]), // 22
  row([BuildingType.TempleOsiris, BuildingType.TempleRa, BuildingType.TemplePtah, BuildingType.TempleSeth, BuildingType.TempleBast]), // 23
  row([BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah, BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast]), // 24
  row([BuildingType.FortInfantry, BuildingType.FortArchers, BuildingType.FortCharioteers]), // 25
  row([1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 17, 18, 19, 20, 34, 35, 36]), // 26
  row([1, 2, 4]), // 27
  row([1, 2, 3]), // 28
  row([BuildingType.ShrineOsiris, BuildingType.ShrineRa, BuildingType.ShrinePtah, BuildingType.ShrineSeth, BuildingType.ShrineBast]), // 29
  row([BuildingType.MudWall, BuildingType.MudTower, BuildingType.MudGatehouseUp]), // 30
  row([BuildingType.BrickWall, BuildingType.BrickTower, BuildingType.BrickGatehouseUp]), // 31
  row([BuildingType.Wall, BuildingType.Tower, BuildingType.GatehouseUp]), // 32
  row([]), // 33
  row([BuildingType.SmallBridge, BuildingType.FerryLanding]), // 34
  row([BuildingType.Gardens, BuildingType.Plaza, BuildingType.SmallStatue, BuildingType.MediumStatue, BuildingType.LargeStatue]), // 35
  row([BuildingType.TempleComplexAltar, BuildingType.TempleComplexOracle]), // 36
  row([1, 2]), // 37
]);

/**
 * Tutorial rules (native tutorialRules). A rule lists building types that the tutorial menu flag of the same
 * index controls while the mission matches missionThreshold.
 */
export const TUTORIAL_RULES = Object.freeze([
  { missionThreshold: 0, buildingTypes: Object.freeze([BuildingType.Firehouse]) }, // 0
  { missionThreshold: 0, buildingTypes: Object.freeze([BuildingType.HuntingLodge, BuildingType.Granary, BuildingType.Bazaar]) }, // 1
  { missionThreshold: 0, buildingTypes: Object.freeze([BuildingType.WaterSupply]) }, // 2
  { missionThreshold: 0, buildingTypes: Object.freeze([BuildingType.ArchitectPost]) }, // 3
  { missionThreshold: 1, buildingTypes: Object.freeze([BuildMenuRow.SubmenuShrines, BuildMenuRow.SubmenuTemples, BuildingType.FestivalSquare, BuildingType.BuildingNone]) }, // 4
  { missionThreshold: 1, buildingTypes: Object.freeze([BuildingType.Booth, BuildingType.JugglerSchool]) }, // 5
  { missionThreshold: 2, buildingTypes: Object.freeze([BuildingType.Apothecary, BuildingType.Physician]) }, // 6
  { missionThreshold: 2, buildingTypes: Object.freeze([BuildingType.ClayPit, BuildMenuRow.SubmenuRawMaterials, BuildingType.Potter, BuildingType.StorageYard]) }, // 7
  { missionThreshold: 2, buildingTypes: Object.freeze([]) }, // 8
  { missionThreshold: 2, buildingTypes: Object.freeze([BuildingType.Gardens, BuildingType.SmallStatue, BuildingType.MediumStatue, BuildingType.LargeStatue, BuildingType.Plaza, BuildMenuRow.SubmenuBeautification, BuildingType.FerryLanding, BuildingType.WaterCrossings, BuildingType.Roadblock]) }, // 9
  { missionThreshold: 3, buildingTypes: Object.freeze([BuildingType.TaxCollector, BuildingType.PersonalMansion]) }, // 10
  { missionThreshold: 4, buildingTypes: Object.freeze([BuildingType.ScribalSchool, BuildingType.PapyrusMaker, BuildingType.ReedGatherer]) }, // 11
  { missionThreshold: 4, buildingTypes: Object.freeze([]) }, // 12
  { missionThreshold: 4, buildingTypes: Object.freeze([BuildingType.Pyramid, BuildingType.BricklayersGuild]) }, // 13
  { missionThreshold: 4, buildingTypes: Object.freeze([]) }, // 14
  { missionThreshold: 0, buildingTypes: Object.freeze([]) }, // 15
  { missionThreshold: 1, buildingTypes: Object.freeze([]) }, // 16
  { missionThreshold: 2, buildingTypes: Object.freeze([]) }, // 17
  { missionThreshold: 3, buildingTypes: Object.freeze([]) }, // 18
  { missionThreshold: 4, buildingTypes: Object.freeze([]) }, // 19
  { missionThreshold: 5, buildingTypes: Object.freeze([]) }, // 20
  { missionThreshold: 6, buildingTypes: Object.freeze([]) }, // 21
  { missionThreshold: 7, buildingTypes: Object.freeze([]) }, // 22
  { missionThreshold: 8, buildingTypes: Object.freeze([]) }, // 23
  { missionThreshold: 9, buildingTypes: Object.freeze([]) }, // 24
  { missionThreshold: 10, buildingTypes: Object.freeze([]) }, // 25
]);

const B = BuildingType;
const G = BuildMenuGroup;
const R = BuildMenuRow;
const A = AllowedBuilding;
const RES = ResourceId;
const RANK = Object.freeze({ lowerMin: 0, lowerMax: 5, middleMin: 6, middleMax: 7, upperMin: 8, upperMax: 10 });
const FARM_RESOURCES = Object.freeze([RES.Barley, RES.Grain, RES.Lettuce, RES.Chickpeas, RES.Flax,
  RES.Pomegranates, RES.Figs, RES.Henna]);
const RAW_RESOURCES = Object.freeze([RES.Reeds, RES.Clay, RES.Wood, RES.PlainStone, RES.Limestone,
  RES.Sandstone, RES.Copper, RES.Gems]);
const GUILD_TYPES = new Set([B.StonemasonsGuild, B.BricklayersGuild, B.CarpentersGuild, B.ArtisansGuild]);
const SUBMENU_BY_TYPE = new Map([
  [R.SubmenuFarms, G.MenuFarms], [R.SubmenuRawMaterials, G.MenuRawMaterials], [R.SubmenuGuilds, G.MenuGuilds],
  [B.Monuments, G.MenuMonuments], [B.WaterCrossings, G.MenuWaterCrossings],
  [R.SubmenuBeautification, G.MenuBeautification], [R.SubmenuMudDefenses, G.MenuMudDefenses],
  [R.SubmenuBrickDefenses, G.MenuBrickDefenses], [R.SubmenuStoneDefenses, G.MenuStoneDefenses],
  [R.SubmenuTemples, G.MenuTemples], [R.SubmenuShrines, G.MenuShrines], [B.Fort, G.MenuForts],
]);

/**
 * Fills the defaults of env (see the module comment).
 * @param {Object} [env] caller state
 * @returns {Object} normalized state with every field set
 */
function normalizeEnv(env = {}) {
  const player = env.player ?? {};
  const empire = env.empire ?? {};
  const monuments = env.monuments ?? {};
  return {
    missionId: env.missionId ?? 0,
    finalMissionId: env.finalMissionId ?? -1,
    isCustomScenario: Boolean(env.isCustomScenario),
    editorActive: Boolean(env.editorActive),
    cheatAllowAll: Boolean(env.cheatAllowAll),
    allowedBuildings: env.allowedBuildings ?? [],
    tutorialFlags: env.tutorialFlags ?? [],
    godStatus: env.godStatus ?? [0, 0, 0, 0, 0],
    complexesAllowed: env.complexesAllowed ?? [],
    goalTextIds: env.goalTextIds ?? [0, 0, 0],
    goalDefinitionIds: env.goalDefinitionIds ?? [0, 0, 0],
    player: {
      initialRank: player.initialRank ?? 0,
      monumentDefinitionIds: player.monumentDefinitionIds ?? [0, 0, 0],
      templeComplexPlaced: Boolean(player.templeComplexPlaced),
      templeComplexBuildingId: player.templeComplexBuildingId ?? 0,
    },
    buildings: env.buildings ?? [],
    models: env.models ?? [],
    climate: env.climate ?? 0,
    canProduce: empire.canProduce ?? (() => true),
    canProducePotentially: empire.canProducePotentially ?? (() => true),
    canImport: empire.canImport ?? (() => true),
    guildRequired: monuments.guildRequired ?? (() => false),
  };
}

/** @returns {boolean} the scenario allows the slot */
const allowed = (e, slot) => Boolean(e.allowedBuildings[slot]);
/** @returns {boolean} the empire produces the resource now */
const producible = (e, resource) => Boolean(e.canProduce(resource));
/** @returns {boolean} the empire can produce the resource later */
const producibleLater = (e, resource) => Boolean(e.canProducePotentially(resource));
/** @returns {boolean} the empire can import the resource */
const importable = (e, resource) => Boolean(e.canImport(resource));
/** @returns {boolean} the given god has a known status */
const godKnown = (e, god) => e.godStatus[god] !== GodStatus.GodStatusUnknown;
/** @returns {boolean} the active player's rank lies in the inclusive range */
const rankBetween = (e, min, max) => e.player.initialRank >= min && e.player.initialRank <= max;
/** @returns {boolean} the tutorial menu rules are unlocked (MissionIsUnlocked) */
const tutorialOk = (e) => e.missionId !== e.finalMissionId || Boolean(e.tutorialFlags[TUTORIAL_UNLOCK_FLAG]);
/** @returns {boolean} a guild is required by a monument (only the four guild types are asked) */
const guildRequired = (e, type) => GUILD_TYPES.has(type) && Boolean(e.guildRequired(type));
/** @returns {boolean} any of the three guilds of the industry menu is required */
const anyGuildRequired = (e) => guildRequired(e, B.StonemasonsGuild) || guildRequired(e, B.BricklayersGuild) ||
  guildRequired(e, B.CarpentersGuild);
/** @returns {boolean} the building record has the temple upgrade (TempleUpgradePresent) */
function templeUpgradePresent(e, buildingId, upgrade) {
  const current = e.buildings[buildingId]?.templeUpgrade ?? 0;
  return current === 3 || current === upgrade;
}
/** @returns {boolean} any of the resources is producible now */
const anyProducible = (e, list) => list.some((resource) => producible(e, resource));
/** @returns {number} the count of non-zero goal text ids (ScenarioGoalTextCount) */
const goalTextCount = (ids) => ids.slice(0, 3).filter((id) => id !== 0).length;
/** @returns {number} the count of non-zero monument definitions (NativeThreeNonzeroCount) */
const monumentCount = (ids) => ids.slice(0, 3).filter((id) => id !== 0).length;
/** @returns {number|undefined} offset from the row kind to the popup text of a brush group */
function brushOffset(category) {
  switch (category) {
    case G.MenuBrushSize: return -1;
    case G.MenuEntryExit: return 4;
    case G.MenuElevation: return 6;
    case G.MenuRiverEntryExit: return 17;
    case G.MenuNatives: return 19;
    case G.MenuAnimalPoints: return 22;
    case G.MenuWaterTerrain: return 34;
    default: return undefined;
  }
}

/**
 * Availability of a building type from the scenario, empire and rank (BuildingMenuBasicAvailability).
 * @param {Object} e normalized env
 * @param {number} type building type or submenu
 * @returns {boolean}
 */
function basicAvailable(e, type) {
  if (type >= B.HouseCrudeHut && type <= B.HousePalatialEstate) return true;
  switch (type) {
    case B.ClearLand: case B.Road: case B.ArchitectPost: case B.Firehouse: case B.PoliceStation: case B.Well:
    case R.SubmenuReserved137:
      return true;
    case B.WaterSupply: return allowed(e, A.AllowedWaterSupply);
    case B.HuntingLodge: return producible(e, RES.GameMeat);
    case B.Granary: return allowed(e, A.AllowedGranary);
    case B.ScribalSchool: return allowed(e, A.AllowedScribalSchool);
    case B.Library: return allowed(e, A.AllowedLibrary);
    case B.Physician: return allowed(e, A.AllowedPhysician);
    case B.Apothecary: return allowed(e, A.AllowedApothecary);
    case B.Mortuary: return allowed(e, A.AllowedMortuary);
    case B.Courthouse: return allowed(e, A.AllowedCourthouse);
    case B.FerryLanding: return allowed(e, A.AllowedFerryLanding);
    case B.GoldMine: return allowed(e, A.AllowedGoldMine);
    case B.Booth: case B.JugglerSchool: return allowed(e, A.AllowedBoothAndJugglerSchool);
    case B.FestivalSquare: return allowed(e, A.AllowedFestivalSquare);
    case B.FigFarm: return producible(e, RES.Figs);
    case B.FlaxFarm: return producible(e, RES.Flax);
    case B.HennaFarm: return producible(e, RES.Henna);
    case B.BarleyFarm: return producible(e, RES.Barley);
    case B.ClayPit: return producible(e, RES.Clay);
    case B.Potter: return producibleLater(e, RES.Clay);
    case B.Gardens: return allowed(e, A.AllowedGardens);
    case B.Brewery: return producibleLater(e, RES.Beer);
    case B.Roadblock: return allowed(e, A.AllowedRoadblock);
    case B.SmallBridge: return allowed(e, A.AllowedSmallBridge);
    case B.TaxCollector: return allowed(e, A.AllowedTaxCollector);
    case B.PapyrusMaker: return producibleLater(e, RES.Reeds);
    case B.LampMaker: return producibleLater(e, RES.Oil) && producibleLater(e, RES.Pottery);
    case B.PaintMaker: return producibleLater(e, RES.Henna);
    case B.ReedGatherer: return producible(e, RES.Reeds);
    case B.Bazaar: return allowed(e, A.AllowedBazaar);
    case B.StorageYard: return allowed(e, A.AllowedStorageYard);
    case B.WorkCamp: return allowed(e, A.AllowedWorkCamp);
    case B.Weaver: return producibleLater(e, RES.Flax);
    case B.TempleOsiris: case B.ShrineOsiris: return godKnown(e, 0);
    case B.TempleBast: case B.ShrineBast: return godKnown(e, 4);
    case B.CarpentersGuild: return producibleLater(e, RES.Wood);
    case B.BricklayersGuild: return producible(e, RES.Bricks) || producibleLater(e, RES.Bricks);
    case B.Shipwright:
      return allowed(e, A.AllowedShipyardIndustry) || allowed(e, A.AllowedWarshipWharf) ||
        allowed(e, A.AllowedTransportWharf);
    case B.Dentist: return allowed(e, A.AllowedDentist);
    case B.VillagePalaceUp: return allowed(e, A.AllowedPalaces) && rankBetween(e, RANK.lowerMin, RANK.lowerMax);
    default: return false;
  }
}

/**
 * Availability of submenus and groups of types (BuildingMenuAggregateAvailability).
 * @param {Object} e normalized env
 * @param {number} type building type or submenu
 * @param {boolean} unlocked tutorialOk for this env
 * @returns {boolean}
 */
function aggregateAvailable(e, type, unlocked) {
  if (unlocked && type === R.SubmenuGuilds) return anyGuildRequired(e);
  switch (type) {
    case R.SubmenuFarms: return anyProducible(e, FARM_RESOURCES);
    case R.SubmenuRawMaterials: return anyProducible(e, RAW_RESOURCES) || allowed(e, A.AllowedGoldMine);
    case B.TempleComplexOsiris: case B.TempleComplexRa: case B.TempleComplexPtah: case B.TempleComplexSeth:
    case B.TempleComplexBast:
      return Boolean(e.complexesAllowed[type - B.TempleComplexOsiris]);
    case R.SubmenuTempleComplexes: return e.complexesAllowed.slice(0, 5).some(Boolean);
    case B.TempleRa: case B.TemplePtah: case B.TempleSeth: return godKnown(e, type - B.TempleOsiris);
    case R.SubmenuTemples: case R.SubmenuShrines: return [0, 1, 2, 3, 4].some((god) => godKnown(e, god));
    case B.ShrineRa: case B.ShrinePtah: case B.ShrineSeth: return godKnown(e, type - B.ShrineOsiris);
    case B.SmallStatue: case B.MediumStatue: case B.LargeStatue: return allowed(e, A.AllowedStatues);
    case R.SubmenuBeautification:
      return allowed(e, A.AllowedGardens) || allowed(e, A.AllowedPlaza) || allowed(e, A.AllowedStatues);
    case B.Plaza: return allowed(e, A.AllowedPlaza);
    case B.WaterCrossings: return allowed(e, A.AllowedSmallBridge) || allowed(e, A.AllowedFerryLanding);
    default: return false;
  }
}

/**
 * Brickworks needs a clay source and grain or straw (BuildingMenuBrickworksAvailable).
 * @param {Object} e normalized env
 * @returns {boolean}
 */
function brickworksAvailable(e) {
  if (!e.isCustomScenario && e.missionId < 7) return false;
  const clay = producible(e, RES.Clay) || producibleLater(e, RES.Clay);
  return (clay && producible(e, RES.Grain)) ||
    (clay && importable(e, RES.Straw)) ||
    (producible(e, RES.Grain) && importable(e, RES.Clay)) ||
    (importable(e, RES.Straw) && importable(e, RES.Clay));
}

/**
 * Availability refined by the scenario, rank and resources (BuildingMenuSpecificAvailability).
 * @param {Object} e normalized env
 * @param {number} type building type or submenu
 * @param {boolean} current availability so far, returned for types without a rule
 * @returns {boolean}
 */
function specificAvailable(e, type, current) {
  switch (type) {
    case B.GrainFarm: return producible(e, RES.Grain);
    case B.CattleRanch: return producible(e, RES.Meat);
    case B.IrrigationDitch: return allowed(e, A.AllowedIrrigationDitch);
    case B.TownPalaceUp: return allowed(e, A.AllowedPalaces) && rankBetween(e, RANK.middleMin, RANK.middleMax);
    case B.CityPalace: return allowed(e, A.AllowedPalaces) && rankBetween(e, RANK.upperMin, RANK.upperMax);
    case B.PersonalMansion: return allowed(e, A.AllowedMansions) && rankBetween(e, RANK.lowerMin, RANK.lowerMax);
    case B.FamilyMansion: return allowed(e, A.AllowedMansions) && rankBetween(e, RANK.middleMin, RANK.middleMax);
    case B.DynastyMansion: return allowed(e, A.AllowedMansions) && rankBetween(e, RANK.upperMin, RANK.upperMax);
    case R.WaterLiftTool: return allowed(e, A.AllowedWaterLift);
    case B.Bandstand: case B.Conservatory: return allowed(e, A.AllowedBandstandAndConservatory);
    case B.Pavilion: case B.DanceSchool: return allowed(e, A.AllowedPavilionAndDanceSchool);
    case B.SenetHouse: return allowed(e, A.AllowedSenetHouse);
    case B.Zoo: return allowed(e, A.AllowedZoo);
    case B.Dock: case B.DockUp: return allowed(e, A.AllowedDock);
    case B.FishingWharf: return producible(e, RES.Fish) && allowed(e, A.AllowedShipyardIndustry);
    case B.TransportWharf: return allowed(e, A.AllowedTransportWharf);
    case B.WarshipWharf: return allowed(e, A.AllowedWarshipWharf);
    case B.Wall: return allowed(e, A.AllowedWalls);
    case B.Tower: return allowed(e, A.AllowedTowers);
    case B.GatehouseUp: return allowed(e, A.AllowedGatehouses);
    case B.Fort:
      return allowed(e, A.AllowedInfantryFort) || allowed(e, A.AllowedArchersFort) ||
        allowed(e, A.AllowedCharioteersFort);
    case B.MilitaryAcademy: return allowed(e, A.AllowedMilitaryAcademy);
    case B.FortCharioteers: return allowed(e, A.AllowedCharioteersFort);
    case B.FortArchers: return allowed(e, A.AllowedArchersFort);
    case B.FortInfantry: return allowed(e, A.AllowedInfantryFort);
    case B.Recruiter: return allowed(e, A.AllowedRecruiter);
    case B.BazaarUp: return allowed(e, A.AllowedBazaar);
    case B.GranaryUp: return allowed(e, A.AllowedGranary);
    case B.StorageYardUp: return allowed(e, A.AllowedStorageYard);
    case R.SubmenuStoneDefenses:
      return allowed(e, A.AllowedWalls) || allowed(e, A.AllowedTowers) || allowed(e, A.AllowedGatehouses);
    case B.LettuceFarm: return producible(e, RES.Lettuce);
    case B.ChickpeasFarm: return producible(e, RES.Chickpeas);
    case B.PomegranatesFarm: return producible(e, RES.Pomegranates);
    case B.Weaponsmith: return allowed(e, A.AllowedWeaponsmith);
    case B.GemstoneMine: return producible(e, RES.Gems);
    case B.CopperMine: return producible(e, RES.Copper);
    case B.WoodCutter: return producible(e, RES.Wood);
    case B.StoneQuarry: return producible(e, RES.PlainStone);
    case B.SandstoneQuarry: return producible(e, RES.Sandstone);
    case B.LimestoneQuarry: return producible(e, RES.Limestone);
    case B.GraniteQuarry: return producible(e, RES.Granite);
    case B.StonemasonsGuild: return producible(e, RES.PlainStone);
    case B.ChariotMaker: return allowed(e, A.AllowedChariotMaker);
    case B.Brickworks: return brickworksAvailable(e);
    case B.TempleGod5: case B.TempleGod6: case B.TempleGod7: case B.TempleGod8: case B.TempleGod9:
    case B.TempleComplexGod5: case B.TempleComplexGod6: case B.TempleComplexGod7: case B.TempleComplexGod8:
    case B.TempleComplexGod9: case B.ShrineGod5: case B.ShrineGod6: case B.ShrineGod7: case B.ShrineGod8:
    case B.ShrineGod9:
      return false;
    case B.TempleComplexAltar: case B.TempleComplexOracle: return true;
    case B.Jeweler: return producibleLater(e, RES.Gems) && (e.missionId !== 5 || e.isCustomScenario);
    default: return current;
  }
}

/**
 * Applies the tutorial rules of the mission to a type (TutorialOverridesBuilding).
 * @param {Object} e normalized env
 * @param {number} type building type
 * @param {boolean} available availability so far
 * @returns {boolean}
 */
function tutorialOverride(e, type, available) {
  if (e.missionId > TUTORIAL_LAST_MISSION || e.isCustomScenario) return available;
  let result = available;
  TUTORIAL_RULES.forEach((rule, index) => {
    if (rule.missionThreshold !== e.missionId || rule.buildingTypes.length === 0) return;
    if (rule.buildingTypes.includes(type)) result = Boolean(e.tutorialFlags[index]);
  });
  return result;
}

/**
 * Computes the enabled flag of every slot (BuildMenuUpdate).
 * @param {Object} e normalized env
 * @returns {Uint8Array} 1 where the slot is enabled, indexed group * BUILD_MENU_ITEMS + row
 */
function computeEnabled(e) {
  const enabled = new Uint8Array(BUILD_MENU_GROUPS * BUILD_MENU_ITEMS);
  const unlocked = tutorialOk(e);
  for (let group = 0; group < BUILD_MENU_GROUPS; group += 1) {
    for (let slot = 0; slot < BUILD_MENU_ITEMS; slot += 1) {
      const index = group * BUILD_MENU_ITEMS + slot;
      if (e.cheatAllowAll || e.editorActive) {
        enabled[index] = 1;
        continue;
      }
      const type = BUILD_MENU_TYPES[group][slot];
      let available = basicAvailable(e, type);
      if (aggregateAvailable(e, type, unlocked)) available = true;
      available = specificAvailable(e, type, available);
      if (!e.isCustomScenario && e.missionId === 0 && type === B.PoliceStation) available = false;
      available = tutorialOverride(e, type, available);
      enabled[index] = available ? 1 : 0;
    }
  }
  return enabled;
}

/**
 * Counts the items a group shows (BuildMenuCountItems). It stops at the first empty slot.
 * @param {Object} e normalized env
 * @param {Uint8Array} enabled slot flags from computeEnabled
 * @param {number} category BuildMenuGroup value
 * @returns {number}
 */
function countRows(e, enabled, category) {
  const types = BUILD_MENU_TYPES[category];
  const complex = e.player.templeComplexBuildingId;
  let count = 0;
  for (let slot = 0; slot < BUILD_MENU_ITEMS; slot += 1) {
    const kind = types[slot];
    if (kind <= 0) return count;
    const index = category * BUILD_MENU_ITEMS + slot;
    let on;
    switch (category) {
      case G.MenuReligion:
        if (kind === B.Monuments) {
          on = tutorialOk(e) && monumentCount(e.player.monumentDefinitionIds) < goalTextCount(e.goalTextIds);
        } else if (kind === R.SubmenuTempleComplexes && e.player.templeComplexPlaced) {
          on = !templeUpgradePresent(e, complex, 1) || !templeUpgradePresent(e, complex, 2);
        } else {
          on = enabled[index] !== 0;
        }
        break;
      case G.MenuIndustry:
        on = kind === R.SubmenuGuilds ? tutorialOk(e) && anyGuildRequired(e) : enabled[index] !== 0;
        break;
      case G.MenuGuilds:
        on = tutorialOk(e) && guildRequired(e, kind);
        break;
      case G.MenuMonuments:
        on = tutorialOk(e) && (e.goalTextIds[kind - 1] ?? 0) !== 0 &&
          (e.player.monumentDefinitionIds[kind - 1] ?? 0) === 0;
        break;
      case G.MenuComplexUpgrades:
        on = !templeUpgradePresent(e, complex, slot + 1);
        break;
      default:
        on = enabled[index] !== 0;
    }
    if (on) count += 1;
  }
  return count;
}

/**
 * Next enabled slot after `previous` (CityBuildMenuNextItem). Returns null at the end of the group.
 * @param {Object} e normalized env
 * @param {Uint8Array} enabled slot flags from computeEnabled
 * @param {number} category BuildMenuGroup value
 * @param {number} previous slot before the search (-1 to start)
 * @returns {number|null} slot index
 */
function nextItem(e, enabled, category, previous) {
  const types = BUILD_MENU_TYPES[category];
  const complex = e.player.templeComplexBuildingId;
  for (let slot = previous + 1; slot < BUILD_MENU_ITEMS; slot += 1) {
    const kind = types[slot];
    if (kind <= 0) return null;
    const index = category * BUILD_MENU_ITEMS + slot;
    switch (category) {
      case G.MenuReligion:
        if (kind === B.Monuments) {
          if (tutorialOk(e) && monumentCount(e.player.monumentDefinitionIds) < goalTextCount(e.goalTextIds)) {
            return slot;
          }
        } else if (kind !== R.SubmenuTempleComplexes || !e.player.templeComplexPlaced) {
          if (enabled[index]) return slot;
        } else {
          if (!templeUpgradePresent(e, complex, 1)) return slot;
          if (!templeUpgradePresent(e, complex, 2)) return slot;
        }
        break;
      case G.MenuIndustry:
        if (kind !== R.SubmenuGuilds) {
          if (enabled[index]) return slot;
        } else if (tutorialOk(e) && anyGuildRequired(e)) {
          return slot;
        }
        break;
      case G.MenuGuilds:
        if (tutorialOk(e) && guildRequired(e, kind)) return slot;
        break;
      case G.MenuMonuments:
        if (tutorialOk(e) && (e.player.monumentDefinitionIds[slot] ?? 0) === 0) return slot;
        break;
      case G.MenuComplexUpgrades:
        if (!templeUpgradePresent(e, complex, slot + 1)) return slot;
        break;
      default:
        if (enabled[index]) return slot;
    }
  }
  return null;
}

/**
 * Submenu opened by a row (classify in CityIngameDispatch).
 * @param {Object} e normalized env
 * @param {number} type building type or submenu of the row
 * @returns {number|null} BuildMenuGroup value or null
 */
function submenuFor(e, type) {
  if (type === R.SubmenuTempleComplexes) {
    return e.player.templeComplexPlaced ? G.MenuComplexUpgrades : G.MenuTempleComplexes;
  }
  return SUBMENU_BY_TYPE.get(type) ?? null;
}

/**
 * Computes the enabled flag of every build menu slot (BuildMenuUpdate). Editor and cheat modes enable all.
 * @param {Object} env caller state (see the module comment)
 * @returns {Uint8Array} 1 where enabled, indexed group * BUILD_MENU_ITEMS + row
 */
export function updateBuildMenu(env) {
  return computeEnabled(normalizeEnv(env));
}

/**
 * Number of items the group shows (BuildMenuCountItems).
 * @param {Object} env caller state
 * @param {number} category BuildMenuGroup value
 * @returns {number}
 */
export function countBuildMenuItems(env, category) {
  const e = normalizeEnv(env);
  return countRows(e, computeEnabled(e), category);
}

/**
 * Item count of each sidebar category (BuildMenuCountItems of every button after one BuildMenuUpdate).
 * @param {Object} env caller state
 * @returns {number[]} twelve counts in SIDEBAR_CATEGORY_ORDER
 */
export function sidebarCategoryCounts(env) {
  const e = normalizeEnv(env);
  const enabled = computeEnabled(e);
  return SIDEBAR_CATEGORY_ORDER.map((category) => countRows(e, enabled, category));
}

/**
 * Whether each sidebar category has at least one item (SidebarUpdateBuildButtons).
 * @param {Object} env caller state
 * @returns {boolean[]} twelve flags in SIDEBAR_CATEGORY_ORDER
 */
export function sidebarCategoryEnabled(env) {
  return sidebarCategoryCounts(env).map((count) => count >= 1);
}

/**
 * Popup rows of a group in the order and with the text the native popup draws (CityBuildPopupDrawForeground).
 * Text is [group, entry] in the native text table. Cost is the model cost of the drawn building, 0 if none.
 * Rows the native skips (unowned monuments) are left out. `row` is the drawn position.
 * @param {Object} env caller state
 * @param {number} category BuildMenuGroup value
 * @returns {Array<{row:number,type:number,text:[number,number],cost:number,submenu:number|null}>}
 */
export function buildMenuRows(env, category) {
  const e = normalizeEnv(env);
  const enabled = computeEnabled(e);
  const count = countRows(e, enabled, category);
  const types = BUILD_MENU_TYPES[category];
  const rows = [];
  let item = -1;
  for (let drawn = 0; drawn < count; drawn += 1) {
    item = nextItem(e, enabled, category, item);
    if (item === null) break;
    const type = types[item];
    const brush = brushOffset(category);
    // Editor list groups (brush, invasion, predator, monuments) pick their tool before the submenu check.
    const isListGroup = brush !== undefined || category === G.MenuInvasionPoints ||
      category === G.MenuPredatorPoints || category === G.MenuMonuments;
    const submenu = isListGroup ? null : submenuFor(e, type);
    let text;
    let cost = 0;
    if (brush !== undefined) {
      text = [48, type + brush];
    } else if (category === G.MenuInvasionPoints) {
      text = [48, type + (type <= 8 ? 9 : 39)];
    } else if (category === G.MenuPredatorPoints) {
      const first = e.climate === 2 ? 83 : e.climate === 1 ? 82 : 84;
      text = [64, drawn !== 0 ? e.climate + 102 : first];
    } else if (category === G.MenuMonuments) {
      const monument = e.goalDefinitionIds[type - 1] ?? 0;
      const owned = e.player.monumentDefinitionIds;
      const skip = ((item === 1 || item === 2) && monument === e.goalDefinitionIds[0] && owned[0] === 0) ||
        (item === 2 && monument === e.goalDefinitionIds[1] && owned[1] === 0) || monument === 0;
      if (skip) continue;
      text = [198, monument];
    } else {
      const complex = category === G.MenuComplexUpgrades
        ? e.buildings[e.player.templeComplexBuildingId]?.buildingType ?? 0 : 0;
      text = category === G.MenuComplexUpgrades ? [189, item + (complex - B.TempleComplexOsiris) * 2] : [28, type];
      cost = costOf(e, type);
    }
    rows.push({ row: drawn, type, text, cost, submenu });
  }
  return rows;
}

/**
 * Model cost of the building drawn for a type. Type 7 is drawn as 90; the fort (57) shows no cost.
 * @param {Object} e normalized env
 * @param {number} type building type
 * @returns {number}
 */
function costOf(e, type) {
  const drawn = type === 7 ? 90 : type;
  if (drawn === B.Fort) return 0;
  return e.models[drawn]?.cost ?? 0;
}

/**
 * God index of a temple building (native BuildingGroupIndex, game/building/TypeQueries.c): Osiris 0, Ra 1, Ptah 2,
 * Seth 3, Bast 4, -1 for any other building.
 * @param {{buildingType: number}|undefined} building building record
 * @returns {number} the god index, or -1
 */
export function buildingGroupIndex(building) {
  switch (building?.buildingType) {
    case BuildingType.TempleOsiris: case BuildingType.TempleComplexOsiris: return 0;
    case BuildingType.TempleRa: case BuildingType.TempleComplexRa: return 1;
    case BuildingType.TemplePtah: case BuildingType.TempleComplexPtah: return 2;
    case BuildingType.TempleSeth: case BuildingType.TempleComplexSeth: return 3;
    case BuildingType.TempleBast: case BuildingType.TempleComplexBast: return 4;
    default: return -1;
  }
}
