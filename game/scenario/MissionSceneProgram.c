#include "scenario/MissionSceneProgram.h"
#include "commerce/LuxuryGoods.h"
#include "simulation/FarmInitialization.h"
#include "monuments/PyramidImages.h"
#include "monuments/ScenarioSlots.h"
#include "ui/MessageIds.h"
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include "building/BuildMenuIds.h"
#include "building/BuildingTypeIds.h"
#include "editor/EditorToolIds.h"
#include "walker/WalkerTypeIds.h"

typedef struct PyramidBentByteBacking {
    uint8_t halfLayers[32]; /* Native5E68D8 */
    int32_t pixelHeights[30]; /* Native5E68F8 */
    int32_t selectedSize; /* Native5E6970, sole mutable selector */
    uint8_t followingLayoutBytes[1630]; /* Native5E6974..5E6FD1 */
} PyramidBentByteBacking;

_Static_assert(offsetof(PyramidBentByteBacking,pixelHeights)==0x20 &&
    offsetof(PyramidBentByteBacking,selectedSize)==0x98 &&
    offsetof(PyramidBentByteBacking,followingLayoutBytes)==0x9c,
    "native bent BYTE window fields");
_Static_assert(offsetof(PyramidBentByteBacking,followingLayoutBytes)+1630==1786,
    "whole-object BYTE view covers 6*255+255 inclusively");

typedef struct MissionSceneProgramDataContext {
    MissionSceneProgramContext program;
    MapSurfaceContext surfaceTables;
    RoadAccessContext roadTables;
    RoadAccessMap accessTables;
    BuildMenuContext menuTables;
    SidebarBuildButton sidebar[2][12];
    EmpireCityImageCatalog empireImages;
    RingOffsetTables rings;
    int16_t distanceOffsets[624];
    int32_t farmProgressMax; /*Actual unsaved BCA34C*/
    ComplexProgressContext complexTables;
    PyramidSummaryContext pyramidTables;
    PyramidPartLayoutEntry pyramidLayout[5][144],mastabaLayout[3][36];
    PyramidBentByteBacking bentBytes;
} MissionSceneProgramDataContext;

/* Relocated logical program data from pinned Pharaoh.exe SHA256
 * fde7cd6542ab00e3952d0366c0c5c52dde59a70160280f172e24d41406d33c8d.
 * Only fields consumed by the established C owners are retained; sidebar
 * reserved bytes and zero-count tutorial pointers are not C API inputs. */
/* Actual56F5A8..56F657: keep four preceding DWORDs for crop-1.
 * The first two also encode the immutable binary64 constant10.0. */
static const int32_t farmHarvestBacking[44]={
    0,1076101120,1202590843,1069841121,
    1,7,-1,-1,
    11,-1,-1,-1,
    4,0,-1,-1,
    3,-1,-1,-1,
    5,10,-1,-1,
    3,-1,-1,-1,
    -1,-1,-1,-1,
    8,-1,-1,-1,
    2,6,-1,-1,
    11,-1,-1,-1,
};

static const MapTileAreaOffset footprints[6][6]={
    {{0,0u},{1,1u},{2,2u},{3,3u},{4,4u},{5,5u}},
    {{228,8u},{229,9u},{230,10u},{231,11u},{232,12u},{233,13u}},
    {{456,16u},{457,17u},{458,18u},{459,19u},{460,20u},{461,21u}},
    {{684,24u},{685,25u},{686,26u},{687,27u},{688,28u},{689,29u}},
    {{912,32u},{913,33u},{914,34u},{915,35u},{916,36u},{917,37u}},
    {{1140,40u},{1141,41u},{1142,42u},{1143,43u},{1144,44u},{1145,45u}},
};

/* Native005CC9E0: 168 signed DWORDs. */
static const int32_t roadOffsets[168]={
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    -228,1,228,-1,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    -228,-227,2,230,457,456,227,-1,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    -228,-227,-226,3,231,459,686,685,684,455,227,-1,
    0,0,0,0,0,0,0,0,0,0,0,0,
    -228,-227,-226,-225,4,232,460,688,915,914,913,912,
    683,455,227,-1,0,0,0,0,0,0,0,0,
    -228,-227,-226,-225,-224,5,233,461,689,917,1144,1143,
    1142,1141,1140,911,683,455,227,-1,0,0,0,0,
    -228,-227,-226,-225,-224,-223,6,234,462,690,918,1146,
    1373,1372,1371,1370,1369,1368,1139,911,683,455,227,-1,
};

/* Native005CCE98: 336 signed DWORDs. */
static const int32_t roadXy[336]={
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,-1,1,0,0,1,-1,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,-1,1,-1,2,0,2,1,1,2,0,2,
    -1,1,-1,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,-1,1,-1,2,-1,3,0,3,1,3,2,
    2,3,1,3,0,3,-1,2,-1,1,-1,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,-1,1,-1,2,-1,3,-1,4,0,4,1,
    4,2,4,3,3,4,2,4,1,4,0,4,
    -1,3,-1,2,-1,1,-1,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
    0,-1,1,-1,2,-1,3,-1,4,-1,5,0,
    5,1,5,2,5,3,5,4,4,5,3,5,
    2,5,1,5,0,5,-1,4,-1,3,-1,2,
    -1,1,-1,0,0,0,0,0,0,0,0,0,
    0,-1,1,-1,2,-1,3,-1,4,-1,5,-1,
    6,0,6,1,6,2,6,3,6,4,6,5,
    5,6,4,6,3,6,2,6,1,6,0,6,
    -1,5,-1,4,-1,3,-1,2,-1,1,-1,0,
};

