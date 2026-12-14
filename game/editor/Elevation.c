#include "map/TerrainFlags.h"
#include "editor/TerrainRefresh.h"
#include "runtime/PlatformMeasureSpeed.h"

/* Native004793E0/00479460; preserve the shared current-tile cursor on all exits. */
static uint32_t SelectTile(EditorTerrainContext *c,int32_t x,int32_t y)
{
    uint32_t tile=(uint32_t)c->surface->map->origin+(uint32_t)y*228u+(uint32_t)x;
    *c->surface->currentTile=tile;
    return tile;
}

void EditorElevationRaiseTile(EditorTerrainContext *c,int32_t x,int32_t y)
{
    uint32_t tile=SelectTile(c,x,y),value=c->elevation[tile],flags,v;
    if(value>=5u)return;
    if(value!=*c->selectedElevation)return;
    flags=c->surface->map->terrain[tile];if(flags&TerrainMaskElevated)return;
    v=c->surface->propertyFlags[tile];
    c->surface->propertyFlags[tile]=(uint8_t)(v&0xf0u);
    c->surface->map->terrain[tile]=flags&~(uint32_t)(TerrainFlagWater|TerrainFlagBuilding|TerrainFlagGarden|TerrainFlagRoad|TerrainFlagDeepWater);
    c->elevation[tile]=(uint8_t)(value+1u);
}

void EditorElevationLowerTile(EditorTerrainContext *c,int32_t x,int32_t y)
{
    uint32_t tile=SelectTile(c,x,y),flags=c->surface->map->terrain[tile],v,w,value;
    if(flags&TerrainFlagAccessRamp){
        v=c->surface->propertyFlags[tile];
        c->surface->map->terrain[tile]=(flags&~(uint32_t)TerrainFlagAccessRamp)|TerrainFlagElevation;
        w=c->surface->edgeFlags[tile];
        c->surface->propertyFlags[tile]=(uint8_t)(v&0xf0u);
        c->surface->edgeFlags[tile]=(uint8_t)(w|0x40u);
    }
    value=c->elevation[tile];
    if(!value){
        flags=c->surface->map->terrain[tile];
        c->surface->map->terrain[tile]=flags&~(uint32_t)TerrainFlagElevation;
        return;
    }
    if(value==*c->selectedElevation){
        flags=c->surface->map->terrain[tile];
        c->surface->map->terrain[tile]=flags&~TerrainMaskElevated;
        c->elevation[tile]=(uint8_t)(value-1u);
    }
}

/* Native00479670. AB623C is unsigned BYTE; four real outside-map queries
 * may reload the live cursor. End-x is exclusive, matching SUB/count native. */
void EditorElevationSmoothPass(EditorTerrainContext *c)
{
    uint32_t row=0,tile,remaining,limit;
    int32_t height=c->surface->map->height,first,last,result;
    uint8_t level;
    if(height<=0)return;
    do{
        first=c->surface->rowXStart[row];last=c->surface->rowXEnd[row];
        tile=(uint32_t)c->surface->rowStartOffset[row];
        *c->surface->currentTile=tile;
        if(first<last){
            remaining=(uint32_t)last-(uint32_t)first;
            do{
                level=c->elevation[tile];
                if(level){
                    limit=(uint32_t)level-1u;
                    if(c->elevation[tile-228u]<limit){
                        result=CityViewGridOffsetIsOutsideMap(c->view,(int32_t)(tile-228u));
                        tile=*c->surface->currentTile;if(!result)goto decrease;
                    }
                    if(c->elevation[tile+1u]<limit){
                        result=CityViewGridOffsetIsOutsideMap(c->view,(int32_t)(tile+1u));
                        tile=*c->surface->currentTile;if(!result)goto decrease;
                    }
                    if(c->elevation[tile+228u]<limit){
                        result=CityViewGridOffsetIsOutsideMap(c->view,(int32_t)(tile+228u));
                        tile=*c->surface->currentTile;if(!result)goto decrease;
                    }
                    if(c->elevation[tile-1u]<limit){
                        result=CityViewGridOffsetIsOutsideMap(c->view,(int32_t)(tile-1u));
                        tile=*c->surface->currentTile;if(!result)goto decrease;
                    }
                }
                goto advance;
            decrease:
                c->elevation[tile]=(uint8_t)(c->elevation[tile]-1u);
            advance:
                ++tile;--remaining;*c->surface->currentTile=tile;
            }while(remaining);
        }
        height=c->surface->map->height;++row;
    }while((int32_t)row<height);
}

/* Native004795E0. Four ordered passes precede the actual surface refreshes. */
void EditorElevationSmoothAll(EditorTerrainContext *c)
{
    int32_t lastX,lastY;
    EditorElevationSmoothPass(c);
    EditorElevationSmoothPass(c);
    EditorElevationSmoothPass(c);
    EditorElevationSmoothPass(c);
    lastY=(int32_t)((uint32_t)c->surface->map->height-1u);
    lastX=(int32_t)((uint32_t)c->surface->map->width-1u);
    /* The real0051F780 is RET; these outgoing arguments are unused. */
    (void)lastY;(void)lastX;ActorWalkingNoOperation();
    MapRefreshRocks(c->surface);
    lastY=(int32_t)((uint32_t)c->surface->map->height-1u);
    lastX=(int32_t)((uint32_t)c->surface->map->width-1u);
    MapRefreshEmptyRegion(c->surface,0,0,lastX,lastY,0,0);
    lastY=(int32_t)((uint32_t)c->surface->map->height-1u);
    lastX=(int32_t)((uint32_t)c->surface->map->width-1u);
    MapRefreshMeadow(c->surface,0,0,lastX,lastY);
    lastY=(int32_t)((uint32_t)c->surface->map->height-1u);
    lastX=(int32_t)((uint32_t)c->surface->map->width-1u);
    MapRefreshFloodplain(c->surface,0,0,lastX,lastY);
}
