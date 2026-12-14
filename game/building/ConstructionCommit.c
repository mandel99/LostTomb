#include "building/ConstructionCommit.h"
#include "core/MemoryStrings.h"
#include "rendering/SpriteRawBlit.h"
#include "map/SurfaceQueries.h"
#include "events/EventQueries.h"
#include "monuments/ObeliskQueries.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "ui/WarningIds.h"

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
    storage.withdrawn=c->cities[0].withdrawn;
    storage.stored=c->cities[0].stored;
    storage.cityCursor=&c->cities[0].storageCursor;
    return StorageWithdrawCity(&storage,player,resource,amount);
}
static void ChargeCity(const ConstructionCommitContext *c,
    int32_t player,int32_t amount)
{
    /* Both views describe the native 0x49D8-byte player record. */
    FinanceProcessConstruction((ScenarioPlayerRuntime *)(void *)c->cities,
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
    if(tool==0)return PercentageScaleValue;
    cityAtDispatch=(*c->allocation->currentPlayer);
    if((int32_t)c->cities[cityAtDispatch].treasury<=-5000) {
        ClearPreview(c);
        CityWarningPost(c->basic->warnings,WarningOutCredit);
        return PercentageScaleValue;
    }
    if(tool!=9&&WalkerEnemyNearBuildingSite(c->walkers,firstX,firstY,lastX,lastY)!=0) {
        switch(tool) {
        case 6:case 0xa8:case 0xa9:case 5:case 8:
        case 0x26:case 0x27:
            MemoryCopyForwardWords64(c->backup->savedTerrain,c->allocation->surface->map->terrain,0x32c40);
            MemoryCopyForwardWords64(c->backup->savedBytes[0],c->allocation->surface->canalWater,0xcb10);
            if(tool==0x26||tool==0x27) {
                MemoryCopyForwardWords64(c->backup->savedBytes[1],c->allocation->surface->propertyFlags,0xcb10);
                MemoryCopyForwardWords64(c->backup->savedBytes[2],c->allocation->surface->edgeFlags,0xcb10);
            }
            MapRestoreFreeTileImages(c->allocation->surface,c->backup->savedImages);
            break;
        case 0x52:case 0x53:c->bridge->state->length=0;break;
        default:ClearPreview(c);break;
        }
        CityWarningPost(c->basic->warnings,WarningTooCloseEnemyTroops);
        return PercentageScaleValue;
    }
    if(tool!=9)cityAtDispatch=(*c->allocation->currentPlayer);
    if(tool==0xcf||tool==0xd0) {
        if(ObeliskFirstUnfinished(c->allocation->surface->buildings,c->allocation->players,(const int32_t *)c->allocation->currentPlayer)>0) {
            Reject(c,0x58);
            return PercentageScaleValue;
        }
        cityAtDispatch=(*c->allocation->currentPlayer);
    }
    (*c->nativeBc9720)=0;
    (*c->cost)=(uint32_t)c->models[tool].cost;

    switch(tool) {
    case 9:
        ConstructionRequestDemolition(c->demolition,0,firstX,firstY,lastX,lastY);
        goto multiplyCount;
    case 6:case 0xa8:case 0xa9:
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,lastX,lastY))goto protectedRegion;
        terrainMask=tool==6?0x4000u:tool==0xa8?0x404000u:0x804000u;
        ConstructionPlaceWallStrip(c->walls,0,firstX,firstY,lastX,lastY,terrainMask);
        goto multiplyCount;
    case 5:
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,lastX,lastY))goto protectedRegion;
        ConstructionPlaceRoadRoute(c->routes,0,firstX,firstY,lastX,lastY);
        goto multiplyCount;
    case 0x26:
        ConstructionPaintPavedRoads(c->paint,firstX,firstY,lastX,lastY);
        goto multiplyCount;
    case 0x1f:case 0x1e:case 0x21:case 0xd1:
        if(tool==0xd1&&c->cities[cityAtDispatch].festivalPlaced!=0) {
            CityWarningPost(c->basic->warnings,WarningOnlyOneBuildingType);
            return PercentageScaleValue;
        }
        footprint=tool==0x1f?1:tool==0x1e?2:tool==0x21?3:4;
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,CommitAdd(firstX,footprint),CommitAdd(firstY,footprint)))goto protectedRegion;
        if(tool==0x1f)queryResult=EntertainmentBuildBooth(c->entertainment,0,lastX,lastY);
        else if(tool==0x1e)queryResult=EntertainmentBuildBandstand(c->entertainment,0,lastX,lastY);
        else if(tool==0x21)queryResult=EntertainmentBuildPavilion(c->entertainment,0,lastX,lastY);
        else queryResult=EntertainmentBuildFestivalSquare(c->entertainment,0,lastX,lastY);
        if(queryResult==0) {
            if(tool==0x1f)ClearPreview(c);
            CityWarningPost(c->basic->warnings,tool==0xd1?WarningBuildFestivalSquareOverRoadIntersection:WarningMustPlaceEntertainmentVenueOverIntersection);
            return PercentageScaleValue;
        }
        if(tool!=0xd1)ConstructionWarningVenueSchools(c->resources,tool);
        goto finish;
    case 0x27:
        if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,lastX,lastY))goto protectedRegion;
        ConstructionPaintGardens(c->paint,firstX,firstY,lastX,lastY);
        (*c->cost)=(*c->count)*(*c->cost);
        RedrawArea(c,lastX,lastY);
        goto finish;
    case 0x52:case 0x53:
        MapPlaceBridge(c->bridge,lastX,lastY,tool==0x53);
        if((int32_t)c->bridge->state->length<2) {
            CityWarningPost(c->basic->warnings,WarningScoutAlongRiverFindSuitableSite);
            return PercentageScaleValue;
        }
        (*c->cost)=c->bridge->state->length*(*c->cost);
        goto finish;
    case 8:
        ConstructionPlaceCanalRoute(c->routes,0,firstX,firstY,lastX,lastY);
        goto multiplyCount;
    case 10:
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
    case 0x3a:case 0xaa:case 0xab:case 200:case 0xc9:case 0xca:case 0x38:
        terrainMask=0xffffffbfu;break;
    case 0x3b:case 0xac:case 0xad:terrainMask=0xff3fbfffu;break;
    case 0x8a:terrainMask=8;break;
    case 0x48:footprint=3;break;
    default:break;
    }
    if((uint8_t)ConstructionAreaHasEntryPoint(c->entryPoints,firstX,firstY,CommitAdd(firstX,CommitAdd(footprint,-1)),CommitAdd(firstY,CommitAdd(footprint,-1))))goto protectedRegion;
    if(tool!=0xab&&tool!=0xca) {
        if(orientation==6)lastY=CommitAdd(lastY,CommitSub(1,(uint32_t)footprint));
        else if(orientation==4) {
            lastX=CommitAdd(lastX,CommitSub(1,(uint32_t)footprint));
            lastY=CommitAdd(lastY,CommitSub(1,(uint32_t)footprint));
        } else if(orientation==2)lastX=CommitAdd(lastX,CommitSub(1,(uint32_t)footprint));
    }

    switch(tool) {
    case 0x4c:case 0xb5:
        if(MapWaterDetermineOrientationSize2(c->footprint,lastX,lastY,0,0)) {
            CityWarningPost(c->basic->warnings,WarningScoutAlongRiverFindSuitableSite);return PercentageScaleValue;
        }
        goto extraChecks;
    case 7:
        if(MapWaterDetermineOrientationSize2(c->footprint,lastX,lastY,0,1)) {
            Reject(c,0x19);return PercentageScaleValue;
        }
        tool=0x5a;
        cell=c->allocation->surface->map->origin+(uint32_t)lastY*228u+(uint32_t)lastX;
        Building=BuildingAllocate(c->allocation,player,0x5a,lastX,lastY,0,0);
        ConstructionWarningWorkers(c->basic,0x5a);
        ConstructionWarningWell(c->basic,0x5a,lastX,lastY);
        (void)MapBuildingUndoCapture(c->allocation->surface->undo,Building);
        {
            uint32_t height=c->allocation->surface->map->height-1u;
            uint32_t width=c->allocation->surface->map->width-1u;
            c->allocation->surface->canalWater[cell]=0;
            MapRefreshChannelRegion(c->allocation->surface,0,0,(int32_t)width,(int32_t)height,0);
        }
        RedrawArea(c,lastX,lastY);
        goto allocate;
    case 0xab:case 0xca:
        if(!(uint8_t)GatehouseSiteFits(c->allocation->surface,c->gatehouseParts,lastX,lastY,(int32_t)(*c->allocation->rotation))) {
            ClearPreview(c);CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;
        }
        goto extraChecks;
    case 0xb6:case 0x4a:case 0x4b:case 0xc0:
        if((tool==0x4b||tool==0xc0)&&(int32_t)(*c->native705c1c)>=10) {
            CityWarningPost(c->basic->warnings,WarningMayOnly10DocksActiveAtOnce);return PercentageScaleValue;
        }
        if(MapWaterDetermineOrientationSize3(c->waterOrientation,lastX,lastY,0)) {CityWarningPost(c->basic->warnings,WarningScoutAlongRiverFindSuitableSite);return PercentageScaleValue;}
        if(!DockIsConnectedToOpenWater(c->dock,lastX,lastY)) {CityWarningPost(c->basic->warnings,WarningInlandLakeNoAccessSea);return PercentageScaleValue;}
        if(tool!=0xb6)goto extraChecks;
        if((int32_t)(*c->nativeBcb9b0)>=6) {CityWarningPost(c->basic->warnings,WarningCityFullComplementWarshipWharves);return PercentageScaleValue;}
        goto allocate;
    case 0x88:
        if(!(*c->nativeBca314)) {
            if(!(*c->nativeBca315))CityWarningPost(c->basic->warnings,WarningNoValidSpotFerryLanding);
            return PercentageScaleValue;
        }
        if(MapWaterDetermineOrientationSize2(c->footprint,lastX,lastY,0,0)) {CityWarningPost(c->basic->warnings,WarningScoutAlongRiverFindSuitableSite);return PercentageScaleValue;}
        goto allocate;
    case 0xe5:
        queryResult=SmallRoyalTombCanPlace(c->monumentSite,c->smallTomb.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        queryResult=SmallRoyalTombHasIncomplete(c->smallTomb.progressObject,c->allocation->surface->buildings,c->smallTomb.progress);
        goto existingLargeComplex;
    case 0xea:
        queryResult=MediumRoyalTombCanPlace(c->monumentSite,c->mediumTomb.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        queryResult=MediumRoyalTombHasIncomplete(c->mediumTomb.progressObject,c->allocation->surface->buildings,c->mediumTomb.progress);
        goto existingLargeComplex;
    case 0xeb:
        queryResult=LargeRoyalTombCanPlace(c->monumentSite,c->largeTomb.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        queryResult=LargeRoyalTombHasIncomplete(c->largeTomb.progressObject,c->allocation->surface->buildings,c->largeTomb.progress);
        goto existingLargeComplex;
    case 0xec:
        queryResult=GrandRoyalTombCanPlace(c->monumentSite,c->grandTomb.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        queryResult=GrandRoyalTombHasIncomplete(c->grandTomb.progressObject,c->allocation->surface->buildings,c->grandTomb.progress);
        goto existingLargeComplex;
    case 0xe4:
        queryResult=LighthouseCanPlace(c->monumentSite,c->lighthouse.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult) {warning=WarningMustBuildEntirelyOverRocks;goto invalidComplexMessage;}
        queryResult=LighthouseHasIncomplete(c->lighthouse.progressObject,c->allocation->surface->buildings,c->lighthouse.progress);
        goto existingSmallComplex;
    case 0xe6:
        queryResult=AbuSimbelCanPlace(c->monumentSite,c->abuSimbel.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult)goto invalidComplex;
        /* 00401430 forwards to the shared existing-building query. Its AL is
         * real; the upper EAX bits are those from this exact preceding check. */
        queryResult=AbuSimbelHasIncomplete(c->abuSimbel.progressObject,c->allocation->surface->buildings,c->abuSimbel.progress);
        goto existingSmallComplex;
    default:break;
    }
    if(!MapEmptyRectangleFits(c->allocation->surface,lastX,lastY,footprint,footprint,(int32_t)terrainMask,0,allowFloodplain)) {
        Reject(c,2);return PercentageScaleValue;
    }
    if(tool==0x35||tool==0xcf||tool==0xd0) {
        if((*c->editorMode)!=1) {
            uint32_t city=(*c->allocation->currentPlayer);
            amount=tool==0x35?500u:tool==0xcf?10000u:20000u;
            resource=tool==0x35?0x17u:0x1au;
            spent=tool==0x35?c->spent23:c->spent26;

            if((int32_t)c->cities[city].stored[resource]<(int32_t)amount) {
                Reject(c,tool==0x35?0x4f:tool==0xcf?0x55:0x56);return PercentageScaleValue;
            }
            (void)WithdrawCity(c,(int32_t)city,(int32_t)resource,(int32_t)amount);
            (*spent)=(*spent)+amount;
        }
        goto allocate;
    }
    if(tool==0xa1) {
        rule=(*c->terrainRule);
        if(rule&&!RegionRule(c,lastX,lastY,2,1,rule)) {
            CityWarningPost(c->basic->warnings,WarningBuildNextRockyAreas);return PercentageScaleValue;
        }
        if(!(uint8_t)CityBuildingsHasTreasury(c->allocation->surface->buildings,(int32_t)*c->allocation->highestId))CityWarningPost(c->basic->warnings,WarningRequiresPalaceConvertGoldIntoDeben);
        goto allocate;
    }
    /* Exactly one requirement branch runs; the order is the native priority. */
    warning=0;
    if(c->requirements->terrain10800) {
        if(!AreaExists(c,lastX,lastY,3,1,0x10800u))warning=WarningBuildFarmsOnMeadow;
    } else if((rule=(*c->terrainRule))!=0) {
        if(!RegionRule(c,lastX,lastY,2,1,rule))warning=WarningBuildNextRockyAreas;
    } else if(c->requirements->forest) {
        if(!AreaExists(c,lastX,lastY,2,1,1))warning=WarningBuildWoodCuttersNextTrees;
    } else if(c->requirements->water40000) {
        if(!AreaExists(c,lastX,lastY,2,1,0x40000u))warning=WarningBuildReedGatherersNearMarshland;
    } else if(c->requirements->water10004) {
        if(!AreaExists(c,lastX,lastY,2,3,0x10004u))warning=WarningBuildClayPitsCloseWater;
    } else if(c->requirements->wall) {
        if(!AreaAll(c,lastX,lastY,2,0,0x4000u))warning=WarningOnlyBuildTowersOnThickWalls;
    } else if(c->requirements->road) {
        /* Cache the cell before the callback, as EBX does in the original. */
        cell=c->allocation->surface->map->origin+(uint32_t)lastY*228u+(uint32_t)lastX;
        if(!AreaAll(c,lastX,lastY,1,0,0x40u))warning=WarningOnlyBuildRoadblocksOnRoads;
        else if(c->bridge->tileDirection[cell])warning=WarningMustBuildOnClearedLand;
    } else if((required=c->requirements->floodplainCount)!=0) {
        int32_t size=(int32_t)(uint32_t)c->allocation->definitions[tool].size;
        if(!MapRegionTerrainCountReached(c->allocation->surface->map,lastX,lastY,size,0,0x80u,(int32_t)required,c->allocation->surface->areaX,c->allocation->surface->areaY))warning=WarningStructureNeedsGroundwater;
    }
    if(warning) {CityWarningPost(c->basic->warnings,warning);return PercentageScaleValue;}

extraChecks:
    if(tool==0x28||tool==0x2c||tool==0x2d) {
        if(!MapEmptyRectangleFits(c->allocation->surface,CommitAdd(lastX,3),CommitAdd(lastY,-1),4,4,(int32_t)terrainMask,0,allowFloodplain)) {
            CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;
        }
        if((int32_t)(*c->nativeBcb9b4)>=6) {CityWarningPost(c->basic->warnings,WarningArmyFullComplementForts);return PercentageScaleValue;}
    }
    switch(tool) {
    case 0xd2:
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
    case 0xd5:
        queryResult=SunTempleCanPlace(c->monumentSite,c->sunParts,(*c->selectedCell));
        if(!(uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        queryResult=SunTempleHasCompleted(c->sunProgress);
        if((uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningOnlyOneSunTempleUnderConstructionAt);return PercentageScaleValue;}
        amount=22000;
        warning=WarningNeed220BlocksSandstoneBuildSunTemple;
        goto specialResource;
    case 0xe1:
        queryResult=LibraryCanPlace(c->monumentSite,c->library.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        queryResult=LibraryHasIncomplete(c->library.progressObject,c->allocation->surface->buildings,c->library.progress);
        if((uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningOnlyBuildOneLibraryAlexandria);return PercentageScaleValue;}
        goto allocate;
    case 0xe3:
        queryResult=CaesareumCanPlace(c->monumentSite,c->caesareum.placement,(*c->selectedCell));
        if(!(uint8_t)queryResult) {CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        queryResult=CaesareumHasIncomplete(c->caesareum.progressObject,c->allocation->surface->buildings,c->caesareum.progress);
        goto existingLargeComplex;
    case 0xde:
        cell=c->allocation->surface->map->origin+(uint32_t)firstY*228u+(uint32_t)firstX;
        if(!MausoleumCanPlace(c->monumentSite,c->mausoleum,c->allocation->surface->orientation,(int32_t)cell)) {CityWarningPost(c->basic->warnings,WarningMustBuildOnClearedLand);return PercentageScaleValue;}
        amount=24000;
        warning=WarningNeed240BlocksSandstoneBuildMausoleum;
        goto specialResource;
    default:break;
    }
    if(tool>=0x41&&tool<=0x45) {
        if(c->cities[(*c->allocation->currentPlayer)].templePlaced)goto existingUnique;
        query=TempleComplexCanPlace(c->templeSite,lastX,lastY);
        if(query==-1) {Reject(c,2);return PercentageScaleValue;}
        if(query==-2)goto protectedRegion;
    }
    if(tool==0xd3||tool==0xd4) {
        query=BuildingFollowLink(c->allocation->surface->buildings,c->allocation->surface->buildingIds[(*c->selectedCell)]);
        cityIndex=(*c->allocation->currentPlayer);
        if(!c->cities[cityIndex].templePlaced) {Reject(c,0x49);return PercentageScaleValue;}
        kind=c->allocation->surface->buildings[query].buildingType;
        if(kind<0x41||kind>0x45) {Reject(c,0x4b);return PercentageScaleValue;}
        if(c->cities[cityIndex].templeCount<2) {Reject(c,0x4e);return PercentageScaleValue;}
        if(TempleUpgradePresent(c->allocation->surface->buildings,(int32_t)c->cities[cityIndex].templeBuilding,tool==0xd3?1u:2u)) {
            Reject(c,0x4a);return PercentageScaleValue;
        }
        goto allocate;
    }
    cityIndex=(*c->allocation->currentPlayer);
    if((tool==0xbd||tool==0xbc||tool==0xbb)&&c->cities[cityIndex].palacePlaced)goto existingUnique;
    if((tool==0x4f||tool==0x4e||tool==0x4d)&&c->cities[cityIndex].mansionPlaced)goto existingUnique;
    if(tool==0x56) {
        if(!c->cities[cityIndex].palacePlaced) {Reject(c,0x59);return PercentageScaleValue;}
    } else if(tool==0x5f) {
        if((int32_t)(*c->native705c6c)>0)goto existingUnique;
        (*c->native705c6c)=1;
    } else if(tool==0x5e) {
        if(c->cities[cityIndex].academyPlaced)goto existingUnique;
    } else if(tool==0xb7) {
        uint32_t failureReason=(uint32_t)firstX;
        cell=c->allocation->surface->map->origin+(uint32_t)lastY*228u+(uint32_t)lastX;
        if(!(uint8_t)PyramidPreviewIsAllowed(c->pyramidPreview,(int32_t)cell,(int32_t)(*c->pyramidTool),&failureReason)) {
            CityWarningPost(c->basic->warnings,failureReason==2?WarningMonumentCausewayMustLeadWater:WarningMustBuiltOnLandFreeObstructions);return PercentageScaleValue;
        }
    }
    goto allocate;

specialResource:
    if((*c->editorMode)==0) {
        uint32_t city=(*c->allocation->currentPlayer);
        if((int32_t)c->cities[city].stored[30]<(int32_t)amount) {
            CityWarningPost(c->basic->warnings,warning);return PercentageScaleValue;
        }
        (void)WithdrawCity(c,(int32_t)city,0x1e,(int32_t)amount);
        (*c->spent30)=(*c->spent30)+amount;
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
    Reject(c,4);
    return PercentageScaleValue;
protectedRegion:
    Reject(c,0x3d);
    return PercentageScaleValue;

allocate:
    status=ConstructionWarnings(c,tool,lastX,lastY,footprint);
    if(status!=PercentageScaleValue)return status;
    (*c->placementByte)=0;
    kind=tool;
    contiguous=0;
    switch(tool) {
    case 0x28:case 0x2c:case 0x2d:kind=0x39;break;
    case 0xb7:contiguous=0x90;break;
    case 0xd5:contiguous=100;skipInitialization=1;break;
    case 0xe6:contiguous=0x10;skipInitialization=1;break;
    case 0xe1:contiguous=0x19;skipInitialization=1;break;
    case 0xe3:contiguous=9;skipInitialization=1;break;
    case 0xe5:contiguous=0xa7;skipInitialization=1;break;
    case 0xea:contiguous=0x9e;skipInitialization=1;break;
    case 0xeb:contiguous=0x1b5;skipInitialization=1;break;
    case 0xec:contiguous=0x201;skipInitialization=1;break;
    case 0xe4:contiguous=2;skipInitialization=1;break;
    case 0xde:contiguous=0x74;skipInitialization=1;break;
    default:break;
    }
    if(tool!=0x5a)
        Building=BuildingAllocate(c->allocation,player,(uint32_t)kind,lastX,lastY,contiguous,0);
    if(Building==0)return PercentageScaleValue;
    if(!skipInitialization)(void)MapBuildingUndoCapture(c->allocation->surface->undo,Building);
    if(Building<1)return PercentageScaleValue;
    BuildingConstructionAddToMap(c->creation,player,tool,Building,lastX,lastY,(int32_t)(*c->size),1,0);
    if(tool==0x88)ConstructionFerryLandingPlaced(c->allocation->ferryState,&Building,c->basic->warnings,c->allocation->surface->undo);
    goto finish;

multiplyCount:
    (*c->cost)=(*c->count)*(*c->cost);
finish:
    MapRoutingInitializeCitizen(c->routing);
    MapRoutingInitializeNoncitizen(c->routing);
    MapRoutingInitializeWalls(c->routing);
    ConstructionAlertFormations(c->alert,lastX,lastY);
    queryResult=tool==0x88&&(*c->allocation->ferryState)==0?0:(*c->cost);
    queryResult-=(*c->credit);
    (*c->cost)=queryResult;
    ChargeCity(c,(int32_t)player,(int32_t)queryResult);
    if(tool!=0x38&&tool!=9)GameUndoFinishBuild((*c->cost),c->undoCursor,c->undoTicks,c->undoReady,c->redraw);
    MonumentRebuildPlayerSlots(c->slots);
    return PercentageScaleValue;
}
