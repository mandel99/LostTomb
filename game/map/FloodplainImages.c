#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "SurfaceRefreshInternal.h"
#include "core/X87Numeric.h"
static const double bankFirstScale=0.01,bankSecondScale=8.0;

void MapSetFloodplainImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set)
{
    uint32_t gy=(uint32_t)(c->geometry->diamondYMin),gx=(uint32_t)(c->geometry->diamondXMin),test,index,flags,cols=3,rows=3,base;
    int32_t left,top,limit,endx,endy;uint8_t water;
    FloodTile *instance;const FloodList *definition;uint32_t anchor,sprite,height,parity,variant,byteMark,byteSecondary,currentColumn,currentRow;
    int32_t worldx=(int32_t)(gx+(uint32_t)x),worldy=(int32_t)(gy+(uint32_t)y);
    test=MapGridIsInside(c->geometry,worldx,worldy);if((uint8_t)test==0)return;
    index=(uint32_t)(c->map->origin)+(uint32_t)y*228u+(uint32_t)x;((*c->currentTile) = (index));
    flags=(uint32_t)c->map->terrain[index];if(set==1)flags|=TerrainFlagFloodplain;else flags&=~TerrainFlagFloodplain;
    left=(int32_t)((uint32_t)x-1u);top=(int32_t)((uint32_t)y-1u);(c->map->terrain[index] = (flags));
    if(left<0){cols=(uint32_t)left+3u;left=0;}else{limit=(int32_t)(c->map->width);if((int32_t)((uint32_t)left+3u)>limit)cols=(uint32_t)limit-(uint32_t)left;}
    if(top<0){rows=(uint32_t)top+3u;top=0;}else{limit=(int32_t)(c->map->height);if((int32_t)((uint32_t)top+3u)>limit)rows=(uint32_t)limit-(uint32_t)top;}
    water=MapSweepHasPassed(*c->sweepCountdown,*c->sweepStart,left);base=(uint32_t)(c->map->origin);endy=(int32_t)((uint32_t)top+rows);
    ((*c->scanY) = ((uint32_t)top));index=base+(uint32_t)top*228u+(uint32_t)left;((*c->currentTile) = (index));if(top>=endy)return;
    endx=(int32_t)((uint32_t)left+cols);
    do{
        ((*c->scanX) = ((uint32_t)left));
        if(left<endx){
            do{
                flags=(uint32_t)c->map->terrain[index];
                if((flags&TerrainFlagFloodplain)&&!(flags&(TerrainFlagBuilding|TerrainFlagRoad|TerrainFlagCanal))){
                    MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagFloodplain);MapAdjacentFlagsInvert(c->adjacent);
                    index=(uint32_t)(*c->currentTile);instance=c->floodTiles[index];
                    if(instance&&(uint8_t)instance->isFloodplain==0){SurfaceMatch(c,c->bankContext,24,0,1);}
                    else{
                        MapAdjacentTerrainAddBits(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagWater,1);
                        ((c->adjacent[7]) = (0));((c->adjacent[5]) = (0));((c->adjacent[3]) = (0));((c->adjacent[1]) = (0));
                        /* Complete484D70 consumes only the first two of the
                           native caller's three pushed arguments(base,24,2). */
                        SurfaceGroupedMatch(c,c->bankContext,24);
                    }
                    sprite=(uint32_t)c->groups[ImageGroupFloodplainEdge].firstImage;variant=(uint32_t)(c->selection->frame);((c->selection->orientationOffset) = (0));index=(uint32_t)(*c->currentTile);sprite+=variant;
                    instance=c->floodTiles[index];
                    if(instance){
                        anchor=(uint32_t)instance->gridOffset;height=(uint32_t)c->meadowValue[anchor];variant=(uint32_t)X87I32MultiplyPair((int32_t)height,&bankFirstScale,&bankSecondScale);
                        parity=(uint32_t)c->random[anchor]&1u;variant=(variant&~1u)|parity;
                        definition=instance->list;sprite+=(uint32_t)definition->recedePasses+variant*6u; /* the recede stage picks the bank image */
                    }
                    if(water){base=(uint32_t)c->groups[ImageGroupFloodplainEdge].firstImage;variant=sprite-base;if((int32_t)variant>=60&&(int32_t)variant<=83)sprite+=(uint32_t)c->groups[ImageGroupFloodplainEdgeBlood].firstImage-base-60u;}
                    byteSecondary=(uint32_t)c->propertyFlags[index];byteMark=(uint32_t)c->edgeFlags[index];
                    (c->propertyFlags[index] = (uint8_t)(byteSecondary&0xf0u));(c->imageIds[index] = (sprite));(c->edgeFlags[index] = (uint8_t)(byteMark|0x40u));(c->canalWater[index] = (uint8_t)(0));
                }
                currentColumn=(uint32_t)(*c->scanX)+1u;++index;((*c->scanX) = (currentColumn));((*c->currentTile) = (index));
            }while((int32_t)currentColumn<endx);
        }
        currentRow=(uint32_t)(*c->scanY)+1u;((*c->scanY) = (currentRow));index+=228u-cols;((*c->currentTile) = (index));
    }while((int32_t)currentRow<endy);
}

