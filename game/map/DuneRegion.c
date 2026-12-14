#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "SurfaceRefreshInternal.h"
#include "map/Moisture.h"
#include "core/StaticObjects.h"

void MapSetDuneImage(MapSurfaceContext *c,int32_t x,int32_t y,int32_t mode)
{
    uint32_t dy=(c->geometry->diamondYMin),dx=(c->geometry->diamondXMin),cell,flags,v,base,sprite,Access;
    if(!(uint8_t)MapGridIsInside(c->geometry,(int32_t)(dx+(uint32_t)x),(int32_t)(dy+(uint32_t)y)))return;
    cell=(c->map->origin)+(uint32_t)y*228u+(uint32_t)x;(*c->currentTile)=cell;flags=c->map->terrain[cell];
    /* Native non-1 mode retains only bit02000000; intention unresolved. */
    if(mode!=1){c->map->terrain[cell]=flags&TerrainFlagDune;return;}
    v=c->random[cell];base=c->groups[ImageGroupDune].firstImage;c->map->terrain[cell]=flags|TerrainFlagDune;
    sprite=c->edgeFlags[cell];c->imageIds[cell]=base+(v&7u);
    Access=c->propertyFlags[cell];c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);c->edgeFlags[cell]=(uint8_t)(sprite|64u);
}

void MapRefreshDuneRegion(MapSurfaceContext *c,int32_t leftIn,int32_t topIn,int32_t rightIn,int32_t bottomIn)
{
    uint32_t left=(uint32_t)leftIn,top=(uint32_t)topIn,right=(uint32_t)rightIn,bottom=(uint32_t)bottomIn,width,height,cell,stride,row,col,next,flags;
    if(leftIn<0)left=0;if(topIn<0)top=0;
    width=(c->map->width);if((int32_t)right>=(int32_t)width)right=width-1u;
    height=(c->map->height);if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
    cell=(c->map->origin);stride=width-right+left-1u;cell+=top*228u+left;
    row=top;
    if((int32_t)row>(int32_t)bottom)return;
    do{
        if((int32_t)left<=(int32_t)right){
            next=cell+right-left+1u;col=left;
            do{
                flags=c->map->terrain[cell];
                if((flags&TerrainFlagDune)&&!(flags&TerrainMaskElevated))MapSetDuneImage(c,(int32_t)col,(int32_t)row,1);
                ++cell;++col;
            }while((int32_t)col<=(int32_t)right);
            cell=next;
        }
        cell+=(*c->borderSize)+stride;++row;
    }while((int32_t)row<=(int32_t)bottom);
}
