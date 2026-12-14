#include "assets/ImageGroups.h"
#include "SurfaceRefreshInternal.h"
#include "map/TerrainFlags.h"

void MapSetWaterImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set)
{
    uint32_t oy=(c->geometry->diamondYMin),ox=(c->geometry->diamondXMin),tile,flags,saved,water,base,frame,sprite,variant,rot=0,level,other,mark;FloodTile *ptr;
    int32_t left,top,cols=3,rows=3,endy,endx,row,col,count,Code;
    uint8_t inactive[8];uint32_t i;
    static const int32_t around[8]={-228,-227,1,229,228,227,-1,-229};
    if(!(uint8_t)MapGridIsInside(c->geometry,(int32_t)((uint32_t)x+ox),(int32_t)((uint32_t)y+oy)))return;
    tile=(c->map->origin)+(uint32_t)y*228u+(uint32_t)x;
    flags=c->map->terrain[tile];flags=set==1?flags|4u:flags&0xfbfffffbu;
    left=(int32_t)((uint32_t)x-1u);top=(int32_t)((uint32_t)y-1u);
    (c->map->terrain[tile] = (flags));
    if(left<0){cols=(int32_t)((uint32_t)left+3u);left=0;}else{int32_t width=(int32_t)(c->map->width);if((int32_t)((uint32_t)left+3u)>width)cols=(int32_t)((uint32_t)width-(uint32_t)left);}
    if(top<0){rows=(int32_t)((uint32_t)top+3u);top=0;}else{int32_t height=(int32_t)(c->map->height);if((int32_t)((uint32_t)top+3u)>height)rows=(int32_t)((uint32_t)height-(uint32_t)top);}
    water=(uint8_t)MapSweepHasPassed(*c->sweepCountdown,*c->sweepStart,left);saved=(*c->currentTile);
    endy=(int32_t)((uint32_t)top+(uint32_t)rows);tile=(c->map->origin)+(uint32_t)top*228u+(uint32_t)left;
    for(row=top;row<endy;row=(int32_t)((uint32_t)row+1u)){
        endx=(int32_t)((uint32_t)left+(uint32_t)cols);
        for(col=left;col<endx;col=(int32_t)((uint32_t)col+1u),++tile){
            flags=c->map->terrain[tile];if(!(flags&TerrainFlagWater)||(flags&TerrainFlagBuilding))continue;
            ((*c->currentTile) = (tile));MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagWater);MapAdjacentFlagsInvert(c->adjacent);
            SurfaceMatch(c,c->waterContext,48,(int32_t)c->random[tile],0);
            flags=c->map->terrain[tile];
            if(flags&TerrainFlagFloodplain){
                variant=(c->selection->orientationOffset);if((int32_t)variant<8)goto fallback;
                if(water){base=c->groups[ImageGroupRiverbankBlood].firstImage;frame=(c->selection->frame);}else{frame=(c->selection->frame);base=c->groups[ImageGroupRiverbank].firstImage;}
                sprite=base+frame+variant;goto signcheck;
            }
            ((*c->currentTile) = (tile));MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagFloodplain);count=MapAdjacentFlagsCount(c->adjacent);
            if(!count){variant=(c->selection->orientationOffset);goto fallback;}
            other=(*c->currentTile);
            for(i=0;i<8;++i){ptr=c->floodTiles[(other+(uint32_t)around[i])];inactive[i]=(uint8_t)(ptr!=0&&ptr->isFloodplain==0);}
            level=(uint32_t)(count<2?count:2)*2u;variant=(c->selection->orientationOffset);Code=-1;
            switch(variant){
            case 8:case 12:case 16:case 20:
                rot=(*c->orientation);i=variant==8?rot-4u:variant==12?rot-2u:variant==16?rot:rot+2u;
                if(inactive[i&7u])Code=variant==8?4:variant==12?6:variant==16?0:2;
                level=0;if(Code<0)goto defaultRoad;break;
            case 24:case 28:case 32:case 36:
                rot=(*c->orientation);
                i=(variant==24||variant==28)?rot-2u:rot+2u;
                if(inactive[i&7u])Code=(variant==24||variant==28)?6:2;
                else {i=(variant==24||variant==36)?rot-4u:rot;if(!inactive[i&7u])goto defaultRoad;Code=(variant==24||variant==36)?4:0;}
                if(level==2){other=(c->adjacent[6]);other|=(c->adjacent[4]);other|=(c->adjacent[2]);other|=(c->adjacent[0]);if(other)level=4;}break;
            default:goto defaultRoad;
            }
            base=c->groups[ImageGroupFloodplainEdge].firstImage;sprite=base+3u*(((uint32_t)Code-4u)&7u)+60u+level;
            if(c->adjacent[(rot+(uint32_t)Code+1u)&7u])++sprite;else if(c->adjacent[(rot+(uint32_t)Code+2u)&7u])++sprite;
            if(water){other=sprite-base;if((int32_t)other>=60&&(int32_t)other<=83)sprite+=c->groups[ImageGroupFloodplainEdgeBlood].firstImage-base-60u;}
            if((int32_t)sprite>=0)goto publish;
defaultRoad:
            frame=(c->selection->frame);base=(water?c->groups[ImageGroupRiverbankBlood].firstImage:c->groups[ImageGroupRiverbank].firstImage);sprite=base+frame+variant;
            ((*c->currentTile) = (tile));MapAdjacentTerrainIncludeExclude(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagCanal,TerrainFlagWater);
            ((c->adjacent[7]) = (0));((c->adjacent[5]) = (0));((c->adjacent[3]) = (0));((c->adjacent[1]) = (0));
            count=MapAdjacentFlagsCount(c->adjacent);variant=(c->selection->orientationOffset);if(!count)goto signcheck;Code=-1;
            switch(variant){
            case 8:case 12:case 16:case 20:
                rot=(*c->orientation);i=variant==8?rot-4u:variant==12?rot-2u:variant==16?rot:rot+2u;
                if(!c->adjacent[(i)&7u])goto signcheck;Code=variant==8?3:variant==12?0:variant==16?1:2;break;
            default:
                rot=(*c->orientation);other=c->adjacent[(rot-2u)&7u];
                if(other&&c->adjacent[(rot-4u)&7u])Code=7;
                else if(other&&c->adjacent[(rot)&7u])Code=4;
                else if(c->adjacent[(rot+2u)&7u]){if(c->adjacent[(rot)&7u])Code=5;else if(c->adjacent[(rot-4u)&7u])Code=6;}
                if(variant==24){if(c->adjacent[(rot-4u)&7u])Code=11;else if(other)Code=8;}
                else if(variant==28){if(other)Code=13;else if(c->adjacent[(rot)&7u])Code=10;}
                else if(variant==32){if(c->adjacent[(rot+2u)&7u])Code=12;else if(c->adjacent[(rot)&7u])Code=15;}
                else if(variant==36){if(c->adjacent[(rot+2u)&7u])Code=9;else if(c->adjacent[(rot-4u)&7u])Code=14;}
                if(Code<0)goto signcheck;break;
            }
            sprite=(water?c->groups[ImageGroupRiverbankCanalBlood].firstImage:c->groups[ImageGroupRiverbankCanal].firstImage)+(uint32_t)Code;
signcheck:
            if((int32_t)sprite>=0)goto publish;
fallback:
            if(c->map->terrain[tile]&TerrainFlagDeepWater){
                MapImageContextReset(c->floodplainEdges,26);((*c->currentTile) = (tile));MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagDeepWater);MapAdjacentFlagsInvert(c->adjacent);
                other=(*c->currentTile);SurfaceMatch(c,c->floodplainEdges,26,(int32_t)c->random[other],1);
                if(water){frame=(c->selection->frame);base=c->groups[ImageGroupDeepWaterBlood].firstImage;variant=(c->selection->orientationOffset);sprite=base+frame*15u+variant;}
                else if((uint8_t)MapSweepMatchesTile(*c->sweepCountdown,*c->sweepStart,left)){other=(*c->currentTile);frame=c->random[other]&3u;rot=(*c->orientation);base=c->groups[ImageGroupDeepWaterSweep].firstImage;sprite=base+frame+(uint32_t)((int32_t)rot/2)*4u;}
                else{frame=(c->selection->frame);base=c->groups[ImageGroupDeepWater].firstImage;variant=(c->selection->orientationOffset);sprite=base+frame*15u+variant;}
            }else{
                base=(variant?(water?c->groups[ImageGroupWaterBlood].firstImage:c->groups[ImageGroupWater].firstImage):(water?c->groups[ImageGroupRiverbankBlood].firstImage:c->groups[ImageGroupRiverbank].firstImage));frame=(c->selection->frame);sprite=base+frame+variant;
            }
