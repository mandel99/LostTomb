#include "assets/ImageGroups.h"
#include "SurfaceRefreshInternal.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"

/* Complete typed reuse of MapImageContextAddCanalSide,0047EB60.
 * Native callers supply one of the cardinal slots0,2,4,6. */
void MapAdjacentAddChannelSide(MapSurfaceContext *c,
    int32_t direction,uint32_t *count)
{
    static const int32_t offsets[4][5]={
        {-228,-1,1,-229,-227},{1,-228,228,-227,229},
        {228,-1,1,227,229},{-1,-228,228,-229,227}};
    const int32_t *side=offsets[direction/2];const uint32_t tile=*c->currentTile;
    const uint32_t current=c->map->terrain[tile],neighbor=c->map->terrain[tile+(uint32_t)side[0]];
    uint32_t connected;
    if(!(neighbor&TerrainFlagCanal))return;
    if(current&TerrainFlagRoad){
        if(neighbor&(TerrainFlagRoad|TerrainFlagSubmergedRoad))return;
        connected=(c->map->terrain[tile+(uint32_t)side[1]]&(TerrainFlagRoad|TerrainFlagSubmergedRoad)) ||
            (c->map->terrain[tile+(uint32_t)side[2]]&(TerrainFlagRoad|TerrainFlagSubmergedRoad));
    }else connected=!(neighbor&(TerrainFlagRoad|TerrainFlagSubmergedRoad)) ||
        (c->map->terrain[tile+(uint32_t)side[3]]&(TerrainFlagRoad|TerrainFlagSubmergedRoad)) ||
        (c->map->terrain[tile+(uint32_t)side[4]]&(TerrainFlagRoad|TerrainFlagSubmergedRoad));
    if(connected){c->adjacent[direction]=1;++*count;}
}

/* Native0047E870. Initial floodplain water edges survive disconnected canals. */
void MapAdjacentChannelFlags(MapSurfaceContext *c)
{
    static const int32_t delta[4]={-228,1,228,-1},opposite[4]={228,-1,-228,1};
    const uint32_t tile=*c->currentTile,current=c->map->terrain[tile];uint32_t count=0;
    for(int32_t i=7;i>=0;--i)c->adjacent[i]=0;
    if(current&TerrainFlagFloodplain)for(int32_t i=0;i<4;++i)
        if(c->map->terrain[tile+(uint32_t)delta[i]]&TerrainFlagWater)c->adjacent[i*2]=1;
    for(int32_t i=0;i<4;++i)MapAdjacentAddChannelSide(c,i*2,&count);
    for(int32_t i=0;i<4;++i){
        const uint32_t neighbor=tile+(uint32_t)delta[i];
        if(!(c->map->terrain[neighbor]&TerrainFlagBuilding))continue;
        const BuildingRecord *b=&c->buildings[c->buildingIds[neighbor]];
        if(b->buildingType!=WaterLift ||
            (c->map->terrain[tile+(uint32_t)opposite[i]]&current&TerrainFlagRoad))continue;
        const uint8_t axis=b->orientation&1u;
        if((i&1)?axis!=0:axis==0)c->adjacent[i*2]=1;
    }
}

/* Native0047BE30 has a different north-road mask from0047BAE0. */
void MapSetChannelImage(MapSurfaceContext *c,int32_t full)
{
    uint32_t tile=*c->currentTile;
    if(c->buildingIds[tile])return;
    uint32_t water=0;
    const volatile uint32_t *image=&c->imageIds[tile];
    const uint32_t base=c->groups[ImageGroupCanal].firstImage;
    /* Possible original bug: both signed comparisons cannot be true for
     * an unchanged image. Preserve the two native reads, do not change AND. */
    if((int32_t)(*image-base)<0 && (int32_t)(*image-base)>=48)water=48;
    if(full)water=48;
    MapAdjacentChannelFlags(c);
    (void)SurfaceMatch(c,c->channelContext,16,-1,0);
    tile=*c->currentTile;
    if(c->map->terrain[tile]&TerrainFlagRoad){
        c->propertyFlags[tile]&=0x7fu;
        if(!c->selection->recordValue)
            c->selection->orientationOffset=(c->map->terrain[tile-228u]&(TerrainFlagRoad|TerrainFlagSubmergedRoad))==0;
        const uint8_t paved=MapLastTileIsBuildableForEditor(c->map->terrain,
            c->heightValues,(int32_t)*c->currentTile);
        c->selection->orientationOffset+=paved?42u:15u;
    }
    tile=*c->currentTile;
    uint32_t result=c->groups[ImageGroupCanal].firstImage+c->selection->frame+
        c->selection->orientationOffset+water;
    if(c->map->terrain[tile]&TerrainFlagFloodplain)
        result=(uint32_t)MapRoadCanalFloodplainImage((int32_t)result);
    tile=*c->currentTile;
    c->imageIds[tile]=result;c->propertyFlags[tile]&=0xf0u;
    c->canalWater[tile]=(uint8_t)c->selection->recordValue;c->edgeFlags[tile]|=0x40u;
}

