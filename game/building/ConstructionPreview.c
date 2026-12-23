#include "map/GridGeometry.h"
#include "map/FootprintFlags.h"
#include "map/TerrainFlags.h"
#include "building/ConstructionPreview.h"
#include "building/FerryLinkIds.h"
#include "rendering/SpriteRawBlit.h"
#include "building/BuildMenuIds.h"
#include "building/BuildingTypeIds.h"

static int32_t AreaQuery(const ConstructionPreviewContext *c,
    int32_t x,int32_t y,int32_t size,int32_t radius,uint32_t mask,uint8_t all)
{
    MapSurfaceContext *s=c->commit->allocation->surface;
    MapAreaCursor cursor={s->areaX,s->areaY,s->areaOffset};
    const int32_t result=all?MapTerrainAllInAreaAre(
        s->map,x,y,size,radius,mask,&cursor):
        MapTerrainExistsInAreaWith(s->map,x,y,size,radius,mask,&cursor);
    return result;
}
static uint32_t RuleCall(uint32_t terrain,void *data)
{return (*(const ConstructionTerrainRule *)data)(terrain);}
static uint32_t FloodplainCount(const ConstructionPreviewContext *c,
    int32_t x,int32_t y,int32_t size,uint32_t required)
{
    MapSurfaceContext *s=c->commit->allocation->surface;
    return MapRegionTerrainCountReached(s->map,x,y,size,0,TerrainFlagGroundwater,
        (int32_t)required,s->areaX,s->areaY);
}

