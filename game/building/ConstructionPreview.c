#include "building/ConstructionPreview.h"
#include "building/FerryLinkIds.h"
#include "rendering/SpriteRawBlit.h"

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
    return MapRegionTerrainCountReached(s->map,x,y,size,0,0x80,
        (int32_t)required,s->areaX,s->areaY);
}

PercentageScaleStatus ConstructionPreview(
    const ConstructionPreviewContext *c,int32_t x1,int32_t y1,
    int32_t x2,int32_t y2,int32_t tool)
{
    const ConstructionCommitContext *p=c->commit;
    BuildingAllocationContext *allocation=p->allocation;
    MapSurfaceContext *s=allocation->surface;
    BuildingTypeRecord *buildings=s->buildings;
    uint32_t *cost=c->connection->previewCost;
    uint32_t baseCost,size,width,mask=UINT32_MAX,value,cell,stage,source;
    uint8_t allow=0;
    *cost=0;*p->credit=0;
    if(tool==0 || p->cities[*allocation->currentPlayer].treasury<=-5000)
        return PercentageScaleValue;
    GraphicsAndBytes((uint32_t *)(void *)s->propertyFlags,0xcb10,0xaf);
    baseCost=(uint32_t)p->models[tool].cost;
    size=allocation->definitions[tool].size;
    *cost=baseCost;*p->size=size;width=size;
    switch(tool) {
    case 5:ConstructionPlaceRoadRoute(p->routes,1,x1,y1,x2,y2);goto scale;
    case 6:ConstructionPlaceWallStrip(p->walls,1,x1,y1,x2,y2,0x4000);goto scale;
    case 7:
        (void)ConstructionPlanConnection(c->connection,1,x1,y1,x2,y2);
        *s->channelsRefreshPending=1;
        MapRefreshChannelRegion(s,0,0,
            (int32_t)((uint32_t)s->map->width-1u),
            (int32_t)((uint32_t)s->map->height-1u),0);
        *p->footprint->placementOk=0;break;
    case 8:ConstructionPlaceCanalRoute(p->routes,1,x1,y1,x2,y2);goto scale;
    case 9:ConstructionRequestDemolition(p->demolition,1,x1,y1,x2,y2);goto scale;
    case 10: {
        const PercentageScaleStatus status=
            ConstructionBuildHousingRectangle(p->housing,1,x1,y1,x2,y2);
        if(status!=PercentageScaleValue)return status;
        goto scale;
    }
    case 30:(void)EntertainmentBuildBandstand(p->entertainment,1,x2,y2);goto scale;
    case 31:(void)EntertainmentBuildBooth(p->entertainment,1,x2,y2);goto scale;
    case 33:(void)EntertainmentBuildPavilion(p->entertainment,1,x2,y2);goto scale;
    case 38:ConstructionPaintPavedRoads(p->paint,x1,y1,x2,y2);goto scale;
    case 39:ConstructionPaintGardens(p->paint,x1,y1,x2,y2);goto scale;
    case 40:case 44:case 45:
        if(*p->nativeBcb9b4>=6)return PercentageScaleValue;
        (void)ConstructionFootprintIsFree(p->footprint,3,x2,y2,UINT32_MAX,1);break;
    case 50:if(c->cities[*allocation->currentPlayer].native4600)break;goto draw;
    case 56:width=3;mask=0xffffffbf;goto draw;
    case 58:case 170:case 200:case 201:width=2;mask=0xffffffbf;goto draw;
    case 65:case 66:case 67:case 68:case 69:case 156:case 157:case 158:case 159:case 160:
        (void)ConstructionFootprintIsFree(p->footprint,3,x2,y2,UINT32_MAX,1);break;
    case 72:case 193:width=3;goto draw;
    case 74:case 75:case 182:
        value=(uint32_t)MapWaterDetermineOrientationSize3(p->waterOrientation,x2,y2,1);
        if(!value)*p->footprint->placementOk=1;
        if(tool==182) {
            if(*p->nativeBcb9b0>=6)return PercentageScaleValue;
            if(!MapWaterDetermineOrientationSize3(p->waterOrientation,x2,y2,1))
                *p->footprint->placementOk=1;
        }
        break;
    case 76:case 90:case 181:
        if(!MapWaterDetermineOrientationSize2(p->footprint,x2,y2,1,0))
            *p->footprint->placementOk=1;
        break;
    case 77:case 78:case 79:
        if(p->cities[*allocation->currentPlayer].mansionPlaced)break;
        if(p->requirements->floodplainCount) {
            if(!FloodplainCount(c,x2,y2,(int32_t)size,p->requirements->floodplainCount))
                return PercentageScaleValue;
            width=*p->size;
        }
        goto draw;
    case 82:case 83:
        value=p->bridge->state->length;
        if((int32_t)value>1)*cost=value*baseCost;
        break;
    case 84:case 85:case 86:case 87:case 187:case 188:case 189:
        if(p->cities[*allocation->currentPlayer].palacePlaced)break;goto draw;
    case 94:if(p->cities[*allocation->currentPlayer].academyPlaced)break;goto draw;
    case 95:if((int32_t)*p->native705c6c>0)break;goto draw;
    case 136:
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
    case 168:ConstructionPlaceWallStrip(p->walls,1,x1,y1,x2,y2,0x404000);goto scale;
    case 169:ConstructionPlaceWallStrip(p->walls,1,x1,y1,x2,y2,0x804000);goto scale;
    case 171:case 202:GatehouseMarkConstruction(p->footprint,x2,y2,*allocation->rotation);break;
    case 207:width=3;mask=0xffffffbf;goto draw;
    case 208:width=5;mask=0xffffffbf;goto draw;
    case 209:(void)EntertainmentBuildFestivalSquare(p->entertainment,1,x2,y2);goto scale;
    case 210:(void)ConstructionFootprintIsFree(p->footprint,6,x2,y2,UINT32_MAX,1);break;
    case 213:case 222:case 225:case 227:case 228:case 229:case 230:case 234:case 235:case 236:break;
    default: {
        allow=(uint8_t)BuildingTypeAllowedOnFloodplain((uint32_t)tool);
        if(!allow && AreaQuery(c,x2,y2,(int32_t)*p->size,0,0x10000,1))
            return PercentageScaleValue;
        if(p->requirements->terrain10800) {
            if(!AreaQuery(c,x2,y2,3,1,0x10800,0))return PercentageScaleValue;
            break;
        }
        const ConstructionTerrainRule rule=*p->terrainRule;
        if(rule) {
            if(!MapRegionMatchesPredicate(s->map,x2,y2,2,1,
                RuleCall,(void *)&rule,s->areaX,s->areaY))return PercentageScaleValue;
            break;
        }
        if(p->requirements->forest) {
            if(!AreaQuery(c,x2,y2,2,1,1,0))return PercentageScaleValue;break;
        }
        if(p->requirements->water10004) {
            if(!AreaQuery(c,x2,y2,2,3,4,0))return PercentageScaleValue;break;
        }
        if(p->requirements->wall) {
            if(!AreaQuery(c,x2,y2,2,0,0x4000,1))return PercentageScaleValue;break;
        }
        if(p->requirements->road) {
            if(!AreaQuery(c,x2,y2,1,0,0x40,1))return PercentageScaleValue;
            allow=0;mask=0xffffffbf;width=*p->size;goto draw;
        }
        if(p->requirements->floodplainCount) {
            if(!FloodplainCount(c,x2,y2,(int32_t)*p->size,p->requirements->floodplainCount))
                return PercentageScaleValue;
            break;
        }
        if(p->requirements->water40000) {
            if(!AreaQuery(c,x2,y2,2,1,0x40000,0))return PercentageScaleValue;break;
        }
        if(tool==183)break;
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
