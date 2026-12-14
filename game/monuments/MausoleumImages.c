#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "monuments/MausoleumImages.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>

_Static_assert(offsetof(BuildingRecord,originX)==0x68 &&
    offsetof(BuildingRecord,mausoleumOrientation)==0x70 &&
    offsetof(BuildingRecord,monumentWorkerId)==0x5c &&
    offsetof(BuildingRecord,serialNumber)==0x16 &&
    offsetof(BuildingRecord,complexProgressFlags)==0x64 &&
    offsetof(BuildingRecord,monumentStage)==0x58 &&
    offsetof(WalkerRecord,actionState)==0x38 &&
    offsetof(WalkerRecord,leadingWalkerId)==0x68 &&
    offsetof(WalkerRecord,roamLength)==0x44,
    "native mausoleum part and worker fields");

static void ReleaseWorker(BuildingRecord *building,
    WalkerRecord *walker, uint8_t doneAction)
{
    building->monumentWorkerId = 0;
    walker->actionState = doneAction;
}

static int32_t MausoleumBlockOffset(uint32_t descriptor)
{
    switch (descriptor & UINT32_C(0xf00)) {
    case 0x100: return 0;
    case 0x200: return 1;
    case 0x400: return 2;
    case 0x800: return 3;
    default: return -1;
    }
}

static uint32_t MausoleumNextSubtile(uint32_t descriptor, uint32_t mask)
{
    uint32_t first;
    switch (descriptor & UINT32_C(0xf000)) {
    case 0x1000: first = 1; break;
    case 0x2000: first = 4; break;
    case 0x4000: first = 0x10; break;
    case 0x8000: first = 0x40; break;
    default: return 0;
    }
    const uint32_t order[4] = { first, first << 1, first << 8, first << 9 };
    for (int32_t index = 0; index < 4; ++index) {
        if ((mask & order[index]) == 0) return order[index];
    }
    return 0;
}

static MausoleumPartDescriptor Describe(MausoleumImageContext *c,
    const BuildingRecord *b)
{
    MausoleumPartDescriptor part;
    MausoleumPartDescribe(c->projection,&part,b->subtype,
        *c->surface->orientation,(int32_t)b->mausoleumOrientation);
    return part;
}

