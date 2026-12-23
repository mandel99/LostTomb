#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "map/SurfaceTiles.h"
#include "building/BuildingTypeIds.h"
#include "core/MemoryStrings.h"
#include "building/BuildingStateIds.h"

static const int32_t stage5Offsets[256]={
    13,13,13,13,13,13,13,5,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,7,13,13,6,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,6,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    1,13,13,13,13,13,13,13,13,13,13,13,0,13,0,11,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,6,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,6,
    13,3,13,13,13,13,13,4,13,13,13,13,13,13,13,4,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,10,
    13,13,13,13,13,13,13,4,13,13,13,13,13,13,13,4,
    13,2,13,2,13,13,13,9,13,2,13,2,0,8,0,12,
};
static const int32_t casingOffsets[256]={
    13,13,13,13,13,0,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,1,4,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,3,13,13,13,7,13,13,13,13,13,13,13,13,13,13,
    2,6,13,13,5,8,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,
};
static const int32_t neighborOffsets[8]={
    -228,-227,1,229,228,227,-1,-229,
};

uint32_t MapBuildingUndoCapture(MapBuildingUndo *c,int32_t building)
{
    if(building<=0)return 0;
    uint32_t found=0,count=0;*c->count=0;
    for(uint32_t i=0;i<525;++i){
        const int32_t value=c->ids[i];if(value)++count;if(value==building)found=1;
    }
    *c->count=count;if(found)return 0;
    for(uint32_t i=0;i<525;++i)if(!c->ids[i]){
        *c->count=count+1u;
        MemoryCopyForwardWords64(&c->live[building],&c->backup[i],264);
        c->ids[i]=(int16_t)(uint16_t)building;return 1;
    }
    *c->available=0;return 0;
}

void PyramidQueueSurfaceRefresh(MapSurfaceContext *c,int32_t building)
{
    const BuildingRecord *b=&c->buildings[building];
    if((int16_t)b->buildingType!=Pyramid)return;
    const uint32_t root=(uint32_t)building-(uint32_t)b->subtype;
    for(int32_t i=0;i<(int32_t)*c->pyramidQueueCount;++i)
        if(c->pyramidQueue[i]==root)return;
    if((int32_t)*c->pyramidQueueCount<4){
        c->pyramidQueue[*c->pyramidQueueCount]=root;++*c->pyramidQueueCount;
    }
}

void PyramidPublishSurfaceQueue(MapSurfaceContext *c)
{
    for(int32_t i=0;i<(int32_t)*c->pyramidQueueCount;++i){
        const BuildingRecord *b=&c->buildings[c->pyramidQueue[i]];
        const int32_t category=b->pyramidSizeVariant;
        if(PyramidHasComplexTemple((int32_t)*c->pyramidStyle,c->pyramidComplexOffsets,category)){
            const int32_t relative=(int32_t)((uint32_t)b->gridOffset+
                (uint32_t)c->pyramidComplexOffsets[category]-(uint32_t)c->map->origin);
            PyramidMapSegmentUpdate(c,relative%228,relative/228,4,0);
        }
    }
    *c->pyramidQueueCount=0;
}

