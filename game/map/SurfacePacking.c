#include "SurfaceRefreshInternal.h"

void MapRefreshGardens(MapSurfaceContext *c)
{
 uint32_t height=(c->map->height),row=0,left,limit,cell,remaining,flags,x,variation,image;
 uint8_t Access,sprite;
 /* The first pass caches height across every row and reads the access BYTE
    before clearing the image DWORD. The second pass has separate row caches. */
 for(row=0;((int32_t)(row))<((int32_t)(height));++row){
  left=c->rowXStart[row];limit=c->rowXEnd[row];cell=c->rowStartOffset[row];
  if(((int32_t)(left))>=((int32_t)(limit)))continue;
  remaining=limit-left;
  do{
   flags=c->map->terrain[cell];
   if((flags&0x20u)&&!(flags&0x600u)){
    Access=c->propertyFlags[cell];c->imageIds[cell]=0;c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);
    sprite=c->edgeFlags[cell];c->edgeFlags[cell]=(uint8_t)(sprite|64u);
   }
   ++cell;--remaining;
  }while(remaining);
 }
 row=0;
 while(((int32_t)(row))<((int32_t)(height))){
  x=c->rowXStart[row];limit=c->rowXEnd[row];cell=c->rowStartOffset[row];
  if(((int32_t)(x))<((int32_t)(limit))){
   do{
    flags=c->map->terrain[cell];
    if((flags&0x20u)&&!(flags&0x600u)&&!c->imageIds[cell]){
     if(SurfaceRectangleFits(c,((int32_t)(x)),((int32_t)(row)),3,3,0x20,1)){
      image=c->groups[0x148].firstImage+7u;MapPlaceSurfaceSquare(c,0,((int32_t)(x)),((int32_t)(row)),3,3,image,0x20);
     }else if(SurfaceRectangleFits(c,((int32_t)(x)),((int32_t)(row)),2,2,0x20,1)){
      variation=c->random[cell]&3u;image=c->groups[0x148].firstImage+(variation<=1u?6u:variation==2u?5u:4u);
      MapPlaceSurfaceSquare(c,0,((int32_t)(x)),((int32_t)(row)),2,2,image,0x20);
     }else{
      image=c->groups[0x148].firstImage+(x&1u)+(row&1u)*2u;c->imageIds[cell]=image;
     }
    }
    ++x;++cell;
   }while(((int32_t)(x))<((int32_t)(limit)));
   /* Empty rows do not reload the native cached height. */
   height=(c->map->height);
  }
  ++row;
 }
}

void MapRefreshRocks(MapSurfaceContext *c)
{
    uint32_t height=(c->map->height),row,left,right,cell,count,flags,Access,sprite,col,mask,base,variation;
    int32_t variant;
    if((int32_t)height<=0)return;
    for(row=0;(int32_t)row<(int32_t)height;++row){
        left=c->rowXStart[row];right=c->rowXEnd[row];cell=c->rowStartOffset[row];
        if((int32_t)left<(int32_t)right){
            count=right-left;
            do{
                flags=c->map->terrain[cell];
                if(flags&2u){
                    Access=c->propertyFlags[cell];
                    if(!(Access&128u)&&!(flags&0x600u)){
                        c->imageIds[cell]=0;c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);
                        sprite=c->edgeFlags[cell];c->edgeFlags[cell]=(uint8_t)(sprite|64u);
                    }
                }
                ++cell;--count;
            }while(count);
        }
    }
    row=0;
    do{
        left=c->rowXStart[row];right=c->rowXEnd[row];cell=c->rowStartOffset[row];
        if((int32_t)left<(int32_t)right){
            col=left;
            do{
                flags=c->map->terrain[cell];
                if((flags&2u)&&!(c->propertyFlags[cell]&128u)&&!(flags&0x600u)&&!c->imageIds[cell]){
                    if((flags&0x100002u)==0x100002u){mask=0x100002u;base=c->groups[0x21b].firstImage;}
                    else if((flags&0x20000002u)==0x20000002u){
                        base=c->groups[0x2e7].firstImage;variant=SurfaceRockVariant(c,cell);
                        if(variant==-1){variation=c->random[cell]&7u;base=c->groups[0x1f9].firstImage;c->imageIds[cell]=variation+base;}
                        else c->imageIds[cell]=(uint32_t)variant+base;
                        goto nextCell;
                    }else{mask=2u;base=c->groups[0x1f9].firstImage;}
                    if(SurfaceRectangleFits(c,(int32_t)col,(int32_t)row,3,3,mask,1)){
                        variation=c->random[cell]&1u;MapPlaceSurfaceSquare(c,0,(int32_t)col,(int32_t)row,3,3,base+variation+12u,mask);
                    }else if(SurfaceRectangleFits(c,(int32_t)col,(int32_t)row,2,2,mask,1)){
                        variation=c->random[cell]&3u;MapPlaceSurfaceSquare(c,0,(int32_t)col,(int32_t)row,2,2,base+variation+8u,mask);
                    }else{variation=c->random[cell]&7u;c->imageIds[cell]=base+variation;}
                }
nextCell:      ++col;++cell;
            }while((int32_t)col<(int32_t)right);
            height=(c->map->height);
        }
        ++row;
    }while((int32_t)row<(int32_t)height);
}

