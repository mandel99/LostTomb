#include "map/TerrainFlags.h"
#include "map/ConstructionFootprint.h"
#include "map/OrientationIds.h"

_Static_assert(sizeof(void *)!=4 || offsetof(FloodTile,isFloodplain)==24,
    "native flood object flag is BYTE+18");
_Static_assert(sizeof(MapTileAreaOffset)==8 && sizeof(GatehouseImagePart)==16,
    "native square/gatehouse table strides");

/* Exact pinned native table data; use the same view across preview/placement. */
const ConstructionFootprintTables constructionFootprintTables={
    .offsetsSize2={0,1,228,229},
    .waterSize2={{1,1,0,0},{0,1,0,1},{0,0,1,1},{1,0,1,0}},
    .waterBorders={{{-1,2},{-227,457},{230,227},{-228,456}},{{-229,-226},{-226,458},{455,458},{-229,455}},{{-228,-227},{2,230},{456,457},{-1,227}}}
};

static void RotatePoint(ConstructionFootprintContext *c,
    uint32_t *x,uint32_t *y,uint32_t rotate,uint32_t distance)
{
    if(rotate==1u){
        uint32_t mode=(uint32_t)*c->surface->orientation;
        if(mode==6u)*y-=distance;
        else if(mode==4u){*x-=distance;*y-=distance;}
        else if(mode==2u)*x-=distance;
    }
}

/* Native0047D4D0: retain the actual8-byte square records and live controls.
 * The earlier scalar-offset helper remains available for its existing users. */
void ConstructionMarkCurrentFootprint(ConstructionFootprintContext *c)
{
    uint32_t rows=*c->rows,columns,base,i,j,tile;
    *c->placementOk=1;if((int32_t)rows<=0)return;
    columns=*c->columns;base=*c->surface->currentTile;
    for(i=0;i<rows;++i)if((int32_t)columns>0)for(j=0;j<columns;++j){
        tile=base+c->surface->footprints[i][j].gridOffset;
        c->surface->propertyFlags[tile]|=16u;
    }
}

/* Complete typed reuse of MenuDragFootprint, native0047D360. The scalar
 * fixed switch suppresses rotation; native performs no indirect call. */
void ConstructionMarkFootprint(ConstructionFootprintContext *c,
    int32_t sizeIn,int32_t xIn,int32_t yIn,uint32_t mask,int32_t fixed,uint8_t allow)
{
    uint32_t size=(uint32_t)sizeIn,x=(uint32_t)xIn,y=(uint32_t)yIn;
    uint32_t base,i,j,tile,flags,seenEmpty=0,seenExisting=0;
    *c->rows=size;*c->columns=size;
    if(!fixed)RotatePoint(c,&x,&y,1,size-1u);
    if((int32_t)x<3||(int32_t)y<3)return;
    if((int32_t)(size+x-1u)>=(int32_t)((uint32_t)c->surface->map->width-3u))return;
    if((int32_t)(size+y-1u)>=(int32_t)((uint32_t)c->surface->map->height-3u))return;
    base=(uint32_t)c->surface->map->origin+y*228u+x;*c->surface->currentTile=base;
    if(sizeIn>0)for(i=0;i<size;++i)for(j=0;j<size;++j){
        tile=c->surface->footprints[i][j].gridOffset+base;
        flags=c->surface->map->terrain[tile];
        if(flags&TerrainFlagFloodplain){if(!allow||seenEmpty)return;seenExisting=1;}
        else{if(seenExisting)return;seenEmpty=1;}
        if(flags&mask&TerrainMaskNotClear)return;
        if(c->blockingObjects[tile])return;
    }
    ConstructionMarkCurrentFootprint(c);
}

/* Complete typed reuse of MenuDragRegionGate, native0047D530; full EAX0/1. */
int32_t ConstructionFootprintIsFree(ConstructionFootprintContext *c,
    int32_t sizeIn,int32_t xIn,int32_t yIn,uint32_t mask,uint8_t allow)
{
    uint32_t size=(uint32_t)sizeIn,x=(uint32_t)xIn,y=(uint32_t)yIn;
    uint32_t row=0,col,columns=size,rows,tile,flags;
    *c->rows=size;*c->columns=size;
    RotatePoint(c,&x,&y,1,size-1u);
    if((int32_t)x<0||(int32_t)y<0)return 0;
    if((int32_t)(size+x-1u)>=c->surface->map->width)return 0;
    if((int32_t)(size+y-1u)>=c->surface->map->height)return 0;
    *c->surface->currentTile=(uint32_t)c->surface->map->origin+y*228u+x;
    if(sizeIn>0)do{
        col=0;
        if((int32_t)columns>0)do{
            const FloodTile *flood;
            tile=c->surface->footprints[row][col].gridOffset+*c->surface->currentTile;
            if(MapGridSizeReachesOutside(c->surface->geometry,
                (int32_t)tile%228,(int32_t)tile/228,3))return 0;
            flood=c->surface->floodTiles[tile];flags=c->surface->map->terrain[tile]&mask;
            if((flags&TerrainFlagFloodplain)&&!allow)return 0;
            if(flags&TerrainMaskNotClear)return 0;
            if(flood&&flood->isFloodplain==0u)return 0;
            columns=*c->columns;++col;
        }while((int32_t)col<(int32_t)columns);
        rows=*c->rows;++row;
    }while((int32_t)row<(int32_t)rows);
    return 1;
}

