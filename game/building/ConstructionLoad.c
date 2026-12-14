#include "building/ConstructionLoad.h"
#include "commerce/ResourceIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "building/VenueImages.h"
#include "commerce/StorageQueries.h"
#include "core/StaticObjects.h"
#include "map/ConstructionRegionImages.h"
#include "building/BuildingStateIds.h"
#include "map/OrientationIds.h"
#include "scenario/PlayerRecord.h"

/* Complete owner of native00470990, reused from ConstructionLoad56.c.
 * Building byte/word aliases below retain their native overlay locations. */
_Static_assert(offsetof(BuildingTypeRecord,prevPartBuildingId)==0x38 &&
    offsetof(BuildingTypeRecord,storageLinkAmount)==0x3c &&
    offsetof(BuildingTypeRecord,houseDiseaseState)==0x87 &&
    offsetof(BuildingTypeRecord,orientation)==0xaa &&
    offsetof(BuildingTypeRecord,ferryQueueId)==0xca,
    "native construction record aliases");

static void *SupportData(const ConstructionLoadOperations *ops)
{return ops->supportUserData != NULL ? ops->supportUserData : ops->userData;}

static int32_t ConstructionSigned(uint32_t value)
{return value<=INT32_MAX?(int32_t)value:(int32_t)((int64_t)value-INT64_C(4294967296));}
static int32_t ConstructionAdd(int32_t value,int32_t delta)
{return ConstructionSigned((uint32_t)value+(uint32_t)delta);}
static BuildingTypeRecord *ConstructionBuilding(ConstructionLoadContext *c,int32_t id)
{return &c->surface->buildings[id];}
static uint32_t ConstructionImage(ConstructionLoadContext *c,int32_t group)
{return c->surface->groups[group].firstImage;}

enum ConstructionNativeKind {
    ImageGroupApothecary = 337,
    ImageGroupArchitectPost = 350,
    ImageGroupArtisansGuild = 741,
    ImageGroupBazaar = 291,
    ImageGroupBooth = 383,
    ImageGroupBrewery = 385,
    ImageGroupBricklayersGuild = 326,
    ImageGroupBrickworks = 393,
    ImageGroupCarpentersGuild = 360,
    ImageGroupCauseway = 761,
    ImageGroupChariotMaker = 389,
    ImageGroupCityPalace = 287,
    ImageGroupClayPit = 309,
    ImageGroupConservatory = 320,
    ImageGroupCopperMine = 465,
    ImageGroupCourthouse = 331,
    ImageGroupDanceSchool = 321,
    ImageGroupDentist = 336,
    ImageGroupDock = 546,
    ImageGroupDockBlood = 729,
    ImageGroupDynastyMansion = 356,
    ImageGroupFamilyMansion = 355,
    ImageGroupFerryLanding = 520,
    ImageGroupFerryLandingBlood = 728,
    ImageGroupFirehouse = 347,
    ImageGroupFishingWharf = 515,
    ImageGroupFishingWharfBlood = 727,
    ImageGroupFort = 335,
    ImageGroupGemstoneMine = 457,
    ImageGroupGoldMine = 454,
    ImageGroupGrainCrops = 325,
    ImageGroupGranary = 368,
    ImageGroupHuntingLodge = 445,
    ImageGroupJeweler = 388,
    ImageGroupJugglerSchool = 315,
    ImageGroupLampMaker = 736,
    ImageGroupLargeStatueVariants = 745,
    ImageGroupLibrary = 312,
    ImageGroupMediumStatueVariants = 746,
    ImageGroupMilitaryAcademy = 442,
    ImageGroupMissionPost = 453,
    ImageGroupMortuary = 444,
    ImageGroupMortuaryTemple = 760,
    ImageGroupNativeHut = 452,
    ImageGroupPaintMaker = 737,
    ImageGroupPapyrusMaker = 313,
    ImageGroupPavilion = 317,
    ImageGroupPersonalMansion = 354,
    ImageGroupPhysician = 339,
    ImageGroupPoliceStation = 333,
    ImageGroupPotter = 394,
    ImageGroupPyramidEntryTile = 497,
    ImageGroupRecruiter = 435,
    ImageGroupRoadblock = 367,
    ImageGroupRuinSmallHouse = 532,
    ImageGroupRuins = 533,
    ImageGroupSandstoneQuarry = 466,
    ImageGroupScribalSchool = 311,
    ImageGroupSenetHouse = 286,
    ImageGroupShipwright = 523,
    ImageGroupShipwrightBlood = 723,
    ImageGroupSmallStatueVariants = 747,
    ImageGroupSphinxEndA = 564,
    ImageGroupSphinxEndB = 566,
    ImageGroupSphinxMiddle = 565,
    ImageGroupStoneQuarry = 456,
    ImageGroupStonemasonsGuild = 357,
    ImageGroupStorageYard = 351,
    ImageGroupStorageYardGoods = 353,
    ImageGroupStorageYardGoodsLate = 714,
    ImageGroupStorageYardSpace = 352,
    ImageGroupTaxCollector = 332,
    ImageGroupTempleBast = 345,
    ImageGroupTempleOsiris = 294,
    ImageGroupTemplePtah = 289,
    ImageGroupTempleRa = 288,
    ImageGroupTempleSeth = 290,
    ImageGroupTower = 404,
    ImageGroupTownPalace = 308,
    ImageGroupTransportWharf = 514,
    ImageGroupTransportWharfBlood = 725,
    ImageGroupValleyTemple = 762,
    ImageGroupVillagePalace = 316,
    ImageGroupWarshipWharf = 525,
    ImageGroupWarshipWharfBlood = 724,
    ImageGroupWaterSupply = 338,
    ImageGroupWeaponsmith = 392,
    ImageGroupWeaver = 391,
    ImageGroupWell = 292,
    ImageGroupWoodCutter = 334,
    ImageGroupWorkCamp = 346,
    ImageGroupZoo = 716,
    TerrainBuilding = 8,
    TerrainCanal = 256,
    TerrainGatehouse = 32768,
    TerrainRoad = 64,
    TerrainWallKinds = 12599296,
};