void MapRefreshDunes(MapSurfaceContext *c)
{
    uint32_t height=(c->map->height),row=0,left,right,cell,count,flags,Access,sprite,col,size,variation,base;
    if((int32_t)height>0)do{
        left=c->rowXStart[row];right=c->rowXEnd[row];cell=c->rowStartOffset[row];
        if((int32_t)left<(int32_t)right){
            count=right-left;
            do{
                flags=c->map->terrain[cell];
                if(flags&0x2000000u){
                    Access=c->propertyFlags[cell];
                    if(!(Access&128u)&&!(flags&0x600u)){
                        c->imageIds[cell]=0;c->propertyFlags[cell]=(uint8_t)(Access&0xf0u);
                        sprite=c->edgeFlags[cell];c->edgeFlags[cell]=(uint8_t)(sprite|64u);
                    }
                }
                ++cell;--count;
            }while(count);
        }
        height=(c->map->height);++row;
    }while((int32_t)row<(int32_t)height);
    height=(c->map->height);row=0;
    if((int32_t)height<=0)return;
    do{
        left=c->rowXStart[row];right=c->rowXEnd[row];cell=c->rowStartOffset[row];
        if((int32_t)left<(int32_t)right){
            col=left;
            do{
                flags=c->map->terrain[cell];
                if((flags&0x2000000u)&&!(c->propertyFlags[cell]&128u)&&!(flags&0x600u)&&!c->imageIds[cell]){
                    if(SurfaceRectangleFits(c,(int32_t)col,(int32_t)row,3,3,0x2000000u,1))size=3;
                    else if(SurfaceRectangleFits(c,(int32_t)col,(int32_t)row,2,2,0x2000000u,1))size=2;
                    else size=1;
                    /* Both original query-result branches perform the same reads
                       and stores. Keep the genuine query and its state effects. */
                    SurfaceTerrainNear(c,(int32_t)col,(int32_t)row,(int32_t)size,4,0x200u);
                    variation=c->random[cell];base=c->groups[0x1fe].firstImage;
                    if(size==3)MapPlaceSurfaceSquare(c,0,(int32_t)col,(int32_t)row,3,3,base+(variation&1u)+12u,0x2000000u);
                    else if(size==2)MapPlaceSurfaceSquare(c,0,(int32_t)col,(int32_t)row,2,2,base+(variation&3u)+8u,0x2000000u);
                    else c->imageIds[cell]=base+(variation&7u);
                }
                ++col;++cell;
            }while((int32_t)col<(int32_t)right);
        }
        height=(c->map->height);++row;
    }while((int32_t)row<(int32_t)height);
}
