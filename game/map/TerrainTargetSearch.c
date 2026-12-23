#include "map/TerrainFlags.h"
#include "map/TerrainTargetSearch.h"
#include "map/TileAdjacency.h"
#include "walker/WalkerTypeIds.h"
/* 0x00486810 */
uint32_t MapFindTerrainTargetRegion(const TerrainTargetSearch *c,int32_t x,int32_t y,uint32_t reserved,uint32_t mask,int32_t minX,int32_t minY,int32_t maxX,int32_t maxY)
{
    (void)reserved; /* Native does not read argument three. */
    uint8_t *available=mask==TerrainFlagMarshland?c->reedsFound:c->treesFound;
    uint8_t rejected=mask==TerrainFlagMarshland?ReedGathererWalker:Lumberjack;
    if(!*available) return 0;
    int32_t count=0,selection=0;
    for(int32_t row=minY;row<maxY;++row) {
        int32_t col=minX;
        uint32_t tile;
        if(c->rowLeft[row]>col) {
            col=c->rowLeft[row]; tile=c->rowStart[row];
        } else tile=(uint32_t)*c->origin+(uint32_t)row*228u+(uint32_t)col;
        int32_t right=c->rowRight[row];
        if(maxX<=right) right=maxX;
        for(;col<right;++col,++tile) {
            uint32_t flags=c->terrain[tile];
            if(flags&TerrainFlagOutsideMap) continue;
            if(mask&flags) {
                if(mask==TerrainFlagMarshland && MapTerrainCountNeighboursWith(c->terrain,mask,(int32_t)tile)!=8) continue;
                if(c->walkers[c->walkerIds[tile]].type==rejected) continue;
                if(c->nativeTileBytes[tile]==0xffu) c->candidates[count++]=(int32_t)tile;
            }
            if(count==3999) {
                selection=MapRouteFindLandFallback(c->routing,x,y,c->candidates,count);
                if(selection) goto selected;
                count=0;
            }
        }
    }
    if(count) {
        selection=MapRouteFindLandFallback(c->routing,x,y,c->candidates,count);
        if(selection) goto selected;
    }
    *available=0;
    return 0;
selected:;
    /* Native selection is one-based; IDIV preserves negative remainder. */
    int32_t delta=(int32_t)((uint32_t)c->candidates[selection-1]-(uint32_t)*c->origin);
    *c->resultX=delta%228;
    *c->resultY=delta/228;
    return 1;
}
/* 0x004867E0 */
uint32_t MapFindTerrainTarget(const TerrainTargetSearch *c,int32_t x,int32_t y,uint32_t reserved,uint32_t mask)
{
    int32_t height=*c->mapHeight,width=*c->mapWidth;
    return MapFindTerrainTargetRegion(c,x,y,reserved,mask,0,0,width,height);
}
