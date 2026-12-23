#include "assets/ImageGroups.h"
#include "map/SurfaceTiles.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "map/SurfaceQueries.h"
#include "core/X87Numeric.h"

_Static_assert(sizeof(void *)!=4 || offsetof(FloodTile,isFloodplain)==24,
    "native flood object flag is BYTE+18");

static const int32_t neighbors[8]={-228,-227,1,229,228,227,-1,-229};
static uint32_t GroupFirstImage(const MapSurfaceContext *c,uint32_t group)
{return c->groups[group].firstImage;}

/* Complete typed reuse of Unit01117, native0047C140. */
void MapPlaceRegionImages(MapSurfaceContext *c,
    int32_t building,int32_t x,int32_t y,int32_t width,int32_t height,
    uint32_t image,uint32_t flags)
{
    uint32_t frame=0;
    if(x<0 || y<0 ||
        (int32_t)((uint32_t)x+(uint32_t)width-1u)>=c->map->width ||
        (int32_t)((uint32_t)y+(uint32_t)height-1u)>=c->map->height){
        *c->placementFailed=1;return;
    }
    const uint32_t base=(uint32_t)c->map->origin+(uint32_t)y*228u+(uint32_t)x;
    *c->currentTile=base;
    for(int32_t row=0;row<height;++row)for(int32_t col=0;col<width;++col){
        const uint32_t tile=base+c->footprints[row][col].gridOffset;
        c->propertyFlags[tile]&=0xe0u;
        c->edgeFlags[tile]|=0x40u;
        c->map->terrain[tile]=(c->map->terrain[tile]&TerrainMaskKeptOnClear)|flags;
        c->buildingIds[tile]=(int16_t)(uint16_t)building;
        c->imageIds[tile]=image+frame++;
    }
}

/* Complete typed reuse of Unit01122, native0047C880. */
int32_t MapEmptyRectangleFits(MapSurfaceContext *c,
    int32_t x,int32_t y,int32_t width,int32_t height,int32_t mask,
    int32_t requiredImage,uint8_t allowFloodplain)
{
    uint32_t seenFlood=0,seenDry=0;
    if(x<3 || y<3 ||
        (int32_t)((uint32_t)x+(uint32_t)width-1u)>=(int32_t)((uint32_t)c->map->width-3u) ||
        (int32_t)((uint32_t)y+(uint32_t)height-1u)>=(int32_t)((uint32_t)c->map->height-3u))return 0;
    *c->currentTile=(uint32_t)c->map->origin+(uint32_t)y*228u+(uint32_t)x;
    for(int32_t row=0;row<height;++row)for(int32_t col=0;col<width;++col){
        const uint32_t tile=*c->currentTile+c->footprints[row][col].gridOffset;
        if(MapGridSizeReachesOutside(c->geometry,(int32_t)tile%228,(int32_t)tile/228,3))return 0;
        uint32_t flags=c->map->terrain[tile]&((uint32_t)mask|TerrainFlagFloodplain|TerrainFlagMonumentSite);
        if(c->floodTiles[tile] && !c->floodTiles[tile]->isFloodplain)return 0;
        if(flags&TerrainFlagFloodplain){if(seenDry)return 0;seenFlood=1;}
        else{if(seenFlood)return 0;seenDry=1;}
        flags&=allowFloodplain ? (TerrainMaskNotClear|TerrainFlagMonumentSite) :
            (TerrainMaskNotClearOrFloodplain|TerrainFlagMonumentSite);
        if(flags || c->blockedGrid[tile])return 0;
        if(requiredImage && c->imageIds[tile]!=(uint32_t)requiredImage-1u)return 0;
    }
    return 1;
}

static int NeighborsBlocked(const MapSurfaceContext *c,int32_t tile)
{
    for(int32_t i=0;i<8;++i)
        if(c->map->terrain[tile+neighbors[i]]&TerrainMaskNotClearOrFloodplain)return 1;
    return 0;
}

