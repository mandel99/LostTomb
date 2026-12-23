#include "building/ConstructionCommitSupport.h"
#include "building/FerryLinkIds.h"
#include "core/MemoryFill.h"
#include "ui/WarningIds.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingTypeIds.h"

/* Complete MapCommitResourceGate C reuse, native004E2B10. */
void ConstructionWarningRoadAccess(const ConstructionAccessWarnings *c,
    int32_t tool,int32_t x,int32_t y,int32_t size)
{
    if(*c->editorActive==1)return;
    switch(tool){
    case SmallStatue:case MediumStatue:case LargeStatue:case Well:case Fort:case MudGatehouse:case BrickGatehouse:case Gatehouse:
    case MudGatehouseUp:case BrickGatehouseUp:case GatehouseUp:case TriumphalArch:case HouseCrudeHut:case FortCharioteers:case FortArchers:case FortInfantry:
    case TempleComplexAltar:case TempleComplexOracle:case Pyramid:case Sphinx:case Caesareum:case AlexandriaLibrary:case AbuSimbel:case Lighthouse:
    case Mausoleum:case SmallObelisk:case LargeObelisk:case SunTemple:case SmallRoyalTomb:case MediumRoyalTomb:case GrandRoyalTomb:case LargeRoyalTomb:return;
    }
    if(MapHasRoadAccess(c->roads,x,y,size))return;
    if((tool==StorageYard||tool==StorageYardUp)&&MapHasRoadAccess(c->roads,x,y,3))return;
    if(tool>=TempleComplexOsiris&&tool<=TempleComplexBast)return;
    if(tool>=ShrineOsiris&&tool<=ShrineGod9&&MapHasRoadAccessNearby(c->roads,x,y))return;
    if(*c->problemMessages>=3)return;
    CityWarningPost(c->warnings,tool>=ShrineOsiris&&tool<=ShrineGod9?WarningShrinesMustWithinTwoSpacesRoadAffect:WarningBuildingNeedsRoadAccess);
}

/* Complete MapCommitWarnings C reuse, native004E3280. */
void ConstructionWarningTower(const ConstructionAccessWarnings *c,
    int32_t tool,int32_t x,int32_t y,int32_t layout)
{
    if(*c->editorActive==1)return;
    if(*c->warningShown)return;
    if((tool==MudTower||tool==BrickTower||tool==Tower)&&
        !MapPatternHasWall(c->map->terrain,c->map->origin,x,y,c->patterns,layout))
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
    BuildingRecord *live)
{
    _Static_assert(sizeof(BuildingRecord)==264 &&
        offsetof(BuildingRecord,demolitionMarked)==0xbf,
        "native reservation record fields");
    const int32_t count = (int32_t)*undo->count;
    for (uint32_t i = 0; (int32_t)i < count; ++i) {
        const int32_t id = undo->ids[i];
        if (id != 0) {
            BuildingRecord *b = &live[id];
            if (b->state == BuildingStateDeletedByPlayer) b->state = BuildingStateInUse;
            b->demolitionMarked = 0;
        }
    }
    *undo->count = 0;
    MemoryFillBytes((uint32_t *)(void *)undo->backup,
        BuildingUndoCapacity * sizeof(BuildingRecord), 0);
    MemoryFillBytes((uint32_t *)(void *)undo->ids,
        BuildingUndoCapacity * sizeof(int16_t), 0);
}
