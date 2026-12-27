#include "map/GridGeometry.h"
#include "map/EdgeFlags.h"
#include "map/FootprintFlags.h"
#include "building/Demolition.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "building/ConstructionCommitSupport.h"
#include "building/VenueImages.h"
#include "core/MemoryStrings.h"
#include "map/VenueTiles.h"
#include "map/ConstructionRegionImages.h"
#include "ui/WarningIds.h"
#include "building/BuildingStateIds.h"
#include "core/OriginalBugFixes.h"
#include "building/BuildMenuIds.h"

_Static_assert(sizeof(BuildingRecord)==264 &&
    offsetof(BuildingRecord,houseSize)==5 &&
    offsetof(BuildingRecord,housePopulation)==0x1c &&
    offsetof(BuildingRecord,prevPartBuildingId)==0x38 &&
    offsetof(BuildingRecord,nextPartBuildingId)==0x3a &&
    offsetof(BuildingRecord,storageId)==0xc1 &&
    offsetof(BuildingRecord,ferryQueueId)==0xca &&
    offsetof(BuildingRecord,repairQueueId)==0xcb,
    "native demolition building fields");

static int NeedsClassConfirmation(int32_t kind)
{
    switch(kind) {
    case TempleComplexOsiris:case TempleComplexRa:case TempleComplexPtah:case TempleComplexSeth:case TempleComplexBast:case SubmenuTempleComplexes:
    case TempleComplexGod5:case TempleComplexGod6:case TempleComplexGod7:case TempleComplexGod8:case TempleComplexGod9:return 1;
    default:return 0;
    }
}

static int PreservedKind(int32_t kind)
{
    switch(kind) {
    case BurningRuin:case NativeHut:case NativeMeeting:case NativeCrops:case MortuaryTemple:case Causeway:case ValleyTemple:case PyramidEntryTile:return 1;
    default:return 0;
    }
}

static void MarkChain(const DemolitionContext *c,int32_t node,int next)
{
    MapSurfaceContext *s=c->surface;
    for(uint32_t i=0;i<525;++i) {
        node=next?s->buildings[node].nextPartBuildingId:
            s->buildings[node].prevPartBuildingId;
        if(node<=0)break;
        (void)MapBuildingUndoCapture(s->undo,node);
        s->buildings[node].state=BuildingStateDeletedByPlayer;
        s->buildings[node].demolitionMarked=1;
    }
}

