#include "map/TerrainFlags.h"
#include "rendering/CityTop.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "rendering/OverlayIds.h"
#include "rendering/UpperSpriteDraw.h"
#include "core/StaticObjects.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
_Static_assert(offsetof(BuildingRecord,houseDiseaseState)==0x87,"native warning byte");

static int32_t S(uint32_t bits){return (int32_t)bits;}
static void DrawTop(CityTopContext *c,int32_t image,int32_t x,int32_t y){const UpperSpriteDrawContext top={c->draw->images,c->draw->imagePixels,*c->draw->imageCount,c->draw->clip,c->draw->surfacePixels,c->draw->pitchBytes,*c->draw->tint,&c->draw->state->source.pixels};(void)ImageDrawIsometricTop(&top,image,x,y);}

static int32_t BuildingId(CityTopContext *c,uint32_t tile)
{
    return (int16_t)((uint16_t)c->ground->buildingIds[tile]);
}
static int NeighborOccludes(CityTopContext *c,uint32_t tile)
{

    int32_t building;
    int32_t id;
    if(S(tile)>=0x0fff0000)return 0;
    building=BuildingId(c,tile);
    if(((uint16_t)c->ground->buildings[building].buildingType)==Pyramid && (c->ground->buildings[building].pyramidWorkColumn)!=0 &&
       ((uint32_t)c->ground->buildings[building].originX)!=0 && (c->ground->buildings[building].pyramidRamp1Height)<=3)return 1;
    id=(int16_t)((uint16_t)c->ground->walkerIds[tile]);
    while(id>0){

        if(c->ground->walkers[id].isGhost==0){
            switch(c->ground->walkers[id].type){
            case Charioteer:case EnemyChariot:case BarbarianChariot:case EgyptianChariot:case KingdomSoldier:return 1;
            default:break;
            }
        }
        id=(int16_t)(uint16_t)c->ground->walkers[id].nextWalkerIdOnSameTile;
    }
    return 0;
}
static int UpperIsOccluded(CityTopContext *c,uint32_t gridIndex,uint32_t alternate)
{
    const uint32_t *const above=&c->ground->cells[gridIndex-CityCellAboveLeft];
    const uint32_t first=alternate?above[0]:above[1],second=alternate?above[1]:above[2];
    if(NeighborOccludes(c,first))return 1;
    return NeighborOccludes(c,second);
}
static int FootprintPosition(CityTopContext *c,uint32_t footprint,uint32_t x,uint32_t y,uint32_t *outX,uint32_t *outY)
{
    switch(footprint){
    case 0:*outX=x;*outY=y;return 1;
    case 1:*outY=y-(c->ground->scan->tileY[3]);*outX=x+(c->ground->scan->tileX[3])+1u;return 1;
    case 2:*outY=y-(c->ground->scan->tileY[2]);*outX=x+(c->ground->scan->tileX[2])+2u;return 1;
    case 3:*outY=y-(c->ground->scan->tileY[1]);*outX=x+(c->ground->scan->tileX[1])+3u;return 1;
    case 4:*outY=y-(c->ground->scan->tileY[0]);*outX=x+(c->ground->scan->tileX[0])+4u;return 1;
    case 5:*outY=y-(c->ground->scan->tileY[0])-(c->ground->scan->tileY[3]);*outX=x+(c->ground->scan->tileX[0])+(c->ground->scan->tileX[3])+5u;return 1;
    default:return 0;
    }
}
static void BaseExtras(CityTopContext *c,int32_t building,uint32_t x,uint32_t y)
{
    uint32_t direction;
    uint16_t state,type;
    if(((uint16_t)c->ground->buildings[building].buildingType)==Sphinx){
        direction=(*c->orientation);
        if(direction==WalkerDirectionBottom||direction==WalkerDirectionRight){state=((uint16_t)c->ground->buildings[building].subtype);if(state==0||state==3)c->operations->drawSphinxSpots(c->operations->userData,x,y);}
        else if(direction==WalkerDirectionTop||direction==WalkerDirectionLeft){state=((uint16_t)c->ground->buildings[building].subtype);if(state==2||state==5)c->operations->drawSphinxSpots(c->operations->userData,x,y);}
    }
    type=((uint16_t)c->ground->buildings[building].buildingType);
    if(type==SmallObelisk||type==LargeObelisk)c->operations->drawObelisk(c->operations->userData,building,x,y);
    if(((uint16_t)c->ground->buildings[building].buildingType)==SunTemple&&((uint16_t)c->ground->buildings[building].subtype)==0){c->operations->drawSunTempleBlocks(c->operations->userData,building,x,y);c->operations->drawSunTempleSpots(c->operations->userData,x,y);}
    if(((uint16_t)c->ground->buildings[building].buildingType)==AlexandriaLibrary){
        direction=(*c->orientation);
        if((direction==0&&((uint16_t)c->ground->buildings[building].subtype)==6)||(direction==2&&((uint16_t)c->ground->buildings[building].subtype)==5)||
           (direction==4&&((uint16_t)c->ground->buildings[building].subtype)==7)||(direction==6&&((uint16_t)c->ground->buildings[building].subtype)==8))c->operations->drawLibrarySpots(c->operations->userData,x,y);
    }
    if(((uint16_t)c->ground->buildings[building].buildingType)==Caesareum&&((uint16_t)c->ground->buildings[building].subtype)==0)c->operations->drawCaesareumSpots(c->operations->userData,x,y);
    type=((uint16_t)c->ground->buildings[building].buildingType);
    if((type==SmallRoyalTomb||type==MediumRoyalTomb||type==GrandRoyalTomb||type==LargeRoyalTomb)&&(c->ground->buildings[building].complexProgressFlags)!=0&&
       c->ground->walkers[c->ground->buildings[building].monumentWorkerId].direction==WalkerDirectionArrived)c->operations->drawRoyalTombSpots(c->operations->userData,x,y,building);
    if(((uint16_t)c->ground->buildings[building].buildingType)==Lighthouse&&((uint16_t)c->ground->buildings[building].subtype)==0)c->operations->drawLighthouseSpots(c->operations->userData,x,y);
}
static void DrawBase(CityTopContext *c,uint32_t tile,uint32_t index,uint32_t alternate,uint32_t x,uint32_t y,uint32_t *extra)
{
    int32_t building=BuildingId(c,tile);
    uint32_t footprint,image,px,py,direction;
    uint16_t type;
    if(building!=0&&(c->ground->buildings[building].demolitionMarked)!=0)(*c->ground->tint)=0xf863;
    footprint=(c->ground->footprints[tile])&15u;image=(c->ground->images[tile]);(*c->ground->currentImage)=image;
    type=((uint16_t)c->ground->buildings[building].buildingType);
    if(type==Pyramid){*extra=32;c->operations->drawPyramid(c->operations->userData,image,x,y,building);}
    else if(type==AbuSimbel){
        *extra=80;
        if((footprint!=0||((c->ground->terrain[tile])&TerrainMaskNotClear)!=0||!UpperIsOccluded(c,index,alternate))&&
           FootprintPosition(c,footprint,x,y,&px,&py))DrawTop(c,image,px,py);
        direction=(*c->orientation);
        if(((direction==WalkerDirectionTop||direction==WalkerDirectionBottom)&&((uint16_t)c->ground->buildings[building].subtype)==0)||
           ((direction==WalkerDirectionRight||direction==WalkerDirectionLeft)&&((uint16_t)c->ground->buildings[building].subtype)==1)){
            c->operations->drawAbuSimbel(c->operations->userData,building,x,y);c->operations->drawAbuSimbelSpots(c->operations->userData,x,y);
        }
    }else{
        if(S(image)>=S(SpriteGroupFirstImage(c->animations->groups,743)+48u)&&S(image)<S(SpriteGroupFirstImage(c->animations->groups,743)+72u)){
            ImageDraw(c->draw,image,x,y-150u);DrawTop(c,(*c->ground->currentImage),x,y-150u);
        }else{
            if((footprint!=0||((c->ground->terrain[tile])&TerrainMaskNotClear)!=0||!UpperIsOccluded(c,index,alternate))&&
               FootprintPosition(c,footprint,x,y,&px,&py)){
                DrawTop(c,image,px,py);
                if(footprint==2&&(uint8_t)c->operations->isFarm(c->operations->userData,building)!=0){
                    FootprintPosition(c,2,x,y,&px,&py);c->operations->drawFarm(c->operations->userData,building,px,py,1);
                }
            }
            if((c->ground->buildings[building].houseSize)!=0){
                if((c->ground->buildings[building].houseDiseaseState)==1)ImageDraw(c->draw,SpriteGroupFirstImage(c->animations->groups,366),x+18u,y-32u);
                if((c->ground->buildings[building].houseSize)!=0&&(c->ground->buildings[building].houseDiseaseState)==2)ImageDraw(c->draw,SpriteGroupFirstImage(c->animations->groups,742),x+18u,y-32u);
            }
        }
    }
    BaseExtras(c,building,x,y);
    (*c->ground->tint)=0;
}

