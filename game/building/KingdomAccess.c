#include "building/KingdomAccess.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "ui/MessageIds.h"
#include "building/BuildingStateIds.h"
#include "ui/WarningIds.h"

_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,roadNetworkId)==0x14 &&
    offsetof(BuildingTypeRecord,accessFailureTicks)==0x24 &&
    offsetof(ScenarioPlayerRuntime,kingdomEntryX)==0x2778 &&
    offsetof(ScenarioPlayerRuntime,kingdomExitTile)==0x2784 &&
    offsetof(ScenarioPlayerRuntime,accessAnchorBuildingId)==0x4674,
    "native kingdom access overlays");

static ScenarioPlayerRuntime *Player(BuildingAccessContext *c)
{
    return &c->players[*c->currentPlayer];
}

/* Complete native00430CD0; retain the native16-bit even-Y mask. */
void CityViewFocusTile(CityViewContext *view,int32_t tile,
    int32_t *resultX,int32_t *resultY)
{
    CityViewGridOffsetToXyView(view->projection,tile,
        resultX,resultY);
    *view->state->cameraX=(int32_t)((uint32_t)*resultX-
        (uint32_t)(view->state->viewport->widthTiles/2));
    *view->state->cameraY=(int32_t)(((uint32_t)*resultY-
        (uint32_t)(view->state->viewport->heightTiles/2))&0xfffeu);
    *view->scrollRequested=1;
    CityViewCheckCameraBoundaries(view);
}

/* Reused BuildingAccessSearch C; complete native00458270 controller. */
void BuildingRemoveHighestSerial(BuildingAccessContext *c)
{
    const BuildingAccessOperations *const ops=c->operations;
    const int32_t count=*c->highestId;
    int32_t chosen=0,best=0;
    for (int32_t i=1;i<=count;++i) {
        const BuildingTypeRecord *const b=&c->buildings[i];
        if ((b->state==BuildingStateInUse || b->state==BuildingStateCreated) && b->runtimeValue016>best) {
            best=b->runtimeValue016;chosen=i;
        }
    }
    if (chosen==0) return;
    chosen=BuildingFollowLink(c->buildings,chosen);
    BuildingTypeRecord *const b=&c->buildings[chosen];
    *c->eventPopup=1;
    ops->postMessage(ops->userData,MessageKingdomRoadBlocked,0,b->gridOffset,0,0);
    b->state=BuildingStateRubble;
    *c->removalUndo=0;
    if (b->buildingType==GatehouseUp) ops->removeSpecial(ops->userData,chosen);
    else ops->removeFootprint(ops->userData,chosen,b->x,b->y,b->size,b->size);
    const int32_t kind=b->buildingType;
    if (kind==Booth || kind==Bandstand || kind==Pavilion || kind==FestivalSquare)
        ops->clearFarmTiles(ops->userData,chosen,kind);
    ops->explosionCloud(ops->userData,b->x,b->y,b->size,1);
    ops->clearParts(ops->userData,chosen,0);
    uint32_t x=(uint32_t)(int32_t)b->x,y=(uint32_t)(int32_t)b->y,size=b->size;
    ops->refreshWater(ops->userData,(int32_t)(x-size),(int32_t)(y-size),
        (int32_t)(x+size),(int32_t)(y+size),1);
    x=(uint32_t)(int32_t)b->x;y=(uint32_t)(int32_t)b->y;size=b->size;
    ops->refreshCitizen(ops->userData,(int32_t)(x-size),(int32_t)(y-size),
        (int32_t)(x+size),(int32_t)(y+size));
}

static RoadAccessMap AccessMap(BuildingAccessContext *c)
{
    RoadAccessMap map=*c->access;
    map.origin=c->surface->map->origin;
    map.width=c->surface->map->width;
    map.height=c->surface->map->height;
    map.preferredRegions=Player(c)->largestRoadNetworks;
    return map;
}

static void PublishNeighbor(BuildingAccessContext *c,
    BuildingTypeRecord *b,uint32_t result,int32_t latePosition)
{
    const uint32_t tile=result-1u;
    const uint8_t color=c->access->regionColor[tile];
    const uint16_t distance=(uint16_t)c->access->routingDistance[tile];
    b->roadNetworkId=color;
    if (latePosition) {
        b->distanceFromEntry=(int16_t)distance;
        b->roadAccessX=(int16_t)*c->access->resultX;
        b->roadAccessY=(int16_t)*c->access->resultY;
    } else {
        const int16_t y=(int16_t)*c->access->resultY;
        const int16_t x=(int16_t)*c->access->resultX;
        b->distanceFromEntry=(int16_t)distance;
        b->roadAccessX=x;b->roadAccessY=y;
    }
}