/* Native005CE3BC: 1140 signed DWORDs. */
static const int32_t menuTypes[1140]={
    [MenuRocks * BuildMenuItems] = EditorToolRock, EditorToolOreRock, EditorToolDune,
        EditorToolMonumentRock,
    [MenuHousing * BuildMenuItems] = HouseCrudeHut,
    [MenuClearLand * BuildMenuItems] = ClearLand,
    [MenuRoads * BuildMenuItems] = Road,
    [MenuFood * BuildMenuItems] = SubmenuFarms, WaterLiftTool, IrrigationDitch,
        CattleRanch, HuntingLodge, FishingWharf, WorkCamp,
    [MenuWaterAndHealth * BuildMenuItems] = Well, WaterSupply, Dentist, Apothecary,
        Physician, Mortuary,
    [MenuReligion * BuildMenuItems] = SubmenuShrines, SubmenuTemples,
        SubmenuTempleComplexes, Monuments, FestivalSquare,
    [MenuEducation * BuildMenuItems] = ScribalSchool, Library,
    [MenuEntertainment * BuildMenuItems] = Booth, Bandstand, Pavilion, SenetHouse,
        JugglerSchool, Conservatory, DanceSchool, Zoo,
    [MenuMunicipal * BuildMenuItems] = Firehouse, ArchitectPost, PoliceStation,
        TaxCollector, Courthouse, VillagePalaceUp, TownPalaceUp, CityPalace,
        PersonalMansion, FamilyMansion, DynastyMansion, Roadblock, WaterCrossings,
        SubmenuBeautification,
    [MenuIndustry * BuildMenuItems] = SubmenuRawMaterials, Jeweler, Potter, Brewery,
        Weaver, PapyrusMaker, Brickworks, Shipwright, LampMaker, PaintMaker,
        SubmenuGuilds,
    [MenuMilitary * BuildMenuItems] = SubmenuStoneDefenses, Recruiter, Fort,
        MilitaryAcademy, Weaponsmith, ChariotMaker, WarshipWharf, TransportWharf,
    [MenuStorage * BuildMenuItems] = Granary, Bazaar, StorageYard, Dock,
    [MenuEditorHouses * BuildMenuItems] =
        HouseCrudeHut, HouseSturdyHut, HouseMeagerShanty, HouseCommonShanty,
        HouseRoughCottage, HouseOrdinaryCottage, HouseModestHomestead,
        HouseSpaciousHomestead, HouseModestApartment, HouseSpaciousApartment,
        HouseCommonResidence, HouseSpaciousResidence, HouseElegantResidence,
        HouseFancyResidence, HouseCommonManor, HouseSpaciousManor,
        HouseElegantManor, HouseStatelyManor, HouseModestEstate,
        HousePalatialEstate,
    [MenuBrushSize * BuildMenuItems] = 1, 2, 3, 4, 5,
    [MenuEntryExit * BuildMenuItems] = 1, 2,
    [MenuElevation * BuildMenuItems] = 1, 2, 3,
    [MenuInvasionPoints * BuildMenuItems] = 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,
    [MenuRiverEntryExit * BuildMenuItems] = 1, 2,
    [MenuNatives * BuildMenuItems] = 1, SubmenuFarms, SubmenuRawMaterials,
    [MenuFarms * BuildMenuItems] = GrainFarm, LettuceFarm, ChickpeasFarm,
        PomegranatesFarm, FigFarm, BarleyFarm, FlaxFarm, HennaFarm,
    [MenuRawMaterials * BuildMenuItems] = WoodCutter, ClayPit, StoneQuarry,
        LimestoneQuarry, GraniteQuarry, SandstoneQuarry, ReedGatherer, GemstoneMine,
        GoldMine, CopperMine,
    [MenuGuilds * BuildMenuItems] = CarpentersGuild, StonemasonsGuild, BricklayersGuild,
        ArtisansGuild,
    [MenuTemples * BuildMenuItems] = TempleOsiris, TempleRa, TemplePtah, TempleSeth,
        TempleBast,
    [MenuTempleComplexes * BuildMenuItems] = TempleComplexOsiris, TempleComplexRa,
        TempleComplexPtah, TempleComplexSeth, TempleComplexBast,
    [MenuForts * BuildMenuItems] = FortInfantry, FortArchers, FortCharioteers,
    [MenuAnimalPoints * BuildMenuItems] = 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 17, 18, 19, 20, 34, 35, 36,
    [MenuWaterTerrain * BuildMenuItems] = 1, 2, 4,
    [MenuMonuments * BuildMenuItems] = 1, 2, 3,
    [MenuShrines * BuildMenuItems] = ShrineOsiris, ShrineRa, ShrinePtah, ShrineSeth,
        ShrineBast,
    [MenuMudDefenses * BuildMenuItems] = MudWall, MudTower, MudGatehouseUp,
    [MenuBrickDefenses * BuildMenuItems] = BrickWall, BrickTower, BrickGatehouseUp,
    [MenuStoneDefenses * BuildMenuItems] = Wall, Tower, GatehouseUp,
    [MenuWaterCrossings * BuildMenuItems] = SmallBridge, FerryLanding,
    [MenuBeautification * BuildMenuItems] = Gardens, Plaza, SmallStatue, MediumStatue,
        LargeStatue,
    [MenuComplexUpgrades * BuildMenuItems] = TempleComplexAltar, TempleComplexOracle,
    [MenuPredatorPoints * BuildMenuItems] = 1, 2,
};