static int RetainBuilding(MapSurfaceContext *c,int32_t tile)
{
    const int32_t id=c->buildingIds[tile];
    const BuildingRecord *b=&c->buildings[id];
    const int32_t type=(int16_t)b->buildingType;
    if(type==Pyramid){
        const int32_t stage=PyramidEffectiveTileStage(c->buildings,
            c->buildingIds,(uint32_t)tile,*c->pyramidStyle,c->pyramidRegular,c->pyramidStyleFive);
        return stage>=11 || (stage>=3 && PyramidSetConstructionTileImage(c,id,(uint32_t)tile,stage,0));
    }
    if(type==SunTemple || type==Caesareum || type==SmallRoyalTomb || type==MediumRoyalTomb ||
        type==LargeRoyalTomb || type==GrandRoyalTomb || type==Lighthouse){
        if(b->monumentStage)return 1;
        return c->buildings[id-b->subtype].monumentStage!=0;
    }
    if(type==AbuSimbel)return c->buildings[id-b->subtype].abuSimbelStage>0;
    if(type==AlexandriaLibrary){
        const int32_t first=id-b->subtype;int32_t minimum=21;
        for(int32_t i=0;i<25;++i){
            const int32_t stage=c->buildings[first+i].monumentStage;
            if(stage<minimum)minimum=stage;
        }
        return minimum>0;
    }
    int32_t previous=(int32_t)((uint32_t)tile-20u),found=0;
    while(previous>c->map->origin){
        found=c->buildingIds[previous];
        if(found || !(c->map->terrain[previous]&TerrainFlagMonumentSite))break;
        previous-=20;
    }
    if(found && c->buildings[found].buildingType==Pyramid)
        PyramidQueueSurfaceRefresh(c,found);
    return 0;
}

static void RedrawFloodplain(MapSurfaceContext *c,int32_t tile)
{
    uint32_t group,variant;const uint32_t saved=*c->currentTile;
    *c->currentTile=(uint32_t)tile;
    MapAdjacentTerrainAny(c->adjacent,c->map->terrain,tile,TerrainFlagFloodplain);
    *c->currentTile=saved;
    if(MapAdjacentFlagsCount(c->adjacent)){
        const MapImageContext image={c->adjacent,*c->orientation,c->selection};
        (void)MapImageContextMatch(&image,c->floodplainEdges,26,-1,0);
        group=ImageGroupFloodplainEdge;variant=c->selection->orientationOffset+0x30u;
    }else{
        const uint32_t fertility=c->fertility[tile];
        variant=(uint32_t)X87FloodplainFertility(fertility);
        if(fertility>100u){
            variant=(variant&8u) ? ((variant-(uint32_t)(*c->orientation/2))&3u)+(variant&8u)
                : (variant-(uint32_t)*c->orientation)&7u;
            variant|=0x80u;
        }
        const uint32_t random=c->random[tile];
        if((int32_t)variant<11){group=ImageGroupFloodplainLow;variant+=(random%3u)*12u;}
        else if((int32_t)variant>=0x80){group=ImageGroupFloodplainFull;variant&=0x7fu;}
        else if(!(c->map->terrain[tile]&TerrainFlagMonumentSite) && NeighborsBlocked(c,tile)){
            group=ImageGroupFloodplainBlocked;variant=random%12u;
        }else{
            group=ImageGroupFloodplainPlain;variant=random%12u;
            for(int32_t i=0;i<8;++i){
                const int32_t at=tile+neighbors[i];
                uint32_t fertilityN=c->fertility[at];
                if(fertilityN>100u)fertilityN=100u;
                if(X87IntegerRatio((int32_t)fertilityN,8)!=11){group=ImageGroupFloodplainShore;break;}
                const uint32_t flags=c->map->terrain[at];
                if((flags&(TerrainFlagTree|TerrainFlagMeadow|TerrainFlagFloodplain)) || (!(flags&TerrainFlagMonumentSite) && NeighborsBlocked(c,at))){group=ImageGroupFloodplainShore;break;}
            }
        }
    }
    if(c->map->terrain[tile]&TerrainFlagRoad)
        variant=(uint32_t)MapRoadCanalCrossingImage((uint32_t)tile,(int32_t)variant);
    c->imageIds[tile]=GroupFirstImage(c,group)+variant;
}

