#include "rendering/CityGround.h"
#include "map/TerrainFlags.h"
#include "map/FootprintFlags.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "core/StaticObjects.h"
#include "map/SurfaceQueries.h"
#include "runtime/PlatformMeasureSpeed.h"
#include <stddef.h>
#include "building/BuildMenuIds.h"
#include "rendering/OverlayIds.h"

_Static_assert(sizeof(CityGroundScan)==0x54 &&
 offsetof(CityGroundScan,cameraRow)==0x34 &&
 offsetof(CityGroundScan,tile)==0x48,"native city scan prefix");
_Static_assert(offsetof(BuildingRecord,demolitionMarked)==0xbf &&
 offsetof(BuildingRecord,pyramidWorkColumn)==0x56 &&
 offsetof(BuildingRecord,originX)==0x68 &&
 offsetof(BuildingRecord,pyramidRamp1Height)==0x59,"native ground fields");

static void ProfileTerrain(CityGroundContext *c,uint32_t flags)
{
 uint32_t i;
 if((flags&TerrainFlagWater)!=0&&(flags&TerrainFlagOutsideMap)==0)i=10;
 else if(flags&TerrainFlagRock)i=9;
 else if(flags&TerrainFlagMeadow)i=7;
 else if(flags&(TerrainFlagFloodplain|TerrainFlagMarshland))i=8;
 else if(flags&(TerrainFlagTree|TerrainFlagShrub))i=11;
 else if(flags&TerrainFlagGroundwater)i=7;
 else i=6;
 ++c->ambientScores[i];
}
static void DrawImage(CityGroundContext *c,int32_t image,int32_t x,int32_t y)
{
 const CityGroundOperations *ops=c->operations;
 ops->drawImage(ops->imageUserData!=NULL?ops->imageUserData:ops->userData,image,x,y);
}
static int NeighborOccludes(CityGroundContext *c,uint32_t tile)
{
 if((int32_t)tile>=0x0fff0000)return 0;
 const BuildingRecord *b=&c->buildings[c->buildingIds[tile]];
 if(b->buildingType==Pyramid && b->pyramidWorkColumn!=0 &&
    b->originX!=0 && b->pyramidRamp1Height<=3)return 1;
 int32_t id=c->walkerIds[tile];
 while(id>0) {
  const WalkerRecord *w=&c->walkers[id];
  if(w->isGhost==0) {
   switch(w->type) {case Charioteer:case EnemyChariot:case BarbarianChariot:case EgyptianChariot:case KingdomSoldier:return 1;default:break;}
  }
  id=w->nextWalkerIdOnSameTile;
 }
 return 0;
}
static int FootprintPosition(CityGroundContext *c,uint32_t size,
 uint32_t x,uint32_t y,uint32_t *px,uint32_t *py)
{
 const CityGroundScan *s=c->scan;
 switch(size) {
 case 0:*px=x;*py=y;return 1;
 case 1:*px=x+s->tileX[3]+1u;*py=y-s->tileY[3];return 1;
 case 2:*px=x+s->tileX[2]+2u;*py=y-s->tileY[2];return 1;
 case 3:*px=x+s->tileX[1]+3u;*py=y-s->tileY[1];return 1;
 case 4:*px=x+s->tileX[0]+4u;*py=y-s->tileY[0];return 1;
 case 5:*px=x+s->tileX[0]+s->tileX[3]+5u;*py=y-s->tileY[0]-s->tileY[3];return 1;
 default:return 0;
 }
}

/* Complete C reuse of Unit00470/Unit00472. No actor-chain repair or cycle
 * guard is added: the original traversal consumes the live chains as stored. */