/* Native005D06DC, five DWORDs per building kind. */
static const BuildingImageProperty buildingProperties[237]={
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},540,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{26,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},547,{0,0,0,0,0,0,0,0}},
    {{1,0,0,0,0,0,0,0},506,{2,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{4,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{4,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,2,0,0,0}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,2,0,0,0}},
    {{4,0,0,0,0,0,0,0},286,{0,0,0,0,2,0,0,0}},
    {{2,0,0,0,0,0,0,0},0,{0,0,0,0,2,0,0,0}},
    {{3,0,0,0,0,0,0,0},320,{0,0,0,0,2,0,0,0}},
    {{4,0,0,0,0,0,0,0},321,{0,0,0,0,2,0,0,0}},
    {{2,0,0,0,0,0,0,0},315,{0,0,0,0,2,0,0,0}},
    {{3,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},437,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},328,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,1,0,0,0},335,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},330,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,1,0,0,0},277,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,1,0,0,0},276,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,1,0,0,0},335,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,1,0,0,0},335,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},337,{0,0,0,0,5,0,0,0}},
    {{2,0,0,0,0,0,0,0},444,{0,0,0,0,5,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},336,{0,0,0,0,5,0,0,0}},
    {{3,0,0,0,0,0,0,0},335,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},311,{0,0,0,0,4,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},312,{0,0,0,0,4,0,0,0}},
    {{4,0,0,0,1,0,0,0},335,{1,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},333,{0,0,0,0,6,0,0,0}},
    {{3,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,1,0,0,0},335,{0,0,0,0,8,0,0,0}},
    {{2,0,0,0,1,0,0,0},0,{1,0,0,0,8,0,0,0}},
    {{2,0,0,0,1,0,0,0},0,{0,0,0,0,8,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{0,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},288,{0,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},289,{0,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},290,{0,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},345,{0,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},288,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},289,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},290,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},345,{1,0,0,0,3,0,0,0}},
    {{2,0,0,0,0,0,0,0},291,{0,0,0,0,0,0,0,0}},
    {{4,0,0,0,0,0,0,0},368,{0,0,0,0,0,0,0,0}},
    {{1,0,0,0,0,0,0,0},351,{0,0,0,0,1,0,0,0}},
    {{1,0,0,0,0,0,0,0},351,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},523,{0,0,0,0,1,0,0,0}},
    {{3,0,0,0,0,0,0,0},546,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},515,{0,0,0,0,0,0,0,0}},
    {{3,0,0,0,0,0,0,0},354,{0,0,0,0,255,255,255,255}},
    {{4,0,0,0,0,0,0,0},355,{0,0,0,0,255,255,255,255}},
    {{5,0,0,0,0,0,0,0},356,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,1,0,0,0},453,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},350,{0,0,0,0,6,0,0,0}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,7,0,0,0}},
    {{5,0,0,0,0,0,0,0},434,{0,0,0,0,7,0,0,0}},
    {{2,0,0,0,0,0,0,0},332,{0,0,0,0,7,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,7,0,0,0}},
    {{1,0,0,0,1,0,0,0},452,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,1,0,0,0},452,{2,0,0,0,255,255,255,255}},
    {{2,0,0,0,1,0,0,0},547,{0,0,0,0,0,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},292,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},325,{0,0,0,0,255,255,255,255}},
    {{4,0,0,0,0,0,0,0},442,{0,0,0,0,8,0,0,0}},
    {{3,0,0,0,0,0,0,0},435,{0,0,0,0,8,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{255,255,255,255,0,0,0,0}},
    {{2,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},494,{0,0,0,0,1,0,0,0}},
    {{3,0,0,0,0,0,0,0},494,{0,0,0,0,1,0,0,0}},
    {{3,0,0,0,0,0,0,0},494,{0,0,0,0,0,0,0,0}},
    {{3,0,0,0,0,0,0,0},494,{0,0,0,0,0,0,0,0}},
    {{3,0,0,0,0,0,0,0},494,{0,0,0,0,0,0,0,0}},
    {{3,0,0,0,0,0,0,0},494,{0,0,0,0,0,0,0,0}},
    {{2,0,0,0,0,0,0,0},456,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},439,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},334,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},309,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},385,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},391,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},392,{0,0,0,0,8,0,0,0}},
    {{2,0,0,0,0,0,0,0},388,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},394,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},445,{0,0,0,0,0,0,0,0}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},520,{0,0,0,0,6,0,0,0}},
    {{1,0,0,0,0,0,0,0},540,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},367,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},344,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},341,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},342,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},343,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},340,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},344,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},344,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},344,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},344,{0,0,0,0,3,0,0,0}},
    {{1,0,0,0,0,0,0,0},344,{0,0,0,0,3,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{3,0,0,0,0,0,0,0},294,{1,0,0,0,3,0,0,0}},
    {{2,0,0,0,0,0,0,0},454,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},457,{0,0,0,0,1,0,0,0}},
    {{1,0,0,0,0,0,0,0},505,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},505,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},505,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},505,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},347,{0,0,0,0,6,0,0,0}},
    {{1,0,0,0,0,0,0,0},0,{26,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},407,{26,0,0,0,255,255,255,255}},
    {{2,0,0,0,1,0,0,0},0,{1,0,0,0,255,255,255,255}},
    {{2,0,0,0,1,0,0,0},404,{1,0,0,0,255,255,255,255}},
    {{2,0,0,0,1,0,0,0},404,{0,0,0,0,8,0,0,0}},
    {{2,0,0,0,1,0,0,0},404,{0,0,0,0,8,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},360,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},326,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},357,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},338,{0,0,0,0,5,0,0,0}},
    {{2,0,0,0,0,0,0,0},514,{0,0,0,0,8,0,0,0}},
    {{3,0,0,0,0,0,0,0},525,{0,0,0,0,8,0,0,0}},
    {{2,0,0,0,1,0,0,0},338,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},331,{0,0,0,0,7,0,0,0}},
    {{4,0,0,0,0,0,0,0},442,{0,0,0,0,8,0,0,0}},
    {{4,0,0,0,0,0,0,0},442,{0,0,0,0,8,0,0,0}},
    {{4,0,0,0,0,0,0,0},316,{0,0,0,0,7,0,0,0}},
    {{5,0,0,0,0,0,0,0},308,{0,0,0,0,7,0,0,0}},
    {{6,0,0,0,0,0,0,0},287,{0,0,0,0,7,0,0,0}},
    {{2,0,0,0,0,0,0,0},314,{0,0,0,0,0,0,0,0}},
    {{4,0,0,0,0,0,0,0},368,{0,0,0,0,0,0,0,0}},
    {{3,0,0,0,0,0,0,0},524,{0,0,0,0,0,0,0,0}},
    {{1,0,0,0,0,0,0,0},351,{0,0,0,0,0,0,0,0}},
    {{3,0,0,0,0,0,0,0},346,{0,0,0,0,0,0,0,0}},
    {{2,0,0,0,0,0,0,0},346,{0,0,0,0,1,0,0,0}},
    {{3,0,0,0,0,0,0,0},346,{0,0,0,0,0,0,0,0}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{2,0,0,0,0,0,0,0},346,{0,0,0,0,0,0,0,0}},
    {{2,0,0,0,1,0,0,0},0,{0,0,0,0,8,0,0,0}},
    {{2,0,0,0,1,0,0,0},0,{0,0,0,0,8,0,0,0}},
    {{2,0,0,0,1,0,0,0},430,{0,0,0,0,8,0,0,0}},
    {{2,0,0,0,0,0,0,0},313,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},393,{0,0,0,0,1,0,0,0}},
    {{4,0,0,0,0,0,0,0},389,{0,0,0,0,8,0,0,0}},
    {{2,0,0,0,0,0,0,0},339,{0,0,0,0,5,0,0,0}},
    {{3,0,0,0,1,0,0,0},564,{0,0,0,0,7,0,0,0}},
    {{5,0,0,0,1,0,0,0},564,{0,0,0,0,7,0,0,0}},
    {{5,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{6,0,0,0,0,0,0,0},564,{0,0,0,0,7,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,0,0,0,0},564,{0,0,0,0,7,0,0,0}},
    {{1,0,0,0,1,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{1,0,0,0,1,0,0,0},497,{0,0,0,0,7,0,0,0}},
    {{2,0,0,0,0,0,0,0},307,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},465,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,1,0,0,0},760,{0,0,0,0,7,0,0,0}},
    {{2,0,0,0,1,0,0,0},761,{0,0,0,0,7,0,0,0}},
    {{2,0,0,0,1,0,0,0},762,{0,0,0,0,7,0,0,0}},
    {{2,0,0,0,0,0,0,0},466,{0,0,0,0,1,0,0,0}},
    {{1,0,0,0,1,0,0,0},564,{0,0,0,0,7,0,0,0}},
    {{1,0,0,0,0,0,0,0},0,{0,0,0,0,255,255,255,255}},
    {{3,0,0,0,0,0,0,0},494,{0,0,0,0,1,0,0,0}},
    {{1,0,0,0,0,0,0,0},766,{0,0,0,0,7,0,0,0}},
    {{6,0,0,0,0,0,0,0},716,{0,0,0,0,2,0,0,0}},
    {{1,0,0,0,0,0,0,0},764,{0,0,0,0,7,0,0,0}},
    {{1,0,0,0,0,0,0,0},765,{0,0,0,0,7,0,0,0}},
    {{1,0,0,0,0,0,0,0},795,{0,0,0,0,7,0,0,0}},
    {{1,0,0,0,0,0,0,0},766,{0,0,0,0,7,0,0,0}},
    {{2,0,0,0,0,0,0,0},741,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},736,{0,0,0,0,1,0,0,0}},
    {{2,0,0,0,0,0,0,0},737,{0,0,0,0,1,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,0,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,0,0,0,0}},
    {{0,0,0,0,0,0,0,0},0,{0,0,0,0,0,0,0,0}},
};

