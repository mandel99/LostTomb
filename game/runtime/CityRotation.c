#include "runtime/CityRotation.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "map/TerrainQueries.h"

#include <stddef.h>
#include "ui/WarningIds.h"
#include "map/OrientationIds.h"

_Static_assert(sizeof(WalkerQueryRecord)==388 &&
    WalkerRecordCount==2000 &&
    offsetof(WalkerQueryRecord,type)==0x0a &&
    offsetof(WalkerQueryRecord,x)==0x14 &&
    offsetof(WalkerQueryRecord,previousX)==0x18 &&
    offsetof(WalkerQueryRecord,gridOffset)==0x20 &&
    offsetof(WalkerQueryRecord,destinationX)==0x24 &&
    offsetof(WalkerQueryRecord,sourceX)==0x2c &&
    offsetof(WalkerQueryRecord,actionState)==0x38 &&
    offsetof(WalkerQueryRecord,progressOnTile)==0x39 &&
    offsetof(WalkerQueryRecord,crossCountryX)==0x4a &&
    offsetof(WalkerQueryRecord,buildingId)==0x5a,
    "native rotation walker fields");
_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,x)==6 &&
    offsetof(BuildingTypeRecord,y)==8,
    "native rotation building coordinates");

static int32_t Add32(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub32(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a-(uint32_t)b);}

/* Reuse complete CityViewManagerRotation.c, qualified against both58-instruction
 * Native bodies. Width70E464 and height70E460 are intentionally not swapped.
 * Left wraps only above6; right wraps only below0, as the original branches do. */
static void RotateView(CityRotationContext *c,int32_t left)
{
    CityViewState *const state=c->view->state;
    const uint32_t centerIndex=(uint32_t)(state->viewport->widthTiles/2)+
        (uint32_t)*state->cameraX+231u*((uint32_t)(state->viewport->heightTiles/2)+
        (uint32_t)*state->cameraY);
    const int32_t center=c->view->projection->cells[centerIndex];
    int32_t orientation;
    if(left) {
        orientation=Add32(*c->cityOrientation,2);
        *c->cityOrientation=orientation;
        if(orientation>6)*c->cityOrientation=OrientationTop;
    } else {
        orientation=Sub32(*c->cityOrientation,2);
        *c->cityOrientation=orientation;
        if(orientation<0)*c->cityOrientation=OrientationLeft;
    }
    CityViewCalculateLookup(c->view,*c->cityOrientation);
    if(center<INT32_C(0x0fff0000)) {
        CityViewGridOffsetToXyView(c->view->projection,center,
            c->resultX,c->resultY);
        if(left) {
            *state->cameraY=Sub32(*c->resultY,state->viewport->heightTiles/2);
            *state->cameraX=Sub32(*c->resultX,state->viewport->widthTiles/2);
            orientation=*c->cityOrientation;
            if(orientation==OrientationTop || orientation==OrientationBottom)*state->cameraX=Add32(*state->cameraX,1);
        } else {
            *state->cameraX=Sub32(*c->resultX,state->viewport->widthTiles/2);
            *state->cameraY=Sub32(*c->resultY,state->viewport->heightTiles/2);
            orientation=*c->cityOrientation;
            if(orientation==OrientationTop || orientation==OrientationBottom)*state->cameraY=Add32(*state->cameraY,2);
        }
    }
}

void CityViewRotateLeft(CityRotationContext *c)
{RotateView(c,1);}
void CityViewRotateRight(CityRotationContext *c)
{RotateView(c,0);}

/* Whole existing Unit01345 C, Native00497B90. Scan IDs1..1999 and preserve
 * every BYTE/WORD store, the global-current-walker loads and call order. */