/* Complete474700; whole ConstructionController algorithm reused. */
void ConstructionDemolish(const DemolitionContext *c,
    int32_t preview,int32_t x1,int32_t y1,int32_t x2,int32_t y2)
{
    MapSurfaceContext *s=c->surface;
    int32_t left=x1<x2?x1:x2,right=x1<x2?x2:x1;
    int32_t top=y1<y2?y1:y2,bottom=y1<y2?y2:y1,kind;
    uint32_t radius=0;
    *c->placedCount=0;
    MapUndoReleaseReservations(s->undo,s->buildings);
    MemoryCopyForwardWords64(c->backup->savedTerrain,
        s->map->terrain,MapGridTiles*sizeof(uint32_t));
    MemoryCopyForwardWords64(c->backup->savedBytes[0],
        c->cleared,MapGridTiles);
    MapRestoreFreeTileImages(s,c->backup->savedImages);
    if(left<0)left=0;
    if(right>=s->map->width)right=(int32_t)((uint32_t)s->map->width-1u);
    if(top<0)top=0;
    if(bottom>=s->map->height)bottom=(int32_t)((uint32_t)s->map->height-1u);
    uint32_t width=(uint32_t)right-(uint32_t)left+1u;
    uint32_t height=(uint32_t)bottom-(uint32_t)top+1u;
    uint32_t cell=(uint32_t)s->map->origin+(uint32_t)top*228u+(uint32_t)left;
    *s->currentTile=cell;*s->scanY=top;
    if(top<=bottom)do {
        *s->scanX=left;
        if(left<=right)do {
            const uint32_t flags=s->map->terrain[cell],masked=flags&TerrainMaskNotClear;
            int32_t id;
            if(masked&(TerrainFlagRock|TerrainFlagElevation|TerrainFlagMarshland|TerrainFlagDune))goto nextCell;
            id=s->buildingIds[cell];
            if((masked&TerrainFlagBuilding)||(masked&TerrainFlagMonumentFloor))goto building;
            if(id&&(flags&TerrainFlagMonumentSite)) {
                kind=s->buildings[id].buildingType;
                if(kind==AlexandriaLibrary||kind==SunTemple)goto building;
            }
            if(masked&TerrainFlagCanal) {
                const uint32_t count=*c->placedCount;
                s->map->terrain[cell]=flags&TerrainMaskKeptOnClear;c->cleared[cell]=0;
                const uint8_t north=c->cleared[cell-228u];
                *c->placedCount=count+1u;
                if(north==5)c->cleared[cell-228u]=1;
                if(c->cleared[cell+1u]==6)c->cleared[cell+1u]=2;
                if(c->cleared[cell+228u]==5)c->cleared[cell+228u]=3;
                if(c->cleared[cell-1u]==6)c->cleared[cell-1u]=4;
            } else if(masked&TerrainFlagWater) {
                if(!preview) {
                    if((int32_t)MapBridgeCountOccupants(c->bridge,cell)>=1) {
                        CityWarningPost(c->warnings,WarningCannotDemolishBridgeWithPeopleOn);goto reloadNext;
                    }
                    cell=*s->currentTile;
                }
                if(c->state->line==1) {
                    MapBridgeMarkOrRemove(c->bridge,cell,(uint32_t)preview);
                    ++*c->placedCount;cell=*s->currentTile;
                }
            } else if(masked) {
                uint8_t edge=s->edgeFlags[cell];
                s->map->terrain[cell]=flags&TerrainMaskKeptOnClear;
                const uint8_t properties=s->propertyFlags[cell]&(uint8_t)~FootprintSizeMask;
                edge|=EdgeDrawTile;s->propertyFlags[cell]=properties;s->edgeFlags[cell]=edge;
                if(!preview) {s->propertyFlags[cell]=properties&(uint8_t)~(FootprintSizeMask|FootprintPavedRoad);s->edgeFlags[cell]=edge|EdgeDrawTile;}
                ++*c->placedCount;
            }
            goto processed;
building:
            if(!id)goto processed;
            kind=s->buildings[id].buildingType;
            if(PreservedKind(kind)||s->buildings[id].state==BuildingStateDeletedByPlayer)goto nextCell;
            if((kind==Fort||kind==FortGround)&&!preview&&c->state->pair!=1)goto nextCell;
            if((uint8_t)BuildingTypeIsMonument(kind)&&!preview&&c->state->sensitive!=1)
                goto reloadNext;
            kind=s->buildings[id].buildingType;
            if(NeedsClassConfirmation(kind)&&!preview&&c->state->classes!=1)goto reloadNext;
            if((kind==Fort||kind==FortGround)&&!preview&&c->state->pair==1)*s->undo->available=0;
            if(kind==Pyramid) {
                PyramidClearComplexTemple(c->pyramid,id);
                PyramidUpdateAuxiliaryReservation(c->pyramid,id,1);
            }
            uint32_t value=s->buildings[id].storageId;
            if(value)c->storages[value].inUse=0;
            value=s->buildings[id].repairQueueId;
            if(value)c->shipQueues[value-1].active=0;
            value=s->buildings[id].ferryQueueId;
            if(value)c->ferryQueues[value].queue.state=0;
            if(s->buildings[id].houseSize&&s->buildings[id].housePopulation&&!preview) {
                const int32_t x=s->buildings[id].x,people=s->buildings[id].housePopulation;
                const int32_t y=s->buildings[id].y,owner=(int32_t)*c->currentPlayer;
                CitySpawnDisplacedPopulation(c->displaced,owner,x,y,people);
                s->buildings[id].housePopulation=0;
            }
            kind=s->buildings[id].buildingType;
            if(kind==WoodCutter||kind==ReedGatherer||kind==HuntingLodge)s->buildings[id].assignedWalkerCount=0;
            if(s->buildings[id].state!=BuildingStateDeletedByPlayer) {
                ++*c->placedCount;(void)MapBuildingUndoCapture(s->undo,id);
            }
            s->buildings[id].state=BuildingStateDeletedByPlayer;
            SoundEffectRequestPlay(c->soundState,c->soundDevice,2);
            s->buildings[id].demolitionMarked=1;
            MarkChain(c,id,0);MarkChain(c,id,1);cell=*s->currentTile;
processed:
            if(!preview&&(masked&(TerrainFlagBuilding|TerrainFlagRoad|TerrainFlagCanal)))radius=5;
            goto nextCell;
reloadNext:
            cell=*s->currentTile;
nextCell:
            *s->scanX=(int32_t)((uint32_t)*s->scanX+1u);++cell;*s->currentTile=cell;
        }while(*s->scanX<=right);
        *s->scanY=(int32_t)((uint32_t)*s->scanY+1u);
        cell+=228u-width;*s->currentTile=cell;
    }while(*s->scanY<=bottom);
    const uint32_t span=((int32_t)width>(int32_t)height?width:height)+2u;
    MapRefreshEmptyRegion(s,left,top,right,bottom,0,1);
    if(radius)MapRefreshEmptyRegion(s,
        (int32_t)((uint32_t)left-radius),(int32_t)((uint32_t)top-radius),
        (int32_t)((uint32_t)right+radius),(int32_t)((uint32_t)bottom+radius),1,0);
    MapRefreshMeadow(s,left,top,right,bottom);
    MapRefreshMarshland(s,left,top,right,bottom);
    MapRefreshFloodplain(s,left,top,right,bottom);
    MapRefreshChannelRegion(s,left,top,right,bottom,0);
    MapRefreshRoadSquare(s,left,top,(int32_t)span);
    MapRefreshRubble(s,left,top,right,bottom);
    MapRefreshGardens(s);
    height=(uint32_t)s->map->height-1u;width=(uint32_t)s->map->width-1u;
    MapRefreshPavedRegion(s,0,0,(int32_t)width,(int32_t)height,1);
    for(int32_t index=1;index<4000;++index) {
        const uint32_t state=s->buildings[index].state;
        if(!state||state==BuildingStateDeletedByPlayer)continue;
        /* Fix of an original game bug: the original also put the plaza of
         * a collapsed (Rubble) venue back on the map. */
        if(OriginalBugFixes&&state==BuildingStateRubble)continue;
        kind=s->buildings[index].buildingType;
        if(kind!=Booth&&kind!=Bandstand&&kind!=Pavilion&&kind!=FestivalSquare)continue;
        if(kind==Bandstand) {
            const int32_t linked=s->buildings[index].nextPartBuildingId;
            if(s->buildings[linked].buildingType==Bandstand)
                MapPublishVenueAdjacentImages(s,index,
                    s->buildings[index].x,s->buildings[index].y);
        }
        if(BuildingFollowLink(s->buildings,index)==index&&
                s->buildings[index].venueHasPlaza) {
            VenueTileContext venue={0};venue.citizenRouting=c->routing->citizen;
            MapBindVenueTiles(&venue,s);
            MapAddVenuePlazaTiles(&venue,
                s->buildings[index].venueGridOffset,kind,(uint16_t)index);
        }
    }
    MapRefreshWallRegion(s,left,top,(int32_t)span);
    MapRefreshWater(s,left,top,right,bottom,0);
    if(!preview) {
        left=(int32_t)((uint32_t)left-1u);top=(int32_t)((uint32_t)top-1u);
        right=(int32_t)((uint32_t)right+1u);bottom=(int32_t)((uint32_t)bottom+1u);
        MapUpdateChannelImages(s,left,top,right,bottom);
        MapRefreshRoadRegion(s,left,top,right,bottom);
        MapRoutingInitializeWater(c->routing);
        MapRoutingInitializeCitizen(c->routing);
        MapRoutingInitializeNoncitizen(c->routing);
        MapRoutingInitializeWalls(c->routing);
    }
}

