#include "assets/ImageGroups.h"
#include "SurfaceRefreshInternal.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"

void MapRefreshPavedRegion(MapSurfaceContext *c,int32_t leftIn,int32_t topIn,int32_t rightIn,int32_t bottomIn,uint32_t clear)
{
 uint32_t left=(uint32_t)leftIn,top=(uint32_t)topIn,right=(uint32_t)rightIn,bottom=(uint32_t)bottomIn;
 uint32_t swap,width,height,tail,cell,rows,columns,x,y,record,variation,image;uint8_t Access,sprite;
 if(((int32_t)(left))>((int32_t)(right))){swap=left;left=right;right=swap;}if(((int32_t)(top))>((int32_t)(bottom))){swap=top;top=bottom;bottom=swap;}
 if(((int32_t)(left))<0)left=0;if(((int32_t)(top))<0)top=0;
 width=(c->map->width);if(((int32_t)(right))>=((int32_t)(width)))right=width-1u;
 height=(c->map->height);if(((int32_t)(bottom))>=((int32_t)(height)))bottom=height-1u;
 if(clear){
  tail=width-right+left-1u;cell=(c->map->origin)+top*228u+left;
  if(((int32_t)(top))<=((int32_t)(bottom))){
   rows=bottom-top+1u;
   do{
    if(((int32_t)(left))<=((int32_t)(right))){
     columns=right-left+1u;
     do{
      if((uint8_t)c->map->terrain[cell]&TerrainFlagRoad){
       Access=c->propertyFlags[cell];
       if(Access&128u){
        record=(uint32_t)(int32_t)(int16_t)c->buildingIds[cell];
        if(!record||c->buildings[record].buildingType!=Roadblock){
         c->imageIds[cell]=0;c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);
         sprite=c->edgeFlags[cell];c->edgeFlags[cell]=(uint8_t)(sprite|64u);
        }
       }
      }
      ++cell;--columns;
     }while(columns);
     /* Native reloads width here but retains its original first-pass tail. */
     width=(c->map->width);
    }
    cell+=(*c->borderSize)+tail;--rows;
   }while(rows);
  }
 }
 tail=width-right+left-1u;cell=(c->map->origin)+top*228u+left;y=top;
 if(((int32_t)(y))>((int32_t)(bottom)))return;
 do{
  x=left;
  if(((int32_t)(x))<=((int32_t)(right)))do{
   if(((uint8_t)c->map->terrain[cell]&TerrainFlagRoad)&&!c->imageIds[cell]&&(c->propertyFlags[cell]&128u)){
    variation=c->random[cell]&1u;
    if(MapPlazaSquareFits(c->map->terrain,c->propertyFlags,c->imageIds,(int32_t)cell)){image=c->groups[ImageGroupPlazaTiles].firstImage+6u+variation;MapPlaceSurfaceSquare(c,0,((int32_t)(x)),((int32_t)(y)),2,2,image,TerrainFlagRoad);}
    else{
     image=c->groups[ImageGroupPlazaTiles].firstImage;if((x&1u)&&(y&1u))++image;else if((x&1u)!=(y&1u))image+=2u;
     c->imageIds[cell]=image;c->edgeFlags[cell]=(uint8_t)(c->edgeFlags[cell]|64u);
    }
   }
   ++x;++cell;
  }while(((int32_t)(x))<=((int32_t)(right)));
  cell+=(*c->borderSize)+tail;++y;
 }while(((int32_t)(y))<=((int32_t)(bottom)));
}

void MapSetFaultImage(MapSurfaceContext *c,int32_t xIn,int32_t yIn,int32_t mode)
{
    uint32_t dy=(c->geometry->diamondYMin),dx=(c->geometry->diamondXMin),x=(uint32_t)xIn,y=(uint32_t)yIn,offset,cell,flags,Access,sprite;
    uint32_t left,top,columns=3,rows=3,width,height,endrow,endcol,col,row,frame,image,variant;
    if(!(uint8_t)MapGridIsInside(c->geometry,(int32_t)(dx+x),(int32_t)(dy+y)))return;
    offset=(c->map->origin);cell=offset+y*228u+x;flags=c->map->terrain[cell];Access=c->propertyFlags[cell];
    if(mode==1){c->map->terrain[cell]=flags|TerrainFlagRock;Access|=128u;}
    else{c->map->terrain[cell]=flags&~TerrainMaskAnyRock;Access&=127u;}
    c->propertyFlags[cell]=(uint8_t)Access;
    left=x-1u;top=y-1u;
    if((int32_t)left<0){columns=left+3u;left=0;}
    else{width=(c->map->width);if((int32_t)(left+3u)>(int32_t)width)columns=width-left;}
    if((int32_t)top<0){rows=top+3u;top=0;}
    else{height=(c->map->height);if((int32_t)(top+3u)>(int32_t)height)rows=height-top;}
    endrow=top+rows;(*c->scanY)=top;cell=offset+top*228u+left;(*c->currentTile)=cell;
    if((int32_t)top>=(int32_t)endrow)return;
    endcol=left+columns;
    do{
        col=left;(*c->scanX)=col;
        if((int32_t)col<(int32_t)endcol)do{
            if(((uint8_t)c->map->terrain[cell]&TerrainFlagRock)&&(c->propertyFlags[cell]&128u)){
                MapAdjacentRoadFlags(c->adjacent,c->map->terrain,c->propertyFlags,(int32_t)*c->currentTile);MapAdjacentFlagsNormalize(c->adjacent);
                if(SurfaceMatch(c,c->faultContext,17,-1,0)){
                    frame=(c->selection->frame);image=c->groups[ImageGroupEarthquakeFault].firstImage;variant=(c->selection->orientationOffset);image+=frame+variant;cell=(*c->currentTile);
                }else{cell=(*c->currentTile);image=c->groups[ImageGroupEarthquakeFault].firstImage;}
                c->imageIds[cell]=image;Access=c->propertyFlags[cell];sprite=c->edgeFlags[cell];
                c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);c->edgeFlags[cell]=(uint8_t)(sprite|64u);
            }
            col=(*c->scanX)+1u;++cell;(*c->scanX)=col;(*c->currentTile)=cell;
        }while((int32_t)col<(int32_t)endcol);
        row=(*c->scanY)+1u;(*c->scanY)=row;cell+=228u-columns;row=(*c->scanY);(*c->currentTile)=cell;
    }while((int32_t)row<(int32_t)endrow);
}