PercentageScaleStatus ConstructionPreview(
    const ConstructionPreviewContext *c,int32_t x1,int32_t y1,
    int32_t x2,int32_t y2,int32_t tool)
{
    const ConstructionCommitContext *p=c->commit;
    BuildingAllocationContext *allocation=p->allocation;
    MapSurfaceContext *s=allocation->surface;
    BuildingRecord *buildings=s->buildings;
    uint32_t *cost=c->connection->previewCost;
    uint32_t baseCost,size,width,mask=UINT32_MAX,value,cell,stage,source;
    uint8_t allow=0;
    *cost=0;*p->credit=0;
    if(tool==BuildingNone || p->cities[*allocation->currentPlayer].treasury<=-5000)
        return PercentageScaleValue;
    GraphicsAndBytes((uint32_t *)(void *)s->propertyFlags,MapGridTiles,
        (uint8_t)~(FootprintPreviewCleared|FootprintPreviewMark));
    baseCost=(uint32_t)p->models[tool].cost;
    size=allocation->definitions[tool].size;
    *cost=baseCost;*p->size=size;width=size;
    switch(tool) {
    case Road:ConstructionPlaceRoadRoute(p->routes,1,x1,y1,x2,y2);goto scale;
    case MudWall:ConstructionPlaceWallStrip(p->walls,1,x1,y1,x2,y2,TerrainFlagWall);goto scale;
    case WaterLiftTool:
        (void)ConstructionPlanConnection(c->connection,1,x1,y1,x2,y2);
        *s->channelsRefreshPending=1;
        MapRefreshChannelRegion(s,0,0,
            (int32_t)((uint32_t)s->map->width-1u),
            (int32_t)((uint32_t)s->map->height-1u),0);
        *p->footprint->placementOk=0;break;
    case IrrigationDitch:ConstructionPlaceCanalRoute(p->routes,1,x1,y1,x2,y2);goto scale;
    case ClearLand:ConstructionRequestDemolition(p->demolition,1,x1,y1,x2,y2);goto scale;
    case HouseCrudeHut: {
        const PercentageScaleStatus status=
            ConstructionBuildHousingRectangle(p->housing,1,x1,y1,x2,y2);
        if(status!=PercentageScaleValue)return status;
        goto scale;
    }
    case Bandstand:(void)EntertainmentBuildBandstand(p->entertainment,1,x2,y2);goto scale;
    case Booth:(void)EntertainmentBuildBooth(p->entertainment,1,x2,y2);goto scale;
    case Pavilion:(void)EntertainmentBuildPavilion(p->entertainment,1,x2,y2);goto scale;
    case Plaza:ConstructionPaintPavedRoads(p->paint,x1,y1,x2,y2);goto scale;
    case Gardens:ConstructionPaintGardens(p->paint,x1,y1,x2,y2);goto scale;
    case FortCharioteers:case FortArchers:case FortInfantry:
        if(*p->legionCount>=6)return PercentageScaleValue;
        (void)ConstructionFootprintIsFree(p->footprint,3,x2,y2,UINT32_MAX,1);break;
    case DistributionCenter:if(c->cities[*allocation->currentPlayer].distributionCenterPlaced)break;goto draw;
    case TriumphalArch:width=3;mask=~(uint32_t)TerrainFlagRoad;goto draw;
    case MudGatehouse:case BrickGatehouse:case MudGatehouseUp:case BrickGatehouseUp:width=2;mask=~(uint32_t)TerrainFlagRoad;goto draw;
    case TempleComplexOsiris:case TempleComplexRa:case TempleComplexPtah:case TempleComplexSeth:case TempleComplexBast:case TempleComplexGod5:case TempleComplexGod6:case TempleComplexGod7:case TempleComplexGod8:case TempleComplexGod9:
        (void)ConstructionFootprintIsFree(p->footprint,3,x2,y2,UINT32_MAX,1);break;
    case StorageYard:case StorageYardUp:width=3;goto draw;
    case Shipwright:case Dock:case WarshipWharf:
        value=(uint32_t)MapWaterDetermineOrientationSize3(p->waterOrientation,x2,y2,1);
        if(!value)*p->footprint->placementOk=1;
        if(tool==WarshipWharf) {
            if(*p->warshipWharfCount>=6)return PercentageScaleValue;
            if(!MapWaterDetermineOrientationSize3(p->waterOrientation,x2,y2,1))
                *p->footprint->placementOk=1;
        }
        break;
    case FishingWharf:case WaterLift:case TransportWharf:
        if(!MapWaterDetermineOrientationSize2(p->footprint,x2,y2,1,0))
            *p->footprint->placementOk=1;
        break;
    case PersonalMansion:case FamilyMansion:case DynastyMansion:
        if(p->cities[*allocation->currentPlayer].mansionPlaced)break;
        if(p->requirements->floodplainCount) {
            if(!FloodplainCount(c,x2,y2,(int32_t)size,p->requirements->floodplainCount))
                return PercentageScaleValue;
            width=*p->size;
        }
        goto draw;
    case SmallBridge:case LargeBridge:
        value=p->bridge->state->length;
        if((int32_t)value>1)*cost=value*baseCost;
        break;
    case VillagePalace:case TownPalace:case TaxCollector:case TaxCollectorUp:case VillagePalaceUp:case TownPalaceUp:case CityPalace:
        if(p->cities[*allocation->currentPlayer].palacePlaced)break;goto draw;
    case MilitaryAcademy:if(p->cities[*allocation->currentPlayer].militaryAcademyPlaced)break;goto draw;
    case Recruiter:if((int32_t)*p->recruiterCount>0)break;goto draw;
    case FerryLanding:
        if(!MapWaterDetermineOrientationSize2(p->footprint,x2,y2,1,0))
            *p->footprint->placementOk=1;
        cell=(uint32_t)s->map->origin+(uint32_t)y2*228u+(uint32_t)x2;
        if(!MapIsFerryLandingAtOffset(c->ferryLandings,(int32_t)cell))break;
        stage=*allocation->ferryState;
        if(stage==FerryLinkNone) {
            *c->ferryLinkAccepted=0;
            if(buildings[s->buildingIds[cell]].linkedFerryBuildingId<0) {
                *allocation->ferryState=FerryLinkExistingFirst;*c->ferryLinkAccepted=1;
                *allocation->firstFerry=(uint32_t)(int32_t)s->buildingIds[
                    (uint32_t)s->map->origin+(uint32_t)y2*228u+(uint32_t)x2];
            }
        } else if(stage==FerryLinkFirstPlaced) {
            const int32_t id=s->buildingIds[cell];
            source=*allocation->firstFerry;*c->ferryLinkAccepted=0;
            if(buildings[id].linkedFerryBuildingId<0) {
                const uint32_t sourceOrientation=(buildings[source].industryOrientation*2u+4u)&7u;
                const uint32_t targetOrientation=buildings[id].industryOrientation*2u;
                const uint32_t sourceSize=buildings[source].size;
                const int32_t sourceY=buildings[source].y,sourceX=buildings[source].x;
                int32_t count=0;
                if(ConstructionFerryRouteIsValid(c->ferryRoute,x2,y2,
                    sourceX,sourceY,sourceSize,(int32_t)targetOrientation,
                    (int32_t)sourceOrientation,0,&count)) {
                    value=(uint32_t)(int32_t)s->buildingIds[cell];source=*allocation->firstFerry;
                    *allocation->ferryState=FerryLinkSecondLinked;*c->ferryLinkAccepted=1;
                    buildings[value].linkedFerryBuildingId=(int32_t)source;
                    buildings[source].linkedFerryBuildingId=(int32_t)value;
                    /* Native486020 ignores the pushed value; reads BC9800. */
                    ConstructionFerryLandingPlaced(allocation->ferryState,
                        (const int32_t *)allocation->firstFerry,p->basic->warnings,s->undo);
                }
            }
        }
        break;
    case BrickWall:ConstructionPlaceWallStrip(p->walls,1,x1,y1,x2,y2,TerrainMaskBrickWall);goto scale;
    case Wall:ConstructionPlaceWallStrip(p->walls,1,x1,y1,x2,y2,TerrainMaskStoneWall);goto scale;
    case Gatehouse:case GatehouseUp:GatehouseMarkConstruction(p->footprint,x2,y2,*allocation->rotation);break;
    case SmallObelisk:width=3;mask=~(uint32_t)TerrainFlagRoad;goto draw;
    case LargeObelisk:width=5;mask=~(uint32_t)TerrainFlagRoad;goto draw;
    case FestivalSquare:(void)EntertainmentBuildFestivalSquare(p->entertainment,1,x2,y2);goto scale;
    case Sphinx:(void)ConstructionFootprintIsFree(p->footprint,6,x2,y2,UINT32_MAX,1);break;
    case SunTemple:case Mausoleum:case AlexandriaLibrary:case Caesareum:case Lighthouse:case SmallRoyalTomb:case AbuSimbel:case MediumRoyalTomb:case LargeRoyalTomb:case GrandRoyalTomb:break;
    default: {
        allow=(uint8_t)BuildingTypeAllowedOnFloodplain((uint32_t)tool);
        if(!allow && AreaQuery(c,x2,y2,(int32_t)*p->size,0,TerrainFlagFloodplain,1))
            return PercentageScaleValue;
        if(p->requirements->floodplainOrMeadow) {
            if(!AreaQuery(c,x2,y2,3,1,TerrainFlagMeadow|TerrainFlagFloodplain,0))return PercentageScaleValue;
            break;
        }
        const ConstructionTerrainRule rule=*p->terrainRule;
        if(rule) {
            if(!MapRegionMatchesPredicate(s->map,x2,y2,2,1,
                RuleCall,(void *)&rule,s->areaX,s->areaY))return PercentageScaleValue;
            break;
        }
        if(p->requirements->forest) {
            if(!AreaQuery(c,x2,y2,2,1,TerrainFlagTree,0))return PercentageScaleValue;break;
        }
        if(p->requirements->floodplainOrWater) {
            if(!AreaQuery(c,x2,y2,2,3,TerrainFlagWater,0))return PercentageScaleValue;break;
        }
        if(p->requirements->wall) {
            if(!AreaQuery(c,x2,y2,2,0,TerrainFlagWall,1))return PercentageScaleValue;break;
        }
        if(p->requirements->road) {
            if(!AreaQuery(c,x2,y2,1,0,TerrainFlagRoad,1))return PercentageScaleValue;
            allow=0;mask=~(uint32_t)TerrainFlagRoad;width=*p->size;goto draw;
        }
        if(p->requirements->floodplainCount) {
            if(!FloodplainCount(c,x2,y2,(int32_t)*p->size,p->requirements->floodplainCount))
                return PercentageScaleValue;
            break;
        }
        if(p->requirements->marshland) {
            if(!AreaQuery(c,x2,y2,2,1,TerrainFlagMarshland,0))return PercentageScaleValue;break;
        }
        if(tool==Pyramid)break;
        width=*p->size;goto draw;
    }
    }
    goto finish;
scale:
    value=*p->count;if((int32_t)value>=0)*cost=value * *cost;
    goto finish;
draw:
    ConstructionMarkFootprint(p->footprint,(int32_t)width,x2,y2,mask,0,allow);
finish:
    *cost-=*p->credit;
    return PercentageScaleValue;
}