/* Reused MausoleumImages49.c, native004DF360. */
uint32_t MausoleumQueryImage(MausoleumImageContext *c,
    int32_t id,uint32_t *flags)
{
    static const int32_t directionImage[4][4] = {
        {0,1,0,1},{3,2,3,2},{0,1,0,1},{3,2,3,2}
    };
    static const char *const scripts[3][3][4] = {
        {{"maus0_1a","maus0_1b","maus0_1c","maus0_1d"},
         {"maus0_2a","maus0_2b","maus0_2c","maus0_2d"},
         {"maus0_3a","maus0_3b","maus0_3c","maus0_3d"}},
        {{"maus1_1a","maus1_1b","maus1_1c","maus1_1d"},
         {"maus1_2a","maus1_2b","maus1_2c","maus1_2d"},
         {"maus1_3a","maus1_3b","maus1_3c","maus1_3d"}},
        {{"maus2_1a","maus2_1b","maus2_1c","maus2_1d"},
         {"maus2_2a","maus2_2b","maus2_2c","maus2_2d"},
         {"maus2_3a","maus2_3b","maus2_3c","maus2_3d"}}
    };
    *flags=0;
    const BuildingRecord *const b=&c->surface->buildings[id];
    const int32_t orientation=(int32_t)b->mausoleumOrientation;
    const MausoleumPartDescriptor part=Describe(c,b);
    const int32_t kind=part.kind&0xff;
    if(kind<4){
        int32_t group;
        if((uint16_t)b->serialNumber==UINT16_MAX)group=786+kind;
        else{
            int32_t stage=0;
            if(b->monumentStage>=0xff &&
                (c->surface->buildings[id-b->subtype].complexProgressFlags&
                    (UINT32_C(0x10)<<kind))!=0)
                stage=b->monumentStage>=0xffff?2:1;
            (void)SpriteLibraryLoadFile(c->libraries,
                scripts[*c->mausoleumSize][stage][kind],5+kind);
            group=564+kind;
        }
        /* Loading can change the live group indices and map orientation. */
        return c->surface->groups[group].firstImage-
            (uint32_t)(((orientation+*c->surface->orientation)/2)&1)+1u;
    }
    if(kind>=4 && kind<8){
        if((uint16_t)b->serialNumber!=UINT16_MAX)*flags=5;
        if(b->monumentStage==2)
            return c->surface->groups[ImageGroupMonumentFoundation].firstImage+(uint32_t)(kind-4);
        if(b->monumentStage==1)return c->surface->groups[ImageGroupMonumentGround].firstImage;
    }else if(kind>=8 && kind<14){
        if((uint16_t)b->serialNumber!=UINT16_MAX)*flags=1;
        if(b->monumentStage==2){
            const int32_t direction=directionImage[orientation/2]
                [*c->surface->orientation/2];
            const uint32_t image=c->surface->groups[ImageGroupMonumentFoundation].firstImage;
            switch(kind){
            case 8:return image+4u+(uint32_t)direction;
            case 9:return image+4u+(uint32_t)((direction-2)&3);
            case 10:return image+9u+(uint32_t)(((direction-2)&3)*2);
            case 11:return image+8u+(uint32_t)(((direction-2)&3)*2);
            case 12:return image+8u+(uint32_t)(direction*2);
            default:return image+9u+(uint32_t)(direction*2);
            }
        }
        *flags|=4;
        if(b->monumentStage==1)return c->surface->groups[ImageGroupMonumentGround].firstImage;
    }else return 0;
    if((part.kind&0x10000)==0)return 0;
    return c->surface->groups[*c->animationSet==3?790:759].firstImage;
}

static uint32_t Query(void *data,int32_t id,uint32_t *flags)
{return MausoleumQueryImage(data,id,flags);}
void MausoleumBindImageQuery(MausoleumImageContext *c)
{c->queryImage=Query;c->queryUserData=c;}

void MausoleumUpdateMap(MausoleumImageContext *c,int32_t id)
{
    MapSurfaceContext *const s=c->surface;
    const MausoleumPartDescriptor part=Describe(c,&s->buildings[id]);
    uint32_t mode=0;
    const uint32_t image=c->queryImage(c->queryUserData!=NULL?
        c->queryUserData:c->userData,id,&mode);
    const int32_t size=part.size;
    const int32_t x=s->buildings[id].x,y=s->buildings[id].y;
    if((mode&1u)==0){
        MapPlaceSurfaceSquare(s,(uint16_t)id,x,y,size,size,image,TerrainFlagBuilding);
        return;
    }
    const uint32_t base=(uint32_t)s->map->origin+(uint32_t)y*228u+(uint32_t)x;
    *s->currentTile=base;
    for(int32_t row=0;row<size;++row)for(int32_t column=0;column<size;++column){
        const uint32_t tile=base+(uint32_t)s->footprints[row][column].gridOffset;
        const uint32_t flags=s->map->terrain[tile]|TerrainFlagMonumentSite;
        s->buildingIds[tile]=(int16_t)id;s->propertyFlags[tile]&=0xe0u;
        s->edgeFlags[tile]|=0x40u;s->map->terrain[tile]=flags;
        if(image==0)s->imageIds[tile]=0;
        else{
            s->imageIds[tile]=image+(image==s->groups[ImageGroupMonumentGround].firstImage?
                s->random[tile]&7u:0u);
            s->map->terrain[tile]=flags&((image==s->groups[ImageGroupMausoleumFloor].firstImage ||
                image==s->groups[ImageGroupMonumentFloor].firstImage)?0xfefed7feu:0xfefed77eu);
        }
    }
    if(image==0){
        const int32_t right=(int32_t)((uint32_t)x+(uint32_t)size-1u);
        const int32_t bottom=(int32_t)((uint32_t)y+(uint32_t)size-1u);
        MapRefreshTrees(s,x,y,right,bottom);
        MapRefreshEmptyRegion(s,x,y,right,bottom,0,1);
        MapRefreshMeadow(s,x,y,right,bottom);
    }
}