static void DrawNormalTile(CityGroundContext *c,uint32_t tile,uint32_t x,uint32_t y,uint32_t alternate,uint32_t columnIndex,uint32_t rowIndex,uint32_t middleColumn,uint32_t middleRow,uint8_t boundary)
{
    int32_t Building=(int16_t)c->buildingIds[tile];
    uint32_t image=c->images[tile],flags=c->terrain[tile],foot;
    uint32_t classification,base,step,span,last,index,first,second,px,py;
    int central=((int32_t)(columnIndex))>((int32_t)(middleColumn-3u))&&((int32_t)(columnIndex))<((int32_t)(middleColumn+3u))&&((int32_t)(rowIndex))>((int32_t)(middleRow-3u))&&((int32_t)(rowIndex))<((int32_t)(middleRow+3u));
    *c->currentImage=image;
    foot=c->footprints[tile];
    if(Building!=0){
        if(c->buildings[Building].demolitionMarked!=0)*c->tint=0xf863;
        if(central){
            classification=SoundCityBuildingAmbientCategory((uint32_t)(int32_t)(int16_t)c->buildings[Building].buildingType);
            if(classification==1)c->ambientScores[1]=c->ambientScores[1]+1u;
            else{
                classification=SoundCityBuildingAmbientCategory((uint32_t)(int32_t)(int16_t)c->buildings[Building].buildingType);
                if(classification==2)c->ambientScores[2]=c->ambientScores[2]+1u;
                else if(SoundCityBuildingAmbientCategory((uint32_t)(int32_t)(int16_t)c->buildings[Building].buildingType)==4)c->ambientScores[4]=c->ambientScores[4]+1u;
            }
            tile=c->scan->tile;image=*c->currentImage;
        }
    }else if(central)ProfileTerrain(c,flags);
    *c->ambientTotal=*c->ambientTotal+1u;
    if(flags&TerrainFlagGarden){
        c->buildings[0].buildingType=Gardens;SoundCityMarkBuildingView(c->buildings,0,2,c->buildingSoundIds,*c->soundSuppressed,c->soundViews);
        tile=c->scan->tile;image=*c->currentImage;
    }
    if(foot&FootprintPreviewCleared){image=*c->clearedImage;*c->currentImage=image;}
    foot&=15u;
    if(foot==0){
        if((flags&TerrainFlagWater)!=0&&*c->advanceAnimation!=0){
            if(flags&TerrainFlagDeepWater){base=boundary?*c->waterVariantB:*c->waterVariantA;step=15;span=90;}
            else{base=*c->waterImage;step=1;span=6;}
            last=base-1u+step*6u;
            if(((int32_t)(image))<=((int32_t)(last))&&((int32_t)(image))>=((int32_t)(base))){
                image+=step;*c->currentImage=image;
                if(((int32_t)(image))>((int32_t)(last))){image-=span;*c->currentImage=image;}
                c->images[tile]=image;
            }
        }
        base=*c->royalTombImage;
        if(((int32_t)(image))<((int32_t)(base+48u))||((int32_t)(image))>=((int32_t)(base+72u))){
            DrawImage(c,image,x,y);tile=c->scan->tile;image=*c->currentImage;
        }
        if((c->terrain[tile]&TerrainMaskNotClear)==0){
            index=c->scan->row*CityCellsPerRow+c->scan->column-CityCellAboveLeft;
            if(alternate){first=c->cells[index];second=c->cells[index+1];}
            else{first=c->cells[index+1];second=c->cells[index+2];}
            if(NeighborOccludes(c,first)||NeighborOccludes(c,second))c->operations->drawTop(c->operations->topUserData!=NULL?c->operations->topUserData:c->operations->userData,image,x,y);
        }
    }else if(FootprintPosition(c,foot,x,y,&px,&py))DrawImage(c,image,px,py);
    *c->tint=0;
}