void MapUpdateChannelImages(MapSurfaceContext *c,
    int32_t x0,int32_t y0,int32_t x1,int32_t y1)
{
    if(x0<0)x0=0;if(y0<0)y0=0;
    if(x1>=c->map->width)x1=c->map->width-1;if(y1>=c->map->height)y1=c->map->height-1;
    const uint32_t tail=(uint32_t)c->map->width-(uint32_t)x1+(uint32_t)x0-1u;
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)y0*228u+(uint32_t)x0;
    *c->scanY=y0;*c->currentTile=tile;
    if(y0>y1)return;
    do{
        *c->scanX=x0;
        if(x0<=x1)do{
            const uint32_t flags=c->map->terrain[tile];
            if((flags&TerrainFlagCanal) && !(flags&(TerrainFlagWater|TerrainFlagBuilding)) && !(c->propertyFlags[tile]&0x80u)){
                MapAdjacentChannelFlags(c);MapSetChannelImage(c,0);
                tile=*c->currentTile;
            }
            ++*c->scanX;++tile;*c->currentTile=tile;
        }while(*c->scanX<=x1);
        ++*c->scanY;tile+=(uint32_t)*c->borderSize+tail;*c->currentTile=tile;
    }while(*c->scanY<=y1);
}

void MapRefreshCanals(MapSurfaceContext *c)
{
 uint32_t height=(c->map->height),cell=(c->map->origin),width,x,y,padding,flags,offset,image;
 uint8_t Access,sprite;
 (*c->currentTile)=cell;(*c->scanY)=0;
 if(((int32_t)(height))<=0)return;
 width=(c->map->width);
 do{
  (*c->scanX)=0;
  if(((int32_t)(width))>0)do{
   flags=c->map->terrain[cell];
   if((flags&TerrainFlagWall)&&!(flags&TerrainFlagBuilding)){
    MapAdjacentTerrainAny(c->adjacent,c->map->terrain,(int32_t)*c->currentTile,TerrainFlagWall);MapAdjacentFlagsInvert(c->adjacent);(void)SurfaceMatch(c,c->canalContext,48,-1,0);
    cell=(*c->currentTile);Access=c->propertyFlags[cell];sprite=c->edgeFlags[cell];
    c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);offset=(c->selection->frame);c->edgeFlags[cell]=(uint8_t)(sprite|64u);
    image=c->groups[ImageGroupIrrigationDitch].firstImage+offset;image+=(c->selection->orientationOffset);c->imageIds[cell]=image;
    if(MapAdjacentFloodplainCardinals(c->adjacent,c->map->terrain,(int32_t)*c->currentTile)){
     MapAdjacentAddCanalFlags(c->adjacent,c->map->terrain,(int32_t)*c->currentTile);
     if(SurfaceMatch(c,c->floodCanalContext,15,-1,0)){
      offset=(c->selection->frame);image=c->groups[ImageGroupIrrigationDitch].firstImage;cell=(*c->currentTile);image+=offset;image+=(c->selection->orientationOffset);c->imageIds[cell]=image;
     }else ActorWalkingNoOperation();
    }
    ActorWalkingNoOperation();width=(c->map->width);
   }
   x=(*c->scanX);cell=(*c->currentTile);++x;++cell;(*c->scanX)=x;(*c->currentTile)=cell;
  }while(((int32_t)(x))<((int32_t)(width)));
  padding=(*c->borderSize);y=(*c->scanY);cell+=padding;height=(c->map->height);++y;
  (*c->currentTile)=cell;(*c->scanY)=y;
 }while(((int32_t)(y))<((int32_t)(height)));
}