/* Verified PascalCase transfer of native 0x004E0050. */
void MausoleumWalkerWorkTick(MausoleumImageContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t doneAction)
{
    BuildingRecord *building = &c->surface->buildings[buildingId];
    WalkerRecord *const walker = &c->walkers[walkerId];
    const uint32_t descriptor =
        (uint32_t)c->projection->initialParts[building->subtype].kind;

    if (walker->type == Laborer) {
        int32_t stage = building->monumentStage;
        if (stage != 0 && stage != 1) {
            building->monumentStage = stage < 0 ? 0 : 2;
            ReleaseWorker(building, walker, doneAction);
            return;
        }
        walker->waitTicks = (int16_t)((uint16_t)walker->waitTicks + 1u);
        if (walker->waitTicks < 50) return;
        building->monumentStage = ++stage;
        if ((descriptor & 0xffu) == 10 || (descriptor & 0xffu) == 12) {
            c->surface->buildings[buildingId + 1].monumentStage = stage;
            MausoleumUpdateMap(c, buildingId + 1);
        }
        MausoleumUpdateMap(c, buildingId);
        const int32_t rootId = buildingId - building->subtype;
        uint32_t started = 1, finished = 1;
        for (int32_t part = 0; part < MausoleumPartCount; ++part) {
            if (((uint32_t)c->projection->initialParts[part].kind & 0xffu) > 3u) {
                const int32_t partStage =
                    c->surface->buildings[rootId + part].monumentStage;
                if (partStage == 0) started = 0;
                if (partStage < 2) finished = 0;
            }
        }
        if (started != 0)
            c->surface->buildings[rootId].complexProgressFlags |= 4u;
        if (finished != 0)
            c->surface->buildings[rootId].complexProgressFlags |= 8u;
        ReleaseWorker(building, walker, doneAction);
        return;
    }

    const uint32_t carpenter = walker->type == Carpenter;
    if (carpenter == 0 && walker->type != StoneMason) {
        walker->actionState = doneAction;
        return;
    }
    const int32_t block = MausoleumBlockOffset(descriptor);
    if (block < 0) {
        ReleaseWorker(building, walker, doneAction);
        return;
    }
    const int32_t rootId = buildingId - building->subtype;
    const int32_t blockId = rootId + block;
    if (blockId == 0) {
        ReleaseWorker(building, walker, doneAction);
        return;
    }
    BuildingRecord *const blockPart =
        &c->surface->buildings[blockId];
    const uint32_t mask = (uint32_t)blockPart->monumentStage;
    uint32_t bit = MausoleumNextSubtile(descriptor, mask);
    if (carpenter != 0) bit = UINT32_C(0x10) << block;
    if (bit == 0) {
        ReleaseWorker(building, walker, doneAction);
        return;
    }
    if (walker->waitTicks < 0) walker->waitTicks = 0;
    walker->waitTicks = (int16_t)((uint16_t)walker->waitTicks + 1u);
    if (walker->waitTicks < 50) return;

    BuildingRecord *const root = &c->surface->buildings[rootId];
    if (carpenter != 0) {
        ReleaseWorker(building, walker, doneAction);
        root->complexProgressFlags |= bit;
        MausoleumUpdateMap(c, blockId);
        return;
    }
    blockPart->monumentStage = (int32_t)(mask | bit);
    MausoleumUpdateMap(c, blockId);
    uint32_t full = 1, lowDone = 1;
    for (int32_t part = 0; part < 4; ++part) {
        const int32_t stage =
            c->surface->buildings[rootId + part].monumentStage;
        if (stage < 0xffff) full = 0;
        if (((uint32_t)stage & UINT32_C(0xff)) != UINT32_C(0xff)) lowDone = 0;
    }
    if (full != 0) root->complexProgressFlags |= 2u;
    if (lowDone != 0) root->complexProgressFlags |= 1u;
    ReleaseWorker(building, walker, doneAction);
}

