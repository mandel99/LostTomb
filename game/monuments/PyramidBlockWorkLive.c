#include "monuments/PyramidBlockWorkLive.h"
#include "walker/WalkerTypeIds.h"
static void Finish(WalkerQueryRecord *w,uint8_t failed){w->actionState=failed;w->pyramidWalkMode=0;}
static void Travel(const PyramidBlockWorkContext *c,int32_t walker,uint8_t ready,uint8_t select)
{
    WalkerQueryRecord *w=&c->walkers[walker];
    w->actionState=ready;
    const int32_t dest=PyramidNextWorkPiece(c->buildings,w->monumentToBuilding,c->workSegments);
    MonumentWorkerBeginTravel(c->motion,walker,dest,(uint16_t)w->monumentToPosition,select);
}
/* 0x004EEB60 */
void PyramidBlockWorkTickLive(const PyramidBlockWorkContext *c,int32_t part,int32_t walker)
{
    BuildingTypeRecord *b=&c->buildings[part];
    WalkerQueryRecord *w=&c->walkers[walker];
    uint8_t failed=0,ready=0,travelling=0;
    if(w->type==StoneMason){failed=12;ready=16;travelling=15;}
    else if(w->type==Bricklayer){failed=9;ready=9;travelling=15;}
    const int32_t root=part-b->subtype;
    BuildingTypeRecord *main=&c->buildings[root];
    const uint8_t kind=main->pyramidSizeVariant;
    if(main->monumentRemainingBlocks<1){Finish(w,failed);return;}
    if(b->pyramidWorkerId64!=walker && PyramidWorkerClaimActive(c->summary,part)){
        if(ready==failed)Finish(w,failed);
        else if(b->pyramidWorkPhase==1)Travel(c,walker,ready,0);
        else PyramidWorkerSelectPiece(c->selection,walker,1,failed,ready,travelling);
        return;
    }
    const int32_t delay=b->pyramidWorkPhase==0?(int32_t)((uint32_t)*c->buildDelayA+(uint32_t)*c->buildDelayB):*c->removeDelay;
    w->waitTicks=(int16_t)((uint16_t)w->waitTicks+1u);
    if(w->waitTicks<delay)return;
    b->pyramidWorkerId64=0;
    main->monumentRemainingBlocks=(int16_t)((uint16_t)main->monumentRemainingBlocks-1u);
    w->waitTicks=0;
    if(b->pyramidWorkPhase==0){
        ++b->pyramidWorkColumn;
        int32_t count=6;
        if(*c->pyramidStyle==1)count=c->styleOneLayerFlags[kind*6+b->pyramidWorkRow]?3:6;
        else if(*c->pyramidStyle==5 && root==part)count=1;
        if(b->pyramidWorkColumn>=count){
            if(b->pyramidWorkRow<b->pyramidTargetLayers){
                if(b->pyramidWorkColumn>count){++b->pyramidWorkRow;b->pyramidWorkColumn=1;}
            }else{b->pyramidWorkPhase=1;b->pyramidWorkColumn=(uint8_t)count;}
        }
    }else{
        --b->pyramidWorkColumn;
        if(b->pyramidWorkColumn<b->pyramidRamp1Height)b->pyramidRamp1Height=0;
        if(b->pyramidWorkColumn<b->pyramidRamp2Height)b->pyramidRamp2Height=0;
    }
    const int32_t rotation=*c->viewOrientation/2;
    PyramidUpdatePieceImage(c->image,part,rotation,kind);
    if(main->monumentRemainingBlocks==0)PyramidUpdateAuxiliaryReservation(c->demolition,root,0);
    if(*c->pyramidStyle==3 && main->monumentRemainingBlocks==0){
        for(int32_t i=0;i<(*c->pyramidStyle==5?c->mastabaParts:c->pyramidParts)[kind];++i){
            BuildingTypeRecord *piece=&c->buildings[root+i];
            if(piece->pyramidRamp1Height!=0 || piece->pyramidRamp2Height!=0){
                piece->pyramidRamp1Height=0;piece->pyramidRamp2Height=0;
                PyramidUpdatePieceImage(c->image,root+i,rotation,kind);
            }
        }
    }else if(b->pyramidWorkPhase==1 && c->buildings[part-b->subtype].pyramidWorkPhase!=0){
        if(ready==0)Finish(w,failed);else Travel(c,walker,ready,1);
    }else PyramidWorkerSelectPiece(c->selection,walker,0,failed,ready,travelling);
}