/* Native005793E8: 1 signed DWORDs. */
static const int32_t tutorialTypes0[1]={
    Firehouse,
};

/* Native005793EC: 3 signed DWORDs. */
static const int32_t tutorialTypes1[3]={
    HuntingLodge,Granary,Bazaar,
};

/* Native005793F8: 2 signed DWORDs. */
static const int32_t tutorialItems1[2]={
    7,0,
};

/* Native00579400: 1 signed DWORDs. */
static const int32_t tutorialTypes2[1]={
    WaterSupply,
};

/* Native00579404: 1 signed DWORDs. */
static const int32_t tutorialTypes3[1]={
    ArchitectPost,
};

/* Native00579408: 4 signed DWORDs. */
static const int32_t tutorialTypes4[4]={
    SubmenuShrines,SubmenuTemples,FestivalSquare,BuildingNone,
};

/* Native00579418: 1 signed DWORDs. */
static const int32_t tutorialItems4[1]={
    11,
};

/* Native0057941C: 2 signed DWORDs. */
static const int32_t tutorialTypes5[2]={
    Booth,JugglerSchool,
};

/* Native00579424: 1 signed DWORDs. */
static const int32_t tutorialItems5[1]={
    10,
};

/* Native00579428: 2 signed DWORDs. */
static const int32_t tutorialTypes6[2]={
    Apothecary,Physician,
};

