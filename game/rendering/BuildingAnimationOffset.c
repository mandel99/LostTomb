#include "rendering/BuildingAnimationOffset.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerMotionIds.h"

static int32_t ImageIndex(const BuildingAnimationOffsetContext *c,
    int32_t image)
{return image<c->imageCount?image:0;}

static int32_t AdvanceSprite(BuildingAnimationOffsetContext *c,
    int32_t image,int32_t tile,int32_t sprite)
{
    const int32_t indexed=ImageIndex(c,image);
    const SpriteImageRecordContext *const record=&c->images[indexed];
    if(c->animationShouldAdvance[record->animationSpeedId]==0)return sprite&0x7f;
    int32_t direction=WalkerDirectionTop,frame;
    if(record->animationCanReverse!=0) {
        direction=(sprite&0x80)!=0;frame=sprite&0x7f;
        if(direction==WalkerDirectionTop) {
            ++frame;
            if(frame>c->images[indexed].animationFrames) {
                frame=c->images[indexed].animationFrames;direction=WalkerDirectionTopRight;
            }
        } else {
            --frame;
            if(frame<1) {frame=1;direction=WalkerDirectionTop;}
        }
    } else {
        frame=sprite+1;
        if(frame>c->images[indexed].animationFrames)frame=1;
    }
    c->sprites[tile]=(uint8_t)(frame|(direction?0x80:0));
    return frame;
}

static int32_t WorkersThenAdvance(BuildingAnimationOffsetContext *c,
    int32_t workers,int32_t image,int32_t tile,int32_t sprite)
{return workers>0?AdvanceSprite(c,image,tile,sprite):0;}

static int32_t SpecialType(int32_t type)
{
    if(type>=110&&type<=Potter)return 1;
    switch(type) {
    case SenetHouse:case Mortuary:case ScribalSchool:case Library:case Shipwright:case Jeweler:
    case CarpentersGuild:case BricklayersGuild:case VillagePalaceUp:case TownPalaceUp:case CityPalace:case CattleRanch:
    case PapyrusMaker:case Brickworks:case ChariotMaker:case Zoo:case ArtisansGuild:case LampMaker:case PaintMaker:return 1;
    default:return 0;
    }
}

static int32_t ListedWorkerType(int32_t type)
{
    switch(type) {
    case PoliceStation:case ArchitectPost:case Bazaar:case BazaarUp:case StorageYard:case StorageYardUp:case Dock:case DockUp:
    case GoldMine:case CopperMine:case GemstoneMine:case StoneQuarry:case SandstoneQuarry:case LimestoneQuarry:case GraniteQuarry:
    case WoodCutter:case ClayPit:case Conservatory:case DanceSchool:case JugglerSchool:case BullfightSchool:case Granary:case GranaryUp:return 1;
    default:return 0;
    }
}

/* Complete typed C translation of Pharaoh.exe 0x0040F2C0. */
int32_t BuildingAnimationOffset(
    BuildingAnimationOffsetContext *c,int32_t image,int32_t tile)
{
    int32_t buildingId=c->buildingIds[tile];
    int32_t sprite=c->sprites[tile];
    if(buildingId==0)return AdvanceSprite(c,image,tile,sprite);
    const BuildingTypeRecord *b=&c->buildings[buildingId];
    int32_t workers=b->numWorkers;
    if(c->isFloodplainFarm(c->userData,buildingId)!=0)
        return workers>0?AdvanceSprite(c,image,tile,sprite):0;
    int32_t type=b->buildingType;
    if(type==LampMaker) {
        return workers>0&&b->loadsStored>0&&b->secondaryInputStock>0?
            AdvanceSprite(c,image,tile,sprite):0;
    }
    if(type==Well) {
        const int32_t water=c->housesWaterInRadius(c->userData,
            buildingId,2);
        return water==1||water==2?0:1;
    }
    if(type==WaterSupply||type==WaterLift)
        return workers>0&&b->farmWaterAccess!=0?
            AdvanceSprite(c,image,tile,sprite):0;
    const int32_t palace=c->isPalace(c->userData,buildingId);
    if(palace==0&&SpecialType(type)) {
        if(c->cheatAllowAll!=0)
            return WorkersThenAdvance(c,workers,image,tile,sprite);
        int32_t allowEmpty=0;
        if(type==Shipwright) {
            const uint16_t order=(uint16_t)b->runtimeValueB4;
            if((order&0xf000u)==0x1000u&&(order&0x0fffu)==25u)
                allowEmpty=1;
        }
        if(b->loadsStored<=0&&allowEmpty==0)return 0;
        if((type==Brickworks||type==Zoo)&&b->secondaryInputStock<=0)return 0;
        return WorkersThenAdvance(c,workers,image,tile,sprite);
    }
    if(ListedWorkerType(type))
        return WorkersThenAdvance(c,workers,image,tile,sprite);
    if(type==SenetHouse||(type==Zoo&&palace!=0))
        return WorkersThenAdvance(c,workers,image,tile,sprite);
    if(type==Booth||type==Bandstand||type==Pavilion) {
        buildingId=c->mainBuilding(c->userData,buildingId);
        b=&c->buildings[buildingId];
        if(b->numWorkers<=0)return 0;
        const uint8_t show=type==Booth?b->runtimeValueA7:
            type==Bandstand?b->runtimeValueA8:b->templeUpgrade;
        return show!=0?AdvanceSprite(c,image,tile,sprite):0;
    }
    if(type==Sphinx)return AdvanceSprite(c,image,tile,sprite);
    if(type==Lighthouse)return b->monumentStage==9?
        AdvanceSprite(c,image,tile,sprite):0;
    if(workers>0||c->models[type].laborers==0)
        return AdvanceSprite(c,image,tile,sprite);
    return 0;
}
