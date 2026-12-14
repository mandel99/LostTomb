#include "rendering/CityObjectLayers.h"
#include <stddef.h>
_Static_assert(offsetof(WalkerRecord,heightAdjustedTicks)==0x77,"native high-layer byte");
static int32_t SignedBits(uint32_t value){return (int32_t)value;}
void CityDrawHighWalkers(CityObjectLayerContext *c,uint32_t selection)
{
    CityGroundContext *const g=c->ground;
    uint32_t counter,row,y,rows=0,parity=0,x,column,columns,width,tile,remaining;
    int32_t actor;
    if((*c->cycleEnabled)==1){counter=(*c->cycleCounter)+1u;(*c->cycleCounter)=counter;if(SignedBits(counter)>=5)(*c->cycleCounter)=0;}
    counter=(g->scan->tileY[3]);row=(g->scan->cameraRow);y=(g->scan->startY)-counter*9u;
    counter=(g->scan->visibleRows)+14u;row-=8u;(g->scan->row)=row;
    if(SignedBits(counter)<=0)return;
    do{
        if(SignedBits(row)>=0&&SignedBits(row)<457){
            x=(g->scan->startX);if(parity)x=x-(g->scan->tileX[3])-1u;
            x+=(0xfffffffeu-(g->scan->tileX[2]))*4u;
            column=(g->scan->cameraColumn)-4u;columns=0;width=(g->scan->visibleColumns)+6u;(g->scan->column)=column;
            if(SignedBits(width)>=0){
                do{
                    if(SignedBits(column)>=0&&SignedBits(column)<231){
                        tile=g->cells[row*CityCellsPerRow+column];(g->scan->tile)=tile;
                        if(SignedBits(tile)<0x0fff0000){
                            actor=g->walkerIds[tile];
                            while(actor>0){
                                if(g->walkers[actor].heightAdjustedTicks!=0){c->operations->drawWalker(c->operations->userData,actor,(int32_t)x,(int32_t)y,selection);row=(g->scan->row);column=(g->scan->column);}
                                actor=g->walkers[actor].nextWalkerIdOnSameTile;
                            }
                        }
                    }
                    x+=(g->scan->tileX[2])+2u;++columns;++column;width=(g->scan->visibleColumns)+6u;(g->scan->column)=column;
                }while(SignedBits(columns)<=SignedBits(width));
            }
            /* The native second traversal retains a local column, writes the
               global cursor only at its ends, and captures its length once. */
            x=(g->scan->startX);if(parity)x=x-(g->scan->tileX[3])-1u;
            x+=(0xfffffffeu-(g->scan->tileX[2]))*4u;
            column=(g->scan->cameraColumn)-4u;width=(g->scan->visibleColumns)+6u;(g->scan->column)=column;
            if(SignedBits(width)>=0){
                remaining=width+1u;
                do{
                    if(SignedBits(column)>=0&&SignedBits(column)<231){
                        counter=(*g->overlay);
                        if(counter==0||counter==51||(*g->alternateOverlay)!=0)
                            (g->scan->tile)=g->cells[row*CityCellsPerRow+column];
                    }
                    ++column;--remaining;x+=(g->scan->tileX[2])+2u;
                }while(remaining!=0);
                (g->scan->column)=column;
            }
        }
        parity=!parity;y+=(g->scan->tileY[3]);++rows;++row;(g->scan->row)=row;
    }while(SignedBits(rows)<SignedBits((g->scan->visibleRows)+14u));
}
void CityDrawGridValues(CityObjectLayerContext *c)
{
    CityGroundContext *const g=c->ground;
    uint32_t row,width,x,y,tile,column,count,rows=0,alternate=0;
    if(!(*c->debugGridA)&&!(*c->debugGridB)&&!(*c->debugGridC))return;
    y=(g->scan->startY)-(g->scan->tileY[3]);row=(g->scan->cameraRow);(g->scan->row)=row;
    if(SignedBits((g->scan->visibleRows))<=0)return;
    width=(g->scan->visibleColumns);
    do{
        x=(g->scan->startX);
        if(alternate)x-=(g->scan->tileX[3])+1u;
        alternate=!alternate;count=0;(g->scan->column)=(g->scan->cameraColumn);
        if(SignedBits(width)>=0)do{
            column=(g->scan->column);
            tile=g->cells[row*CityCellsPerRow+column];(g->scan->tile)=tile;
            if(SignedBits(tile)<0x0fff0000){
                c->operations->drawGridValue(c->operations->userData,SignedBits(x),SignedBits(y));row=(g->scan->row);width=(g->scan->visibleColumns);
            }
            column=(g->scan->column);++count;x+=(g->scan->tileX[2])+2u;(g->scan->column)=column+1u;
        }while(SignedBits(count)<=SignedBits(width));
        y+=(g->scan->tileY[3]);++rows;++row;(g->scan->row)=row;
    }while(SignedBits(rows)<SignedBits((g->scan->visibleRows)));
}

static void High(void *data,int32_t selection){CityDrawHighWalkers(data,(uint32_t)selection);}
static void Grid(void *data){CityDrawGridValues(data);}
void CityRenderBindObjectLayers(CityRenderOperations *ops,
 CityObjectLayerContext *c)
{
 ops->drawHighWalkers=High;ops->drawGridValues=Grid;
 ops->passUserData[CityPassHighWalkers]=c;
 ops->passUserData[CityPassGridValues]=c;
}