publish:
            other=c->propertyFlags[tile];mark=c->edgeFlags[tile];
            (c->edgeFlags[tile] = (uint8_t)(mark|0x40u));(c->imageIds[tile] = (sprite));(c->propertyFlags[tile] = (uint8_t)(other&0xf0u));
        }
        tile+=228u-(uint32_t)cols;
    }
    ((*c->currentTile) = (saved));
}

void MapRefreshWater(MapSurfaceContext *c,int32_t xmin,int32_t ymin,int32_t xmax,int32_t ymax,uint32_t flags)
{
 uint32_t width,height,rowstep,tile,scan,terrain;int32_t row,x;
 if((uint8_t)flags)MapUpdateDeepwater(c,(int32_t)((uint32_t)xmin-5u),(int32_t)((uint32_t)ymin-5u),(int32_t)((uint32_t)xmax+5u),(int32_t)((uint32_t)ymax+5u));
 if(xmin<0)xmin=0;if(ymin<0)ymin=0;
 width=(c->map->width);if(xmax>=(int32_t)width)xmax=(int32_t)(width-1u);
 height=(c->map->height);if(ymax>=(int32_t)height)ymax=(int32_t)(height-1u);
 rowstep=width-(uint32_t)xmax+(uint32_t)xmin-1u;
 tile=(c->map->origin)+(uint32_t)ymin*228u+(uint32_t)xmin;
 row=ymin;
 if(row<=ymax){do{
  if(xmin<=xmax){
   scan=tile;tile+=(uint32_t)xmax-(uint32_t)xmin+1u;x=xmin;
   do{
    terrain=c->map->terrain[scan];
    if((terrain&TerrainFlagWater)&&!(terrain&TerrainFlagBuilding))MapSetWaterImage(c,x,row,1);
    x=(int32_t)((uint32_t)x+1u);++scan;
   }while(x<=xmax);
  }
  tile+=(*c->borderSize)+rowstep;row=(int32_t)((uint32_t)row+1u);
 }while(row<=ymax);}
}