void MapRefreshFloodplain(MapSurfaceContext *c,int32_t xmin,int32_t ymin,int32_t xmax,int32_t ymax)
{
    int32_t width,height,x,y;uint32_t index,next,tile,step,flags;
    if(xmin<0)xmin=0;if(ymin<0)ymin=0;
    width=(int32_t)(c->map->width);if(xmax>=width)xmax=(int32_t)((uint32_t)width-1u);
    height=(int32_t)(c->map->height);if(ymax>=height)ymax=(int32_t)((uint32_t)height-1u);
    step=(uint32_t)width-(uint32_t)xmax+(uint32_t)xmin-1u;
    index=(uint32_t)(c->map->origin)+(uint32_t)ymin*228u+(uint32_t)xmin;
    for(y=ymin;y<=ymax;++y){
        if(xmin<=xmax){
            tile=index;next=index+(uint32_t)xmax-(uint32_t)xmin+1u;
            for(x=xmin;x<=xmax;++x,++tile){flags=(uint32_t)c->map->terrain[tile];if((flags&TerrainFlagFloodplain)&&!(flags&TerrainFlagBuilding))MapSetFloodplainImage(c,x,y,1);}
            index=next;
        }
        index+=(uint32_t)(*c->borderSize)+step;
    }
}

void MapSetMarshlandImage(MapSurfaceContext *c,int32_t xIn,int32_t yIn,int32_t mode)
{
    uint32_t dy=(c->geometry->diamondYMin),dx=(c->geometry->diamondXMin),x=(uint32_t)xIn,y=(uint32_t)yIn,cell,flags,Access,sprite;
    uint32_t left,top,columns=3,rows=3,width,height,endrow,endcol,col,row,bound,frame,image,variant,variation;
    if(!(uint8_t)MapGridIsInside(c->geometry,(int32_t)(dx+x),(int32_t)(dy+y)))return;
    cell=(c->map->origin)+y*228u+x;(*c->currentTile)=cell;flags=c->map->terrain[cell];
    c->map->terrain[cell]=mode==1?flags|TerrainFlagMarshland:flags&~(uint32_t)TerrainFlagMarshland;
    left=x-1u;top=y-1u;
    if((int32_t)left<0){columns=left+3u;left=0;}
    else{width=(c->map->width);if((int32_t)(left+3u)>(int32_t)width)columns=width-left;}
    if((int32_t)top<0){rows=top+3u;top=0;}
    else{height=(c->map->height);if((int32_t)(top+3u)>(int32_t)height)rows=height-top;}
    /* Native also pushes the unused top coordinate to the x-only water leaf. */
    bound=(uint8_t)MapSweepHasPassed(*c->sweepCountdown,*c->sweepStart,(int32_t)left);
    cell=(c->map->origin)+top*228u+left;endrow=top+rows;(*c->scanY)=top;(*c->currentTile)=cell;
    if((int32_t)top>=(int32_t)endrow)return;
    endcol=left+columns;
    do{
        col=left;(*c->scanX)=col;
        if((int32_t)col<(int32_t)endcol)do{
            flags=c->map->terrain[cell];
            if((flags&TerrainFlagMarshland)&&!(flags&TerrainFlagBuilding)){
                MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagMarshland);MapAdjacentFlagsInvert(c->adjacent);cell=(*c->currentTile);variation=c->random[cell];
                SurfaceMatch(c,c->waterContext,48,(int32_t)variation,0);
                frame=(c->selection->frame);image=(bound?c->groups[ImageGroupFloodplainBlood].firstImage:c->groups[ImageGroupFloodplain].firstImage);variant=(c->selection->orientationOffset);image+=frame+variant;cell=(*c->currentTile);
                c->imageIds[cell]=image;Access=c->propertyFlags[cell];sprite=c->edgeFlags[cell];
                c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);c->edgeFlags[cell]=(uint8_t)(sprite|64u);
                MapSetVegetationImage(c,cell);cell=(*c->currentTile);
            }
            col=(*c->scanX)+1u;++cell;(*c->scanX)=col;(*c->currentTile)=cell;
        }while((int32_t)col<(int32_t)endcol);
        row=(*c->scanY)+1u;(*c->scanY)=row;cell+=228u-columns;row=(*c->scanY);(*c->currentTile)=cell;
    }while((int32_t)row<(int32_t)endrow);
}

void MapRefreshMarshland(MapSurfaceContext *c,int32_t leftIn,int32_t topIn,int32_t rightIn,int32_t bottomIn)
{
    uint32_t left=(uint32_t)leftIn,top=(uint32_t)topIn,right=(uint32_t)rightIn,bottom=(uint32_t)bottomIn,width,height,cell,stride,row,col,flags;
    if(leftIn<0)left=0;if(topIn<0)top=0;
    width=(c->map->width);if((int32_t)right>=(int32_t)width)right=width-1u;
    height=(c->map->height);if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
    cell=(c->map->origin);stride=width-right+left-1u;cell+=top*228u+left;row=top;
    if((int32_t)row>(int32_t)bottom)return;
    do{
        if((int32_t)left<=(int32_t)right){
            col=left;
            do{flags=c->map->terrain[cell];if((flags&TerrainFlagMarshland)&&!(flags&TerrainFlagBuilding))MapSetMarshlandImage(c,(int32_t)col,(int32_t)row,1);++cell;++col;}while((int32_t)col<=(int32_t)right);
        }
        cell+=(*c->borderSize)+stride;++row;
    }while((int32_t)row<=(int32_t)bottom);
}