void MapRefreshChannelRegion(MapSurfaceContext *c,int32_t leftIn,int32_t topIn,int32_t rightIn,int32_t bottomIn,uint32_t refresh)
{
 uint32_t left=(uint32_t)leftIn,top=(uint32_t)topIn,right=(uint32_t)rightIn,bottom=(uint32_t)bottomIn;
 uint32_t swap,width,height,columns,cell,x,y,flags,difference,alternate,pattern,offset,image,result;
 uint8_t Access,sprite,animation;
 if(((int32_t)(left))>((int32_t)(right))){swap=left;left=right;right=swap;}if(((int32_t)(top))>((int32_t)(bottom))){swap=top;top=bottom;bottom=swap;}
 --left;++right;--top;++bottom;if(((int32_t)(left))<0)left=0;
 width=(c->map->width);if(((int32_t)(right))>=((int32_t)(width)))right=width-1u;if(((int32_t)(top))<0)top=0;
 height=(c->map->height);if(((int32_t)(bottom))>=((int32_t)(height)))bottom=height-1u;
 columns=right-left+1u;cell=(c->map->origin)+top*228u+left;(*c->scanY)=top;(*c->currentTile)=cell;
 if(((int32_t)(top))>((int32_t)(bottom))){(*c->channelsRefreshPending)=0;return;}
 do{
  (*c->scanX)=left;
  if(((int32_t)(left))<=((int32_t)(right)))do{
   flags=c->map->terrain[cell];
   if((flags&TerrainFlagCanal)&&!(flags&(TerrainFlagWater|TerrainFlagBuilding))&&c->canalWater[cell]<=15u){
    difference=c->imageIds[cell];difference-=c->groups[ImageGroupCanal].firstImage;alternate=(((int32_t)(difference))<0||((int32_t)(difference))>=48)?48u:0u;if(refresh)alternate=48;
    MapAdjacentChannelFlags(c);(void)SurfaceMatch(c,c->channelContext,16,-1,0);cell=(*c->currentTile);
    if((uint8_t)c->map->terrain[cell]&TerrainFlagRoad){
     Access=c->propertyFlags[cell];pattern=(c->selection->recordValue);c->propertyFlags[cell]=(uint8_t)(Access&127u);
     if(!pattern){flags=c->map->terrain[(cell-228u)];(c->selection->orientationOffset)=(flags&TerrainFlagRoad)==0;}
     result=MapLastTileIsBuildableForEditor(c->map->terrain,c->heightValues,(int32_t)*c->currentTile);offset=(c->selection->orientationOffset)+(result?42u:15u);cell=(*c->currentTile);(c->selection->orientationOffset)=offset;
    }
    offset=(c->selection->frame);image=c->groups[ImageGroupCanal].firstImage+offset;image+=(c->selection->orientationOffset);flags=c->map->terrain[cell];image+=alternate;
    if(flags&TerrainFlagFloodplain){image=(uint32_t)MapRoadCanalFloodplainImage(((int32_t)(image)));cell=(*c->currentTile);}
    Access=c->propertyFlags[cell];c->imageIds[cell]=image;sprite=c->edgeFlags[cell];c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);
    animation=(uint8_t)(c->selection->recordValue);c->edgeFlags[cell]=(uint8_t)(sprite|64u);c->canalWater[cell]=animation;
   }
   x=(*c->scanX)+1u;++cell;(*c->scanX)=x;(*c->currentTile)=cell;
  }while(((int32_t)(x))<=((int32_t)(right)));
  y=(*c->scanY)+1u;cell+=228u-columns;(*c->scanY)=y;(*c->currentTile)=cell;
 }while(((int32_t)(y))<=((int32_t)(bottom)));
 (*c->channelsRefreshPending)=0;
}