void CityDrawGround(CityGroundContext *c)
{
    uint32_t y,ystep,widthBound,heightBound,middleColumn,middleRow,row,column,x,alternate=0,rows=0,columns,tile;
    uint8_t boundary;
    NativeAmbientScoresClear(c->ambientScores,c->ambientTotal);
    ystep=c->scan->tileY[3];widthBound=c->scan->visibleColumns+6u;y=c->scan->startY-ystep*9u;
    middleColumn=(uint32_t)(((int32_t)(widthBound))/2);heightBound=c->scan->visibleRows+14u;middleRow=(uint32_t)(((int32_t)(heightBound))/2);
    row=c->scan->cameraRow-8u;c->scan->row=row;
    if(((int32_t)(heightBound))<=0)return;
    do{
        x=c->scan->startX;if(alternate)x=x-c->scan->tileX[3]-1u;
        alternate=!alternate;x+=(0xfffffffeu-c->scan->tileX[2])*4u;
        column=c->scan->cameraColumn-4u;c->scan->column=column;columns=0;
        if(((int32_t)(widthBound))>=0){
            do{
                if(((int32_t)(column))>=0&&((int32_t)(column))<231&&((int32_t)(row))>=0&&((int32_t)(row))<457){
                    tile=c->cells[row*CityCellsPerRow+column];c->scan->tile=tile;
                    boundary=(uint8_t)MapSweepHasPassed(*c->sweepCountdown,*c->sweepStart,(int32_t)column);
                    tile=c->scan->tile;
                    if(tile==*c->markedTile){*c->markedX=x;*c->markedY=y;}
                    if(((int32_t)(tile))>=0x0fff0000){
                        *c->currentImage=*c->debugInvalid==1?0:tile-0x0fff0000u;
                        DrawImage(c,*c->currentImage,x,y);
                    }else if(c->propertyFlags[tile]&0x40u){
                        DrawNormalTile(c,tile,x,y,alternate,columns,rows,middleColumn,middleRow,boundary);
                    }
                    row=c->scan->row;column=c->scan->column;
                }
                ++columns;++column;x+=c->scan->tileX[2]+2u;widthBound=c->scan->visibleColumns+6u;c->scan->column=column;
            }while(((int32_t)(columns))<=((int32_t)(widthBound)));
            ystep=c->scan->tileY[3];
        }
        y+=ystep;++rows;++row;c->scan->row=row;
    }while(((int32_t)(rows))<((int32_t)(c->scan->visibleRows+14u)));
}

static int SpecialBuilding(uint16_t type)
{
    return type==SmallRoyalTomb||type==MediumRoyalTomb||type==LargeRoyalTomb||type==GrandRoyalTomb||type==AbuSimbel;
}
static void DrawOverlayTile(CityGroundContext *c,uint32_t tile,uint32_t x,uint32_t y)
{
    uint32_t mode,flags,foot,px,py,a=0,b=0;
    int32_t Building=(int16_t)c->buildingIds[tile];
    int special,prefix=1;
    special=SpecialBuilding(c->buildings[Building].buildingType);mode=*c->overlay;
    switch(mode){
    case OverlayDesirability:if(!special){c->operations->drawDesirabilityOverlay(c->operations->userData,x,y,0);return;}break;
    case OverlayFertility:if(!special){c->operations->drawFertilityOverlay(c->operations->userData,x,y);return;}break;
    case OverlayGrain:a=1;b=0;break;
    case OverlayChickpeas:a=3;b=2;break;
    case OverlayPomegranates:a=6;b=5;break;
    case OverlayFigs:a=2;b=1;break;
    case OverlayMeat:a=4;b=3;break;
    case OverlayGame:a=5;b=4;break;
    case OverlayPottery:a=13;b=9;break;
    case OverlayJewelry:a=19;b=11;break;
    case OverlayLinen:a=17;b=10;break;
    case OverlayBeer:a=15;b=8;break;
    default:prefix=0;break;
    }
    if(prefix&&!special){c->operations->drawResourceOverlay(c->operations->userData,x,y,a,b);return;}
    if((c->propertyFlags[tile]&0x40u)==0)return;
    if(SpecialBuilding(c->buildings[Building].buildingType)){
        *c->currentImage=c->images[tile];foot=c->footprints[tile]&15u;
        if(FootprintPosition(c,foot,x,y,&px,&py))DrawImage(c,*c->currentImage,px,py);
        return;
    }
    mode=*c->overlay;
    if(mode==OverlayWater){c->operations->drawWaterOverlay(c->operations->userData,x,y);return;}
    if(mode==OverlayNative){ActorWalkingNoOperation();return;}
    if(mode==OverlayHideCliffs||*c->alternateOverlay!=0){c->operations->drawIrrigationOverlay(c->operations->userData,x,y);return;}
    foot=c->footprints[tile]&15u;flags=c->terrain[tile];
    if(flags&TerrainFlagCanal){
        *c->currentImage=c->images[tile];
        if(foot!=0)return;
    }else if((flags&TerrainFlagRoad)!=0&&(flags&TerrainFlagBuilding)==0){
        *c->currentImage=c->images[tile];
        if(foot>1)return;
    }else{
        if(flags&TerrainFlagMonumentFloor){c->operations->drawBuildingOverlay(c->operations->userData,Building,x,y,0);return;}
        if(mode!=49&&(flags&TerrainMaskAnyWall)!=0){*c->currentImage=*c->clearedImage;foot=0;}
        else{
            if(flags&TerrainFlagBuilding){c->operations->drawBuildingOverlay(c->operations->userData,Building,x,y,0);return;}
            *c->currentImage=c->images[tile];
        }
    }
    if(FootprintPosition(c,foot,x,y,&px,&py))DrawImage(c,*c->currentImage,px,py);
}