uint8_t PyramidSetConstructionTileImage(MapSurfaceContext *c,
    int32_t building,uint32_t tile,int32_t stage,uint8_t action)
{
    const int32_t *table;uint32_t base,variants=1,mask=255,bits=0;
    (void)building;
    switch((uint32_t)stage-3u){
    case 0:base=c->groups[ImageGroupMonumentFloor].firstImage;table=(const int32_t *)c->pyramidStage3Offset;mask=0;break;
    case 1:
        if(action){
            c->imageIds[tile]=0;
            const int32_t relative=(int32_t)(tile-(uint32_t)c->map->origin),x=relative%228,y=relative/228;
            MapRefreshTrees(c,x,y,x,y);
            MapRefreshEmptyRegion(c,x,y,x,y,0,1);
            MapRefreshMeadow(c,x,y,x,y);
        }
        return action;
    case 2:base=c->groups[ImageGroupPyramidLayer].firstImage;table=stage5Offsets;variants=8;break;
    case 3:case 5:base=c->groups[ImageGroupPyramidCasing].firstImage;table=casingOffsets;mask=85;break;
    case 4:base=c->groups[ImageGroupPyramidCasingSecond].firstImage;table=casingOffsets;mask=85;break;
    case 6:base=c->groups[ImageGroupPyramidCasingThird].firstImage;table=casingOffsets;mask=85;break;
    case 7:base=c->groups[ImageGroupPyramidCasingFourth].firstImage;table=casingOffsets;mask=85;break;
    default:return 0;
    }
    for(uint32_t i=0;i<8;++i){
        const uint32_t at=tile+(uint32_t)neighborOffsets[((uint32_t)*c->orientation+i)&7u];
        const int32_t neighbor=PyramidEffectiveTileStage(c->buildings,c->buildingIds,at,
            *c->pyramidStyle,c->pyramidRegular,c->pyramidStyleFive);
        if(stage==5?(neighbor>=5 || !neighbor):neighbor>=0)bits|=1u<<i;
    }
    bits&=mask;c->imageIds[tile]=(uint32_t)table[bits]+base;
    if(bits==255u && variants>1u)c->imageIds[tile]+=c->random[tile]%variants;
    return 1;
}

/* Native004ED360, complete modes1..6; mode1 requires real render endpoints. */
static uint32_t Flags(const MapSurfaceContext *c,uint32_t cell){return (c->map->terrain[cell]);}
static int Outside(const MapSurfaceContext *c,uint32_t x,uint32_t y,uint32_t extra)
{
    uint32_t wy=(c->geometry->diamondYMin)+y+extra,wx=(c->geometry->diamondXMin)+x+extra;
    return (uint8_t)MapGridSizeReachesOutside(c->geometry,(int32_t)wx,(int32_t)wy,3)!=0;
}
static void Draw(MapSurfaceContext *c,uint32_t x,uint32_t y,uint32_t samples,uint32_t mask)
{
    int32_t sx,sy;uint32_t i;
    c->render->projectTile(c->render->userData,(int32_t)x,(int32_t)y,&sx,&sy);
    for(i=0;(int32_t)i<(int32_t)samples;++i){
        uint32_t yy=(c->previewOffsets[i][1])+(uint32_t)sy,xx=(c->previewOffsets[i][0])+(uint32_t)sx;
        c->render->drawMaskedSprite(c->render->userData,(int32_t)(c->groups[ImageGroupPlacementMask].firstImage),(int32_t)xx,(int32_t)yy,mask);
    }
}
static void TerrainOr(MapSurfaceContext *c,uint32_t cell)
{
    (c->map->terrain[cell] = Flags(c,cell)|TerrainFlagMonumentSite);
    (c->map->terrain[cell+1u] = (c->map->terrain[cell+1u])|TerrainFlagMonumentSite);
    (c->map->terrain[cell+228u] = (c->map->terrain[cell+228u])|TerrainFlagMonumentSite);
    (c->map->terrain[cell+229u] = (c->map->terrain[cell+229u])|TerrainFlagMonumentSite);
}
static void TerrainAnd(MapSurfaceContext *c,uint32_t cell)
{
    (c->map->terrain[cell] = Flags(c,cell)&(TerrainMaskKeptOnClear|TerrainFlagWater));
    (c->map->terrain[cell+1u] = (c->map->terrain[cell+1u])&(TerrainMaskKeptOnClear|TerrainFlagWater));
    (c->map->terrain[cell+228u] = (c->map->terrain[cell+228u])&(TerrainMaskKeptOnClear|TerrainFlagWater));
    (c->map->terrain[cell+229u] = (c->map->terrain[cell+229u])&(TerrainMaskKeptOnClear|TerrainFlagWater));
}
static int Missing(MapSurfaceContext *c,uint32_t cell,uint32_t Code)
{
    if((c->buildingIds[cell]))return 0;
    (c->pyramidPlacement->missingTile = cell);(c->pyramidPlacement->missingType = Code);return 1;
}
static int Matches(MapSurfaceContext *c,uint32_t cell)
{
    if((uint32_t)(int32_t)(c->buildingIds[cell])!=(c->pyramidPlacement->targetBuilding))return 0;
    (c->pyramidPlacement->found = 1);return 1;
}
_Static_assert((TerrainMaskNotClearOrFloodplain&~(uint32_t)(TerrainFlagTree|TerrainFlagShrub))==0xeeffd76eu &&
    ~(uint32_t)(TerrainFlagWater|TerrainFlagGroundwater|TerrainFlagDeepWater)==0xfbffff7bu &&
    ~(uint32_t)(TerrainFlagWater|TerrainFlagGroundwater|TerrainFlagDeepWater|TerrainFlagBuilding|
        TerrainFlagMonumentSite)==0xebffff73u, "native pyramid segment masks");