enum ConstructionRule {
    ConstructionGridStride = 228,
    ConstructionStatueFacingMask = 15,
    ConstructionStatueVariantShift = 4,
    ConstructionStatueDirections = 4,
    ConstructionStockLateFirst = 31,
    ConstructionStockImagesPerResource = 4,
    ConstructionYardCells = 9,
    ConstructionTempleScriptSlot = 10,
    ConstructionRuinRandomMask = 3,
    ConstructionRuinImages = 9,
    ConstructionTowerWallRadius = 10,
    ConstructionNativeHutVariantMask = 1,
    ConstructionHalfTurnVariantMask = 1
};
/* The native footprint helpers read the live map globals; the typed view is
 * refreshed from the surface before each use, as rotated buildings do. */
static BuildingFootprintMap *ConstructionWaterFootprint(ConstructionLoadContext *c)
{
    MapBindWaterFootprint(c->waterFootprint,c->surface);
    return c->waterFootprint;
}
static void ConstructionPublish(ConstructionLoadContext *c,int32_t id,int32_t x,int32_t y,int32_t size,uint32_t image,uint32_t terrain)
{MapPlaceSurfaceSquare(c->surface,(uint16_t)id,x,y,size,size,image,terrain);}
static void ConstructionClearSelections(ConstructionLoadContext *c)
{
    c->monumentSelections[5]=0;
    c->monumentSelections[4]=0;
    c->monumentSelections[2]=0;
    c->monumentSelections[3]=0;
    c->monumentSelections[0]=0;
    c->monumentSelections[1]=0;
}
static uint32_t ConstructionGridOffset(ConstructionLoadContext *c,int32_t x,int32_t y)
{return (uint32_t)c->surface->map->origin+(uint32_t)y*ConstructionGridStride+(uint32_t)x;}
/* Native simple switch arms contain a live image-group load and publication. */
static int ConstructionBaseImage(ConstructionLoadContext *c,int32_t kind,uint32_t *image)
{
    switch(kind) {
    case NativeCrops:
        *image=ConstructionImage(c,ImageGroupGrainCrops);return 1;
    case PaintMaker:
        *image=ConstructionImage(c,ImageGroupPaintMaker);return 1;
    case SenetHouse:
    case BullfightSchool:
        *image=ConstructionImage(c,ImageGroupSenetHouse);return 1;
    case Conservatory:
        *image=ConstructionImage(c,ImageGroupConservatory);return 1;
    case DanceSchool:
        *image=ConstructionImage(c,ImageGroupDanceSchool);return 1;
    case JugglerSchool:
        *image=ConstructionImage(c,ImageGroupJugglerSchool);return 1;
    case Apothecary:
        *image=ConstructionImage(c,ImageGroupApothecary);return 1;
    case Mortuary:
        *image=ConstructionImage(c,ImageGroupMortuary);return 1;
    case Dentist:
        *image=ConstructionImage(c,ImageGroupDentist);return 1;
    case ScribalSchool:
        *image=ConstructionImage(c,ImageGroupScribalSchool);return 1;
    case Library:
        *image=ConstructionImage(c,ImageGroupLibrary);return 1;
    case PoliceStation:
        *image=ConstructionImage(c,ImageGroupPoliceStation);return 1;
    case TempleOsiris:
    case TempleGod5:
    case TempleGod6:
    case TempleGod7:
    case TempleGod8:
    case TempleGod9:
        *image=ConstructionImage(c,ImageGroupTempleOsiris);return 1;
    case TempleRa:
        *image=ConstructionImage(c,ImageGroupTempleRa);return 1;
    case TemplePtah:
        *image=ConstructionImage(c,ImageGroupTemplePtah);return 1;
    case TempleSeth:
        *image=ConstructionImage(c,ImageGroupTempleSeth);return 1;
    case TempleBast:
        *image=ConstructionImage(c,ImageGroupTempleBast);return 1;
    case MissionPost:
        *image=ConstructionImage(c,ImageGroupMissionPost);return 1;
    case ArchitectPost:
        *image=ConstructionImage(c,ImageGroupArchitectPost);return 1;
    case TaxCollector:
        *image=ConstructionImage(c,ImageGroupTaxCollector);return 1;
    case Well:
        *image=ConstructionImage(c,ImageGroupWell);return 1;
    case MilitaryAcademy2:
    case MilitaryAcademy3:
        *image=ConstructionImage(c,ImageGroupMilitaryAcademy);return 1;
    case StoneQuarry:
        *image=ConstructionImage(c,ImageGroupStoneQuarry);return 1;
    case WoodCutter:
        *image=ConstructionImage(c,ImageGroupWoodCutter);return 1;
    case ClayPit:
        *image=ConstructionImage(c,ImageGroupClayPit);return 1;
    case Brewery:
        *image=ConstructionImage(c,ImageGroupBrewery);return 1;
    case Weaver:
        *image=ConstructionImage(c,ImageGroupWeaver);return 1;
    case Weaponsmith:
        *image=ConstructionImage(c,ImageGroupWeaponsmith);return 1;
    case Jeweler:
        *image=ConstructionImage(c,ImageGroupJeweler);return 1;
    case Potter:
        *image=ConstructionImage(c,ImageGroupPotter);return 1;
    case HuntingLodge:
        *image=ConstructionImage(c,ImageGroupHuntingLodge);return 1;
    case GoldMine:
        *image=ConstructionImage(c,ImageGroupGoldMine);return 1;
    case GemstoneMine:
        *image=ConstructionImage(c,ImageGroupGemstoneMine);return 1;
    case Firehouse:
        *image=ConstructionImage(c,ImageGroupFirehouse);return 1;
    case CarpentersGuild:
        *image=ConstructionImage(c,ImageGroupCarpentersGuild);return 1;
    case BricklayersGuild:
        *image=ConstructionImage(c,ImageGroupBricklayersGuild);return 1;
    case StonemasonsGuild:
        *image=ConstructionImage(c,ImageGroupStonemasonsGuild);return 1;
    case WaterSupply:
        *image=ConstructionImage(c,ImageGroupWaterSupply);return 1;
    case Courthouse:
        *image=ConstructionImage(c,ImageGroupCourthouse);return 1;
    case WorkCamp:
        *image=ConstructionImage(c,ImageGroupWorkCamp);return 1;
    case PapyrusMaker:
        *image=ConstructionImage(c,ImageGroupPapyrusMaker);return 1;
    case Brickworks:
        *image=ConstructionImage(c,ImageGroupBrickworks);return 1;
    case ChariotMaker:
        *image=ConstructionImage(c,ImageGroupChariotMaker);return 1;
    case Physician:
        *image=ConstructionImage(c,ImageGroupPhysician);return 1;
    case CopperMine:
        *image=ConstructionImage(c,ImageGroupCopperMine);return 1;
    case SandstoneQuarry:
        *image=ConstructionImage(c,ImageGroupSandstoneQuarry);return 1;
    case Zoo:
        *image=ConstructionImage(c,ImageGroupZoo);return 1;
    case ArtisansGuild:
        *image=ConstructionImage(c,ImageGroupArtisansGuild);return 1;
    case LampMaker:
        *image=ConstructionImage(c,ImageGroupLampMaker);return 1;
    default:return 0;
    }
}
static void ConstructionPlaceFort(ConstructionLoadContext *c,uint32_t owner,int32_t kind,int32_t id,int32_t x,int32_t y,
    int32_t size,uint32_t creating)
{
    ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupFort),TerrainBuilding);
    int32_t ground;
    if (!creating) ground=ConstructionBuilding(c,id)->nextPartBuildingId;
    else {
        int32_t formationId=c->operations->legionCreate(c->operations->userData,id);
        BuildingTypeRecord *building=ConstructionBuilding(c,id);
        building->prevPartBuildingId=0;
        building->formationId=(int16_t)formationId;
        int32_t walkerType,savedIndex;
        if (kind==FortCharioteers) {walkerType=Charioteer;savedIndex=2;}
        else if (kind==FortArchers) {walkerType=Archer;savedIndex=1;}
        else {walkerType=Infantry;savedIndex=0;}
        building->subtype=(int16_t)walkerType;
        ConstructionFormation *formation=&c->formations[formationId];
        volatile ConstructionSavedLegion *saved=&c->savedLegions[savedIndex];
        uint8_t savedTroops=saved->troopCount.bytes.low;
        formation->walkerType=(int16_t)walkerType;
        if (savedTroops) {
            formation->legionId=saved->legionId.bytes.low;
            c->operations->legionAddSoldiers(c->operations->userData,(int32_t)(saved->troopCount.value&UINT8_MAX),formationId,
                ConstructionAdd(x,4),ConstructionAdd(y,1));
            formation->experience=(int16_t)saved->experience.words.low;
            saved->experience.value=UINT32_MAX;
            saved->troopCount.bytes.low=0;
            saved->legionId.bytes.low=UINT8_MAX;
        }
        ground=BuildingAllocate(c->allocation,owner,FortGround,
            ConstructionAdd(x,3),ConstructionAdd(y,-1),0,0);
        MapBuildingUndoCapture(c->surface->undo,ground);
        BuildingTypeRecord *created=ConstructionBuilding(c,ground);
        created->formationId=(int16_t)formationId;
        created->prevPartBuildingId=(int16_t)id;
        building->nextPartBuildingId=(int16_t)ground;
        created->nextPartBuildingId=0;
    }
    ConstructionPublish(c,ground,ConstructionAdd(x,3),ConstructionAdd(y,-1),4,
        ConstructionImage(c,ImageGroupFort)+1,TerrainBuilding);
}
static void ConstructionPlaceStorageYard(ConstructionLoadContext *c,uint32_t owner,int32_t id,int32_t x,int32_t y,
    int32_t size,uint32_t creating)
{
    typedef struct {int32_t dx,dy,imageGroup;} YardCell;
    /* Native471E96/9A initialize the first two zero coordinates, which the
     * decompiler split from its remaining25-DWORD local array. */
    static const YardCell cells[ConstructionYardCells]={
        {0,0,ImageGroupStorageYard},{1,0,ImageGroupStorageYardSpace},
        {2,0,ImageGroupStorageYardSpace},{0,1,ImageGroupStorageYardSpace},
        {1,1,ImageGroupStorageYardSpace},{2,1,ImageGroupStorageYardSpace},
        {0,2,ImageGroupStorageYardSpace},{1,2,ImageGroupStorageYardSpace},
        {2,2,ImageGroupStorageYardSpace}
    };
    int32_t previous=id;
    if (creating) {
        ConstructionBuilding(c,id)->storageId=(uint8_t)c->operations->storageAllocate(SupportData(c->operations),id);
        ConstructionBuilding(c,id)->prevPartBuildingId=0;
    }
    for (int32_t index=0;index<ConstructionYardCells;++index) {
        uint32_t image=ConstructionImage(c,cells[index].imageGroup);
        if (index>0 && !creating) {
            int32_t resource=ConstructionBuilding(c,id)->subtype;
            if (resource) {
                if (resource<ConstructionStockLateFirst)
                    image=ConstructionImage(c,ImageGroupStorageYardGoods)+(uint32_t)resource*4u-4u;
                else image=ConstructionImage(c,ImageGroupStorageYardGoodsLate)+
                    (uint32_t)resource*4u-ConstructionStockLateFirst*4u;
                image+=NativeReturnZero();
                image+=(uint32_t)StorageImageLevel(ConstructionBuilding(c,id)->storageLinkAmount);
            }
        }
        ConstructionPublish(c,id,ConstructionAdd(x,cells[index].dx),ConstructionAdd(y,cells[index].dy),
            size,image,TerrainBuilding);
        if (index<ConstructionYardCells-1) {
            if (!creating) id=ConstructionBuilding(c,id)->nextPartBuildingId;
            else {
                id=BuildingAllocate(c->allocation,owner,StorageRoom,
                    ConstructionAdd(x,cells[index+1].dx),ConstructionAdd(y,cells[index+1].dy),0,0);
                MapBuildingUndoCapture(c->surface->undo,id);
                ConstructionBuilding(c,id)->prevPartBuildingId=(int16_t)previous;
                ConstructionBuilding(c,previous)->nextPartBuildingId=(int16_t)id;
            }
            previous=id;
        }
    }
}
static uint32_t ConstructionStatueImage(ConstructionLoadContext *c,int32_t kind,int32_t id)
{
    const BuildingTypeRecord *building=ConstructionBuilding(c,id);
    int32_t facing=(int32_t)(building->orientation&ConstructionStatueFacingMask)-(*c->surface->orientation)/2;
    uint32_t variant=building->orientation>>ConstructionStatueVariantShift;
    --facing;if (facing<0) facing+=ConstructionStatueDirections;
    uint32_t image;
    if (variant<2) image=ConstructionImage(c,c->properties[kind].imageGroup);
    else {
        int32_t group=kind==SmallStatue?ImageGroupSmallStatueVariants:
            kind==MediumStatue?ImageGroupMediumStatueVariants:ImageGroupLargeStatueVariants;
        image=ConstructionImage(c,group)-8u;
    }
    return image+variant*ConstructionStatueDirections+(uint32_t)facing;
}