void CityDrawOverlayGround(CityGroundContext *c)
{
    uint32_t ystep=c->scan->tileY[3],row=c->scan->cameraRow-8u,y=c->scan->startY-ystep*9u,rows=0,alternate=0;
    uint32_t height=c->scan->visibleRows+14u,origin,x,column,tile,columns;
    c->scan->row=row;
    if(((int32_t)(height))<=0)return;
    origin=c->scan->startX;
    do{
        x=origin;if(alternate)x=x-c->scan->tileX[3]-1u;alternate=!alternate;
        x+=(0xfffffffeu-c->scan->tileX[2])*4u;c->scan->column=c->scan->cameraColumn-4u;columns=0;
        if(((int32_t)(c->scan->visibleColumns+6u))>=0){
            do{
                column=c->scan->column;
                if(((int32_t)(column))>=0&&((int32_t)(column))<231&&((int32_t)(c->scan->row))>=0&&((int32_t)(c->scan->row))<457){
                    tile=c->cells[c->scan->row*CityCellsPerRow+column];c->scan->tile=tile;
                    if(tile==*c->markedTile){*c->markedX=x;*c->markedY=y;}
                    if(((int32_t)(tile))>=0x0fff0000){*c->currentImage=tile-0x0fff0000u;DrawImage(c,*c->currentImage,x,y);}
                    else DrawOverlayTile(c,tile,x,y);
                }
                ++columns;x+=c->scan->tileX[2]+2u;c->scan->column=c->scan->column+1u;
            }while(((int32_t)(columns))<=((int32_t)(c->scan->visibleColumns+6u)));
            ystep=c->scan->tileY[3];origin=c->scan->startX;
        }
        y+=ystep;++rows;c->scan->row=c->scan->row+1u;
    }while(((int32_t)(rows))<((int32_t)(c->scan->visibleRows+14u)));
}

static void GroundStep(void *data) { CityDrawGround(data); }
static void OverlayStep(void *data) { CityDrawOverlayGround(data); }
void CityRenderBindGround(CityRenderOperations *ops,
    CityGroundContext *ground)
{
    ops->drawBase=GroundStep;
    ops->drawOverlayBase=OverlayStep;
    ops->passUserData[CityPassBase]=ground;
    ops->passUserData[CityPassOverlayBase]=ground;
}
