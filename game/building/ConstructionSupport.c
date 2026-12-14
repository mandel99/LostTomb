#include "map/TerrainFlags.h"
#include "building/ConstructionSupport.h"
#include "building/BuildingTypeIds.h"
#include "building/ConstructionLoad.h"
#include "core/StaticObjects.h"
#include "monuments/Stages.h"

#include <string.h>
#include "commerce/TradeIds.h"

_Static_assert(sizeof(BuildingStorageRecord)==196 &&
    offsetof(BuildingStorageRecord,inUse)==8 &&
    offsetof(BuildingStorageRecord,resourceState)==10 &&
    offsetof(BuildingStorageRecord,acceptAmount)==0x34 &&
    offsetof(BuildingStorageRecord,getAmount)==0x7c &&
    sizeof(FerryQueueRecord)==224 &&
    offsetof(FerryQueueRecord,buildingId)==220,
    "native construction storage and ferry records");
_Static_assert(offsetof(BuildingRecord,prevPartBuildingId)==0x38 &&
    offsetof(BuildingRecord,pyramidWorkPhase)==0x55 &&
    offsetof(CityRecord,monumentBuildingIds)==0x473c &&
    sizeof(CityRecord)==0x49d8,
    "native construction monument fields and shared player stride");

/* Reused StorageSettings C, native0046B100. Availability is recomputed even
 * when every allocation slot is occupied. Slot0 is deliberately skipped. */
uint32_t ConstructionStorageAllocate(
    ConstructionSupportContext *c,int32_t building)
{
    CityResourceDetermineAvailable(c->resources);
    uint32_t slot;
    for(slot=1;slot<BuildingStorageCount;++slot)
        if(c->storages[slot].inUse==0) break;
    if(slot==BuildingStorageCount) return 0;
    BuildingStorageRecord *const storage=&c->storages[slot];
    memset(storage,0,sizeof(*storage));
    const int32_t maximum=*c->highestStorage;
    storage->inUse=1;
    storage->buildingId=(int16_t)building;
    if(maximum<=(int32_t)slot) *c->highestStorage=(int32_t)slot;
    const int32_t kind=c->surface->buildings[building].buildingType;
    if(kind==Bazaar||kind==BazaarUp) {
        uint32_t i=0;
        if(*c->resources->resourceCount>0) do {
            const uint32_t resource=(uint32_t)c->resources->resources[i];
            if(NativeResourceIsFood(resource))
                storage->resourceState[resource]=StorageOrderAccept;
            ++i;
        } while((int32_t)i<*c->resources->resourceCount);
        return slot;
    }
    if(kind!=Granary&&kind!=StorageYard) return slot;
    for(uint32_t i=0;i<36;++i) {
        storage->resourceState[i]=StorageOrderRefuse;
        storage->acceptAmount[i]=3200;
        storage->getAmount[i]=3200;
    }
    if(kind==Granary) {
        uint32_t remaining=(uint32_t)*c->resources->foodCount,i=0;
        if((int32_t)remaining>0) do {
            const uint32_t resource=(uint32_t)c->resources->foods[i];
            ++i;
            storage->resourceState[resource]=StorageOrderAccept;
        } while(--remaining!=0);
    } else {
        uint32_t remaining=(uint32_t)*c->resources->resourceCount,i=0;
        if((int32_t)remaining>0) do {
            const uint32_t resource=(uint32_t)c->resources->resources[i];
            if((int32_t)resource<Grain||(int32_t)resource>GameMeat)
                storage->resourceState[resource]=StorageOrderAccept;
            ++i;
        } while(--remaining!=0);
    }
    return slot;
}

/* Reused BuildingSupport C, native0046EFD0. Allocation zeroes the entire row;
 * ring initialization remains the caller's subsequent operation. */
uint32_t ConstructionFerryQueueAllocate(
    ConstructionSupportContext *c,uint32_t building)
{
    for(uint32_t slot=1;slot<FerryQueueCount;++slot) {
        FerryQueueRecord *const queue=&c->ferryQueues[slot];
        if(queue->queue.state!=0) continue;
        memset(queue,0,sizeof(*queue));
        queue->queue.state=1;
        queue->buildingId=building<=INT32_MAX?(int32_t)building:
            (int32_t)((int64_t)building-INT64_C(4294967296));
        return slot;
    }
    return 0;
}