static void DetailAnimation(CityTopContext *c,uint32_t image,uint32_t frames,int32_t building,uint32_t footprint,uint32_t x,uint32_t y,int resetTint)
{
    uint32_t base,variant,group,px,py,top,height,left,chosen;
    const SpriteImageRecordContext *record;
    int32_t actor;
    static const int32_t offsets[16]={132,-7,115,25,60,20,49,-4,152,-13,123,16,65,14,38,-12};
    switch((int16_t)((uint16_t)c->ground->buildings[building].buildingType)){
    case Granary:case GranaryUp:
        base=SpriteGroupFirstImage(c->animations->groups,624);BuildingDrawSpriteAtOffset(c->animations,base-1u+frames,x,y,113,3);break;
    case StorageYard:case StorageYardUp:
        base=SpriteGroupFirstImage(c->animations->groups,628);BuildingDrawSpriteAtOffset(c->animations,base-1u+frames,x,y,22,24);
        base=SpriteGroupFirstImage(c->animations->groups,351);ImageDraw(c->draw,base+17u,x-4u,y-42u);break;
    case WaterLift:
        base=SpriteGroupFirstImage(c->animations->groups,547);variant=(image-base)&3u;
        switch(variant){
        case 0:group=578;px=4;py=0;break;
        case 1:group=579;px=3;py=0xfffffffeu;break;
        case 2:group=580;px=12;py=0;break;
        default:group=581;px=15;py=6;break;
        }
        base=SpriteGroupFirstImage(c->animations->groups,group);BuildingDrawSpriteAtOffset(c->animations,base-1u+frames,x,y,px-8u+(c->ground->scan->tileX[3])*2u,py+(c->ground->scan->tileY[3]));break;
    case Dock:case DockUp:
        actor=(int16_t)((uint16_t)c->ground->buildings[building].boatWalkerId);base=SpriteGroupFirstImage(c->animations->groups,546);variant=(image-base)&3u;chosen=(variant-1u)&3u;
        group=632;
        if(actor!=0&&c->ground->walkers[actor].actionState==TradeShipActionDocked){variant+=4;group=633;if(S(frames)>20)frames=20;}
        base=SpriteGroupFirstImage(c->animations->groups,group);
        BuildingDrawSpriteAtOffset(c->animations,base+chosen-4u+frames*4u,x,y,offsets[variant*2u],offsets[variant*2u+1u]);break;
    case Shipwright:BuildingDrawShipwrightAnimation(c->animations,image,frames,x,y,((uint16_t)c->ground->buildings[building].boatWalkerId));break;
    case FishingWharf:BuildingDrawFishingWharfAnimation(c->animations,image,frames,x,y,(int16_t)((uint16_t)c->ground->buildings[building].boatWalkerId));break;
    case GoldMine:case GemstoneMine:case CopperMine:BuildingDrawMineAnimation(c->animations,image,frames,x,y);break;
    case StoneQuarry:case LimestoneQuarry:case GraniteQuarry:case SandstoneQuarry:BuildingDrawQuarryAnimation(c->animations,image,frames,x,y);break;
    case Bandstand:BuildingDrawBandstandAnimation(c->animations,image,frames,x,y);break;
    case Conservatory:BuildingDrawConservatoryAnimation(c->animations,image,frames,x,y);break;
    case Booth:BuildingDrawBoothAnimation(c->animations,image,frames,x,y);break;
    case Pavilion:BuildingDrawPavilionAnimation(c->animations,image,frames,x,y);break;
    case DanceSchool:BuildingDrawDanceSchoolAnimation(c->animations,image,frames,x,y);break;
    default:
        if(footprint>5)break;
        record=SpriteImageRecord(c->draw->images,*c->draw->imageCount,(int32_t)image);top=(uint32_t)(int32_t)(int16_t)(uint16_t)record->spriteOffsetY;
        record=SpriteImageRecord(c->draw->images,*c->draw->imageCount,(int32_t)image);height=(uint32_t)(int32_t)(int16_t)(uint16_t)record->height;
        py=top-height;
        switch(footprint){
        case 0:py+=y+30u;break;
        case 1:py=py-(c->ground->scan->tileY[3])+y+60u;break;
        case 2:py=py-(c->ground->scan->tileY[2])+y+90u;break;
        case 3:py=py-(c->ground->scan->tileY[1])+y+120u;break;
        case 4:py=py-(c->ground->scan->tileY[0])+y+150u;break;
        default:py=py-(c->ground->scan->tileY[0])-(c->ground->scan->tileY[3])+y+180u;break;
        }
        record=SpriteImageRecord(c->draw->images,*c->draw->imageCount,(int32_t)image);left=(uint32_t)(int32_t)(int16_t)(uint16_t)record->spriteOffsetX;
        ImageDraw(c->draw,image+frames,x+left,py);break;
    }
    if(resetTint)(*c->ground->tint)=0;
    (void)building;
}
static void DrawDetail(CityTopContext *c,uint32_t tile,uint32_t x,uint32_t y)
{
    uint32_t image,index,frames,footprint;
    int32_t building;
    uint16_t type,state;
    uint8_t edge;
    if(((c->ground->terrain[tile])&(TerrainFlagWater|TerrainFlagRoad))==(TerrainFlagWater|TerrainFlagRoad)&&(c->sprites[tile])!=0){
        ImageDraw(c->draw,(uint32_t)(c->sprites[tile])-1u+SpriteGroupFirstImage(c->animations->groups,560),x,y-(c->ground->scan->tileY[2]));return;
    }
    image=(c->ground->images[tile]);index=S(image)<S((*c->draw->imageCount))?image:0;
    if((uint16_t)c->draw->images[index].animationFrames==0){
        building=BuildingId(c,tile);edge=(c->ground->propertyFlags[tile]);type=((uint16_t)c->ground->buildings[building].buildingType);
        if(type==Fort){
            if(edge&0x40){
                state=((uint16_t)c->ground->buildings[building].subtype);
                if(state==Charioteer){ImageDraw(c->draw,SpriteGroupFirstImage(c->animations->groups,335)+3u,x+93u,y-20u);tile=(c->ground->scan->tile);}
                else if(state==Infantry){ImageDraw(c->draw,SpriteGroupFirstImage(c->animations->groups,335)+4u,x+93u,y-20u);tile=(c->ground->scan->tile);}
                else if(state==Archer){ImageDraw(c->draw,SpriteGroupFirstImage(c->animations->groups,335)+2u,x+93u,y-20u);tile=(c->ground->scan->tile);}
            }
        }else if(type==GatehouseUp){if(edge&0x40){c->operations->drawTempleAnnex(c->operations->userData,building,x,y);tile=(c->ground->scan->tile);}}
        else if(type==Granary||type==GranaryUp){c->operations->drawGranaryStores(c->operations->userData,building,tile,x,y);tile=(c->ground->scan->tile);}
    }else{
        if(((c->ground->propertyFlags[tile])&0x40)==0)return;
        building=BuildingId(c,tile);
        if(building!=0&&(c->ground->buildings[building].demolitionMarked)!=0)(*c->ground->tint)=0xf863;
        type=((uint16_t)c->ground->buildings[building].buildingType);
        if(type==Granary||type==GranaryUp){c->operations->drawGranaryStores(c->operations->userData,building,tile,x,y);tile=(c->ground->scan->tile);}
        type=((uint16_t)c->ground->buildings[building].buildingType);
        if(type==Dock)image=(c->ground->images[tile]);
        if(type==StorageYard||type==StorageYardUp){ImageDraw(c->draw,SpriteGroupFirstImage(c->animations->groups,351)+17u,x-4u,y-42u);tile=(c->ground->scan->tile);}
        frames=c->operations->animationOffset(c->operations->userData,image,tile);
        if(S(frames)>0){
            index=S(image)<S((*c->draw->imageCount))?image:0;
            if(S(frames)>(int16_t)(uint16_t)c->draw->images[index].animationFrames){
                index=S(image)<S((*c->draw->imageCount))?image:0;frames=(uint32_t)(int32_t)(int16_t)(uint16_t)c->draw->images[index].animationFrames;
            }
            tile=(c->ground->scan->tile);footprint=(c->ground->footprints[tile])&15u;
            if((uint8_t)c->operations->isFloodplainFarm(c->operations->userData,building)!=0){NativeFloodplainFarmNoop();(*c->ground->tint)=0;}
            else DetailAnimation(c,image,frames,building,footprint,x,y,1);
        }else (*c->ground->tint)=0;
        tile=(c->ground->scan->tile);
    }
    if((c->ground->propertyFlags[tile])&0x40)c->operations->drawBuildingDetails(c->operations->userData,BuildingId(c,tile),x,y);
}