void MapRefreshFaults(MapSurfaceContext *c,int32_t leftIn,int32_t topIn,int32_t rightIn,int32_t bottomIn)
{
    uint32_t left=(uint32_t)leftIn,top=(uint32_t)topIn,right=(uint32_t)rightIn,bottom=(uint32_t)bottomIn,width,height,cell,stride,row,col;
    if(leftIn<0)left=0;if(topIn<0)top=0;
    width=(c->map->width);if((int32_t)right>=(int32_t)width)right=width-1u;
    height=(c->map->height);if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
    cell=(c->map->origin);stride=width-right+left-1u;cell+=top*228u+left;row=top;
    if((int32_t)row>(int32_t)bottom)return;
    do{
        if((int32_t)left<=(int32_t)right){
            col=left;
            do{if(((uint8_t)c->map->terrain[cell]&TerrainFlagRock)&&(c->propertyFlags[cell]&128u))MapSetFaultImage(c,(int32_t)col,(int32_t)row,1);++cell;++col;}while((int32_t)col<=(int32_t)right);
        }
        cell+=(*c->borderSize)+stride;++row;
    }while((int32_t)row<=(int32_t)bottom);
}

void MapSetRubbleImage(MapSurfaceContext *c,int32_t xIn,int32_t yIn)
{
    uint32_t dy=(c->geometry->diamondYMin),dx=(c->geometry->diamondXMin),x=(uint32_t)xIn,y=(uint32_t)yIn,cell,base,Access,variation,flags,sprite;
    if(!(uint8_t)MapGridIsInside(c->geometry,(int32_t)(dx+x),(int32_t)(dy+y)))return;
    cell=(c->map->origin)+y*228u+x;base=c->groups[ImageGroupRubble].firstImage;Access=c->propertyFlags[cell];
    (*c->currentTile)=cell;variation=c->random[cell];c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);
    flags=c->map->terrain[cell];c->canalWater[cell]=0;c->imageIds[cell]=base+(variation&7u);
    sprite=c->edgeFlags[cell];c->edgeFlags[cell]=(uint8_t)(sprite|64u);c->map->terrain[cell]=flags|TerrainFlagRubble;
}

void MapRefreshRubble(MapSurfaceContext *c,int32_t leftIn,int32_t topIn,int32_t rightIn,int32_t bottomIn)
{
    uint32_t left=(uint32_t)leftIn,top=(uint32_t)topIn,right=(uint32_t)rightIn,bottom=(uint32_t)bottomIn,width,height,cell,step,row,col,flags;
    if(leftIn<0)left=0;if(topIn<0)top=0;
    width=(c->map->width);if((int32_t)right>=(int32_t)width)right=width-1u;
    height=(c->map->height);if((int32_t)bottom>=(int32_t)height)bottom=height-1u;
    cell=(c->map->origin)+top*228u+left;step=width-right+left-1u;
    if((int32_t)top>(int32_t)bottom)return;
    row=top;
    do{
        if((int32_t)left<=(int32_t)right){
            col=left;
            do{
                flags=c->map->terrain[cell];
                if((flags&TerrainFlagRubble)&&!(flags&(TerrainFlagCanal|TerrainFlagElevation|TerrainFlagAccessRamp))&&!(flags&(TerrainFlagBuilding|TerrainFlagGarden|TerrainFlagRoad)))MapSetRubbleImage(c,(int32_t)col,(int32_t)row);
                ++col;++cell;
            }while((int32_t)col<=(int32_t)right);
        }
        cell+=(*c->borderSize)+step;++row;
    }while((int32_t)row<=(int32_t)bottom);
}
