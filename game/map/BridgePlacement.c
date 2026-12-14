#include "map/TerrainFlags.h"
#include "map/BridgePlacement.h"

/* Only recognized native directions write a piece byte. In particular an
 * unsupported direction keeps the old byte, except the unconditional ship
 * segment13 at indices1 andlength-2. */
static void BridgePiece(volatile uint8_t *destination,uint32_t direction,
    int32_t mode,uint32_t index,uint32_t length,uint32_t middle)
{
    static const uint8_t lowFirst[4] = {4,1,6,3};
    static const uint8_t lowLast[4] = {6,3,4,1};
    static const uint8_t lowInside[4] = {5,2,5,2};
    static const uint8_t shipFirst[4] = {7,8,9,10};
    static const uint8_t shipLast[4] = {9,10,7,8};
    static const uint8_t shipMiddle[4] = {14,15,14,15};
    static const uint8_t shipInside[4] = {11,12,11,12};
    const uint8_t *pieces;

    if(mode==0){
        if(index==length-1u)pieces=lowLast;
        else if(index==0)pieces=lowFirst;
        else pieces=lowInside;
    }else{
        /* These tests precede endpoint and middle selection natively. */
        if(index==length-2u || index==1u){*destination=13;return;}
        if(index==length-1u)pieces=shipLast;
        else if(index==0)pieces=shipFirst;
        else if(index==middle)pieces=shipMiddle;
        else pieces=shipInside;
    }
    if(direction<=6u && (direction&1u)==0)
        *destination=pieces[direction>>1];
}

void MapPlaceBridge(const BridgePlacementContext *c,
    int32_t x,int32_t y,int32_t mode)
{
    BridgePlacementState *const state=c->state;
    if(state->available<=0){state->length=0;return;}
    const int32_t length=state->length;
    if(length<=1){state->length=0;return;}
    if(mode==1 && length<5){state->length=0;return;}

    const uint32_t count=(uint32_t)length;
    uint32_t tile=(uint32_t)c->routing->geometry->gridStart+
        (uint32_t)y*228u+(uint32_t)x;
    uint32_t direction=state->direction-
        (uint32_t)*c->routing->mapOrientation;
    state->direction=direction;
    /* Native adds8 only once when the wrapped subtraction has its signbit. */
    if((int32_t)direction<0){direction+=8u;state->direction=direction;}

    uint32_t middle=0;
    if(mode==1){
        if(count==9u || count==10u)middle=4;
        else if(count==11u || count==12u)middle=5;
        else if(count==13u || count==14u)middle=6;
        else if(count==15u || count==16u)middle=7;
        else middle=8;
    }
    const uint32_t step=state->tileStep;
    volatile uint32_t *const terrain=c->routing->terrain;
    volatile uint8_t *const directions=c->tileDirection;
    for(uint32_t index=0;index<count;++index){
        /* Whole DWORD OR and conditional BYTE store, including step0. */
        terrain[tile]|=TerrainFlagRoad;
        BridgePiece(&directions[tile],direction,mode,index,count,middle);
        tile+=step;
    }
    MapRoutingInitializeWater(c->routing);
    MapRoutingInitializeCitizen(c->routing);
    MapRoutingInitializeNoncitizen(c->routing);
}