static void Confirm(const DemolitionContext *c,uint32_t *decision)
{
    const uint8_t answer=c->popup->popupFlag;
    const int32_t y2=c->state->y2,x2=c->state->x2,x1=c->state->x1;
    *decision=answer==1?1u:UINT32_MAX;
    const int32_t y1=c->state->y1;
    ConstructionDemolish(c,0,x1,y1,x2,y2);
}

/* Complete4021D0/2210/2250/2290; the real stored answer controls each DWORD. */
void DemolitionConfirmMonument(const DemolitionContext *c)
{Confirm(c,&c->state->sensitive);}
void DemolitionConfirmClass(const DemolitionContext *c)
{Confirm(c,&c->state->classes);}
void DemolitionConfirmPair(const DemolitionContext *c)
{Confirm(c,&c->state->pair);}
void DemolitionConfirmBridge(const DemolitionContext *c)
{Confirm(c,&c->state->line);}

static void MonumentResponse(const void *c){DemolitionConfirmMonument(c);}
static void ClassResponse(const void *c){DemolitionConfirmClass(c);}
static void PairResponse(const void *c){DemolitionConfirmPair(c);}
static void BridgeResponse(const void *c){DemolitionConfirmBridge(c);}

/* Complete4743F0; original coordinates are saved after the normalized scan. */
void ConstructionRequestDemolition(const DemolitionContext *c,
    int32_t preview,int32_t x1,int32_t y1,int32_t x2,int32_t y2)
{
    MapSurfaceContext *s=c->surface;
    int32_t left=x1<x2?x1:x2,right=x1<x2?x2:x1;
    int32_t top=y1<y2?y1:y2,bottom=y1<y2?y2:y1;
    int sensitive=0,classes=0,pair=0,line=0;
    c->state->pair=0;c->state->line=0;c->state->sensitive=0;c->state->classes=0;
    if(preview) {ConstructionDemolish(c,preview,x1,y1,x2,y2);return;}
    if(left<0)left=0;
    if(right>=s->map->width)right=(int32_t)((uint32_t)s->map->width-1u);
    if(top<0)top=0;
    if(bottom>=s->map->height)bottom=(int32_t)((uint32_t)s->map->height-1u);
    const uint32_t width=(uint32_t)right-(uint32_t)left+1u;
    uint32_t cell=(uint32_t)s->map->origin+(uint32_t)top*228u+(uint32_t)left;
    *s->scanY=top;*s->currentTile=cell;
    if(top<=bottom)do {
        *s->scanX=left;
        if(left<=right)do {
            const int32_t id=s->buildingIds[cell];
            const uint32_t marker=c->bridge->pieces[cell],water=s->map->terrain[cell]&TerrainFlagWater;
            if(id) {
                const int32_t kind=s->buildings[id].buildingType;
                if(kind==Fort||kind==FortGround)pair=1;
            }
            if(marker&&water&&!id)line=1;
            if((uint8_t)BuildingTypeIsMonument(s->buildings[id].buildingType))sensitive=1;
            if(NeedsClassConfirmation(s->buildings[id].buildingType))classes=1;
            *s->scanX=(int32_t)((uint32_t)*s->scanX+1u);++cell;*s->currentTile=cell;
        }while(*s->scanX<=right);
        *s->scanY=(int32_t)((uint32_t)*s->scanY+1u);
        cell+=228u-width;*s->currentTile=cell;
    }while(*s->scanY<=bottom);
    c->state->x1=x1;c->state->y1=y1;c->state->x2=x2;c->state->y2=y2;
    if(sensitive)PopupWindowOpenContext(c->popup,104,MonumentResponse,c,2);
    else if(classes)PopupWindowOpenContext(c->popup,106,ClassResponse,c,2);
    else if(pair)PopupWindowOpenContext(c->popup,16,PairResponse,c,2);
    else if(line)PopupWindowOpenContext(c->popup,20,BridgeResponse,c,2);
    else ConstructionDemolish(c,0,x1,y1,x2,y2);
}