/* Complete typed reuse of MenuDragTerrainGraph, native004767D0. */
void MapRefreshEmptyRegion(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1,
    uint8_t preserveClear,uint8_t exactRectangle)
{
    if(!exactRectangle){x0=(int32_t)((uint32_t)x0-1u);y0=(int32_t)((uint32_t)y0-1u);
        x1=(int32_t)((uint32_t)x1+1u);y1=(int32_t)((uint32_t)y1+1u);}
    if(x0<0)x0=0;if(y0<0)y0=0;
    const int32_t width=c->map->width,height=c->map->height;
    if(x1>=width)x1=(int32_t)((uint32_t)width-1u);
    if(y1>=height)y1=(int32_t)((uint32_t)height-1u);
    const uint32_t step=(uint32_t)width-(uint32_t)x1-1u+(uint32_t)x0;
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)y0*228u+(uint32_t)x0;
    for(int32_t y=y0;y<=y1;++y){
        for(int32_t x=x0;x<=x1;++x,++tile){
            uint32_t flags=c->map->terrain[tile];
            if(flags&TerrainFlagMonumentSite){flags&=~(uint32_t)(TerrainFlagBuilding|TerrainFlagMonumentSite);if(RetainBuilding(c,(int32_t)tile))continue;}
            if(c->floodTiles[tile] && !c->floodTiles[tile]->isFloodplain){if(flags&TerrainFlagBuilding)continue;}
            else if(flags&TerrainMaskNotClearOrFloodplain)continue;
            if(flags&TerrainFlagGroundwater){if(!(flags&(TerrainMaskAnyRock|TerrainFlagTree|TerrainFlagMeadow|TerrainFlagFloodplain|TerrainFlagDune)))RedrawFloodplain(c,(int32_t)tile);}
            else if(!preserveClear){
                const uint8_t properties=c->propertyFlags[tile],edge=c->edgeFlags[tile];
                c->imageIds[tile]=0;c->propertyFlags[tile]=(uint8_t)(properties&0xf0u);
                c->edgeFlags[tile]=(uint8_t)(edge|0x40u);
            }
        }
        tile+=(uint32_t)*c->borderSize+step;
    }
    if(!preserveClear)for(int32_t phase=0;phase<2;++phase){
        tile=(uint32_t)c->map->origin+(uint32_t)y0*228u+(uint32_t)x0;
        for(int32_t y=y0;y<=y1;++y){
            for(int32_t x=x0;x<=x1;++x,++tile){
                uint32_t flags=c->map->terrain[tile],objectFlags=0,image;
                int32_t building=0,size=1;
                if(flags&TerrainFlagMonumentSite){flags&=~(uint32_t)(TerrainFlagBuilding|TerrainFlagMonumentSite);building=c->buildingIds[tile];objectFlags=0x10000008u;}
                if((flags&TerrainMaskNotClear) || c->imageIds[tile])continue;
                if(!phase){
                    const uint32_t random=c->random[tile];if(random&0xf0u)continue;
                    image=GroupFirstImage(c,(c->propertyFlags[tile]&0x20u)?ImageGroupEmptyGroundFlagged:ImageGroupEmptyGround)+(random&7u);
                }else{
                    const uint32_t group=(c->propertyFlags[tile]&0x20u)?ImageGroupEmptyGroundFlagged:ImageGroupEmptyGround;
                    if(MapEmptyRectangleFits(c,x,y,4,4,0xffff,1,1)){size=4;image=0x2a;}
                    else if(MapEmptyRectangleFits(c,x,y,3,3,0xffff,1,1)){size=3;image=0x18u+(c->random[tile]&1u)*9u;}
                    else if(MapEmptyRectangleFits(c,x,y,2,2,0xffff,1,1)){size=2;image=8u+(c->random[tile]&3u)*4u;}
                    else image=c->random[tile]&7u;
                    image+=GroupFirstImage(c,group);
                }
                MapPlaceRegionImages(c,building,x,y,size,size,image,objectFlags);
            }
            tile+=(uint32_t)*c->borderSize+step;
        }
    }
    PyramidPublishSurfaceQueue(c);
}