static void ConstructionPlaceSphinx(ConstructionLoadContext *c,uint32_t owner,int32_t id,int32_t x,int32_t y,int32_t size,uint32_t creating)
{
    if (creating) {
        c->cities[(*c->currentPlayer)].sphinxStage=1;
        SphinxResetWorkSpots(c->animations->sphinx,c->animationScripts,c->animationScriptCount,c->random);
        ConstructionBuilding(c,id)->subtype=((*c->surface->orientation)==OrientationTop||(*c->surface->orientation)==OrientationBottom)?0:3;
        ConstructionBuilding(c,id)->prevPartBuildingId=0;
        int32_t middle=BuildingAllocate(c->allocation,owner,Sphinx,ConstructionAdd(x,6),y,0,0);
        MapBuildingUndoCapture(c->surface->undo,middle);
        ConstructionBuilding(c,middle)->subtype=((*c->surface->orientation)==OrientationTop||(*c->surface->orientation)==OrientationBottom)?1:4;
        ConstructionBuilding(c,middle)->prevPartBuildingId=(int16_t)id;
        ConstructionBuilding(c,id)->nextPartBuildingId=(int16_t)middle;
        ConstructionBuilding(c,middle)->nextPartBuildingId=0;
        int32_t end=BuildingAllocate(c->allocation,owner,Sphinx,ConstructionAdd(x,12),y,0,0);
        MapBuildingUndoCapture(c->surface->undo,end);
        ConstructionBuilding(c,end)->subtype=((*c->surface->orientation)==OrientationTop||(*c->surface->orientation)==OrientationBottom)?2:5;
        ConstructionBuilding(c,end)->prevPartBuildingId=(int16_t)middle;
        ConstructionBuilding(c,middle)->nextPartBuildingId=(int16_t)end;
        ConstructionBuilding(c,end)->nextPartBuildingId=0;
        c->operations->sphinxCreate(SupportData(c->operations),id);
    }
    if (BuildingFollowLink(c->surface->buildings,id)==id) {
        uint32_t image;
        if ((*c->surface->orientation)==OrientationTop) image=ConstructionImage(c,ImageGroupSphinxEndA)+1;
        else if ((*c->surface->orientation)==OrientationBottom) image=ConstructionImage(c,ImageGroupSphinxEndB)+1;
        else {
            image=ConstructionImage(c,ImageGroupSphinxEndB);
            if ((*c->surface->orientation)!=OrientationRight) image=ConstructionImage(c,ImageGroupSphinxEndA);
        }
        ConstructionPublish(c,id,x,y,size,image,TerrainBuilding);
        int32_t middle=ConstructionBuilding(c,id)->nextPartBuildingId;
        if ((*c->surface->orientation)==OrientationTop) image=ConstructionImage(c,ImageGroupSphinxMiddle)+1;
        else if ((*c->surface->orientation)==OrientationBottom) image=ConstructionImage(c,ImageGroupSphinxMiddle)+1;
        else if ((*c->surface->orientation)==OrientationRight||(*c->surface->orientation)==OrientationLeft) image=ConstructionImage(c,ImageGroupSphinxMiddle);
        ConstructionPublish(c,middle,ConstructionAdd(x,6),y,size,image,TerrainBuilding);
        uint32_t endImage;
        if ((*c->surface->orientation)==OrientationTop) endImage=ConstructionImage(c,ImageGroupSphinxEndB)+1;
        else if ((*c->surface->orientation)==OrientationBottom) endImage=ConstructionImage(c,ImageGroupSphinxEndA)+1;
        else {
            endImage=ConstructionImage(c,ImageGroupSphinxEndA);
            if ((*c->surface->orientation)!=OrientationRight) {
                endImage=image;
                if ((*c->surface->orientation)==OrientationLeft) endImage=ConstructionImage(c,ImageGroupSphinxEndB);
            }
        }
        ConstructionPublish(c,ConstructionBuilding(c,middle)->nextPartBuildingId,ConstructionAdd(x,12),y,size,endImage,TerrainBuilding);
    }
    SphinxLoadStageLibraries(c->libraries,c->cities[*c->currentPlayer].sphinxStage,c->sphinxStageNames,c->sphinxFixedLibrary);
}
static void ConstructionStorePalace(ConstructionLoadContext *c,int32_t id,int32_t x,int32_t y)
{
    CityRecord *city=&c->cities[(*c->currentPlayer)];
    if (city->palaceGridOffset) return;
    city->palaceBuildingId=id;
    city->palaceX=(int16_t)x;
    city->palaceY=(int16_t)y;
    city->palaceGridOffset=ConstructionSigned(ConstructionGridOffset(c,x,y));
}
static void ConstructionPublishWaterfront(ConstructionLoadContext *c,int32_t kind,int32_t id,int32_t x,int32_t y)
{
    if (kind==FishingWharf||kind==TransportWharf||kind==FerryLanding)
        c->operations->waterDetermineOrientationSize2(c->operations->userData,x,y,0,0);
    else MapWaterDetermineOrientationSize3(c->waterOrientationMap,x,y,0);
    ConstructionBuilding(c,id)->orientation=(uint8_t)*c->waterOrientation;
    uint32_t blood=(uint8_t)MapSweepHasPassed(*c->surface->sweepCountdown,*c->surface->sweepStart,x),image;
    switch (kind) {
    case Shipwright:image=ConstructionImage(c,blood?ImageGroupShipwrightBlood:ImageGroupShipwright);break;
    case Dock:case DockUp:image=ConstructionImage(c,blood?ImageGroupDockBlood:ImageGroupDock);break;
    case FishingWharf:image=ConstructionImage(c,blood?ImageGroupFishingWharfBlood:ImageGroupFishingWharf);break;
    case TransportWharf:image=ConstructionImage(c,blood?ImageGroupTransportWharfBlood:ImageGroupTransportWharf);break;
    case WarshipWharf:image=ConstructionImage(c,blood?ImageGroupWarshipWharfBlood:ImageGroupWarshipWharf);break;
    default:image=ConstructionImage(c,blood?ImageGroupFerryLandingBlood:ImageGroupFerryLanding);break;
    }
    image+=(*c->waterImageOffset);
    if (kind==FishingWharf||kind==TransportWharf||kind==FerryLanding)
        MapBuildingTilesAddWaterSize2(ConstructionWaterFootprint(c),(int16_t)id,x,y,image);
    else MapBuildingTilesAddWaterSize3(ConstructionWaterFootprint(c),(int16_t)id,x,y,image);
}