/* Native00579430: 1 signed DWORDs. */
static const int32_t tutorialItems6[1]={
    8,
};

/* Native00579434: 4 signed DWORDs. */
static const int32_t tutorialTypes7[4]={
    ClayPit,SubmenuRawMaterials,Potter,StorageYard,
};

/* Native00579444: 1 signed DWORDs. */
static const int32_t tutorialItems7[1]={
    1,
};

/* Native00579448: 1 signed DWORDs. */
static const int32_t tutorialItems8[1]={
    4,
};

/* Native0057944C: 9 signed DWORDs. */
static const int32_t tutorialTypes9[9]={
    Gardens,SmallStatue,MediumStatue,LargeStatue,Plaza,SubmenuBeautification,FerryLanding,WaterCrossings,Roadblock,
};

/* Native00579470: 2 signed DWORDs. */
static const int32_t tutorialTypes10[2]={
    TaxCollector,PersonalMansion,
};

/* Native00579478: 2 signed DWORDs. */
static const int32_t tutorialItems10[2]={
    12,13,
};

/* Native00579480: 3 signed DWORDs. */
static const int32_t tutorialTypes11[3]={
    ScribalSchool,PapyrusMaker,ReedGatherer,
};

/* Native0057948C: 1 signed DWORDs. */
static const int32_t tutorialItems11[1]={
    9,
};

/* Native00579490: 1 signed DWORDs. */
static const int32_t tutorialItems12[1]={
    6,
};

/* Native00579494: 2 signed DWORDs. */
static const int32_t tutorialTypes13[2]={
    Pyramid,BricklayersGuild,
};

/* Native0057949C: 1 signed DWORDs. */
static const int32_t tutorialItems13[1]={
    14,
};

/* Native005794A0: 1 signed DWORDs. */
static const int32_t tutorialItems19[1]={
    5,
};

/* Native005794A4: 2 signed DWORDs. */
static const int32_t tutorialItems20[2]={
    2,3,
};

static const TutorialRule tutorialRules[26]={
    {0,1,tutorialTypes0,0,NULL,{.message=MessageFireInTheVillage}},
    {0,3,tutorialTypes1,2,tutorialItems1,{.message=MessageFoodOrFamine}},
    {0,1,tutorialTypes2,0,NULL,{.message=MessageCleanWater}},
    {0,1,tutorialTypes3,0,NULL,{.message=MessageCollapsedBuilding}},
    {1,4,tutorialTypes4,1,tutorialItems4,{.message=MessageTheGodsOfEgypt}},
    {1,2,tutorialTypes5,1,tutorialItems5,{.message=MessageEntertainment}},
    {2,2,tutorialTypes6,1,tutorialItems6,{.message=MessageBasicHealthcare}},
    {2,4,tutorialTypes7,1,tutorialItems7,{.message=MessageIndustry}},
    {2,0,NULL,1,tutorialItems8,{.message=MessageRequestsFromOtherCities}},
    {2,9,tutorialTypes9,0,NULL,{.message=MessageMunicipalStructures}},
    {3,2,tutorialTypes10,2,tutorialItems10,{.message=MessageFinances}},
    {4,3,tutorialTypes11,1,tutorialItems11,{.message=MessageEducation}},
    {4,0,NULL,1,tutorialItems12,{.message=MessageTradeWithOtherCities}},
    {4,2,tutorialTypes13,1,tutorialItems13,{.message=MessageMonuments}},
    {4,0,NULL,0,NULL,{.message=MessageTheWorldMap}},
    {0,0,NULL,0,NULL,{.message=MessageHousingAndRoads}},
    {1,0,NULL,0,NULL,{.message=MessageGoldAndCrime}},
    {2,0,NULL,0,NULL,{.message=MessageFarmingAlongTheNile}},
    {3,0,NULL,0,NULL,{.message=MessageDevelopingCulture}},
    {4,0,NULL,1,tutorialItems19,{.message=MessageGettingStarted}},
    {5,0,NULL,2,tutorialItems20,{.message=MessageSoldiersAndForts}},
    {6,0,NULL,0,NULL,{.message=MessageAtTheWatersEdge}},
    {7,0,NULL,0,NULL,{.message=MessageAtTheWatersEdgeBricks}},
    {8,0,NULL,0,NULL,{.message=MessageTheFinerThingsLuxuryGoods}},
    {9,0,NULL,0,NULL,{.message=MessageTheFinerThingsJewelry}},
    {10,0,NULL,0,NULL,{.message=MessageInnovations}},
};

/* Native005D1960: 5 signed DWORDs. */
static const int32_t difficultyPercentages[5]={
    200,100,100,100,75,
};

/* Native005D1988: 5 signed DWORDs. */
static const int32_t startingFavor[5]={
    70,60,50,50,40,
};

/* Native005D0320: 11 signed DWORDs. */
static const int32_t salaryByRank[11]={
    0,2,5,8,12,20,30,40,60,80,100,
};

