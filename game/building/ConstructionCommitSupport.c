#include "building/ConstructionCommitSupport.h"
#include "building/FerryLinkIds.h"
#include "core/MemoryFill.h"
#include "ui/WarningIds.h"
#include "building/BuildingStateIds.h"

/* Complete MapCommitResourceGate C reuse, native004E2B10. */
void ConstructionWarningRoadAccess(const ConstructionAccessWarnings *c,
    int32_t tool,int32_t x,int32_t y,int32_t size)
{
    if(*c->editorActive==1)return;
    switch(tool){
    case 41:case 42:case 43:case 92:case 57:case 58:case 170:case 171:
    case 200:case 201:case 202:case 56:case 10:case 40:case 44:case 45:
    case 211:case 212:case 183:case 210:case 227:case 225:case 230:case 228:
    case 222:case 207:case 208:case 213:case 229:case 234:case 236:case 235:return;
    }
    if(MapHasRoadAccess(c->roads,x,y,size))return;
    if((tool==72||tool==193)&&MapHasRoadAccess(c->roads,x,y,3))return;
    if(tool>=65&&tool<=69)return;
    if(tool>=140&&tool<=149&&MapHasRoadAccessNearby(c->roads,x,y))return;
    if(*c->problemMessages>=3)return;
    CityWarningPost(c->warnings,tool>=140&&tool<=149?WarningShrinesMustWithinTwoSpacesRoadAffect:WarningBuildingNeedsRoadAccess);
}

/* Complete MapCommitWarnings C reuse, native004E3280. */
void ConstructionWarningTower(const ConstructionAccessWarnings *c,
    int32_t tool,int32_t x,int32_t y,int32_t layout)
{
    if(*c->editorActive==1)return;
    if(*c->warningShown)return;
    if((tool==59||tool==172||tool==173)&&
        !MapPatternHasMask4000(c->map->terrain,c->map->origin,x,y,c->patterns,layout))
        CityWarningPost(c->warnings,WarningMustNextWallSendOutPatrol);
}

/* Complete MapCommitState C reuse, native00485830. End-X is exclusive;
 * unlike painting/smoothing, this leaf does not change the shared cursor. */
void MapRestoreFreeTileImages(const MapSurfaceContext *c,
    const uint32_t *backupImages)
{
    uint32_t height=(uint32_t)c->map->height,row,first,last,tile,count;
    if((int32_t)height<=0)return;
    for(row=0;(int32_t)row<(int32_t)height;++row){
        first=(uint32_t)c->rowXStart[row];last=(uint32_t)c->rowXEnd[row];
        tile=(uint32_t)c->rowStartOffset[row];
        if((int32_t)first<(int32_t)last){
            count=last-first;
            do{
                if(!c->buildingIds[tile])c->imageIds[tile]=backupImages[tile];
                ++tile;--count;
            }while(count);
        }
    }
}

/* Complete MapCommitWarnings C reuse, native00486020. Real post/capture
 * operations retain native ordering; the captured state is not re-read. */
void ConstructionFerryLandingPlaced(uint32_t *ferryState,
    const int32_t *building,CityWarningContext *warnings,MapBuildingUndo *undo)
{
    uint32_t mode=*ferryState;
    if(mode==FerryLinkNone){*ferryState=FerryLinkFirstPlaced;CityWarningPost(warnings,WarningPlaceOtherFerryLanding);}
    else{*ferryState=FerryLinkNone;if(mode==FerryLinkSecondLinked)(void)MapBuildingUndoCapture(undo,*building);}
}

/* Complete native00485080, reused from BuildingReservation.c. The count is
 * captured once. A nonzero signedWORD ID is not replaced by a positive-ID
 * condition, and byteBF is cleared for every referenced record. */
void MapUndoReleaseReservations(MapBuildingUndo *undo,
    BuildingTypeRecord *live)
{
    _Static_assert(sizeof(BuildingTypeRecord)==264 &&
        offsetof(BuildingTypeRecord,renderTintBf)==0xbf,
        "native reservation record fields");
    const int32_t count = (int32_t)*undo->count;
    for (uint32_t i = 0; (int32_t)i < count; ++i) {
        const int32_t id = undo->ids[i];
        if (id != 0) {
            BuildingTypeRecord *b = &live[id];
            if (b->state == BuildingStateDeletedByPlayer) b->state = BuildingStateInUse;
            b->renderTintBf = 0;
        }
    }
    *undo->count = 0;
    MemoryFillBytes((uint32_t *)(void *)undo->backup, 0x21d68, 0);
    MemoryFillBytes((uint32_t *)(void *)undo->ids, 0x41a, 0);
}