void MausoleumRepositionPart(MausoleumImageContext *c,int32_t id)
{
    BuildingRecord *const b=&c->surface->buildings[id];
    const MausoleumPartDescriptor part=Describe(c,b);
    int32_t x=(int32_t)((uint32_t)b->originX+(uint32_t)part.dx);
    int32_t y=(int32_t)((uint32_t)b->originY+(uint32_t)part.dy);
    b->x=(int16_t)x;b->y=(int16_t)y;
    b->gridOffset=(int32_t)((uint32_t)c->surface->map->origin+
        (uint32_t)y*228u+(uint32_t)x);
    /* Native004E0C50 views the building buffer from +4, at stride264:
     * its x/y WORDs at +2/+4 are the building's +6/+8 fields. */
    const void *const workTiles=(const uint8_t *)c->surface->buildings+4;
    (void)MausoleumGetWorkTile(workTiles,id,&x,&y);
    b->roadAccessX=(int16_t)x;b->roadAccessY=(int16_t)y;
    int32_t worker=b->monumentWorkerId;
    if(worker!=0){
        WalkerRecord *w=&c->walkers[worker];
        const uint8_t type=w->type,state=w->actionState;
        if(((type==Carpenter || type==StoneMason) && state==CarpenterActionGoingToSite) || (type==Laborer && state==LaborerActionReturningToMausoleum)){
            w->destinationX=b->roadAccessX;w->destinationY=(int16_t)y;
            w->destinationGridOffset=b->gridOffset;
            goto retarget;
        }
        if((type==Carpenter && state==CarpenterActionWorking) || (type==Laborer && state==LaborerActionWorkingMausoleum) ||
                (type==StoneMason && (state==StonemasonActionWaiting || state==StonemasonActionWorking))){
            c->unlinkTile(c->movementUserData!=NULL?
                c->movementUserData:c->userData,worker);
            w->x=b->x;w->y=b->y;const int32_t tile=b->gridOffset;
            w->gridOffset=tile;if(type==StoneMason)w->destinationGridOffset=tile;
            c->linkTile(c->movementUserData!=NULL?
                c->movementUserData:c->userData,worker);
            if(type==StoneMason && w->actionState==StonemasonActionWaiting){
                const int32_t related=c->walkers[*c->currentWalkerId].leadingWalkerId;
                if(related!=0){
                    w=&c->walkers[related];
                    if(w->type==Laborer && w->actionState==LaborerActionHaulingToMausoleum){
                        worker=related;w->destinationX=b->roadAccessX;
                        w->destinationY=b->roadAccessY;
                        w->destinationGridOffset=b->gridOffset;
retarget:
                        WalkerDetachSlotLink(c->walkers,c->slotWalkers,worker);
                        w->roamLength=0;
                    }
                }
            }
        }
    }
    MausoleumUpdateMap(c,id);
}

static void Reposition(void *data,int32_t id)
{MausoleumRepositionPart(data,id);}
void RotatedBindMausoleumImage(RotatedBuildingOperations *ops,
    MausoleumImageContext *c)
{
    ops->mausoleum=Reposition;ops->mausoleumUserData=c;
}

static void UnlinkTile(void *data,int32_t id)
{WalkerDetachFromTile(data,id);}
static void LinkTile(void *data,int32_t id)
{WalkerAttachToTile(data,id);}
void MausoleumBindTileChains(MausoleumImageContext *c,
    WalkerTileChainContext *chains)
{
    c->unlinkTile=UnlinkTile;c->linkTile=LinkTile;
    c->walkers=chains->walkers;
    c->movementUserData=chains;
}