/* Native005D2E60, ten signed DWORDs used by V91 upgrade. */
static const int32_t defaultResourcePrices[5][2]={{110,85},{40,30},{155,116},{250,190},{72,54}};
static const uint32_t exportCategories[6]={Grain,Pottery,Beer,Linen,Papyrus,LuxuryGoods};
const int32_t empireCultureTable[66][2]={
    {11,38},
    {11,38},
    {14,40},
    {9,38},
    {11,38},
    {11,38},
    {9,38},
    {15,42},
    {11,38},
    {14,44},
    {11,38},
    {14,46},
    {1,48},
    {14,50},
    {16,46},
    {9,38},
    {11,38},
    {11,38},
    {9,44},
    {11,38},
    {11,38},
    {16,46},
    {11,38},
    {9,44},
    {14,42},
    {11,38},
    {0,48},
    {5,40},
    {11,38},
    {11,38},
    {11,38},
    {4,40},
    {11,38},
    {11,38},
    {11,38},
    {11,38},
    {2,46},
    {12,42},
    {11,38},
    {11,38},
    {11,38},
    {11,38},
    {3,38},
    {14,44},
    {11,46},
    {9,42},
    {11,52},
    {11,38},
    {11,52},
    {9,38},
    {10,46},
    {11,38},
    {11,52},
    {11,40},
    {15,46},
    {11,38},
    {9,38},
    {4,48},
    {4,40},
    {11,38},
    {11,38},
    {14,44},
    {11,38},
    {11,38},
    {4,40},
    {4,40},
};
static const SidebarBuildButton sidebarInitial[2][12]={
    {{1,{0},0,1,{0}},{1,{0},0,3,{0}},{1,{0},0,2,{0}},{1,{0},0,4,{0}},{1,{0},0,10,{0}},{1,{0},0,12,{0}},{1,{0},0,8,{0}},{1,{0},0,6,{0}},{1,{0},0,7,{0}},{1,{0},0,5,{0}},{1,{0},0,9,{0}},{1,{0},0,11,{0}}},
    {{1,{0},0,1,{0}},{1,{0},0,3,{0}},{1,{0},0,2,{0}},{1,{0},0,4,{0}},{1,{0},0,10,{0}},{1,{0},0,12,{0}},{1,{0},0,8,{0}},{1,{0},0,6,{0}},{1,{0},0,7,{0}},{1,{0},0,5,{0}},{1,{0},0,9,{0}},{1,{0},0,11,{0}}},
};