/* Reused BuildingSupport C, native004F4F80. EAA978 is player1's definition
 * array (EA1870+49D8+4730), independent of the current player's building IDs. */
int32_t ConstructionMonumentRegister(
    ConstructionSupportContext *c,int32_t building)
{
    if(c->surface->buildings[building].prevPartBuildingId!=0) return -1;
    const int32_t definition=MonumentDefinitionForBuilding(c->monuments,building);
    if(definition<0) return -1;
    for(int32_t slot=0;slot<3;++slot) {
        if(c->monuments->goalDefinitionIds[slot]!=definition ||
            c->monuments->players[1].monumentDefinitionIds[slot]!=0) continue;
        c->monuments->players[1].monumentDefinitionIds[slot]=definition;
        CitySetMonumentBuildingId(
            c->monuments->players[*c->monuments->currentPlayer].monumentBuildingIds,
            building,slot);
        return slot;
    }
    return -1;
}

/* Native004E57F0 stores slot AX but returns only AL=1 after the reset child.
 * Do not expose its untouched upper EAX as a WORD or DWORD result. */
uint8_t ConstructionObeliskCreate(
    ConstructionSupportContext *c,int32_t building)
{
    (void)ConstructionMonumentRegister(c,building);
    const int32_t slot=CityFindMonumentSlot(
        c->monuments->players[*c->monuments->currentPlayer].monumentBuildingIds,
        building);
    c->surface->buildings[building].subtype=(int16_t)slot;
    c->surface->buildings[building].pyramidWorkPhase=33;
    ObeliskResetWorkSpots(c->surface->buildings[building].buildingType,
        c->animations->smallObelisk,c->animations->largeObelisk,
        c->animationScripts,c->animationScriptCount,c->random);
    return UINT8_C(1);
}

/* Reused FarmDisplay54 C, native004E5840. The loader may mutate the building:
 * subtype and footprint are deliberately reloaded after the library call. */
void ConstructionObeliskUpdateImage(
    ConstructionSupportContext *c,int32_t building,int32_t x,int32_t y)
{
    BuildingRecord *const record=&c->surface->buildings[building];
    int32_t progress=((int32_t)record->pyramidWorkPhase-66)*3;
    if(progress<0) progress=0;
    const bool small=record->buildingType==SmallObelisk;
    const int32_t last=small?3:5;
    int32_t stage=(last+1)*progress/100;
    if(stage>last) stage=last;
    (void)SpriteLibraryLoadFile(c->libraries,
        c->obeliskScripts[(small?0:4)+stage],record->subtype+5);
    const int32_t group=record->subtype==0?564:record->subtype==1?565:
        record->subtype==2?566:0;
    const uint32_t image=group?c->surface->groups[group].firstImage:0;
    MapPlaceSurfaceSquare(c->surface,(uint16_t)building,x,y,
        record->size,record->size,image,TerrainFlagBuilding);
}

static uint8_t StorageAdapter(void *data,int32_t building)
{return (uint8_t)ConstructionStorageAllocate(data,building);}
static uint8_t FerryAdapter(void *data,uint32_t building)
{return (uint8_t)ConstructionFerryQueueAllocate(data,building);}
static void RegisterAdapter(void *data,int32_t building)
{(void)ConstructionMonumentRegister(data,building);}
static void ObeliskAdapter(void *data,int32_t building)
{(void)ConstructionObeliskCreate(data,building);}
static void ObeliskImageAdapter(void *data,int32_t building,int32_t x,int32_t y)
{ConstructionObeliskUpdateImage(data,building,x,y);}

void ConstructionBindSupportOperations(
    ConstructionLoadOperations *ops,ConstructionSupportContext *c)
{
    ops->supportUserData=c;
    ops->storageAllocate=StorageAdapter;
    ops->ferryQueueAllocate=FerryAdapter;
    ops->sphinxCreate=RegisterAdapter;
    ops->obeliskCreate=ObeliskAdapter;
    ops->obeliskUpdateImage=ObeliskImageAdapter;
}