void CityDrawTop(CityTopContext *c,uint32_t actorParameter)
{
    uint32_t y=(c->ground->scan->startY)-(c->ground->scan->tileY[3])*9u,alternate=0,rows=0,extra=4;
    uint32_t x,row,column,step,index,tile,iteration;
    int32_t id;
    (*c->passSequence)=(uint16_t)((*c->passSequence)+1u);
    (c->ground->scan->row)=(c->ground->scan->cameraRow)-8u;
    if(S((c->ground->scan->visibleRows)+18u)<=0)return;
    do{
        if(S((c->ground->scan->row))>=0&&S((c->ground->scan->row))<457){
            x=(c->ground->scan->startX);if(alternate)x=x-(c->ground->scan->tileX[3])-1u;
            step=(c->ground->scan->tileX[2]);(c->ground->scan->column)=(c->ground->scan->cameraColumn)-4u;x+=(0xfffffffeu-step)*4u;
            row=(c->ground->scan->row);iteration=0;
            if(S((c->ground->scan->visibleColumns)+6u)>=0)do{
                column=(c->ground->scan->column);
                if(S(column)>=0&&S(column)<231){
                    index=row*CityCellsPerRow+column;tile=(c->ground->cells[index]);(c->ground->scan->tile)=tile;
                    if(S(tile)<0x0fff0000&&(((*c->ground->overlay)!=OverlayHideCliffs&&(*c->ground->alternateOverlay)==0)||
                       ((c->ground->terrain[tile])&TerrainMaskMonumentRock)!=TerrainMaskMonumentRock)&&((c->ground->propertyFlags[tile])&0x40)){
                        DrawBase(c,tile,index,alternate,x,y,&extra);row=(c->ground->scan->row);step=(c->ground->scan->tileX[2]);
                    }
                }
                ++iteration;(c->ground->scan->column)=(c->ground->scan->column)+1u;x+=step+2u;
            }while(S(iteration)<=S((c->ground->scan->visibleColumns)+6u));

            /* Actors whose terrain has any bit in the native priority mask. */
            x=(c->ground->scan->startX);if(alternate)x=x-(c->ground->scan->tileX[3])-1u;
            x+=(0xfffffffeu-step)*4u;column=(c->ground->scan->cameraColumn)-4u;(c->ground->scan->column)=column;iteration=0;
            if(S((c->ground->scan->visibleColumns)+6u)>=0)do{
                if(S(column)>=0&&S(column)<231){
                    tile=(c->ground->cells[row*CityCellsPerRow+column]);(c->ground->scan->tile)=tile;
                    if(S(tile)<0x0fff0000&&((c->ground->terrain[tile])&TerrainMaskNotClear)!=0){
                        id=(int16_t)((uint16_t)c->ground->walkerIds[tile]);
                        while(id>0){

                            if(c->ground->walkers[id].isGhost==0&&(uint16_t)c->ground->walkers[id].monumentWalkMode==0){
                                c->operations->drawWalker(c->operations->userData,id,x,y,actorParameter);column=(c->ground->scan->column);row=(c->ground->scan->row);
                            }
                            id=(int16_t)(uint16_t)c->ground->walkers[id].nextWalkerIdOnSameTile;
                        }
                    }
                }
                ++iteration;++column;(c->ground->scan->column)=column;x+=(c->ground->scan->tileX[2])+2u;
            }while(S(iteration)<=S((c->ground->scan->visibleColumns)+6u));

            /* Building upper animation and state overlays. */
            x=(c->ground->scan->startX);if(alternate)x=x-(c->ground->scan->tileX[3])-1u;
            x+=(0xfffffffeu-(c->ground->scan->tileX[2]))*4u;(c->ground->scan->column)=(c->ground->scan->cameraColumn)-4u;iteration=0;
            if(S((c->ground->scan->visibleColumns)+6u)>=0)do{
                column=(c->ground->scan->column);
                if(S(column)>=0&&S(column)<231){
                    tile=(c->ground->cells[c->ground->scan->row*CityCellsPerRow+column]);(c->ground->scan->tile)=tile;
                    if(S(tile)<0x0fff0000)DrawDetail(c,tile,x,y);
                }
                ++iteration;(c->ground->scan->column)=(c->ground->scan->column)+1u;x+=(c->ground->scan->tileX[2])+2u;
            }while(S(iteration)<=S((c->ground->scan->visibleColumns)+6u));

            /* Complementary actors follow the upper building pass. */
            x=(c->ground->scan->startX);if(alternate)x=x-(c->ground->scan->tileX[3])-1u;
            x+=(0xfffffffeu-(c->ground->scan->tileX[2]))*4u;column=(c->ground->scan->cameraColumn)-4u;row=(c->ground->scan->row);(c->ground->scan->column)=column;iteration=0;
            if(S((c->ground->scan->visibleColumns)+6u)>=0)do{
                if(S(column)>=0&&S(column)<231){
                    tile=(c->ground->cells[row*CityCellsPerRow+column]);(c->ground->scan->tile)=tile;
                    if(S(tile)<0x0fff0000&&((c->ground->terrain[tile])&TerrainMaskNotClear)==0){
                        id=(int16_t)((uint16_t)c->ground->walkerIds[tile]);
                        while(id>0){

                            if(c->ground->walkers[id].isGhost==0&&(uint16_t)c->ground->walkers[id].monumentWalkMode==0){
                                c->operations->drawWalker(c->operations->userData,id,x,y,actorParameter);column=(c->ground->scan->column);row=(c->ground->scan->row);
                            }
                            id=(int16_t)(uint16_t)c->ground->walkers[id].nextWalkerIdOnSameTile;
                        }
                    }
                }
                x+=(c->ground->scan->tileX[2])+2u;++iteration;++column;(c->ground->scan->column)=column;
            }while(S(iteration)<=S((c->ground->scan->visibleColumns)+6u));
        }
        alternate=!alternate;y+=(c->ground->scan->tileY[3]);++rows;(c->ground->scan->row)=(c->ground->scan->row)+1u;
    }while(S(rows)<S((c->ground->scan->visibleRows)+extra+14u));
}

static void TopStep(void *data,int32_t selection)
{
    CityDrawTop(data,(uint32_t)selection);
}
void CityRenderBindTop(CityRenderOperations *ops,
    CityTopContext *context)
{
    ops->drawTop=TopStep;
    ops->passUserData[CityPassTop]=context;
}

void CityTopDrawTypeAnimation(CityTopContext *c,int32_t image,uint32_t frame,int32_t building,uint32_t footprint,int32_t x,int32_t y)
{
 DetailAnimation(c,(uint32_t)image,frame,building,footprint,(uint32_t)x,(uint32_t)y,0);
}