/* 0x56f7f8 / ea14eddf370f51aa6ff61fc379d7b9b2df4f87a288a941c4fe667d10335143e4 */
static const int32_t infoLayerCounts[5]={12,18,24,30,36};
/* 0x56f80c / aa40162a9de91219204ffa2fa5a404d52a9e5aa4329f6170d803217ba83afd42 */
static const int32_t infoBentLayerCounts[5]={9,12,18,0,0};
/* 0x56f820 / 2573308f890ccadf8fa56bce0c0f06706c1e29b48d7cf0f37fcdd21a27a7f848 */
static const int32_t infoMastabaLayerCounts[3]={6,6,12};
/* 0x56f82c / d72843d91dda7ef175c3b5b3da7427b532bbc0704bcd5f5bc78eef13108adccc */
static const int32_t infoBentCasingTotals[3]={84,168,336};
/* 0x5f5c40 / 5c36971df24f40c1b82ada34c9cff77f95bc7a5adcf0ebd0ddd3b65556b71f03 */
static const int32_t infoBlockTotals[5]={216,552,1104,1920,3048};
/* 0x5f5c54 / 76ae2316b712b8e7cea39d0d23cf1ced4b875068dc6b4e1e14339a47bad1ee89 */
static const int32_t infoSteppedBlockTotals[5]={120,336,720,1320,2184};
/* 0x5f5c68 / c5595dbc3ac2146eff9a8409ab512d59fde75ab148d9389041a73f027c0e65b1 */
static const int32_t infoBentBlockTotals[5]={192,444,996,1644,2772};
/* 0x5f5c7c / a56ccf76e61fdea2a27be9bc5f26b9ac42ab9257bed834e21558d4912a0b457f */
static const int32_t infoMastabaBlockTotals[3]={55,121,373};
/* 0x5f5c88 / ad0115b2ce63f465c5306f552588233e019c466ba81d72fb0fc1eb5e51b0f230 */
static const int32_t infoPrepTotals[5]={401,901,1601,2501,3601};
/* 0x5f5c9c / fec960a672feb59d36097f7cd94c47a4f2ae3e1b9469c95120bc8cb7990e5bf7 */
static const int32_t infoMastabaPrepTotals[3]={50,126,180};
/* 0x570070 / 78421d0fab51fea237e2218b37378b48a73f6eb323703056a1abe38a74b07c7f */
static const int32_t infoDescriptorCounts[5]={6,12,18,24,30};
/* 5 variants x 48 x 20B. Five actual DWORDs, including both stored reserved DWORDs. */
static const PyramidWorkDescriptor infoWorkDescriptors[240]={
 {13,1,0,0,0},
 {14,2,0,15,0},
 {11,3,0,0,0},
 {9,4,0,7,0},
 {6,5,0,0,0},
 {5,6,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {31,1,0,0,0},
 {32,2,0,0,0},
 {33,3,0,0,0},
 {34,4,0,35,0},
 {29,5,0,0,0},
 {27,6,0,0,0},
 {9,7,0,7,0},
 {6,8,0,0,0},
 {5,9,0,0,0},
 {8,10,0,0,0},
 {10,11,0,12,0},
 {13,12,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {57,1,0,0,0},
 {58,2,0,0,0},
 {59,3,0,0,0},
 {60,4,0,0,0},
 {61,5,0,0,0},
 {62,6,0,0,0},
 {29,7,0,0,0},
 {27,8,0,0,0},
 {25,9,0,0,0},
 {23,10,0,21,0},
 {20,11,0,0,0},
 {19,12,0,0,0},
 {5,13,0,4,0},
 {8,14,0,0,0},
 {10,15,0,0,0},
 {13,16,0,0,0},
 {14,17,0,15,0},
 {11,18,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {91,1,0,0,0},
 {92,2,0,0,0},
 {93,3,0,0,0},
 {94,4,0,0,0},
 {95,5,0,0,0},
 {96,6,0,0,0},
 {62,7,0,63,0},
 {55,8,0,0,0},
 {53,9,0,0,0},
 {51,10,0,0,0},
 {49,11,0,0,0},
 {47,12,0,0,0},
 {20,13,0,0,0},
 {19,14,0,0,0},
 {18,15,0,0,0},
 {17,16,0,16,0},
 {22,17,0,0,0},
 {24,18,0,0,0},
 {10,19,0,12,0},
 {13,20,0,0,0},
 {14,21,0,0,0},
 {11,22,0,0,0},
 {9,23,0,7,0},
 {6,24,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {133,1,0,0,0},
 {134,2,0,0,0},
 {135,3,0,0,0},
 {136,4,0,0,0},
 {137,5,0,0,0},
 {138,6,0,0,0},
 {96,7,0,0,0},
 {97,8,0,0,0},
 {98,9,0,0,0},
 {89,10,0,0,0},
 {87,11,0,0,0},
 {85,12,0,0,0},
 {51,13,0,0,0},
 {49,14,0,0,0},
 {47,15,0,0,0},
 {45,16,0,43,0},
 {42,17,0,0,0},
 {41,18,0,0,0},
 {19,19,0,0,0},
 {18,20,0,0,0},
 {17,21,0,0,0},
 {22,22,0,0,0},
 {24,23,0,0,0},
 {26,24,0,0,0},
 {13,25,0,0,0},
 {14,26,0,15,0},
 {11,27,0,0,0},
 {9,28,0,7,0},
 {6,29,0,0,0},
 {5,30,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
 {0,0,0,0,0},
};
/* kind COLUMN projection from raw base 0x5e2ad8 + 0x0c. Reserved bytes are unconsumed typed padding, not raw geometry. */
static const ComplexPartDefinition infoMausoleumKindProjection[116]={
 {.kind=0},
 {.kind=1},
 {.kind=2},
 {.kind=3},
 {.kind=65540},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=65540},
 {.kind=4},
 {.kind=4356},
 {.kind=4},
 {.kind=16644},
 {.kind=4},
 {.kind=4612},
 {.kind=4},
 {.kind=16900},
 {.kind=4},
 {.kind=5124},
 {.kind=4},
 {.kind=17412},
 {.kind=4},
 {.kind=6148},
 {.kind=4},
 {.kind=18436},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=4},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=8453},
 {.kind=5},
 {.kind=33029},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=8709},
 {.kind=5},
 {.kind=33285},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=9221},
 {.kind=5},
 {.kind=33797},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=10245},
 {.kind=5},
 {.kind=34821},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=5},
 {.kind=10},
 {.kind=11},
 {.kind=10},
 {.kind=11},
 {.kind=10},
 {.kind=11},
 {.kind=12},
 {.kind=13},
 {.kind=12},
 {.kind=13},
 {.kind=12},
 {.kind=13},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=7},
 {.kind=65543},
 {.kind=7},
 {.kind=65543},
};
/* kind COLUMN projection from raw base 0x601dd8 + 0x0c. Reserved bytes are unconsumed typed padding, not raw geometry. */
static const ComplexPartDefinition infoSunTempleKindProjection[100]={
 {.kind=0},
 {.kind=1},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=4},
 {.kind=5},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=6},
 {.kind=3},
 {.kind=2},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=7},
 {.kind=11},
 {.kind=11},
 {.kind=11},
 {.kind=11},
 {.kind=11},
 {.kind=11},
 {.kind=8},
 {.kind=8},
 {.kind=10},
 {.kind=8},
 {.kind=8},
 {.kind=10},
 {.kind=8},
 {.kind=8},
 {.kind=10},
 {.kind=8},
 {.kind=8},
 {.kind=10},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=8},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=9},
 {.kind=12},
};
/* Native596084, 16B source stride. Slot pointers must be relocated to saved.destinations[149], never retained as PE addresses. */
static const int32_t infoSunReferenceIds[13]={Carpenter,Carpenter,Carpenter,Carpenter,StoneMason,Carpenter,StoneMason,Carpenter,StoneMason,Carpenter,StoneMason,Carpenter,StoneMason};

/* Exact initialized Native5E68D8..5E6FD1. Only selectedSize mutates.
 * BYTE view starts at this complete object's representation, never at an
 * exhausted halfLayers array. Win32/x86 keeps the original little-endian
 * int32_t representation. No read reaches the object's trailing C padding. */
