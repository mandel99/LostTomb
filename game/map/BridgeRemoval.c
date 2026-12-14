#include "map/BridgeRemoval.h"
#include "map/TerrainFlags.h"

static int BridgeCell(const BridgeRemovalContext *c,uint32_t cell)
{
    return (c->terrain[cell]&TerrainFlagWater)!=0 && c->pieces[cell]!=0;
}

static uint32_t BridgeDirection(
    const BridgeRemovalContext *c,uint32_t cell)
{
    static const uint32_t offsets[8]={
        UINT32_C(0xffffff1c),UINT32_C(0xfffffe38),228,456,
        1,2,UINT32_MAX,UINT32_C(0xfffffffe)};
    uint32_t vertical=0,horizontal=0;
    for (uint32_t i=0;i<8;++i) {
        if (BridgeCell(c,cell+offsets[i])) {
            if (i<4) ++vertical;
            else ++horizontal;
        }
    }
    return vertical>=horizontal?228u:1u;
}

static uint32_t BridgeBeginning(
    const BridgeRemovalContext *c,uint32_t cell,uint32_t step)
{
    while (BridgeCell(c,cell-step)) cell-=step;
    return cell;
}

/* Complete native0047F810, reused from the whole ConstructionLines C. */
void MapBridgeMarkOrRemove(
    const BridgeRemovalContext *c,uint32_t cell,uint32_t mark)
{
    if (!BridgeCell(c,cell)) return;
    const uint32_t step=BridgeDirection(c,cell);
    cell=BridgeBeginning(c,cell,step);
    for (;;) {
        if (mark!=0) c->propertyFlags[cell]|=0x40u;
        else {
            const uint32_t flags=c->terrain[cell];
            c->pieces[cell]=0;
            c->terrain[cell]=flags&~(uint32_t)TerrainFlagRoad;
        }
        const uint32_t next=cell+step;
        if (!BridgeCell(c,next)) break;
        cell=next;
    }
}

/* Complete native0047F9B0, including its preview-clearing side effect. */
uint32_t MapBridgeCountOccupants(
    const BridgeRemovalContext *c,uint32_t cell)
{
    if (!BridgeCell(c,cell)) return 0;
    const uint32_t step=BridgeDirection(c,cell);
    cell=BridgeBeginning(c,cell,step);
    uint32_t count=0;
    for (;;) {
        if (c->actorIds[cell]!=0) ++count;
        c->propertyFlags[cell]&=0xbfu;
        const uint32_t next=cell+step;
        if (!BridgeCell(c,next)) break;
        cell=next;
    }
    return count;
}
