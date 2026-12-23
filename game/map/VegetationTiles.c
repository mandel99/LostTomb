#include "assets/ImageGroups.h"
#include "map/SurfaceTiles.h"
#include "map/TerrainFlags.h"
#include "map/SurfaceQueries.h"
#include "runtime/MapRing.h"
#include "core/X87Numeric.h"

static const double meadowFirstScale=0.010101010101010102;
static const double meadowSecondScale=3.0;
static const double fertilityDivisor=96.0,fertilityScale=12.0;
static uint32_t GroupImage(const MapSurfaceContext *c,uint32_t group)
{return c->groups[group].firstImage;}

/* Native00481490. Ring0 does not update the shared scan tile. */
uint8_t MapRingIsWooded(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t ring)
{
    if(ring<=0)return 1;
    const int32_t level=ring>=11?11:ring;
    const int32_t count=level*8,start=(level-1)*level*4;
    *c->currentTile=(uint32_t)c->map->origin+(uint32_t)y*228u+(uint32_t)x;
    for(int32_t i=0;i<count;++i){
        if(!MapRingPointIsOutside(c->rings,c->map->width,c->map->height,
            x,y,1,level,i)){
            const uint32_t tile=*c->currentTile+(uint32_t)c->distanceOffsets[start+i];
            if(!(c->map->terrain[tile]&TerrainMaskTreeRock))return 0;
        }
    }
    return 1;
}

/* Native00486600. */
void MapSetVegetationImage(MapSurfaceContext *c,uint32_t tile)
{
    const uint32_t flags=c->map->terrain[tile];
    uint32_t group,variant,band;
    if((flags&TerrainFlagTree) && !(flags&TerrainFlagOutsideMap)){
        uint32_t fertility=c->fertility[tile];
        if(fertility>100u)fertility=100u;
        band=fertility/34u;
        if(c->variationTag[tile]!=255u){
            c->imageIds[tile]=GroupImage(c,ImageGroupTreeVariation)+(c->random[tile]&7u)+band*8u;
            return;
        }
        const int32_t relative=(int32_t)(tile-(uint32_t)c->map->origin);
        const int32_t x=relative%228,y=relative/228;
        int32_t ring;
        for(ring=3;;--ring)if(MapRingIsWooded(c,x,y,ring) || !ring)break;
        if(ring<2)band<<=4;else{band=48;ring-=2;}
        c->imageIds[tile]=GroupImage(c,ImageGroupTrees)+(c->random[tile]&7u)+(uint32_t)ring*8u+band;
        return;
    }
    if(!(flags&TerrainFlagMarshland) || (flags&TerrainFlagOutsideMap) ||
        MapTerrainCountNeighboursWith(c->map->terrain,TerrainFlagMarshland,(int32_t)tile)!=8u)return;
    const int32_t relative=(int32_t)(tile-(uint32_t)c->map->origin);
    const uint8_t bound=MapSweepHasPassed(*c->sweepCountdown,*c->sweepStart,relative%228);
    if(c->variationTag[tile]==255u)group=bound?ImageGroupMarshVegetationBlood:ImageGroupMarshVegetation;
    else group=bound?ImageGroupFloodplainBlood:ImageGroupFloodplain;
    variant=c->random[tile]&7u;
    c->imageIds[tile]=GroupImage(c,group)+variant;
}

/* Shared clipping arithmetic of00479770/00479B70, without changing their
 * different observable writes to scanX/scanY/currentTile. */
static void ClipNeighborhood(const MapSurfaceContext *c,int32_t x,int32_t y,
    int32_t *left,int32_t *top,int32_t *cols,int32_t *rows)
{
    *left=(int32_t)((uint32_t)x-1u);*top=(int32_t)((uint32_t)y-1u);*cols=3;*rows=3;
    if(*left<0){*cols=(int32_t)((uint32_t)*left+3u);*left=0;}
    else if((int32_t)((uint32_t)*left+3u)>c->map->width)*cols=c->map->width-*left;
    if(*top<0){*rows=(int32_t)((uint32_t)*top+3u);*top=0;}
    else if((int32_t)((uint32_t)*top+3u)>c->map->height)*rows=c->map->height-*top;
}

void MapSetTreeImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set)
{
    if(!MapGridIsInside(c->geometry,
        (int32_t)((uint32_t)c->geometry->diamondXMin+(uint32_t)x),
        (int32_t)((uint32_t)c->geometry->diamondYMin+(uint32_t)y)))return;
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)y*228u+(uint32_t)x;
    c->map->terrain[tile]=set==1?c->map->terrain[tile]|TerrainFlagTree:c->map->terrain[tile]&~(uint32_t)TerrainFlagTree;
    int32_t left,top,cols,rows;
    ClipNeighborhood(c,x,y,&left,&top,&cols,&rows);
    const int32_t endrow=top+rows,endcol=left+cols;
    *c->scanY=top;
    tile=(uint32_t)c->map->origin+(uint32_t)top*228u+(uint32_t)left;*c->currentTile=tile;
    if(top>=endrow)return;
    do{
        *c->scanX=left;
        if(left<endcol)do{
            const uint32_t flags=c->map->terrain[tile];
            if((flags&TerrainFlagTree) && !(flags&TerrainMaskElevated)){
                MapSetVegetationImage(c,tile);tile=*c->currentTile;
                c->propertyFlags[tile]&=0xf0u;c->edgeFlags[tile]|=0x40u;c->canalWater[tile]=0;
            }
            ++*c->scanX;++tile;*c->currentTile=tile;
        }while(*c->scanX<endcol);
        ++*c->scanY;tile+=228u-(uint32_t)cols;*c->currentTile=tile;
    }while(*c->scanY<endrow);
}

void MapSetMeadowImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t set)
{
    if(!MapGridIsInside(c->geometry,
        (int32_t)((uint32_t)c->geometry->diamondXMin+(uint32_t)x),
        (int32_t)((uint32_t)c->geometry->diamondYMin+(uint32_t)y)))return;
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)y*228u+(uint32_t)x;
    c->map->terrain[tile]=set==1?c->map->terrain[tile]|TerrainFlagMeadow:c->map->terrain[tile]&~(uint32_t)TerrainFlagMeadow;
    int32_t left,top,cols,rows;ClipNeighborhood(c,x,y,&left,&top,&cols,&rows);
    const int32_t endrow=top+rows,endcol=left+cols;*c->scanY=top;
    tile=(uint32_t)c->map->origin+(uint32_t)top*228u+(uint32_t)left;*c->currentTile=tile;
    if(top>=endrow)return;
    *c->scanY=endrow;
    for(int32_t row=top;row<endrow;++row){
        *c->scanX=left;
        if(left<endcol){
            *c->scanX=endcol;
            for(int32_t col=left;col<endcol;++col,++tile){
                const uint32_t flags=c->map->terrain[tile];
                if(!(flags&TerrainFlagMeadow) || (flags&(TerrainFlagCanal|TerrainFlagElevation|TerrainFlagAccessRamp)) || (flags&TerrainFlagRoad) ||
                    ((flags&TerrainFlagBuilding) && !(flags&TerrainFlagMonumentSite)) || (flags&TerrainFlagGarden) || (flags&TerrainFlagRubble))continue;
                uint32_t first=(uint32_t)X87I32MultiplyPair((int32_t)c->meadowValue[tile]-1,
                    &meadowFirstScale,&meadowSecondScale);
                uint32_t fertility=c->fertility[tile];if(fertility>100u)fertility=100u;
                uint32_t second=(uint32_t)X87I32DivideMultiply((int32_t)fertility-1,
                    &fertilityDivisor,&fertilityScale);
                uint32_t group=ImageGroupMeadow;
                if(!first && !second){group=ImageGroupMeadowBare;second=c->random[tile]&7u;}
                else if(first==2u && !second){group=ImageGroupMeadowEdge;first=0;second=c->random[tile]&7u;}
                else if(first==2u && second==11u){group=ImageGroupMeadowCorner;first=0;second=c->random[tile]&7u;}
                c->imageIds[tile]=GroupImage(c,group)+first*12u+second;
                c->propertyFlags[tile]&=0xf0u;c->edgeFlags[tile]|=0x40u;c->canalWater[tile]=0;
            }
        }
        tile+=228u-(uint32_t)cols;
    }
    *c->currentTile=tile;
}

void MapRefreshTrees(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
    if(x0<0)x0=0;if(y0<0)y0=0;
    if(x1>=c->map->width)x1=c->map->width-1;if(y1>=c->map->height)y1=c->map->height-1;
    const uint32_t step=(uint32_t)c->map->width-(uint32_t)x1+(uint32_t)x0-1u;
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)y0*228u+(uint32_t)x0;
    for(int32_t y=y0;y<=y1;++y){
        for(int32_t x=x0;x<=x1;++x,++tile){
            const uint32_t flags=c->map->terrain[tile];
            if((flags&TerrainFlagTree) && !(flags&TerrainMaskElevated))MapSetTreeImage(c,x,y,1);
        }
        tile+=(uint32_t)*c->borderSize+step;
    }
}

void MapRefreshMeadow(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
    if(x0<0)x0=0;if(y0<0)y0=0;
    if(x1>=c->map->width)x1=c->map->width-1;if(y1>=c->map->height)y1=c->map->height-1;
    const uint32_t step=(uint32_t)c->map->width-(uint32_t)x1+(uint32_t)x0-1u;
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)y0*228u+(uint32_t)x0;
    for(int32_t y=y0;y<=y1;++y){
        for(int32_t x=x0;x<=x1;++x,++tile){
            const uint32_t flags=c->map->terrain[tile];
            if((flags&TerrainFlagMeadow) && !(flags&(TerrainFlagCanal|TerrainFlagElevation|TerrainFlagAccessRamp|TerrainFlagRubble)) && !(flags&TerrainFlagRoad) &&
                (!(flags&TerrainFlagBuilding) || (flags&TerrainFlagMonumentSite)) && !(flags&TerrainFlagGarden))
                MapSetMeadowImage(c,x,y,1);
        }
        tile+=(uint32_t)*c->borderSize+step;
    }
}