static const PyramidBentByteBacking pyramidBentInitial={
 .halfLayers={
  0,1,0,0,0,0,0,1,1,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,
 },
 .pixelHeights={0,90,0,0,0,0,0,90,135,180,0,0,0,90,180,225,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
 .selectedSize=4,
 .followingLayoutBytes={
  0,0,0,0,254,255,255,255,4,0,0,0,0,0,0,0,255,255,255,255,255,255,255,255,
  8,0,0,0,0,0,0,0,1,0,0,0,255,255,255,255,5,0,0,0,0,0,0,0,
  254,255,255,255,0,0,0,0,10,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,1,0,0,0,2,0,0,0,0,0,0,0,6,0,0,0,0,0,0,0,
  253,255,255,255,1,0,0,0,12,0,0,0,0,0,0,0,255,255,255,255,1,0,0,0,
  2,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,
  3,0,0,0,1,0,0,0,7,0,0,0,0,0,0,0,254,255,255,255,2,0,0,0,
  13,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,3,0,0,0,1,0,0,0,
  2,0,0,0,2,0,0,0,9,0,0,0,0,0,0,0,255,255,255,255,3,0,0,0,
  14,0,0,0,0,0,0,0,1,0,0,0,3,0,0,0,11,0,0,0,0,0,0,0,
  0,0,0,0,4,0,0,0,15,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
 }
};

/* Data relocation only. Existing complete query/progress algorithms remain
 * the consumers. The bent selector is seeded exactly once at owner create. */
static void BindMonumentProgramTables(MissionSceneProgramDataContext *d)
{
    d->bentBytes=pyramidBentInitial;
    for(int32_t size=0;size<5;++size) for(int32_t part=0;part<144;++part) {
        const PyramidImageShape *source=&pyramidImageInitialData.regular[size][part];
        d->pyramidLayout[size][part]=(PyramidPartLayoutEntry){
            source->shape,(int32_t)source->native04};
    }
    for(int32_t size=0;size<3;++size) for(int32_t part=0;part<36;++part) {
        const PyramidImageShape *source=&pyramidImageInitialData.mastaba[size][part];
        d->mastabaLayout[size][part]=(PyramidPartLayoutEntry){
            source->shape,(int32_t)source->native04};
    }
    d->complexTables=(ComplexProgressContext){
        .mausoleumParts=infoMausoleumKindProjection,
        .sunTempleParts=infoSunTempleKindProjection,
        .referenceIds=infoSunReferenceIds};
    d->pyramidTables=(PyramidSummaryContext){
        .partCounts=(const int32_t *)(const void *)pyramidPartCounts,
        .mastabaPartCounts=(const int32_t *)(const void *)mastabaPartCounts,
        .layerCounts=infoLayerCounts,.bentLayerCounts=infoBentLayerCounts,
        .mastabaLayerCounts=infoMastabaLayerCounts,.bentCasingTotals=infoBentCasingTotals,
        .blockTotals=infoBlockTotals,.steppedBlockTotals=infoSteppedBlockTotals,
        .bentBlockTotals=infoBentBlockTotals,.mastabaBlockTotals=infoMastabaBlockTotals,
        .prepTotals=infoPrepTotals,.mastabaPrepTotals=infoMastabaPrepTotals,
        .pyramidLayout=(const PyramidPartLayoutEntry (*)[144])d->pyramidLayout,
        .mastabaLayout=(const PyramidPartLayoutEntry (*)[36])d->mastabaLayout,
        .bentHalfLayerBytes=(const uint8_t *)(const void *)&d->bentBytes,
        .descriptorCounts=infoDescriptorCounts,.descriptors=infoWorkDescriptors};
}

static void BindProgram(MissionSceneProgramDataContext *d,
    const CampaignIndex *campaign,const uint32_t (*exportLimits)[6])
{
    memset(d,0,sizeof(*d));
    BindMonumentProgramTables(d);
    FarmMaxProgressConstruct(&d->farmProgressMax);
    const MapRingInitContext rings={&d->rings,d->distanceOffsets};
    MapRingInitialize(&rings);
    d->surfaceTables.footprints=footprints;
    d->surfaceTables.rings=&d->rings;
    d->surfaceTables.distanceOffsets=d->distanceOffsets;
    d->roadTables.ringOffsets=roadOffsets;
    d->roadTables.ringXy=roadXy;
    d->accessTables.perimeterOffsets=(const int32_t (*)[24])roadOffsets;
    d->accessTables.coordinateOffsets=(const int32_t (*)[24][2])roadXy;
    memcpy(d->sidebar,sidebarInitial,sizeof(d->sidebar));
    d->menuTables.types=menuTypes;
    d->menuTables.tutorialRules=tutorialRules;
    d->menuTables.finalMissionId=4;
    d->menuTables.sidebarButtons[0]=d->sidebar[0];
    d->menuTables.sidebarButtons[1]=d->sidebar[1];
    d->empireImages.nameOffsets=empireCultureTable;
    d->program=(MissionSceneProgramContext){
        .surfaceTables=&d->surfaceTables,.roadTables=&d->roadTables,.accessTables=&d->accessTables,
        .menuTables=&d->menuTables,.empireImages=&d->empireImages,.buildingProperties=buildingProperties,
        .defaultResourcePrices=defaultResourcePrices,.exportCategories=exportCategories,.exportLimits=exportLimits,
        .campaignIndex=campaign,.difficultyPercentages=difficultyPercentages,
        .startingFavor=startingFavor,.salaryByRank=salaryByRank,
        .farmProgressMax=&d->farmProgressMax,.farmHarvestMonths=farmHarvestBacking+4,
        .complexTables=&d->complexTables,.pyramidTables=&d->pyramidTables,
        .pyramidSizeSelector=&d->bentBytes.selectedSize};
}

MissionSceneProgramDataContext *MissionSceneProgramCreate(
    const CampaignIndex *campaign,const uint32_t (*exportLimits)[6])
{
    if(campaign==NULL || exportLimits==NULL) return NULL;
    MissionSceneProgramDataContext *d=malloc(sizeof(*d));
    if(d!=NULL) BindProgram(d,campaign,exportLimits);
    return d;
}
const MissionSceneProgramContext *MissionSceneProgramData(
    const MissionSceneProgramDataContext *data)
{return data!=NULL?&data->program:NULL;}
void MissionSceneProgramDestroy(MissionSceneProgramDataContext *data)
{free(data);}
