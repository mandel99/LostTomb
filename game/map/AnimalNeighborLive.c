#include "map/TerrainFlags.h"
#include "map/AnimalNeighborLive.h"
#include "ui/UnitCommandUi.h"
uint8_t MapAnimalNeighborLive(const AnimalNeighborLive *c,int32_t x,int32_t y,int32_t fromX,int32_t fromY,int32_t *outX,int32_t *outY){
    const AnimalRoutingContext *r=c->routing;
    /* Native x steps run opposite to the tile offsets; the stored target keeps them. */
    const int32_t dy[8]={-1,-1,0,1,1,1,0,-1},dx[8]={0,-1,-1,-1,0,1,1,1};
    const int32_t offset[8]={-228,-227,1,229,228,227,-1,-229};
    UnitDirectionResult result=UnitTargetDirection(fromX,fromY,x,y);
    if(result.status!=PercentageScaleValue){c->divideFault();return 0;}
    int32_t dir=result.direction,end=(dir+7)&7;
    int32_t base=(int32_t)((uint32_t)*r->gridOrigin+(uint32_t)y*228u+(uint32_t)x);
    while(dir!=end){
        int32_t cell=(int32_t)((uint32_t)base+(uint32_t)offset[dir]);
        if(!r->blocked[cell]){uint32_t terrain=r->terrain[cell];
            if(!(terrain&TerrainFlagOutsideMap)&& (uint8_t)EditorTerrainKindResult(r->terrainKind,terrain,1)){
                *outX=(int32_t)((uint32_t)x+(uint32_t)dx[dir]);
                *outY=(int32_t)((uint32_t)y+(uint32_t)dy[dir]);
                if(MapRoutingAnimalCanTravel(r,x,y,*outX,*outY))return 1;
            }
        }
        dir=(dir+1)&7;
    }
    return 0;
}
