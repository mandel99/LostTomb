#include "building/BuildingStateIds.h"
#include "building/ConstructionUndo.h"
#include "core/MemoryFill.h"
#include "core/MemoryStrings.h"

uint32_t ConstructionBackupMap(const ConstructionUndoContext *c)
{
    for(int32_t i=0;i<36;++i) c->costs[i]=0;
    const int32_t tool=*c->currentTool;
    *c->undoReady=0;*c->buildingUndo->available=1;*c->undoTicks=0;
    *c->undoCursor=0;*c->buildingUndo->count=0;*c->savedTool=tool;
    MemoryFillBytes((uint32_t *)(void *)c->buildingUndo->backup,BuildingUndoCapacity*sizeof(BuildingRecord),0);
    MemoryFillBytes((uint32_t *)(void *)c->buildingUndo->ids,BuildingUndoCapacity*sizeof(int16_t),0);
    for(int32_t id=1;id<4000;++id){
        const uint8_t state=c->buildingUndo->live[id].state;
        if(state==BuildingStateUndo){*c->buildingUndo->available=0;return 0;}
        if(state==BuildingStateDeletedByPlayer) *c->buildingUndo->available=0;
    }
    MemoryCopyForwardWords64(c->liveImages,c->savedImages,0x32c40);
    MemoryCopyForwardWords64(c->liveTerrain,c->savedTerrain,0x32c40);
    for(int32_t i=0;i<4;++i)
        MemoryCopyForwardWords64(c->liveBytes[i],c->savedBytes[i],0xcb10);
    return 1;
}