static void PublishPosition(BuildingAccessContext *c,
    BuildingTypeRecord *b,int32_t earlyDistance)
{
    const uint32_t y=(uint32_t)*c->access->resultY;
    const uint32_t x=(uint32_t)*c->access->resultX;
    const uint32_t tile=(uint32_t)c->surface->map->origin+y*228u+x;
    uint16_t distance=0;
    if (earlyDistance) distance=(uint16_t)c->access->routingDistance[tile];
    b->roadNetworkId=c->access->regionColor[tile];
    if (!earlyDistance) distance=(uint16_t)c->access->routingDistance[tile];
    b->distanceFromEntry=(int16_t)distance;
    b->roadAccessX=(int16_t)x;b->roadAccessY=(int16_t)y;
}

static BuildingAccessPositionFunction PositionFinder(
    const BuildingAccessOperations *ops,int32_t kind)
{
    switch (kind) {
    case SunTemple:return ops->sunTemplePosition;
    case AlexandriaLibrary:return ops->libraryPosition;
    case AbuSimbel:return ops->entrancePosition;
    case Caesareum:return ops->caesareumPosition;
    case Lighthouse:return ops->lighthousePosition;
    case Mausoleum:return ops->mausoleumPosition;
    case SmallRoyalTomb:return ops->smallTombPosition;
    case MediumRoyalTomb:return ops->mediumTombPosition;
    case LargeRoyalTomb:return ops->largeTombPosition;
    case GrandRoyalTomb:return ops->grandTombPosition;
    default:return NULL;
    }
}

static void UpdateHouse(BuildingAccessContext *c,
    BuildingTypeRecord *b,uint32_t *pending)
{
    const BuildingAccessOperations *const ops=c->operations;
    RoadAccessMap map=AccessMap(c);
    if (!MapRoadExistsWithinDistance(&map,b->x,b->y,b->size,2)) {
        b->distanceFromEntry=0;
        b->accessFailureTicks=(uint16_t)(b->accessFailureTicks+1u);
        if ((int16_t)b->accessFailureTicks>4) {
            if (b->housePopulation!=0) {
                ops->displaceHouse(ops->userData,*c->currentPlayer,
                    b->x,b->y,b->housePopulation);
                b->housePopulation=0;b->accessFailureTicks=0;
            }
            b->state=BuildingStateUndo;
        }
    } else {
        const uint32_t tile=(uint32_t)*map.lastTile;
        if (c->access->routingDistance[tile]==0) {
            b->distanceFromEntry=0;
            const uint8_t empty=b->buildingType==HouseCrudeHut && b->housePopulation==0;
            uint16_t timer=b->accessFailureTicks;
            if (!timer && (empty || !*pending)) *pending=(uint32_t)b->gridOffset;
            timer=(uint16_t)(timer+1u);b->accessFailureTicks=timer;
            if ((int16_t)timer>8) {
                b->accessFailureTicks=0;
                if (empty) b->state=BuildingStateUndo;
            }
        } else {
            b->distanceFromEntry=(int16_t)c->access->routingDistance[tile];
            b->accessFailureTicks=0;
        }
    }
}

/* Reused BuildingAccess C; complete native00457AF0. Child operations above
 * remain mandatory, explicit native boundaries rather than fallback actions. */
