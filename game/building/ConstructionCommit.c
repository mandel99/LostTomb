#include "commerce/ResourceIds.h"
#include "monuments/MausoleumProjection.h"
#include "map/TerrainFlags.h"
#include "building/ConstructionCommit.h"
#include "core/MemoryStrings.h"
#include "rendering/SpriteRawBlit.h"
#include "map/SurfaceQueries.h"
#include "events/EventQueries.h"
#include "monuments/ObeliskQueries.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "ui/WarningIds.h"
#include "building/BuildMenuIds.h"
#include "building/BuildingTypeIds.h"
#include "map/OrientationIds.h"
#include "ui/MenuModeIds.h"

static int32_t CommitAdd(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t CommitSub(int32_t a,uint32_t b)
{return (int32_t)((uint32_t)a-b);}

static void ClearPreview(const ConstructionCommitContext *c)
{
    GraphicsAndBytes((uint32_t *)(void *)
        c->allocation->surface->propertyFlags,0xcb10,0xaf);
}
static void Reject(const ConstructionCommitContext *c,int32_t message)
{
    CityWarningPost(c->basic->warnings,message);
    ClearPreview(c);
}
static void RedrawArea(const ConstructionCommitContext *c,int32_t x,int32_t y)
{
    uint32_t radius=*c->size;
    MapRoutingUpdateCitizenRect(c->routing,
        CommitSub(x,radius),CommitSub(y,radius),
        (int32_t)((uint32_t)x+radius),(int32_t)((uint32_t)y+radius),1);
    radius=*c->size;
    const SceneRouting *r=c->routing;
    MapRoutingUpdateLandNoncitizenRect(r,
        CommitSub(x,radius),CommitSub(y,radius),
        (int32_t)((uint32_t)x+radius),(int32_t)((uint32_t)y+radius));
}
static int32_t AreaExists(const ConstructionCommitContext *c,
    int32_t x,int32_t y,int32_t size,int32_t radius,uint32_t mask)
{
    MapSurfaceContext *s=c->allocation->surface;
    MapAreaCursor cursor={s->areaX,s->areaY,s->areaOffset};
    const int32_t result=MapTerrainExistsInAreaWith(
        s->map,x,y,size,radius,mask,&cursor);return result;
}
static int32_t AreaAll(const ConstructionCommitContext *c,
    int32_t x,int32_t y,int32_t size,int32_t radius,uint32_t mask)
{
    MapSurfaceContext *s=c->allocation->surface;
    MapAreaCursor cursor={s->areaX,s->areaY,s->areaOffset};
    const int32_t result=MapTerrainAllInAreaAre(
        s->map,x,y,size,radius,mask,&cursor);return result;
}
static uint32_t ActualRule(uint32_t terrain,void *data)
{return (*(const ConstructionTerrainRule *)data)(terrain);}
static int32_t RegionRule(const ConstructionCommitContext *c,
    int32_t x,int32_t y,int32_t size,int32_t radius,
    ConstructionTerrainRule rule)
{
    return MapRegionMatchesPredicate(c->allocation->surface->map,
        x,y,size,radius,ActualRule,&rule,
        c->allocation->surface->areaX,c->allocation->surface->areaY);
}
static int32_t WithdrawCity(const ConstructionCommitContext *c,
    int32_t player,int32_t resource,int32_t amount)
{
    StorageWithdrawContext storage=*c->storage;
    storage.withdrawn=c->cities[0].storageSpace;
    storage.stored=c->cities[0].resourcesStored;
    storage.cityCursor=&c->cities[0].storageCityCursor;
    return StorageWithdrawCity(&storage,player,resource,amount);
}
static void ChargeCity(const ConstructionCommitContext *c,
    int32_t player,int32_t amount)
{
    /* Both views describe the native 0x49D8-byte player record. */
    FinanceProcessConstruction(c->cities,
        c->basic->editorActive,player,amount);
}

static PercentageScaleStatus ConstructionWarnings(
    const ConstructionCommitContext *c,int32_t tool,int32_t x,
    int32_t y,int32_t footprint)
{
    const PercentageScaleStatus status=
        ConstructionWarningFoodSupply(c->basic,tool);
    if(status!=PercentageScaleValue)return status;
    ConstructionWarningWorkers(c->basic,tool);
    ConstructionWarningGranary(c->basic,tool);
    ConstructionWarningBooth(c->basic,tool);
    ConstructionWarningBandstand(c->basic,tool);
    ConstructionWarningPavilion(c->basic,tool);
    ConstructionWarningFort(c->basic,tool);
    ConstructionWarningMilitary(c->military,tool);
    ConstructionWarningRecruiter(c->basic,tool);
    ConstructionWarningTower(c->access,tool,x,y,footprint);
    ConstructionWarningWell(c->basic,tool,x,y);
    ActorWalkingNoOperation();
    ConstructionWarningBrewery(c->resources,tool);
    ConstructionWarningWeaver(c->resources,tool);
    ConstructionWarningJeweler(c->resources,tool);
    ConstructionWarningPotter(c->resources,tool);
    ConstructionWarningPapyrus(c->resources,tool);
    ConstructionWarningBricks(c->resources,tool);
    ConstructionWarningLamps(c->resources,tool);
    ConstructionWarningPaint(c->resources,tool);
    ConstructionWarningCattle(c->resources,tool);
    ConstructionWarningSenet(c->resources,tool);
    ConstructionWarningZoo(c->resources,tool);
    ConstructionWarningPapyrusUsers(c->resources,tool);
    ConstructionWarningMortuary(c->resources,tool);
    ConstructionWarningCarpenters(c->resources,tool);
    ConstructionWarningArtisans(c->resources,tool);
    ConstructionWarningPyramid(c->resources,tool);
    ConstructionWarningSandstone(c->resources,tool);
    ConstructionWarningPtolemaic(c->resources,tool);
    ConstructionWarningVenueSchools(c->resources,tool);
    ConstructionWarningRoadAccess(c->access,tool,x,y,footprint);
    return PercentageScaleValue;
}

/* Complete Native004728A0; whole Unit01022 C algorithm reused. */
PercentageScaleStatus ConstructionCommit(
    const ConstructionCommitContext *c,uint32_t player,int32_t orientation,int32_t firstX,
                        int32_t firstY,int32_t lastX,int32_t lastY,int32_t tool)
{
    uint8_t allowFloodplain=(uint8_t)BuildingTypeAllowedOnFloodplain((uint32_t)tool);
    uint32_t cityAtDispatch,terrainMask=UINT32_MAX,queryResult,cityIndex;
    uint32_t amount,resource,required,cell;
    uint32_t *spent;
    ConstructionTerrainRule rule;
    PercentageScaleStatus status;
    int32_t footprint,Building=0,query,warning,kind,contiguous;
    int skipInitialization=0;

    (*c->basic->warnings->redraw)=0;
    (*c->cost)=0;
    (*c->credit)=0;
    if(tool==BuildingNone)return PercentageScaleValue;
    cityAtDispatch=(*c->allocation->currentPlayer);
    if((int32_t)c->cities[cityAtDispatch].treasury<=-5000) {
        ClearPreview(c);
        CityWarningPost(c->basic->warnings,WarningOutCredit);
        return PercentageScaleValue;
    }
    if(tool!=ClearLand&&WalkerEnemyNearBuildingSite(c->walkers,firstX,firstY,lastX,lastY)!=0) {
        switch(tool) {
        case MudWall:case BrickWall:case Wall:case Road:case IrrigationDitch:
        case Plaza:case Gardens:
            MemoryCopyForwardWords64(c->backup->savedTerrain,c->allocation->surface->map->terrain,0x32c40);
            MemoryCopyForwardWords64(c->backup->savedBytes[0],c->allocation->surface->canalWater,0xcb10);
            if(tool==Plaza||tool==Gardens) {
                MemoryCopyForwardWords64(c->backup->savedBytes[1],c->allocation->surface->propertyFlags,0xcb10);
                MemoryCopyForwardWords64(c->backup->savedBytes[2],c->allocation->surface->edgeFlags,0xcb10);
            }
            MapRestoreFreeTileImages(c->allocation->surface,c->backup->savedImages);
            break;
        case SmallBridge:case LargeBridge:c->bridge->state->length=0;break;
        default:ClearPreview(c);break;
        }
        CityWarningPost(c->basic->warnings,WarningTooCloseEnemyTroops);
        return PercentageScaleValue;
    }
    if(tool!=ClearLand)cityAtDispatch=(*c->allocation->currentPlayer);
    if(tool==SmallObelisk||tool==LargeObelisk) {
        if(ObeliskFirstUnfinished(c->allocation->surface->buildings,c->allocation->players,(const int32_t *)c->allocation->currentPlayer)>0) {
            Reject(c,WarningOnlyOneObeliskAtTime);
            return PercentageScaleValue;
        }
        cityAtDispatch=(*c->allocation->currentPlayer);
    }
    (*c->commitState)=0;
    (*c->cost)=(uint32_t)c->models[tool].cost;

    switch(tool) {
    case ClearLand:
        ConstructionRequestDemolition(c->demolition,0,firstX,firstY,lastX,lastY);
        goto multiplyCount;
    case MudWall:case BrickWall:case Wall:
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,lastX,lastY))goto protectedRegion;
        terrainMask=tool==MudWall?(uint32_t)TerrainFlagWall:tool==BrickWall?TerrainMaskBrickWall:TerrainMaskStoneWall;
        ConstructionPlaceWallStrip(c->walls,0,firstX,firstY,lastX,lastY,terrainMask);
        goto multiplyCount;
    case Road:
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,lastX,lastY))goto protectedRegion;
        ConstructionPlaceRoadRoute(c->routes,0,firstX,firstY,lastX,lastY);
        goto multiplyCount;
    case Plaza:
        ConstructionPaintPavedRoads(c->paint,firstX,firstY,lastX,lastY);
        goto multiplyCount;
    case Booth:case Bandstand:case Pavilion:case FestivalSquare:
        if(tool==FestivalSquare&&c->cities[cityAtDispatch].festivalSquarePlaced!=0) {
            CityWarningPost(c->basic->warnings,WarningOnlyOneBuildingType);
            return PercentageScaleValue;
        }
        footprint=tool==Booth?1:tool==Bandstand?2:tool==Pavilion?3:4;
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,CommitAdd(firstX,footprint),CommitAdd(firstY,footprint)))goto protectedRegion;
        if(tool==Booth)queryResult=EntertainmentBuildBooth(c->entertainment,0,lastX,lastY);
        else if(tool==Bandstand)queryResult=EntertainmentBuildBandstand(c->entertainment,0,lastX,lastY);
        else if(tool==Pavilion)queryResult=EntertainmentBuildPavilion(c->entertainment,0,lastX,lastY);
        else queryResult=EntertainmentBuildFestivalSquare(c->entertainment,0,lastX,lastY);
        if(queryResult==0) {
            if(tool==Booth)ClearPreview(c);
            CityWarningPost(c->basic->warnings,tool==FestivalSquare?WarningBuildFestivalSquareOverRoadIntersection:WarningMustPlaceEntertainmentVenueOverIntersection);
            return PercentageScaleValue;
        }
        if(tool!=FestivalSquare)ConstructionWarningVenueSchools(c->resources,tool);
        goto finish;
    case Gardens:
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,lastX,lastY))goto protectedRegion;
        ConstructionPaintGardens(c->paint,firstX,firstY,lastX,lastY);
        (*c->cost)=(*c->count)*(*c->cost);
        RedrawArea(c,lastX,lastY);
        goto finish;
    case SmallBridge:case LargeBridge:
        MapPlaceBridge(c->bridge,lastX,lastY,tool==LargeBridge);
        if((int32_t)c->bridge->state->length<2) {
            CityWarningPost(c->basic->warnings,WarningScoutAlongRiverFindSuitableSite);
            return PercentageScaleValue;
        }
        (*c->cost)=c->bridge->state->length*(*c->cost);
        goto finish;
    case IrrigationDitch:
        ConstructionPlaceCanalRoute(c->routes,0,firstX,firstY,lastX,lastY);
        goto multiplyCount;
    case HouseCrudeHut:
        /* The pinned original performs this guard as well as the housing
         * commit's individual-cell checks. */
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,lastX,lastY))goto protectedRegion;
        status=ConstructionBuildHousingRectangle(c->housing,0,firstX,firstY,lastX,lastY); if(status!=PercentageScaleValue)return status;
        goto multiplyCount;
    default:break;
    }

    footprint=(int32_t)(uint32_t)c->allocation->definitions[tool].size;
    (*c->size)=(uint32_t)footprint;
    switch(tool) {
    case MudGatehouse:case BrickGatehouse:case Gatehouse:case MudGatehouseUp:case BrickGatehouseUp:case GatehouseUp:case TriumphalArch:
        terrainMask=~(uint32_t)TerrainFlagRoad;break;
    case MudTower:case BrickTower:case Tower:terrainMask=~TerrainMaskAnyWall;break;
    case Roadblock:terrainMask=TerrainFlagBuilding;break;
    case StorageYard:footprint=3;break;
    default:break;
    }
    if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,CommitAdd(firstX,CommitAdd(footprint,-1)),CommitAdd(firstY,CommitAdd(footprint,-1))))goto protectedRegion;
    if(tool!=Gatehouse&&tool!=GatehouseUp) {
        if(orientation==OrientationLeft)lastY=CommitAdd(lastY,CommitSub(1,(uint32_t)footprint));
        else if(orientation==OrientationBottom) {
            lastX=CommitAdd(lastX,CommitSub(1,(uint32_t)footprint));
            lastY=CommitAdd(lastY,CommitSub(1,(uint32_t)footprint));
        } else if(orientation==OrientationRight)lastX=CommitAdd(lastX,CommitSub(1,(uint32_t)footprint));
    }

    switch(tool) {
    case FishingWharf:case TransportWharf:
        if(MapWaterDetermineOrientationSize2(c->footprint,lastX,lastY,0,0)) {
            CityWarningPost(c->basic->warnings,WarningScoutAlongRiverFindSuitableSite);return PercentageScaleValue;
        }
        goto extraChecks;
    case WaterLiftTool:
        if(MapWaterDetermineOrientationSize2(c->footprint,lastX,lastY,0,1)) {
            Reject(c,WarningScoutAlongRiverFindSuitableSite);return PercentageScaleValue;
        }
        tool=WaterLift;
        cell=c->allocation->surface->map->origin+(uint32_t)lastY*228u+(uint32_t)lastX;
        Building=BuildingAllocate(c->allocation,player,WaterLift,lastX,lastY,0,0);
        ConstructionWarningWorkers(c->basic,WaterLift);
        ConstructionWarningWell(c->basic,WaterLift,lastX,lastY);
        (void)MapBuildingUndoCapture(c->allocation->surface->undo,Building);
        {
            uint32_t height=c->allocation->surface->map->height-1u;
            uint32_t width=c->allocation->surface->map->width-1u;
            c->allocation->surface->canalWater[cell]=0;
            MapRefreshChannelRegion(c->allocation->surface,0,0,(int32_t)width,(int32_t)height,0);
        }
        RedrawArea(c,lastX,lastY);
        goto allocate;
    case Gatehouse:case GatehouseUp:
        if(!(uint8_t)GatehouseSiteFits(c->allocation->surface,c->gatehouseParts,lastX,lastY,(int32_t)(*c->allocation->rotation))) {
            ClearPreview(c);CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;
        }
        goto extraChecks;
    case WarshipWharf:case Shipwright:case Dock:case DockUp:
        if((tool==Dock||tool==DockUp)&&(int32_t)(*c->dockCount)>=10) {
            CityWarningPost(c->basic->warnings,WarningMayOnly10DocksActiveAtOnce);return PercentageScaleValue;
        }
        if(MapWaterDetermineOrientationSize3(c->waterOrientation,lastX,lastY,0)) {CityWarningPost(c->basic->warnings,WarningScoutAlongRiverFindSuitableSite);return PercentageScaleValue;}
        if(!DockIsConnectedToOpenWater(c->dock,lastX,lastY)) {CityWarningPost(c->basic->warnings,WarningInlandLakeNoAccessSea);return PercentageScaleValue;}
        if(tool!=WarshipWharf)goto extraChecks;
        if((int32_t)(*c->warshipWharfCount)>=6) {CityWarningPost(c->basic->warnings,WarningCityFullComplementWarshipWharves);return PercentageScaleValue;}
        goto allocate;
    case FerryLanding:
        if(!(*c->ferryLandingOk)) {
            if(!(*c->ferryLinkAccepted))CityWarningPost(c->basic->warnings,WarningNoValidSpotFerryLanding);
            return PercentageScaleValue;
        }
        if(MapWaterDetermineOrientationSize2(c->footprint,lastX,lastY,0,0)) {CityWarningPost(c->basic->warnings,WarningScoutAlongRiverFindSuitableSite);return PercentageScaleValue;}
        goto allocate;
    case SmallRoyalTomb:
        queryResult=SmallRoyalTombCanPlace(c->monumentSite,c->smallTomb.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        queryResult=SmallRoyalTombHasIncomplete(c->smallTomb.progressObject,c->allocation->surface->buildings,c->smallTomb.progress);
        goto existingLargeComplex;
    case MediumRoyalTomb:
        queryResult=MediumRoyalTombCanPlace(c->monumentSite,c->mediumTomb.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        queryResult=MediumRoyalTombHasIncomplete(c->mediumTomb.progressObject,c->allocation->surface->buildings,c->mediumTomb.progress);
        goto existingLargeComplex;
    case LargeRoyalTomb:
        queryResult=LargeRoyalTombCanPlace(c->monumentSite,c->largeTomb.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        queryResult=LargeRoyalTombHasIncomplete(c->largeTomb.progressObject,c->allocation->surface->buildings,c->largeTomb.progress);
        goto existingLargeComplex;
    case GrandRoyalTomb:
        queryResult=GrandRoyalTombCanPlace(c->monumentSite,c->grandTomb.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        queryResult=GrandRoyalTombHasIncomplete(c->grandTomb.progressObject,c->allocation->surface->buildings,c->grandTomb.progress);
        goto existingLargeComplex;
    case Lighthouse:
        queryResult=LighthouseCanPlace(c->monumentSite,c->lighthouse.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult) {warning=WarningMustBuildEntirelyOverRocks;goto invalidComplexMessage;}
        queryResult=LighthouseHasIncomplete(c->lighthouse.progressObject,c->allocation->surface->buildings,c->lighthouse.progress);
        goto existingSmallComplex;
    case AbuSimbel:
        queryResult=AbuSimbelCanPlace(c->monumentSite,c->abuSimbel.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        /* 00401430 forwards to the shared existing-building query. Its AL is
         * real; the upper EAX bits are those from this exact preceding check. */
        queryResult=AbuSimbelHasIncomplete(c->abuSimbel.progressObject,c->allocation->surface->buildings,c->abuSimbel.progress);
        goto existingSmallComplex;
    default:break;
    }
    if(!MapEmptyRectangleFits(c->allocation->surface,lastX,lastY,footprint,footprint,(int32_t)terrainMask,0,allowFloodplain)) {
        Reject(c,WarningMustBuildOnClearedLand);return PercentageScaleValue;
    }
    if(tool==Library||tool==SmallObelisk||tool==LargeObelisk) {
        if((*c->editorMode)!=EditorModeMapEditor) {
            uint32_t city=(*c->allocation->currentPlayer);
            amount=tool==Library?500u:tool==SmallObelisk?10000u:20000u;
            resource=tool==Library?Papyrus:Granite;
            spent=tool==Library?c->spentPapyrus:c->spentGranite;

            if((int32_t)c->cities[city].resourcesStored[resource]<(int32_t)amount) {
                Reject(c,tool==Library?WarningNeed500PapyrusBuildLibrary:tool==SmallObelisk?WarningNeed100BlocksGraniteSmallObelisk:WarningNeed200BlocksGraniteLargeObelisk);return PercentageScaleValue;
            }
            (void)WithdrawCity(c,(int32_t)city,(int32_t)resource,(int32_t)amount);
            (*spent)=(*spent)+amount;
        }
        goto allocate;
    }
    if(tool==GoldMine) {
        rule=(*c->terrainRule);
        if(rule&&!RegionRule(c,lastX,lastY,2,1,rule)) {
            CityWarningPost(c->basic->warnings,WarningBuildNextRockyAreas);return PercentageScaleValue;
        }
        if(!(uint8_t)CityBuildingsHasTreasury(c->allocation->surface->buildings,(int32_t)*c->allocation->highestId))CityWarningPost(c->basic->warnings,WarningRequiresPalaceConvertGoldIntoDeben);
        goto allocate;
    }
    /* Exactly one requirement branch runs; the order is the native priority. */
    warning=0;
    if(c->requirements->floodplainOrMeadow) {
        if(!AreaExists(c,lastX,lastY,3,1,TerrainFlagMeadow|TerrainFlagFloodplain))warning=WarningBuildFarmsOnMeadow;
    } else if((rule=(*c->terrainRule))!=0) {
        if(!RegionRule(c,lastX,lastY,2,1,rule))warning=WarningBuildNextRockyAreas;
    } else if(c->requirements->forest) {
        if(!AreaExists(c,lastX,lastY,2,1,TerrainFlagTree))warning=WarningBuildWoodCuttersNextTrees;
    } else if(c->requirements->marshland) {
        if(!AreaExists(c,lastX,lastY,2,1,TerrainFlagMarshland))warning=WarningBuildReedGatherersNearMarshland;
    } else if(c->requirements->floodplainOrWater) {
        if(!AreaExists(c,lastX,lastY,2,3,TerrainFlagWater|TerrainFlagFloodplain))warning=WarningBuildClayPitsCloseWater;
    } else if(c->requirements->wall) {
        if(!AreaAll(c,lastX,lastY,2,0,TerrainFlagWall))warning=WarningOnlyBuildTowersOnThickWalls;
    } else if(c->requirements->road) {
        /* Cache the cell before the callback, as EBX does in the original. */
        cell=c->allocation->surface->map->origin+(uint32_t)lastY*228u+(uint32_t)lastX;
        if(!AreaAll(c,lastX,lastY,1,0,TerrainFlagRoad))warning=WarningOnlyBuildRoadblocksOnRoads;
        else if(c->bridge->tileDirection[cell])warning=WarningMustBuildOnClearedLand;
    } else if((required=c->requirements->floodplainCount)!=0) {
        int32_t size=(int32_t)(uint32_t)c->allocation->definitions[tool].size;
        if(!MapRegionTerrainCountReached(c->allocation->surface->map,lastX,lastY,size,0,TerrainFlagGroundwater,(int32_t)required,c->allocation->surface->areaX,c->allocation->surface->areaY))warning=WarningStructureNeedsGroundwater;
    }
    if(warning) {CityWarningPost(c->basic->warnings,warning);return PercentageScaleValue;}

extraChecks:
    if(tool==FortCharioteers||tool==FortArchers||tool==FortInfantry) {
        if(!MapEmptyRectangleFits(c->allocation->surface,CommitAdd(lastX,3),CommitAdd(lastY,-1),4,4,(int32_t)terrainMask,0,allowFloodplain)) {
            CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;
        }
        if((int32_t)(*c->legionCount)>=6) {CityWarningPost(c->basic->warnings,WarningArmyFullComplementForts);return PercentageScaleValue;}
    }
    switch(tool) {
    case Sphinx:
        if(c->cities[(*c->allocation->currentPlayer)].sphinxStage) {CityWarningPost(c->basic->warnings,WarningOnlyOneBuildingType);return PercentageScaleValue;}
        if(!MapEmptyRectangleFits(c->allocation->surface,CommitAdd(lastX,6),lastY,6,6,(int32_t)terrainMask,0,allowFloodplain)) {
            CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;
        }
        if(!MapEmptyRectangleFits(c->allocation->surface,CommitAdd(lastX,12),lastY,6,6,(int32_t)terrainMask,0,allowFloodplain)) {
            CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;
        }
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,CommitAdd(lastX,6),lastY,CommitAdd(lastX,11),CommitAdd(firstY,5)))
            goto protectedRegion;
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,CommitAdd(lastX,12),lastY,CommitAdd(lastX,17),CommitAdd(firstY,5)))
            goto protectedRegion;
        goto allocate;
    case SunTemple:
        queryResult=SunTempleCanPlace(c->monumentSite,c->sunParts,(*c->selectedCell));
        if(!(uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        queryResult=SunTempleHasCompleted(c->sunProgress);
        if((uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningOnlyOneSunTempleUnderConstructionAt);return PercentageScaleValue;}
        amount=22000;
        warning=WarningNeed220BlocksSandstoneBuildSunTemple;
        goto specialResource;
    case AlexandriaLibrary:
        queryResult=LibraryCanPlace(c->monumentSite,c->library.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        queryResult=LibraryHasIncomplete(c->library.progressObject,c->allocation->surface->buildings,c->library.progress);
        if((uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningOnlyBuildOneLibraryAlexandria);return PercentageScaleValue;}
        goto allocate;
    case Caesareum:
        queryResult=CaesareumCanPlace(c->monumentSite,c->caesareum.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        queryResult=CaesareumHasIncomplete(c->caesareum.progressObject,c->allocation->surface->buildings,c->caesareum.progress);
        goto existingLargeComplex;
    case Mausoleum:
        cell=c->allocation->surface->map->origin+(uint32_t)firstY*228u+(uint32_t)firstX;
        if(!MausoleumCanPlace(c->monumentSite,c->mausoleum,c->allocation->surface->orientation,(int32_t)cell)) {CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        amount=24000;
        warning=WarningNeed240BlocksSandstoneBuildMausoleum;
        goto specialResource;
    default:break;
    }
    if(tool>=TempleComplexOsiris&&tool<=TempleComplexBast) {
        if(c->cities[(*c->allocation->currentPlayer)].templeComplexPlaced)goto existingUnique;
        query=TempleComplexCanPlace(c->templeSite,lastX,lastY);
        if(query==-1) {Reject(c,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        if(query==-2)goto protectedRegion;
    }
    if(tool==TempleComplexAltar||tool==TempleComplexOracle) {
        query=BuildingFollowLink(c->allocation->surface->buildings,c->allocation->surface->buildingIds[(*c->selectedCell)]);
        cityIndex=(*c->allocation->currentPlayer);
        if(!c->cities[cityIndex].templeComplexPlaced) {Reject(c,WarningMustBuildTempleComplexFirst);return PercentageScaleValue;}
        kind=c->allocation->surface->buildings[query].buildingType;
        if(kind<TempleComplexOsiris||kind>TempleComplexBast) {Reject(c,WarningMustPlaceOraclesAltarsOnTempleComplex);return PercentageScaleValue;}
        if(c->cities[cityIndex].templeComplexUpgrades<2) {Reject(c,WarningMustHaveCompletedTempleFirst);return PercentageScaleValue;}
        if(TempleUpgradePresent(c->allocation->surface->buildings,(int32_t)c->cities[cityIndex].templeComplexBuildingId,tool==TempleComplexAltar?1u:2u)) {
            Reject(c,WarningTempleComplexOnlyOneOracleAndAltar);return PercentageScaleValue;
        }
        goto allocate;
    }
    cityIndex=(*c->allocation->currentPlayer);
    if((tool==CityPalace||tool==TownPalaceUp||tool==VillagePalaceUp)&&c->cities[cityIndex].palacePlaced)goto existingUnique;
    if((tool==DynastyMansion||tool==FamilyMansion||tool==PersonalMansion)&&c->cities[cityIndex].mansionPlaced)goto existingUnique;
    if(tool==TaxCollector) {
        if(!c->cities[cityIndex].palacePlaced) {Reject(c,WarningCannotCollectTaxesWithoutPalace);return PercentageScaleValue;}
    } else if(tool==Recruiter) {
        if((int32_t)(*c->recruiterCount)>0)goto existingUnique;
        (*c->recruiterCount)=1;
    } else if(tool==MilitaryAcademy) {
        if(c->cities[cityIndex].militaryAcademyPlaced)goto existingUnique;
    } else if(tool==Pyramid) {
        uint32_t failureReason=(uint32_t)firstX;
        cell=c->allocation->surface->map->origin+(uint32_t)lastY*228u+(uint32_t)lastX;
        if(!(uint8_t)PyramidPreviewIsAllowed(c->pyramidPreview,(int32_t)cell,(int32_t)(*c->pyramidTool),&failureReason)) {
            CityWarningPost(c->basic->warnings,failureReason==2?WarningMonumentCausewayMustLeadWater:WarningMustBuiltOnLandFreeObstructions);return PercentageScaleValue;
        }
    }
    goto allocate;

specialResource:
    if((*c->editorMode)==EditorModeGame) {
        uint32_t city=(*c->allocation->currentPlayer);
        if((int32_t)c->cities[city].resourcesStored[Sandstone]<(int32_t)amount) {
            CityWarningPost(c->basic->warnings,warning);return PercentageScaleValue;
        }
        (void)WithdrawCity(c,(int32_t)city,Sandstone,(int32_t)amount);
        (*c->spentSandstone)=(*c->spentSandstone)+amount;
    }
    goto allocate;

existingLargeComplex:
    if((uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningOnlyBuildOneCaesareum);return PercentageScaleValue;}
    goto allocate;
existingSmallComplex:
    if((uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningOnlyBuildOnePharosLighthouse);return PercentageScaleValue;}
    goto allocate;
invalidComplex:
    warning=WarningMustBuildEntirelyOverCliffs;
invalidComplexMessage:
    CityWarningPost(c->basic->warnings,warning);
    CityWarningPost(c->basic->warnings,WarningWithEntrancewayOnClearLand);
    return PercentageScaleValue;
existingUnique:
    Reject(c,WarningOnlyOneBuildingType);
    return PercentageScaleValue;
protectedRegion:
    Reject(c,WarningCannotBuildOverAnimalBreedingGrounds);
    return PercentageScaleValue;

allocate:
    status=ConstructionWarnings(c,tool,lastX,lastY,footprint);
    if(status!=PercentageScaleValue)return status;
    (*c->placementByte)=0;
    kind=tool;
    /* Building records each monument reserves in one contiguous run. */
    enum { PyramidParts=0x90, SunTempleParts=100, AbuSimbelParts=0x10,
        AlexandriaLibraryParts=0x19, CaesareumParts=9, SmallRoyalTombParts=0xa7,
        MediumRoyalTombParts=0x9e, LargeRoyalTombParts=0x1b5, GrandRoyalTombParts=0x201,
        LighthouseParts=2 };
    contiguous=0;
    switch(tool) {
    case FortCharioteers:case FortArchers:case FortInfantry:kind=Fort;break;
    case Pyramid:contiguous=PyramidParts;break;
    case SunTemple:contiguous=SunTempleParts;skipInitialization=1;break;
    case AbuSimbel:contiguous=AbuSimbelParts;skipInitialization=1;break;
    case AlexandriaLibrary:contiguous=AlexandriaLibraryParts;skipInitialization=1;break;
    case Caesareum:contiguous=CaesareumParts;skipInitialization=1;break;
    case SmallRoyalTomb:contiguous=SmallRoyalTombParts;skipInitialization=1;break;
    case MediumRoyalTomb:contiguous=MediumRoyalTombParts;skipInitialization=1;break;
    case LargeRoyalTomb:contiguous=LargeRoyalTombParts;skipInitialization=1;break;
    case GrandRoyalTomb:contiguous=GrandRoyalTombParts;skipInitialization=1;break;
    case Lighthouse:contiguous=LighthouseParts;skipInitialization=1;break;
    case Mausoleum:contiguous=MausoleumPartCount;skipInitialization=1;break;
    default:break;
    }
    if(tool!=WaterLift)
        Building=BuildingAllocate(c->allocation,player,(uint32_t)kind,lastX,lastY,contiguous,0);
    if(Building==0)return PercentageScaleValue;
    if(!skipInitialization)(void)MapBuildingUndoCapture(c->allocation->surface->undo,Building);
    if(Building<1)return PercentageScaleValue;
    BuildingConstructionAddToMap(c->creation,player,tool,Building,lastX,lastY,(int32_t)(*c->size),1,0);
    if(tool==FerryLanding)ConstructionFerryLandingPlaced(c->allocation->ferryState,&Building,c->basic->warnings,c->allocation->surface->undo);
    goto finish;

multiplyCount:
    (*c->cost)=(*c->count)*(*c->cost);
finish:
    MapRoutingInitializeCitizen(c->routing);
    MapRoutingInitializeNoncitizen(c->routing);
    MapRoutingInitializeWalls(c->routing);
    ConstructionAlertFormations(c->alert,lastX,lastY);
    queryResult=tool==FerryLanding&&(*c->allocation->ferryState)==0?0:(*c->cost);
    queryResult-=(*c->credit);
    (*c->cost)=queryResult;
    ChargeCity(c,(int32_t)player,(int32_t)queryResult);
    if(tool!=TriumphalArch&&tool!=ClearLand)GameUndoFinishBuild((*c->cost),c->undoCursor,c->undoTicks,c->undoReady,c->redraw);
    MonumentRebuildPlayerSlots(c->slots);
    return PercentageScaleValue;
}