/* Complete typed reuse of MenuDragFootprint, native0047CC70. Flood/water
 * state persists across candidates; borders use the live orientation latch. */
int32_t MapWaterDetermineOrientationSize2(ConstructionFootprintContext *c,
    int32_t xIn,int32_t yIn,uint32_t rotate,uint8_t allow)
{
    uint32_t x=(uint32_t)xIn,y=(uint32_t)yIn,base,orient=0,state=0;
    uint32_t cost,matched,i,j,tile,required,flags,retain,latched,result;
    const FloodTile *flood;
    RotatePoint(c,&x,&y,rotate,1);
    if((int32_t)x<0||(int32_t)y<0)return 999;
    if((int32_t)(x+1u)>=c->surface->map->width)return 999;
    if((int32_t)(y+1u)>=c->surface->map->height)return 999;
    *c->adjustedOrientation=OrientationTop;base=(uint32_t)c->surface->map->origin+y*228u+x;
    do{
        cost=0;matched=0;
        for(i=0;i<4u;++i){
            tile=c->tables->offsetsSize2[i]+base;
            required=c->tables->waterSize2[orient][i];flags=c->surface->map->terrain[tile];
            if(required){
                flood=c->surface->floodTiles[tile];retain=0;
                if(flood&&flood->isFloodplain==0u&&state!=2u){state=1;if(allow)retain=1;}
                if((flags&TerrainFlagWater)&&state!=1u)state=2;else if(!retain)break;
                ++matched;if(flags&TerrainFlagRoad)++cost;if(flags&TerrainFlagTree)++cost;
            }else{
                if(flags&(TerrainFlagWater|TerrainFlagFloodplain)){
                    if(!allow)break;flood=c->surface->floodTiles[tile];
                    if(!flood||flood->isFloodplain)break;
                }
                ++matched;if((flags&TerrainFlagRoad)||(flags&TerrainMaskObstacle)||(flags&TerrainFlagBuilding))++cost;
            }
        }
        latched=(uint32_t)*c->adjustedOrientation;
        for(i=0;i<2u;++i)for(j=0;j<3u;++j){
            tile=(uint32_t)c->tables->waterBorders[j][latched][i]+base;
            flags=c->surface->map->terrain[tile];
            if(!(flags&(allow?0x10004u:4u))){
                if(!allow)matched=0;
                else{flood=c->surface->floodTiles[tile];if(!flood||flood->isFloodplain)matched=0;}
            }
        }
        if(matched==4u){
            result=(uint32_t)*c->adjustedOrientation;*c->rawOrientation=(int32_t)latched;
            result-=(uint32_t)(*c->surface->orientation/2);
            *c->adjustedOrientation=(int32_t)result;
            if((int32_t)result<0)*c->adjustedOrientation=(int32_t)(result+4u);
            return (int32_t)cost;
        }
        orient=latched+1u;*c->adjustedOrientation=(int32_t)orient;
    }while((int32_t)orient<4);
    return 999;
}

/* Complete typed reuse of MenuDragPreviewGeometry, native004BFA50. */
void GatehouseMarkConstruction(ConstructionFootprintContext *c,
    int32_t xIn,int32_t yIn,uint32_t layout)
{
    uint32_t index;
    for(index=0;index<4u;++index){
        uint32_t part=c->templeTables->gateOrder[layout][index],x,y,orientation,size;
        const GatehouseImagePart *record=&c->templeTables->gateParts[part];
        if(layout==0u){x=(uint32_t)record->dx+(uint32_t)xIn;y=(uint32_t)record->dy+(uint32_t)yIn;}
        else if(layout==1u){x=(uint32_t)record->dy+(uint32_t)xIn;y=(uint32_t)record->dx+(uint32_t)yIn;}
        else{x=(uint32_t)xIn;y=(uint32_t)yIn;}
        orientation=(uint32_t)*c->surface->orientation;
        if(orientation!=OrientationTop){
            size=(uint32_t)record->size;
            if(orientation==OrientationRight)x+=size-1u;
            else if(orientation==OrientationBottom){x+=size-1u;y+=size-1u;}
            else y+=size-1u;
        }
        size=(uint32_t)record->size;
        ConstructionMarkFootprint(c,(int32_t)size,(int32_t)x,(int32_t)y,~(uint32_t)TerrainFlagRoad,0,0);
    }
}