void PyramidMapSegmentUpdate(MapSurfaceContext *c,int32_t inputX,int32_t inputY,int32_t mode,uint32_t mask)
{
    uint32_t x=(uint32_t)inputX,y=(uint32_t)inputY,base=(c->map->origin),cell=base+y*228u+x;
    uint32_t reject=TerrainMaskNotClearOrFloodplain&~(uint32_t)(TerrainFlagTree|TerrainFlagShrub),
        terminal=~(uint32_t)(TerrainFlagWater|TerrainFlagGroundwater|TerrainFlagDeepWater),samples,value,record;
    (c->pyramidPlacement->found = 0);(c->pyramidPlacement->step = 1);(c->pyramidPlacement->size = 2);
    (c->pyramidPlacement->terminalTile = 0);(c->pyramidPlacement->span = 0);(c->pyramidPlacement->missingTile = 0);
    (c->pyramidPlacement->anchorTile = cell);(c->pyramidPlacement->missingType = 0);
    if(mode==3||mode==4||mode==5||mode==6){reject&=~(uint32_t)TerrainFlagBuilding;terminal&=~(uint32_t)(TerrainFlagBuilding|TerrainFlagMonumentSite);}
    if(Outside(c,x,y,0)||Outside(c,x,y,1))return;
    if(((c->map->terrain[cell+1u])&reject)||((c->map->terrain[cell+228u])&reject)||((c->map->terrain[cell+229u])&reject))return;
    samples=(*c->previewCount);
    if(mode==1)Draw(c,x,y,samples,mask);
    else if(mode==2){
        TerrainOr(c,cell);value=(c->groups[ImageGroupMonumentFloor].firstImage);
        (c->imageIds[cell] = value);(c->imageIds[cell+1u] = value);
        (c->imageIds[cell+228u] = value);(c->imageIds[cell+229u] = value);
    }else if(mode==3){if(Missing(c,cell,MortuaryTemple))return;}
    else if(mode==4){
        if(!(c->buildingIds[cell])){
            (c->map->terrain[cell] = Flags(c,cell)|TerrainFlagMonumentSite);
            (c->map->terrain[cell+1u] = (c->map->terrain[cell+1u])|TerrainFlagMonumentSite);
            (c->map->terrain[cell+228u] = (c->map->terrain[cell+228u])|TerrainFlagMonumentSite);
            record=(c->map->terrain[cell+229u])|TerrainFlagMonumentSite;value=(c->groups[ImageGroupMonumentFloor].firstImage);
            (c->imageIds[cell] = value);(c->imageIds[cell+1u] = value);(c->imageIds[cell+228u] = value);
            (c->map->terrain[cell+229u] = record);(c->imageIds[cell+229u] = value);
        }
    }else if(mode==5){
        record=(uint32_t)(int32_t)(c->buildingIds[cell]);
        if(record){MapBuildingUndoCapture(c->undo,(int32_t)record);(*c->snapshotCalls = (*c->snapshotCalls)+1u);(c->buildings[record].state = BuildingStateDeletedByPlayer);}
        else TerrainAnd(c,cell);
    }else if(mode==6){if(Matches(c,cell))return;}
    cell+=(c->pyramidPlacement->step)*2u;x+=2u;
    if(Outside(c,x,y,0))return;
    for(;;){
        if(Outside(c,x,y,1))return;
        if(((c->map->terrain[cell+1u])&reject)||((c->map->terrain[cell+228u])&reject)||((c->map->terrain[cell+229u])&reject))break;
        if(mode==1)Draw(c,x,y,samples,mask);
        else if(mode==2)TerrainOr(c,cell);
        else if(mode==4){if(!(c->buildingIds[cell]))TerrainOr(c,cell);}
        else if(mode==3){if(Missing(c,cell,Causeway))return;}
        else if(mode==5){
            record=(uint32_t)(int32_t)(c->buildingIds[cell]);
            if(record){MapBuildingUndoCapture(c->undo,(int32_t)record);(*c->snapshotCalls = (*c->snapshotCalls)+1u);(c->buildings[record].state = BuildingStateDeletedByPlayer);}
            else TerrainAnd(c,cell);
        }else if(mode==6){if(Matches(c,cell))return;}
        value=(c->pyramidPlacement->span)+1u;(c->pyramidPlacement->span = value);
        if((int32_t)value>20)return;
        if((int32_t)((c->geometry->diamondYMin)+y)>=(int32_t)(c->geometry->diamondYMax))return;
        cell+=(c->pyramidPlacement->step)*2u;x+=2u;
        if(Outside(c,x,y,0))return;
    }
    if(!(c->pyramidPlacement->span))return;
    value=(c->map->terrain[cell+1u]);
    if((value&terminal)||((c->map->terrain[cell+228u])&reject))return;
    record=(c->map->terrain[cell+229u]);
    if((record&terminal)||!(value&TerrainFlagWater)||!(record&TerrainFlagWater))return;
    if(Outside(c,x,y,0)||Outside(c,x,y,1))return;
    if(mode==1){samples=(*c->previewCount);Draw(c,x,(uint32_t)inputY,samples,mask);(c->pyramidPlacement->terminalTile = cell);return;}
    if(mode==2||(mode==4&&!(c->buildingIds[cell]))){
        value=Flags(c,cell);(c->pyramidPlacement->terminalTile = cell);(c->map->terrain[cell] = value|TerrainFlagMonumentSite);
        (c->map->terrain[cell+1u] = (c->map->terrain[cell+1u])|TerrainFlagMonumentSite);
        (c->map->terrain[cell+228u] = (c->map->terrain[cell+228u])|TerrainFlagMonumentSite);
        (c->map->terrain[cell+229u] = (c->map->terrain[cell+229u])|TerrainFlagMonumentSite);
        value=(c->groups[ImageGroupMonumentFloor].firstImage);(c->imageIds[cell] = value);(c->imageIds[cell+228u] = value);return;
    }
    if(mode==3){if(Missing(c,cell,ValleyTemple))return;}
    else if(mode==5){
        record=(uint32_t)(int32_t)(c->buildingIds[cell]);
        if(record){
            MapBuildingUndoCapture(c->undo,(int32_t)record);value=(*c->snapshotCalls)+1u;
            (c->pyramidPlacement->terminalTile = cell);(*c->snapshotCalls = value);(c->buildings[record].state = BuildingStateDeletedByPlayer);return;
        }
        value=Flags(c,cell)&(TerrainMaskKeptOnClear|TerrainFlagWater);(c->pyramidPlacement->terminalTile = cell);(c->map->terrain[cell] = value);
        (c->map->terrain[cell+1u] = (c->map->terrain[cell+1u])&(TerrainMaskKeptOnClear|TerrainFlagWater));
        (c->map->terrain[cell+228u] = (c->map->terrain[cell+228u])&(TerrainMaskKeptOnClear|TerrainFlagWater));
        (c->map->terrain[cell+229u] = (c->map->terrain[cell+229u])&(TerrainMaskKeptOnClear|TerrainFlagWater));return;
    }else if(mode==6){if(Matches(c,cell))return;}
    (c->pyramidPlacement->terminalTile = cell);
}