void BuildingConstructionAddToMap(ConstructionLoadContext *c,uint32_t owner,int32_t kind,int32_t id,
    int32_t x,int32_t y,int32_t size,uint32_t creating,uint32_t mode)
{
    /* Native normalizes the generic fort from the record before dispatch. */
    if (kind==Fort) {
        int16_t subtype=ConstructionBuilding(c,id)->subtype;
        kind=subtype==Charioteer?FortCharioteers:
            subtype==Archer?FortArchers:FortInfantry;
    }
    uint32_t image;
    if (ConstructionBaseImage(c,kind,&image)) {ConstructionPublish(c,id,x,y,size,image,TerrainBuilding);return;}
    switch(kind) {
    case HouseCrudeHut:case HouseSturdyHut:case HouseMeagerShanty:
    case HouseCommonShanty:case HouseRoughCottage:case HouseOrdinaryCottage:
    case HouseModestHomestead:case HouseSpaciousHomestead:case HouseModestApartment:
    case HouseSpaciousApartment:case HouseCommonResidence:case HouseSpaciousResidence:
    case HouseElegantResidence:case HouseFancyResidence:case HouseCommonManor:
    case HouseSpaciousManor:case HouseElegantManor:case HouseStatelyManor:
    case HouseModestEstate:case HousePalatialEstate:
        if (!ConstructionBuilding(c,id)->houseDiseaseState&&!ConstructionBuilding(c,id)->housePopulation)
            HouseChangeToVacantLots(c->allocation,c->buildingTiles,id);
        else HouseChangeTypeImage(c->surface,c->houseImages,id,(int16_t)kind);
        return;
    case Bandstand:
        if (ConstructionBuilding(c,ConstructionBuilding(c,id)->nextPartBuildingId)->buildingType==Bandstand)
            (void)MapPublishVenueAdjacentImages(c->surface,id,x,y);
        if (BuildingFollowLink(c->surface->buildings,id)!=id||!ConstructionBuilding(c,id)->venueHasPlaza) return;
        MapAddVenuePlazaTiles(c->venueTiles,(uint32_t)ConstructionBuilding(c,id)->venueGridOffset,Bandstand,(uint16_t)id);
        return;
    case Booth:case Pavilion:
        ConstructionPublish(c,id,x,y,kind==Pavilion?2:size,
            ConstructionImage(c,kind==Pavilion?ImageGroupPavilion:ImageGroupBooth),TerrainBuilding);
        if (BuildingFollowLink(c->surface->buildings,id)!=id||!ConstructionBuilding(c,id)->venueHasPlaza) return;
        MapAddVenuePlazaTiles(c->venueTiles,(uint32_t)ConstructionBuilding(c,id)->venueGridOffset,kind,(uint16_t)id);
        return;
    case FortCharioteers:case FortArchers:case FortInfantry:
        ConstructionPlaceFort(c,owner,kind,id,x,y,size,creating);return;
    case SmallStatue:case MediumStatue:case LargeStatue:
        ConstructionPublish(c,id,x,y,size,ConstructionStatueImage(c,kind,id),TerrainBuilding);return;
    case DistributionCenter: {
        c->cities[(*c->currentPlayer)].distributionCenterPlaced=1;
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupRecruiter),TerrainBuilding);
        CityRecord *city=&c->cities[(*c->currentPlayer)];
        if (city->distributionCenterGridOffset) return;
        city->distributionCenterBuildingId=id;
        city->distributionCenterX=(int16_t)x;city->distributionCenterY=(int16_t)y;
        city->distributionCenterGridOffset=ConstructionSigned(ConstructionGridOffset(c,x,y));return;
    }
    case TempleComplexOsiris:case TempleComplexRa:case TempleComplexPtah:
    case TempleComplexSeth:case TempleComplexBast:case TempleComplexGod5:
    case TempleComplexGod6:case TempleComplexGod7:case TempleComplexGod8:case TempleComplexGod9: {
        uint32_t god=BuildingGroupIndex(c->surface->buildings,id);
        (void)SpriteLibraryLoadFile(c->libraries,c->templeScripts[god],ConstructionTempleScriptSlot);
        c->operations->templeComplexCreate(c->operations->userData,id,x,y,owner,kind,creating);return;
    }
    case Bazaar:case BazaarUp:case Granary:case GranaryUp:
        if (creating) {
            CityResourceDetermineAvailable(c->resources);
            ConstructionBuilding(c,id)->storageId=(uint8_t)c->operations->storageAllocate(SupportData(c->operations),id);
        }
        image=ConstructionImage(c,(kind==Bazaar||kind==BazaarUp)?ImageGroupBazaar:ImageGroupGranary);
        ConstructionPublish(c,id,x,y,size,image,TerrainBuilding);return;
    case StorageYard:case StorageYardUp:
        ConstructionPlaceStorageYard(c,owner,id,x,y,size,creating);return;
    case Shipwright:case Dock:case DockUp:case FishingWharf:
    case TransportWharf:case WarshipWharf:
        if (kind==Dock||kind==DockUp) {
            MapWaterDetermineOrientationSize3(c->waterOrientationMap,x,y,0);
            if (creating) ++(*c->dockCount);
            ConstructionBuilding(c,id)->orientation=(uint8_t)*c->waterOrientation;
            uint32_t blood=(uint8_t)MapSweepHasPassed(*c->surface->sweepCountdown,*c->surface->sweepStart,x);
            image=ConstructionImage(c,blood?ImageGroupDockBlood:ImageGroupDock)+(*c->waterImageOffset);
            MapBuildingTilesAddWaterSize3(ConstructionWaterFootprint(c),(int16_t)id,x,y,image);
        } else ConstructionPublishWaterfront(c,kind,id,x,y);
        if (kind==WarshipWharf&&creating) ++(*c->warshipWharfCount);
        return;
    case PersonalMansion:
        c->cities[(*c->currentPlayer)].mansionPlaced=1;
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupPersonalMansion),TerrainBuilding);return;
    case FamilyMansion:
        c->cities[(*c->currentPlayer)].mansionPlaced=1;
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupFamilyMansion),TerrainBuilding);return;
    case DynastyMansion:
        c->cities[(*c->currentPlayer)].mansionPlaced=1;
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupDynastyMansion),TerrainBuilding);return;
    case VillagePalace:case TownPalace:case VillagePalaceUp:
    case TownPalaceUp:case CityPalace:
        c->cities[(*c->currentPlayer)].palacePlaced=1;
        image=ConstructionImage(c,kind==CityPalace?ImageGroupCityPalace:
            kind==TownPalaceUp?ImageGroupTownPalace:ImageGroupVillagePalace);
        ConstructionPublish(c,id,x,y,size,image,TerrainBuilding);ConstructionStorePalace(c,id,x,y);return;
    case NativeHut:
        image=ConstructionImage(c,ImageGroupNativeHut);
        image+=CrtRandomNext(c->random)&ConstructionNativeHutVariantMask;
        ConstructionPublish(c,id,x,y,size,image,TerrainBuilding);return;
    case NativeMeeting:
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupNativeHut)+2,TerrainBuilding);return;
    case WaterLift:
        if (creating) {
            c->operations->waterDetermineOrientationSize2(c->operations->userData,x,y,0,1);
            ConstructionBuilding(c,id)->orientation=(uint8_t)*c->waterOrientation;
        }
        MapUpdateWaterLiftImage(c->surface,c->waterFootprint,c->waterLiftImages,id);return;
    case MilitaryAcademy:
        c->cities[(*c->currentPlayer)].militaryAcademyPlaced=1;
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupMilitaryAcademy),TerrainBuilding);return;
    case Recruiter: {
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupRecruiter),TerrainBuilding);
        CityRecord *city=&c->cities[(*c->currentPlayer)];
        if (city->recruiterGridOffset) return;
        city->recruiterBuildingId=id;city->recruiterX=(int16_t)x;city->recruiterY=(int16_t)y;
        city->recruiterGridOffset=ConstructionSigned(ConstructionGridOffset(c,x,y));return;
    }
    case BurningRuin: {
        const BuildingTypeRecord *building=ConstructionBuilding(c,id);
        if (building->state==BuildingStateRubble) {
            c->operations->clearBuildingRectangle(c->operations->userData,id,building->x,building->y,building->size,building->size);return;
        }
        uint32_t random=c->surface->random[(uint32_t)building->gridOffset]&ConstructionRuinRandomMask;
        if (building->houseSize&&building->subtype<=1) image=ConstructionImage(c,ImageGroupRuinSmallHouse);
        else image=ConstructionImage(c,ImageGroupRuins)+random*ConstructionRuinImages;
        ConstructionPublish(c,id,building->x,building->y,1,image,TerrainBuilding);return;
    }
    case BarleyFarm:case FlaxFarm:case GrainFarm:case LettuceFarm:
    case PomegranatesFarm:case ChickpeasFarm:case CattleRanch:
    case ReedGatherer:case FigFarm:case HennaFarm:
        c->operations->farmUpdateImage(c->operations->userData,id,0);return;
    case LimestoneQuarry:case GraniteQuarry:
        image=ConstructionImage(c,(int32_t)QuarryImageGroup(kind==LimestoneQuarry?Limestone:Granite));
        ConstructionPublish(c,id,x,y,size,image,TerrainBuilding);return;
    case FerryLanding:
        if (creating) {
            ConstructionBuilding(c,id)->ferryQueueId=(uint8_t)c->operations->ferryQueueAllocate(SupportData(c->operations),(uint32_t)id);
            (void)RingQueueInitialize(&c->ferryQueues[ConstructionBuilding(c,id)->ferryQueueId].queue);
            if ((*c->ferryState)==0) ConstructionBuilding(c,id)->linkedFerryBuildingId=0;
        }
        ConstructionPublishWaterfront(c,kind,id,x,y);
        if ((*c->ferryState)==1) {MapBuildingUndoCapture(c->surface->undo,(*c->firstFerry));MapBuildingUndoCapture(c->surface->undo,id);}
        if ((*c->ferryState)==2) MapBuildingUndoCapture(c->surface->undo,id);
        return;
    case Roadblock:
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupRoadblock),
            (c->surface->map->terrain[ConstructionGridOffset(c,x,y)]&TerrainCanal)|TerrainBuilding|TerrainRoad);return;
    case ShrineOsiris:case ShrineRa:case ShrinePtah:case ShrineSeth:
    case ShrineBast:case ShrineGod5:case ShrineGod6:case ShrineGod7:
    case ShrineGod8:case ShrineGod9:
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,c->properties[kind].imageGroup),TerrainBuilding);return;
    case Gatehouse:case GatehouseUp:
        GatehouseUpdateMap(c->templeImages,id);return;
    case Tower:
        MapTerrainAndArea(c->surface->map,x,y,2,0,~(uint32_t)TerrainWallKinds,c->terrainCursor);
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupTower),TerrainBuilding|TerrainGatehouse);
        MapRefreshWallRegion(c->surface,x,y,ConstructionTowerWallRadius);return;
    case Pyramid:
        if (creating) c->operations->pyramidCreateParts(c->operations->userData,owner,x,y,(uint32_t)size,id);
        if (!ConstructionBuilding(c,id)->prevPartBuildingId) PyramidRefreshPartImages(c->pyramidImages,id);
        if (creating) (void)ConstructionCancelLive(c->cancel);return;
    case SmallObelisk:case LargeObelisk:
        if (creating) c->operations->obeliskCreate(SupportData(c->operations),id);
        c->operations->obeliskUpdateImage(SupportData(c->operations),id,x,y);return;
    case FestivalSquare:
        MapAddVenuePlazaTiles(c->venueTiles,(uint32_t)ConstructionBuilding(c,id)->venueGridOffset,FestivalSquare,(uint16_t)id);
        c->cities[(*c->currentPlayer)].festivalSquarePlaced=1;return;
    case Sphinx:ConstructionPlaceSphinx(c,owner,id,x,y,size,creating);return;
    case TempleComplexAltar:case TempleComplexOracle: {
        int32_t cachedPlayer=(int32_t)(*c->currentPlayer);
        if (creating) {
            int32_t complex=c->cities[(*c->currentPlayer)].templeComplexBuildingId;
            ConstructionBuilding(c,complex)->templeUpgrade+=(uint8_t)(kind==TempleComplexAltar?1:2);
        }
        TempleComplexUpdateMap(c->templeImages,c->cities[cachedPlayer].templeComplexBuildingId,0);return;
    }
    case SunTemple:
        if (!creating) {SunTempleUpdateMap(c->sunTempleImages,(uint32_t)id);return;}
        c->operations->sunTempleCreate(c->operations->userData,x,y,(uint32_t)id);SunTempleResetWorkSpots(c->animations->sunTemple,c->animationScripts,c->animationScriptCount,c->random);ConstructionClearSelections(c);return;
    case PyramidEntryTile:
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupPyramidEntryTile),TerrainBuilding|TerrainRoad);return;
    case MortuaryTemple:
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupMortuaryTemple)+((uint32_t)((*c->surface->orientation)/2)&ConstructionHalfTurnVariantMask),TerrainBuilding);return;
    case Causeway:
        ConstructionPublish(c,id,x,y,size,ConstructionImage(c,ImageGroupCauseway)+((uint32_t)((*c->surface->orientation)/2)&ConstructionHalfTurnVariantMask),TerrainBuilding);return;
    case ValleyTemple:
        MapBuildingTilesAddWaterSize2(ConstructionWaterFootprint(c),(int16_t)id,x,y,ConstructionImage(c,ImageGroupValleyTemple)+(uint32_t)((*c->surface->orientation)/2));return;
    case Mausoleum:
        if (!creating) {MausoleumUpdateMap(c->mausoleumImages,id);return;}
        c->operations->mausoleumPlace(c->operations->userData,x,y,id,(uint8_t)mode);ConstructionClearSelections(c);return;
    case AlexandriaLibrary:
        if (!creating) {LibraryUpdateMap(c->monumentImages[RotatedLibrary],id);return;}
        c->operations->libraryPlace(c->operations->userData,x,y,id,(uint8_t)mode!=0);
        LibraryResetWorkSpots(c->animations->library,c->animationScripts,c->animationScriptCount,c->random);ConstructionClearSelections(c);return;
    case Caesareum:
        if (!creating) {MonumentUpdateImageParts(c->monumentImages[RotatedCaesareum],id);return;}
        c->operations->caesareumPlace(c->operations->userData,x,y,id,false);
        CaesareumResetWorkSpots(c->animations->caesareum,c->animationScripts,c->animationScriptCount,c->random);(void)ConstructionCancelLive(c->cancel);return;
    case Lighthouse:
        if (!creating) {LighthouseUpdateMap(c->monumentImages[RotatedLighthouse],id);return;}
        c->operations->lighthousePlace(c->operations->userData,x,y,id,(uint8_t)mode!=0);
        LighthouseResetWorkSpots(c->animations->lighthouse,c->animationScripts,c->animationScriptCount,c->random);ConstructionClearSelections(c);return;
    case AbuSimbel:
        if (!creating) {MonumentUpdateImageParts(c->monumentImages[RotatedAbuSimbel],id);return;}
        c->operations->abuSimbelPlace(c->operations->userData,x,y,id,(uint8_t)mode!=0);
        AbuSimbelResetWorkSpots(c->animations->abuSimbel,c->animationScripts,c->animationScriptCount,c->random);ConstructionClearSelections(c);return;
    case SmallRoyalTomb:case MediumRoyalTomb:case LargeRoyalTomb:case GrandRoyalTomb: {
        MonumentImageContext *object=kind==SmallRoyalTomb?c->monumentImages[RotatedSmallTomb]:
            kind==MediumRoyalTomb?c->monumentImages[RotatedMediumTomb]:
            kind==LargeRoyalTomb?c->monumentImages[RotatedLargeTomb]:c->monumentImages[RotatedGrandTomb];
        if (!creating) {RoyalTombUpdateMap(object,id);return;}
        bool skip=(uint8_t)mode!=0;
        if (kind==SmallRoyalTomb) c->operations->smallTombPlace(c->operations->userData,x,y,id,skip);
        else if (kind==MediumRoyalTomb) c->operations->mediumTombPlace(c->operations->userData,x,y,id,skip);
        else if (kind==LargeRoyalTomb) c->operations->largeTombPlace(c->operations->userData,x,y,id,skip);
        else c->operations->grandTombPlace(c->operations->userData,x,y,id,false);
        RoyalTombResetWorkSpots(c->animations->royalTomb,c->animationScripts,c->animationScriptCount,c->random);
        if (kind==GrandRoyalTomb) (void)ConstructionCancelLive(c->cancel);
        else c->monumentSelections[5]=0;
        return;
    }
    default:return;
    }
}
