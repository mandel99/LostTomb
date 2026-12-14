#include "walker/TileChain.h"
#include "runtime/PlatformMeasureSpeed.h"

#include <stddef.h>

_Static_assert(sizeof(WalkerQueryRecord)==388 &&
    offsetof(WalkerQueryRecord,nextWalkerIdOnSameTile)==8 &&
    offsetof(WalkerQueryRecord,gridOffset)==0x20 &&
    offsetof(WalkerQueryRecord,tileChainOrdinal)==0x8a,
    "native tile-chain walker fields");

/* Reused MenuDragActorWalkLink C. The native no-operation child is real RET. */
void WalkerAttachToTile(WalkerTileChainContext *c,int32_t id)
{
    WalkerQueryRecord *const walker=&c->walkers[id];
    if(walker->gridOffset>=0){
        int32_t tail=c->gridHeads[walker->gridOffset];
        walker->tileChainOrdinal=0;
        if(tail==0){
            c->gridHeads[walker->gridOffset]=(int16_t)id;
            ActorWalkingNoOperation();
            return;
        }
        walker->tileChainOrdinal=1;
        int32_t next=c->walkers[tail].nextWalkerIdOnSameTile;
        while(next!=0){
            tail=next;
            if(tail==id)goto complete;
            walker->tileChainOrdinal=(uint8_t)(walker->tileChainOrdinal+1u);
            next=c->walkers[tail].nextWalkerIdOnSameTile;
        }
        if(walker->tileChainOrdinal>20)walker->tileChainOrdinal=20;
        /* Possible original bug: an existing one-element head equal to id
         * becomes self-linked. Keep the native order and lack of a guard. */
        c->walkers[tail].nextWalkerIdOnSameTile=(int16_t)id;
    }
complete:
    ActorWalkingNoOperation();
}

/* Reused MenuDragActorWalkUnlink C. */
void WalkerDetachFromTile(WalkerTileChainContext *c,int32_t id)
{
    WalkerQueryRecord *const walker=&c->walkers[id];
    const int32_t tile=walker->gridOffset;
    if(tile<0){ActorWalkingNoOperation();return;}
    int32_t previous=c->gridHeads[tile];
    if(previous==0){ActorWalkingNoOperation();return;}
    if(previous==id){
        c->gridHeads[tile]=walker->nextWalkerIdOnSameTile;
        walker->nextWalkerIdOnSameTile=0;
        ActorWalkingNoOperation();return;
    }
    int32_t next=c->walkers[previous].nextWalkerIdOnSameTile;
    while(next!=id){
        if(previous==0)return;
        previous=next;
        /* Native visits record zero before testing previous on the next
         * iteration. Do not replace this with an earlier end-of-list test. */
        next=c->walkers[previous].nextWalkerIdOnSameTile;
    }
    c->walkers[previous].nextWalkerIdOnSameTile=
        walker->nextWalkerIdOnSameTile;
    walker->nextWalkerIdOnSameTile=0;
    ActorWalkingNoOperation();
    ActorWalkingNoOperation();
}

/* Native004B53B0. The old Unit01452 algorithm used Undefined4 DAT pointer
 * units for native byte/word fields. Bind qualified record/grid types here. */
void WalkerRefreshTileOrdinal(WalkerTileChainContext *c,int32_t id)
{
    WalkerQueryRecord *const walker=&c->walkers[id];
    walker->tileChainOrdinal=0;
    int32_t current=c->gridHeads[walker->gridOffset];
    while(current!=0){
        if(current==id)return;
        walker->tileChainOrdinal=(uint8_t)(walker->tileChainOrdinal+1u);
        current=c->walkers[current].nextWalkerIdOnSameTile;
    }
    if(walker->tileChainOrdinal>20)walker->tileChainOrdinal=20;
}
