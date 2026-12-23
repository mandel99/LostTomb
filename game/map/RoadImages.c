#include "map/EdgeFlags.h"
#include "map/FootprintFlags.h"
#include "assets/ImageGroups.h"
#include "SurfaceRefreshInternal.h"
#include "map/TerrainFlags.h"

void MapRefreshRoadRegion(MapSurfaceContext *c,int32_t xmin,int32_t ymin,int32_t xmax,int32_t ymax)
{
    int32_t width,height;uint32_t tile,step,column,row,flags,padding;
    if(xmin<0)xmin=0;if(ymin<0)ymin=0;
    width=(int32_t)(c->map->width);if(xmax>=width)xmax=(int32_t)((uint32_t)width-1u);
    height=(int32_t)(c->map->height);if(ymax>=height)ymax=(int32_t)((uint32_t)height-1u);
    ((*c->scanY) = ((uint32_t)ymin));step=(uint32_t)width-(uint32_t)xmax+(uint32_t)xmin-1u;
    tile=(c->map->origin)+(uint32_t)ymin*228u+(uint32_t)xmin;((*c->currentTile) = (tile));if(ymin>ymax)return;
    do{
        ((*c->scanX) = ((uint32_t)xmin));
        if(xmin<=xmax){do{
            flags=c->map->terrain[tile];
            if((flags&TerrainFlagRoad)&&!(flags&(TerrainFlagWater|TerrainFlagBuilding))){MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagRoad|TerrainFlagSubmergedRoad);MapAdjacentAddGatehouseFlags(c);MapSetRoadImage(c);tile=(*c->currentTile);}
            column=(*c->scanX)+1u;++tile;((*c->scanX) = (column));((*c->currentTile) = (tile));
        }while((int32_t)column<=xmax);}
        padding=(*c->borderSize);row=(*c->scanY)+1u;tile+=padding+step;((*c->scanY) = (row));((*c->currentTile) = (tile));
    }while((int32_t)row<=ymax);
}

void MapSetRoadImage(MapSurfaceContext *c)
{
    FloodTile *instance;
    uint32_t tile=(*c->currentTile),flags,mode,frame,base,direction,sprite,saved,old,attribute,a,b;
    if(c->buildingIds[tile]!=0)return;
    if(c->propertyFlags[tile]&FootprintPavedRoad)return;
    mode=(*c->forcePavedRoads);
    if(mode==1){
        SurfaceMatch(c,c->pavedRoadContext,48,-1,0);MapAdjacentFlagsNormalize(c->adjacent);frame=(c->selection->frame);base=c->groups[ImageGroupPavedRoad].firstImage;direction=(c->selection->orientationOffset);tile=(*c->currentTile);sprite=base+frame+direction;
    }else{
        flags=c->map->terrain[tile];
        if(flags&TerrainFlagCanal){
            old=c->imageIds[tile];base=c->groups[ImageGroupCanal].firstImage;saved=(int32_t)(old-base)>=48?48u:0u;
            MapAdjacentChannelFlags(c);SurfaceMatch(c,c->channelContext,16,-1,0);attribute=(c->selection->recordValue);
            if(attribute==0){tile=(*c->currentTile);a=c->map->terrain[(tile-1u)];if(a&TerrainFlagCanal)((c->selection->orientationOffset) = (0));else{a=c->map->terrain[(tile+1u)];((c->selection->orientationOffset) = (1));if(a&TerrainFlagCanal)((c->selection->orientationOffset) = (0));}}
            if(MapLastTileIsBuildableForEditor(c->map->terrain,c->heightValues,(int32_t)*c->currentTile)){
                direction=(c->selection->orientationOffset);base=c->groups[ImageGroupCanal].firstImage;tile=(*c->currentTile);sprite=base+direction+saved+42u;
            }else{
                direction=(c->selection->orientationOffset);base=c->groups[ImageGroupCanal].firstImage;sprite=base+direction+saved+15u;tile=(*c->currentTile);
                if(c->map->terrain[tile]&TerrainFlagFloodplain){sprite=(uint32_t)MapRoadCanalFloodplainImage((int32_t)sprite);tile=(*c->currentTile);}
            }
        }else if(!(flags&TerrainFlagFloodplain)&&(!(instance=c->floodTiles[tile])||instance->isFloodplain!=0)){
            if(MapLastTileIsBuildableForEditor(c->map->terrain,c->heightValues,(int32_t)*c->currentTile)){
                SurfaceMatch(c,c->pavedRoadContext,48,-1,0);MapAdjacentFlagsNormalize(c->adjacent);frame=(c->selection->frame);base=c->groups[ImageGroupPavedRoad].firstImage;direction=(c->selection->orientationOffset);sprite=base+frame+direction;tile=(*c->currentTile);
            }else{
                SurfaceMatch(c,c->dirtRoadContext,17,-1,0);MapAdjacentFlagsNormalize(c->adjacent);frame=(c->selection->frame);base=c->groups[ImageGroupDirtRoad].firstImage;direction=(c->selection->orientationOffset);tile=(*c->currentTile);sprite=base+frame+direction;
            }
        }else{
            old=c->imageIds[tile];base=c->groups[ImageGroupFloodplainEdge].firstImage;saved=old-base;sprite=(uint32_t)MapRoadCanalCrossingImage(tile,(int32_t)saved);
            if(sprite!=saved||((int32_t)saved>=84&&(int32_t)saved<=87)){base=c->groups[ImageGroupFloodplainEdge].firstImage;sprite+=base;}
            else{SurfaceMatch(c,c->dirtRoadContext,17,-1,0);MapAdjacentFlagsNormalize(c->adjacent);frame=(c->selection->frame);base=c->groups[ImageGroupFloodplainRoad].firstImage;sprite=frame+base;direction=(c->selection->orientationOffset);sprite+=direction;}
            tile=(*c->currentTile);
        }
    }
    (c->imageIds[tile] = (sprite));a=c->propertyFlags[tile];b=c->edgeFlags[tile];(c->propertyFlags[tile] = (uint8_t)(a&~FootprintSizeMask));(c->edgeFlags[tile] = (uint8_t)(b|EdgeDrawTile));
}

void MapRefreshRoads(MapSurfaceContext *c)
{MapRefreshRoadRegion(c,0,0,c->map->width-1,c->map->height-1);}