void BuildingUpdateKingdomAccess(BuildingAccessContext *c)
{
    const BuildingAccessOperations *const ops=c->operations;
    RoutingSearchState *const route=c->repair->routing;
    route->gridStart=c->surface->map->origin;
    (void)MapRoutingCitizenAccess(route,Player(c)->kingdomEntryX,
        Player(c)->kingdomEntryY,-2,-2);
    uint32_t pending=0;
    for (int32_t id=1;id<=*c->highestId;++id) {
        BuildingTypeRecord *const b=&c->buildings[id];
        if (b->state!=BuildingStateInUse) continue;
        if (b->houseSize!=0) {UpdateHouse(c,b,&pending);continue;}
        const int32_t kind=b->buildingType;
        RoadAccessMap map=AccessMap(c);
        if (kind==StorageYard || kind==StorageYardUp) {
            if (!Player(c)->accessAnchorBuildingId)
                Player(c)->accessAnchorBuildingId=id;
            b->distanceFromEntry=0;
            const uint32_t result=BuildingFindAccess(&map,b->x,b->y,3);
            if (result) PublishNeighbor(c,b,result,1);
            continue;
        }
        b->distanceFromEntry=0;
        if (kind==Sphinx) {
            /* Possible original bug:487D00 returns a zero-based tile, but the
             * common publication path still reads result-1. Retain it. */
            const uint32_t result=(uint32_t)MapSphinxAccessTile(
                c->surface->map->origin,b->x,b->y,map.resultX,map.resultY);
            if (result) PublishNeighbor(c,b,result,0);
        } else {
            const BuildingAccessPositionFunction find=PositionFinder(ops,kind);
            if (find!=NULL) {
                if (find(ops->userData,id,map.resultX,map.resultY)) {
                    if (kind==SunTemple || kind==Mausoleum) {
                        const int16_t x=(int16_t)*map.resultX;
                        const int16_t y=(int16_t)*map.resultY;
                        b->roadAccessX=x;b->roadAccessY=y;
                    } else PublishPosition(c,b,kind==AlexandriaLibrary || kind==SmallRoyalTomb ||
                        kind==MediumRoyalTomb || kind==LargeRoyalTomb || kind==GrandRoyalTomb);
                }
            } else if ((kind>=TempleComplexOsiris && kind<=TempleComplexBast) || (kind>=TempleComplexGod5 && kind<=TempleComplexGod9)) {
                const uint32_t result=BuildingFindWideAccess(&map,b->x,b->y,3);
                if (result) PublishNeighbor(c,b,result,0);
            } else if (kind==StorageRoom) {
                const int32_t linked=BuildingFollowLink(c->buildings,id);
                const BuildingTypeRecord *const other=&c->buildings[linked];
                b->roadNetworkId=other->roadNetworkId;
                b->distanceFromEntry=other->distanceFromEntry;
                b->roadAccessX=other->roadAccessX;b->roadAccessY=other->roadAccessY;
            } else if (kind==Pyramid) {
                uint32_t tile;
                if (BuildingSpecialEntry(c->pyramid,id,&tile,
                        map.resultX,map.resultY)) PublishNeighbor(c,b,tile+1u,1);
            } else {
                const uint32_t result=BuildingFindAccess(&map,b->x,b->y,b->size);
                if (result) PublishNeighbor(c,b,result,0);
            }
        }
    }
    if (c->access->routingDistance[Player(c)->kingdomExitTile]!=0) {
        if (pending) {
            ops->postProblem(ops->userData,WarningCityPartIsolatedFromKingdomRoad,0,0);
            ops->postProblem(ops->userData,WarningSectorStagnatesUntilAccessRestored,0,0);
            CityViewFocusTile(c->view,(int32_t)pending,
                c->access->resultX,c->access->resultY);
        }
        return;
    }
    for (uint32_t attempt=0;attempt<15;++attempt) {
        route->gridStart=c->surface->map->origin;
        (void)MapRoutingClearFirstBlocker(c->repair,
            Player(c)->kingdomEntryX,Player(c)->kingdomEntryY,-2,-2);
        route->gridStart=c->surface->map->origin;
        (void)MapRoutingClearFirstBlocker(c->repair,
            Player(c)->kingdomExitX,Player(c)->kingdomExitY,-2,-2);
        MapRoutingInitializeCitizen(c->routes);
        MapRoutingInitializeNoncitizen(c->routes);
        MapRoutingInitializeWalls(c->routes);
        MapRefreshCanals(c->surface);
        MapRefreshChannelRegion(c->surface,0,0,
            c->surface->map->width-1,c->surface->map->height-1,0);
        MapRefreshEmptyRegion(c->surface,0,0,
            c->surface->map->width-1,c->surface->map->height-1,0,0);
        MapRefreshMeadow(c->surface,0,0,
            c->surface->map->width-1,c->surface->map->height-1);
        MapRefreshGardens(c->surface);
        route->gridStart=c->surface->map->origin;
        (void)MapRoutingCitizenAccess(route,Player(c)->kingdomEntryX,
            Player(c)->kingdomEntryY,-2,-2);
        if (c->access->routingDistance[Player(c)->kingdomExitTile]!=0) {
            *c->eventPopup=1;
            ops->postMessage(ops->userData,MessageKingdomRoadObstructed,0,0,0,0);
            *c->removalUndo=0;
            return;
        }
    }
    BuildingRemoveHighestSerial(c);
}

static void UpdateAccess(void *context)
{
    BuildingUpdateKingdomAccess(context);
}

void SavedGameBindKingdomAccessStep(
    SavedGameInitializeOperations *ops,BuildingAccessContext *c)
{
    ops->step[InitKingdomAccess]=
        (SavedGameStepBinding){c,UpdateAccess};
}