void CityRotationRepairSentries(CityRotationWalkerContext *c)
{
    WalkerQueryRecord *const walkers=c->tileChain->walkers;
    for(int32_t id=1;id<WalkerRecordCount;++id) {
        WalkerQueryRecord *const w=&walkers[id];
        if(w->type!=Sentry || c->markedTiles[w->gridOffset]==0)continue;
        const int32_t found=MapFindUnmarkedTileWithinRadius(
            c->markedTiles,*c->origin,*c->width,*c->height,
            w->x,w->y,1,2,c->searchTile,c->resultX,c->resultY);
        if(!found) {
            w->actionState=WallSentryActionPatrolling;
            WalkerDetachFromTile(c->tileChain,id);
            const BuildingTypeRecord *const b=&c->buildings[w->buildingId];
            const int16_t x=b->x,y=b->y;
            w->x=x;w->sourceX=x;w->y=y;w->sourceY=y;
            w->gridOffset=(int32_t)((uint32_t)*c->origin+(uint32_t)(int32_t)w->x+
                (uint32_t)(int32_t)w->y*228u);
            WalkerAttachToTile(c->tileChain,id);
            w->actionState=WallSentryActionPatrolling;
            WalkerDetachSlotLink(walkers,c->slotWalkers,id);
        } else {
            WalkerDetachSlotLink(walkers,c->slotWalkers,(int32_t)*c->currentWalker);
            w->progressOnTile=0;
            WalkerDetachFromTile(c->tileChain,id);
            const int32_t x=*c->resultX,y=*c->resultY;
            w->x=(int16_t)x;w->previousX=(int16_t)x;
            w->y=(int16_t)y;w->previousY=(int16_t)y;
            w->crossCountryX=(int16_t)((uint32_t)x*15u);
            w->crossCountryY=(int16_t)((uint32_t)y*15u);
            w->gridOffset=(int32_t)((uint32_t)*c->origin+(uint32_t)x+(uint32_t)y*228u);
            WalkerAttachToTile(c->tileChain,id);
            WalkerQueryRecord *const current=&walkers[*c->currentWalker];
            current->actionState=WallSentryActionReturning;
            current->destinationX=current->sourceX;
            current->destinationY=current->sourceY;
        }
    }
}

/* Existing Unit01134 sequencer; final4DDF90 is a real tail-call, not a hook. */
void CityRotationRebuild(CityRotationContext *c)
{
    MapUpdateEntryExitFlags(c->surface,1);
    *c->undoAvailable=0;
    MapUpdateOrientationCorners(c->mapLeaf);
    MapRefreshAllTiles(c->surface);
    MapRefreshRotatedBuildingImages(c->rotatedBuildings);
    MapRotateBridgeSprites(c->mapLeaf);
    MapRoutingInitializeWalls(c->routing);
    CityRotationRepairSentries(c->walkerRepair);
    CityViewCalculateMapBounds(c->view);
}

static void FinishRotation(CityRotationContext *c)
{
    CityRotationRebuild(c);
    CityViewCheckCameraBoundaries(c->view);
    CityWarningPost(c->warning,WarningOrientation);
    *c->redrawRequested=1;
}

/* Whole Unit00074 C,55 Native instructions. This is a logical void UI action;
 * incidental EAX/flags and unobserved indirect consumers remain unqualified.
 * Do not collapse the two rebuilds in the back view. */
void CityRotateCommand(CityRotationContext *c)
{
    const uint32_t parameter=*c->buttonParameter;
    if(parameter==0) {
        const int32_t orientation=*c->mapOrientation;
        if(orientation==OrientationTop)return;
        if(orientation==OrientationRight) {
            *c->bridgeTurn=1;
            CityViewRotateRight(c);
            *c->mapOrientation=*c->cityOrientation;
        } else {
            *c->bridgeTurn=0;
            CityViewRotateLeft(c);
            if(orientation!=OrientationLeft)CityViewRotateLeft(c);
            *c->mapOrientation=*c->cityOrientation;
            if(orientation!=OrientationLeft)CityRotationRebuild(c);
        }
        FinishRotation(c);
        return;
    }
    if(parameter==2) {
        CityViewRotateLeft(c);
        *c->bridgeTurn=*c->buttonParameter;
    } else if(parameter==1) {
        CityViewRotateRight(c);
        *c->bridgeTurn=*c->buttonParameter;
    } else *c->bridgeTurn=parameter;
    *c->mapOrientation=*c->cityOrientation;
    FinishRotation(c);
}
