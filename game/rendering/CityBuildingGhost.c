#include "core/NativeFunctionIds.h"
#include "rendering/CityBuildingGhost.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "building/BuildMenuIds.h"
#include "editor/EditorToolIds.h"
#include "map/OrientationIds.h"
#include "scenario/PlayerRecord.h"
/* Footprint byte 0x80: the road on this tile is paved. */
enum { FootprintPavedRoad = 0x80 };

_Static_assert(sizeof(GhostImageGroup)==8&&sizeof(GhostDrawQueueEntry)==16&&
    sizeof(GhostScreenOffset)==8&&offsetof(GhostMapObject,state)==24,
    "native image groups, deferred draw records, offsets and object BYTE");
static int32_t SignedBits(uint32_t v)
{ return v<=INT32_MAX?(int32_t)v:(int32_t)(v&INT32_MAX)-INT32_MAX-1; }
static int32_t PvAdd(int32_t a,int32_t b) { return SignedBits((uint32_t)a+(uint32_t)b); }
static int32_t PvSub(int32_t a,int32_t b) { return SignedBits((uint32_t)a-(uint32_t)b); }
static int32_t PvMul(int32_t a,int32_t b) { return SignedBits((uint32_t)a*(uint32_t)b); }
static int32_t Treasury(const CityBuildingGhostContext *c)
{ return c->cities[*c->currentPlayer].treasury; }
static uint32_t Terrain(const CityBuildingGhostContext *c,int32_t tile)
{ return c->map->terrain[tile]; }
static uint8_t LiveObject(const CityBuildingGhostContext *c,int32_t tile)
{ return c->objects[tile]&&c->objects[tile]->state==0; }
static void Project(const CityBuildingGhostContext *c,int32_t x,int32_t y,int32_t *px,int32_t *py)
{ CityViewTileToPixel(c->view->state,c->view->projection,c->view->mapBounds,x,y,px,py); }
static void DrawImage(const CityBuildingGhostContext *c,int32_t image,int32_t x,int32_t y)
{ (void)ImageDraw(c->images,image,x,y); }
static void DrawTop(const CityBuildingGhostContext *c,int32_t image,int32_t x,int32_t y)
{
    UpperSpriteDrawContext top=*c->upper;top.tintMask=*c->tint;
    (void)ImageDrawIsometricTop(&top,image,x,y);
}
static void DrawMask(const CityBuildingGhostContext *c,int32_t image,int32_t x,int32_t y,uint32_t mask)
{ (void)ImageDrawMasked(c->images,image,x,y,mask); }
static void DrawValid(const CityBuildingGhostContext *c,int32_t image,int32_t x,int32_t y)
{ *c->tint=0x1fe3;DrawImage(c,image,x,y);DrawTop(c,image,x,y);*c->tint=0; }
static int32_t RegionExists(const CityBuildingGhostContext *c,
    int32_t x,int32_t y,int32_t size,int32_t radius,uint32_t mask)
{ return MapTerrainExistsInAreaWith(c->map,x,y,size,radius,mask,c->area); }
static int32_t RegionAll(const CityBuildingGhostContext *c,
    int32_t x,int32_t y,int32_t size,int32_t radius,uint32_t mask)
{ return MapTerrainAllInAreaAre(c->map,x,y,size,radius,mask,c->area); }
static uint32_t Predicate(uint32_t bits,void *data)
{ return (*(const ConstructionTerrainRule *)data)(bits); }
static int32_t RegionPredicate(const CityBuildingGhostContext *c,
    int32_t x,int32_t y,int32_t size,int32_t radius,ConstructionTerrainRule rule)
{
    return MapRegionMatchesPredicate(c->map,x,y,size,radius,Predicate,&rule,
        c->surface->areaX,c->surface->areaY);
}
static int32_t RegionCount(const CityBuildingGhostContext *c,
    int32_t x,int32_t y,int32_t size,int32_t radius,uint32_t mask,uint32_t required)
{
    return (int32_t)MapRegionTerrainCountReached(c->map,x,y,size,radius,mask,
        SignedBits(required),c->surface->areaX,c->surface->areaY);
}
static void ChannelMatch(const CityBuildingGhostContext *c)
{
    MapImageContext match=*c->imageMatch;match.orientation=*c->orientation;
    (void)MapImageContextMatch(&match,c->surface->channelContext,16,-1,0);
}

/* Whole43B630, reused from the complete Unit00565 C. The split below keeps
 * road/canal/bridge and ordinary building algorithms, including native reloads
 * after children, deferred reverse drawing, tint stores and per-cell failures. */
static void DrawRoad(const CityBuildingGhostContext *c)
{
    int32_t tile=*c->selectedTile,image=*c->dirtRoadImage,x,y,base;uint32_t bits;uint8_t invalid=0;
    Project(c,*c->tileX,*c->tileY,&x,&y);y=PvAdd(y,*c->halfHeight);bits=Terrain(c,tile);
    if((bits&TerrainFlagFloodplain)||LiveObject(c,tile)) {
        image=*c->floodplainImage;
        if(!MapCanPlaceRoadOnCanalObject(c->routes,tile))invalid=1;
        else image=PvAdd(image,MapRoadCanalCrossingImage(tile,PvSub(c->imageIds[tile],image)));
    }
    bits&=TerrainMaskNotClear;
    if(bits&TerrainFlagCanal) {
        image=*c->canalImage;if(!MapCanPlaceRoadUnderCanal(c->map->terrain,c->imageIds,*c->canalImage,*c->orientation,tile))invalid=1;else image=PvAdd(image,(int32_t)c->operations->roadCanalImage.query(c->operations->roadCanalImage.context,tile));
    } else if(bits)invalid=1;
    else {
        image=(c->propertyFlags[tile]&FootprintPavedRoad)?*c->pavedRoadImage:*c->dirtRoadImage;
        if(!MapTerrainHasAdjacentY(c->map->terrain,*c->selectedTile,TerrainFlagRoad)&&MapTerrainHasAdjacentX(c->map->terrain,*c->selectedTile,TerrainFlagRoad))image=PvAdd(image,1);
    }
    if(Treasury(c)<=-5000)invalid=1;
    if(MapGridSizeReachesOutside(c->geometry,PvAdd(*c->viewOriginX,*c->tileX),PvAdd(*c->viewOriginY,*c->tileY),3))invalid=1;
    base=PvSub(y,*c->halfHeight);
    if(invalid)DrawMask(c,*c->ghostMaskImage,x,base,0xfffff863u);else DrawValid(c,image,x,base);
}
static void DrawWell(const CityBuildingGhostContext *c)
{
    int32_t x,y,screenY,tile,image;uint8_t invalid=0;
    Project(c,*c->tileX,*c->tileY,&x,&y);y=PvAdd(y,*c->halfHeight);
    if(!*c->dragStarted) {
        tile=PvAdd(PvAdd(*c->mapOrigin,PvMul(*c->tileY,228)),*c->tileX);*c->surface->currentTile=tile;
        if(Terrain(c,tile)&TerrainFlagRoad)invalid=MapCanPlaceCanalOnRoad(c->routes,tile)==0;
        else invalid=(Terrain(c,tile)&TerrainMaskNotClear)!=0||LiveObject(c,tile);
    } else if(!*c->previewCost)invalid=1;
    if(Treasury(c)<=-5000)invalid=1;
    if(MapGridSizeReachesOutside(c->geometry,PvAdd(*c->viewOriginX,*c->tileX),PvAdd(*c->viewOriginY,*c->tileY),3))invalid=1;
    screenY=PvSub(y,*c->halfHeight);
    if(invalid){DrawMask(c,*c->ghostMaskImage,x,screenY,0xfffff863u);return;}
    *c->tint=0x1fe3;*c->surface->currentTile=*c->selectedTile;MapAdjacentChannelFlags(c->surface);ChannelMatch(c);tile=*c->surface->currentTile;
    if(Terrain(c,tile)&TerrainFlagRoad) {
        if(!c->imageMatch->selection->recordValue)c->imageMatch->selection->orientationOffset=((uint8_t)~(uint8_t)c->map->terrain[PvSub(tile,228)]>>6)&1;
        if(c->propertyFlags[tile]&0x80)image=PvSub(c->imageIds[tile],*c->canalImage);
        else {MapLastTileIsBuildableForEditor(c->map->terrain,c->surface->heightValues,(int32_t)*c->surface->currentTile);image=PvAdd(c->imageMatch->selection->orientationOffset,48);}
    } else image=PvAdd(c->imageMatch->selection->orientationOffset,48);
    DrawImage(c,PvAdd(*c->canalImage,image),x,screenY);*c->tint=0;
}
static void QueueDraw(const CityBuildingGhostContext *c)
{
    GhostDrawQueueEntry *q=&c->drawQueue[*c->drawCount];
    q->image=c->images->state->image;q->x=c->images->state->x;q->y=c->images->state->y;
    *c->drawCount+=1u;
}
static void Step(const CityBuildingGhostContext *c,int32_t Direction,int32_t *x,int32_t *y)
{
    switch(Direction){case OrientationTop:*x=PvAdd(*x,*c->halfWidth);*y=PvSub(*y,*c->halfHeight);break;case OrientationRight:*x=PvAdd(*x,*c->halfWidth);*y=PvAdd(*y,*c->halfHeight);break;case OrientationBottom:*x=PvSub(*x,*c->halfWidth);*y=PvAdd(*y,*c->halfHeight);break;case OrientationLeft:*x=PvSub(*x,*c->halfWidth);*y=PvSub(*y,*c->halfHeight);break;}
}
static void Bridge(const CityBuildingGhostContext *c)
{
    int32_t x,y,Direction,length,index,image,peak=5;uint8_t invalid;
    Project(c,*c->tileX,*c->tileY,&x,&y);y=PvAdd(y,*c->halfHeight);c->operations->bridgeProbe.draw(c->operations->bridgeProbe.context,*c->tileX,*c->tileY,*c->tool==SmallBridge?0:1);
    Direction=PvSub(SignedBits(c->bridge->direction),*c->orientation);if(Direction<0)Direction=PvAdd(Direction,8);
    length=c->bridge->length;invalid=(*c->tool==LargeBridge&&length<5)||!c->bridge->available;
    if(Treasury(c)<=-5000||invalid) {
        int32_t remaining;y=PvSub(y,*c->halfHeight);DrawMask(c,*c->ghostMaskImage,x,y,length<1?0xfffff863u:0x1fe3u);
        if(c->bridge->length<2)return;
        remaining=PvSub(c->bridge->length,1);do{Step(c,Direction,&x,&y);remaining=PvSub(remaining,1);}while(remaining);
        DrawMask(c,*c->ghostMaskImage,x,y,0xfffff863u);return;
    }
    y=PvSub(PvSub(y,*c->bridgeHeight),*c->halfHeight);*c->tint=0x1fe3;*c->drawCount=0;
    if(*c->tool==SmallBridge) {
        image=Direction==0?3:Direction==2?0:Direction==4?5:2;
        DrawMask(c,PvAdd(*c->bridgeImage,image),x,y,0x1fe3);DrawImage(c,PvAdd(*c->bridgeImage,image),x,y);QueueDraw(c);
        for(index=1;index<c->bridge->length;index=PvAdd(index,1)) {
            Step(c,Direction,&x,&y);
            if(index==PvSub(c->bridge->length,1))image=Direction==0?5:Direction==2?2:Direction==4?3:0;
            else image=Direction==OrientationTop||Direction==4?4:1;
            DrawImage(c,PvAdd(*c->bridgeImage,image),x,y);QueueDraw(c);
        }
    } else {
        int32_t lengthNow=c->bridge->length;
        if(lengthNow==9||lengthNow==10)peak=4;else if(lengthNow==13||lengthNow==14)peak=6;else if(lengthNow==15||lengthNow==16)peak=7;else if(lengthNow!=11&&lengthNow!=12)peak=8;
        switch(Direction){case OrientationTop:DrawImage(c,PvAdd(*c->bridgeImage,11),PvSub(x,3),PvSub(y,50));break;case OrientationRight:DrawImage(c,PvAdd(*c->bridgeImage,6),PvSub(x,1),PvSub(y,12));break;case OrientationBottom:DrawImage(c,PvAdd(*c->bridgeImage,9),PvSub(x,30),PvSub(y,12));break;case OrientationLeft:DrawImage(c,PvAdd(*c->bridgeImage,8),PvSub(x,23),PvSub(y,53));break;}
        QueueDraw(c);
        for(index=1;index<c->bridge->length;index=PvAdd(index,1)) {
            int32_t drawX=x,drawY=y;uint8_t Draw=1;Step(c,Direction,&x,&y);drawX=x;drawY=y;
            if(index==1||index==PvSub(c->bridge->length,1))continue;
            if(index==PvSub(c->bridge->length,2)) {
                switch(Direction){case OrientationTop:image=9;drawX=PvAdd(x,1);drawY=PvSub(y,24);break;case OrientationRight:image=8;drawX=PvAdd(x,7);drawY=PvSub(y,39);break;case OrientationBottom:image=11;drawX=PvSub(x,34);drawY=PvSub(y,35);break;case OrientationLeft:image=6;drawX=PvSub(x,29);drawY=PvSub(y,22);break;default:Draw=0;image=0;break;}
            } else if(index==peak) {
                if(Direction==OrientationTop||Direction==OrientationBottom){image=13;drawY=PvSub(y,38);}
                else if(Direction==OrientationRight||Direction==OrientationLeft){image=12;drawX=PvAdd(x,7);drawY=PvSub(y,38);}else{Draw=0;image=0;}
            } else {
                if(Direction==OrientationTop||Direction==OrientationBottom){image=10;drawY=PvSub(y,37);}
                else if(Direction==OrientationRight||Direction==OrientationLeft){image=7;drawX=PvAdd(x,7);drawY=PvSub(y,38);}else{Draw=0;image=0;}
            }
            if(Draw)DrawImage(c,PvAdd(*c->bridgeImage,image),drawX,drawY);QueueDraw(c);
        }
    }
    if((Direction==OrientationTop||Direction==OrientationLeft)&&PvSub(*c->drawCount,1)>=0) {
        int32_t remaining=*c->drawCount;const GhostDrawQueueEntry *row=&c->drawQueue[PvSub(remaining,1)];
        do {DrawImage(c,row->image,row->x,row->y);--row;remaining=PvSub(remaining,1);}while(remaining);
    }
    *c->tint=0;
}
static void Building(const CityBuildingGhostContext *c);
static void Draw(const CityBuildingGhostContext *c)
{
    int32_t mode=*c->tool;*c->specialTool=mode==SmallRoyalTomb||mode==MediumRoyalTomb||mode==LargeRoyalTomb||mode==GrandRoyalTomb;
    if(!*c->selectedTile||(*c->scrollRequested&&!*c->placementByte)||*c->placementOk||mode<=BuildingNone)return;
    if(*c->editor==1) {
        switch(mode){case EditorToolInvasionPoint:case EditorToolFishingPoint:case EditorToolHerdPoint:case EditorToolEntryPoint:case EditorToolExitPoint:case EditorToolEarthquakePoint:case EditorToolRiverEntry:case EditorToolRiverExit:case EditorToolPredatorPoint:case EditorToolLandingPoint:case NativeHut:case NativeMeeting:case NativeCrops:case EditorToolAccessRamp:break;default:return;}
    }
    switch(mode) {
    case WaterLiftTool:case WaterLift:c->operations->previewWaterLift.draw(c->operations->previewWaterLift.context,1,1);return;
    case Road:DrawRoad(c);return;case IrrigationDitch:DrawWell(c);return;case SmallBridge:case LargeBridge:Bridge(c);return;
    case FortCharioteers:case FortArchers:case FortInfantry:c->operations->previewFort.draw(c->operations->previewFort.context);return;case Sphinx:c->operations->previewSphinx.draw(c->operations->previewSphinx.context);return;case SunTemple:c->operations->previewSunTemple.draw(c->operations->previewSunTemple.context);return;
    case AlexandriaLibrary:c->operations->previewLibrary.draw(c->operations->previewLibrary.context);return;case AbuSimbel:c->operations->previewAbuSimbel.draw(c->operations->previewAbuSimbel.context);return;
    case Caesareum:c->operations->previewCaesareum.draw(c->operations->previewCaesareum.context);return;case SmallRoyalTomb:c->operations->previewSmallTomb.draw(c->operations->previewSmallTomb.context);return;
    case MediumRoyalTomb:c->operations->previewMediumTomb.draw(c->operations->previewMediumTomb.context);return;case LargeRoyalTomb:c->operations->previewLargeTomb.draw(c->operations->previewLargeTomb.context);return;
    case GrandRoyalTomb:c->operations->previewGrandTomb.draw(c->operations->previewGrandTomb.context);return;case Lighthouse:c->operations->previewLighthouse.draw(c->operations->previewLighthouse.context);return;
    case Mausoleum:c->operations->previewMausoleum.draw(c->operations->previewMausoleum.context);return;case Shipwright:c->operations->previewWaterside.draw(c->operations->previewWaterside.context,0x20b);return;case Pyramid:c->operations->previewPyramid.draw(c->operations->previewPyramid.context);return;
    case FishingWharf:case TransportWharf:c->operations->previewWaterLift.draw(c->operations->previewWaterLift.context,1,0);return;case WarshipWharf:c->operations->previewWaterside.draw(c->operations->previewWaterside.context,0x20d);return;case Dock:c->operations->previewWaterside.draw(c->operations->previewWaterside.context,0x222);return;case DockUp:c->operations->previewWaterside.draw(c->operations->previewWaterside.context,0x20c);return;
    case EditorToolAccessRamp:c->operations->previewEditorTool.draw(c->operations->previewEditorTool.context);return;case TempleComplexOsiris:case TempleComplexRa:case TempleComplexPtah:case TempleComplexSeth:case TempleComplexBast:c->operations->previewTempleComplex.draw(c->operations->previewTempleComplex.context,mode);return;
    case TempleComplexAltar:case TempleComplexOracle:c->operations->previewTempleUpgrade.draw(c->operations->previewTempleUpgrade.context,mode);return;case Gatehouse:case GatehouseUp:c->operations->previewGatehouse.draw(c->operations->previewGatehouse.context);return;
    case SmallStatue:case MediumStatue:case LargeStatue:c->operations->previewRotating.draw(c->operations->previewRotating.context);return;case FerryLanding:c->operations->previewFerry.draw(c->operations->previewFerry.context);return;
    case Booth:case Pavilion:case Bandstand:case FestivalSquare:c->operations->previewVenue.draw(c->operations->previewVenue.context,mode);return;
    }
    Building(c);
}

static uint8_t ScenarioForbids(const CityBuildingGhostContext *c)
{
    const uint32_t player=*c->currentPlayer;
    const CityRecord *city=&c->cities[player];
    switch(*c->tool) {
    case VillagePalaceUp:case TownPalaceUp:case CityPalace:return city->palacePlaced!=0;
    case PersonalMansion:case FamilyMansion:case DynastyMansion:return city->mansionPlaced!=0;
    case Recruiter:return *c->recruiterCount!=0;
    case DistributionCenter:return c->previewCities[player].distributionCenterPlaced!=0;
    case MilitaryAcademy:return city->militaryAcademyPlaced!=0;default:return 0;
    }
}
static uint8_t IndividualTerrainMode(int32_t mode)
{
    switch(mode){case EditorToolInvasionPoint:case EditorToolFishingPoint:case EditorToolHerdPoint:case EditorToolEntryPoint:case EditorToolExitPoint:case EditorToolEarthquakePoint:case EditorToolRiverEntry:case EditorToolRiverExit:case EditorToolPredatorPoint:case EditorToolLandingPoint:return 1;default:return 0;}
}
static void Building(const CityBuildingGhostContext *c)
{
    int32_t mode,size,originX,originY,tile,image,count,orientation,x,y,baseY,n;
    uint8_t allInvalid=0,anyInvalid=0,skipScenario=0,seenRaised=0,seenGround=0,canRaise;
    const int32_t *offsetBase;const BuildingTypeProperties *definition;
    if(*c->variant>0&&c->operations->keyState(c->operations->keyboardContext,0x52)==-32767)*c->variant=2-(*c->variant!=1);
    tile=*c->selectedTile;mode=*c->tool;definition=&c->definitions[mode];
    size=definition->size;image=PvAdd(c->imageGroups[definition->imageGroup].firstImage,definition->imageOffset);if(mode==StorageYard)size=3;
    originX=*c->tileX;originY=*c->tileY;
    if(*c->orientation==OrientationRight)originX=PvAdd(PvSub(originX,size),1);
    else if(*c->orientation!=OrientationTop){if(*c->orientation==OrientationBottom)originX=PvAdd(PvSub(originX,size),1);originY=PvAdd(PvSub(originY,size),1);}
    if(!*c->editor&&(*c->tileX<3||PvAdd(PvSub(*c->tileX,1),size)>=PvSub(c->geometry->width,3)||*c->tileY<3||PvAdd(PvSub(*c->tileY,1),size)>=PvSub(c->geometry->height,3)))allInvalid=anyInvalid=1;
    if(RegionExists(c,originX,originY,size,1,TerrainFlagOutsideMap))allInvalid=anyInvalid=1;
    if(c->requirements->floodplainOrMeadow){if(!RegionExists(c,originX,originY,3,1,TerrainFlagMeadow|TerrainFlagFloodplain))allInvalid=anyInvalid=1;}
    else if(*c->terrainRuleToken){if(!RegionPredicate(c,originX,originY,2,1,c->terrainPredicate))allInvalid=anyInvalid=1;}
    else if(c->requirements->forest){if(!RegionExists(c,originX,originY,2,1,TerrainFlagTree))allInvalid=anyInvalid=1;}
    else if(c->requirements->floodplainOrWater){if(!RegionExists(c,originX,originY,2,3,TerrainFlagWater|TerrainFlagFloodplain))allInvalid=anyInvalid=1;}
    else if(c->requirements->marshland){if(!RegionExists(c,originX,originY,2,1,TerrainFlagMarshland))allInvalid=anyInvalid=1;}
    else if(c->requirements->wall){if(!RegionAll(c,originX,originY,2,0,TerrainFlagWall))allInvalid=anyInvalid=1;}
    else if(c->requirements->road){if(!RegionAll(c,originX,originY,1,0,TerrainFlagRoad))allInvalid=anyInvalid=1;}
    else if(c->requirements->floodplainCount){if(!RegionCount(c,originX,originY,size,0,TerrainFlagGroundwater,c->requirements->floodplainCount))allInvalid=anyInvalid=1;}
    else {
        mode=*c->tool;
        if(mode==EditorToolInvasionPoint||mode==EditorToolEntryPoint||mode==EditorToolExitPoint||mode==EditorToolRiverEntry||mode==EditorToolRiverExit) {
            if(!MapGridSizeReachesOutside(c->geometry,PvAdd(*c->viewOriginX,*c->tileX),PvAdd(*c->viewOriginY,*c->tileY),4))allInvalid=anyInvalid=1;
            mode=*c->tool;
            if(mode==EditorToolInvasionPoint){skipScenario=1;if(*c->invasionPoint>8&&!(Terrain(c,*c->selectedTile)&TerrainFlagWater))allInvalid=anyInvalid=1;}
            else if((mode==EditorToolRiverEntry||mode==EditorToolRiverExit)&&!MapWaterCornerAt(c->map->terrain,*c->selectedTile))allInvalid=anyInvalid=1;
        } else if(mode==EditorToolFishingPoint){skipScenario=1;if(!(Terrain(c,*c->selectedTile)&TerrainFlagWater))allInvalid=anyInvalid=1;}
        else if(mode==EditorToolHerdPoint||mode==EditorToolPredatorPoint){if(!(uint8_t)EditorTerrainKindResult(c->editorTerrain,Terrain(c,*c->selectedTile),mode==EditorToolPredatorPoint))allInvalid=anyInvalid=1;}
        else if(mode==EditorToolLandingPoint){if(!EditorTileDeepWaterEdge(c->map->terrain,*c->mapOrigin,*c->tileX,*c->tileY))allInvalid=anyInvalid=1;}
        else if(mode>=SmallStatue&&mode<=LargeStatue)image=PvAdd(image,*c->variant);
    }
    if(!skipScenario&&ScenarioForbids(c))allInvalid=anyInvalid=1;
    Project(c,*c->tileX,*c->tileY,&x,&y);baseY=PvAdd(y,*c->halfHeight);
    count=c->footprintCounts[size];orientation=*c->orientation/2;canRaise=(uint8_t)BuildingTypeAllowedOnFloodplain(*c->tool);offsetBase=c->footprintOffsets[orientation];
    for(n=0;n<count;n=PvAdd(n,1)) {
        int32_t cell=PvAdd(offsetBase[n],tile);uint32_t bits,blocked;uint8_t test=1;
        if(LiveObject(c,cell)){allInvalid=anyInvalid=1;continue;}
        bits=Terrain(c,cell);
        if(bits&TerrainFlagFloodplain){if(seenGround||!canRaise)anyInvalid=1;seenRaised=1;}
        else {if(seenRaised)anyInvalid=1;seenGround=1;}
        blocked=bits&TerrainMaskNotClear;mode=*c->tool;
        if(mode==MudTower||mode==BrickTower||mode==Tower)blocked&=~TerrainMaskAnyWall;
        if(mode==TriumphalArch||mode==Plaza)blocked&=~(uint32_t)TerrainFlagRoad;
        else if(mode==Roadblock)blocked&=8;
        else {
            if(mode==EditorToolEntryPoint||mode==EditorToolExitPoint||mode==EditorToolEarthquakePoint)blocked&=~(uint32_t)TerrainFlagRoad;
            if(mode==EditorToolInvasionPoint){if(*c->invasionPoint<=8)blocked&=~(uint32_t)TerrainFlagRoad;else test=0;}
            else {if(mode==EditorToolRiverEntry||mode==EditorToolRiverExit)blocked=0;if(mode==EditorToolFishingPoint||mode==EditorToolPredatorPoint||mode==EditorToolHerdPoint||mode==EditorToolLandingPoint)test=0;}
        }
        if(test&&blocked)anyInvalid=1;
        if(c->walkerIds[cell])anyInvalid=1;
    }
    mode=*c->tool;
    if(mode==Plaza) {
        if(!(Terrain(c,PvAdd(offsetBase[0],tile))&TerrainFlagRoad))anyInvalid=1;*c->surface->currentTile=tile;if(!MapLastTileIsBuildableForEditor(c->map->terrain,c->surface->heightValues,(int32_t)*c->surface->currentTile))anyInvalid=1;
    }
    if(*c->tool==Roadblock){uint32_t bits=Terrain(c,PvAdd(offsetBase[0],tile));if(!(bits&TerrainFlagRoad)||(bits&TerrainFlagFloodplain)||c->tileDirection[tile])anyInvalid=1;}
    if(Treasury(c)<=-5000)allInvalid=1;
    else if(!anyInvalid) {
        int32_t drawY=PvSub(baseY,*c->halfHeight);mode=*c->tool;
        if(IndividualTerrainMode(mode)){DrawMask(c,*c->ghostMaskImage,x,drawY,0x1fe3);return;}
        if(mode==ReedGatherer||mode==CattleRanch) {
            const int32_t *source=mode==ReedGatherer?c->reedGathererImage:c->cattleRanchImage;*c->tint=0x1fe3;DrawImage(c,*source,x,drawY);DrawTop(c,*source,x,drawY);*c->tint=0;return;
        }
        if((uint8_t)BuildingTypeIsFarm(mode)) {
            *c->tint=0x1fe3;
            if((uint8_t)RegionHasActiveOccupant(c->occupancy,*c->tileX,*c->tileY,3,3)){int32_t base=*c->floodplainFarmImage;image=PvAdd(base,FoodSupplyAreaQuality(c->food,*c->tileX,*c->tileY,3,3)/14);}
            else image=*c->meadowFarmImage;
            DrawImage(c,image,x,drawY);DrawTop(c,image,x,drawY);*c->tint=0;return;
        }
        mode=*c->tool;
        if(mode==SmallObelisk||mode==LargeObelisk) {
            *c->tint=0x1fe3;switch(*c->pyramidChoice){case 1:image=*c->smallObeliskImage;break;case 2:image=*c->mediumObeliskImage;break;case 3:image=*c->largeObeliskImage;break;default:image=0;break;}
            DrawImage(c,image,x,drawY);DrawTop(c,image,x,drawY);*c->tint=0;return;
        }
        if(mode==StorageYard||mode==StorageYardUp) {
            int32_t pos;*c->tint=0x1fe3;DrawImage(c,image,x,drawY);DrawTop(c,image,x,drawY);DrawImage(c,PvAdd(*c->storageYardTopImage,17),PvSub(x,4),PvSub(drawY,42));
            for(pos=1;pos<9;++pos) {
                int32_t xx=PvAdd(x,c->screenOffsets[pos].x),yy=PvAdd(baseY,PvSub(c->screenOffsets[pos].y,*c->halfHeight));
                DrawImage(c,*c->storageEmptyImage,xx,yy);DrawTop(c,*c->storageEmptyImage,xx,yy);
            }
            *c->tint=0;return;
        }
        if(mode!=Granary&&mode!=GranaryUp) {
            if(mode==HouseCrudeHut){*c->tint=0x1fe3;DrawImage(c,*c->vacantLotImage,x,drawY);DrawTop(c,*c->vacantLotImage,x,drawY);*c->tint=0;return;}
            if(mode>10&&mode<Bandstand){for(n=0;n<count;n=PvAdd(n,1))DrawMask(c,*c->ghostMaskImage,PvAdd(x,c->screenOffsets[n].x),PvAdd(baseY,PvSub(c->screenOffsets[n].y,*c->halfHeight)),0x1fe3);return;}
            if(mode==TriumphalArch)return;
        }
        DrawValid(c,image,x,drawY);return;
    }
    for(n=0;n<count;n=PvAdd(n,1)) {
        int32_t xx=PvAdd(x,c->screenOffsets[n].x),yy=PvAdd(baseY,PvSub(c->screenOffsets[n].y,*c->halfHeight)),cell=PvAdd(offsetBase[n],tile);
        uint32_t bits=Terrain(c,cell),raised=bits&TerrainFlagFloodplain,blocked,mask=0xfffff863u;
        if(*c->tool==Plaza){*c->surface->currentTile=cell;if(!MapLastTileIsBuildableForEditor(c->map->terrain,c->surface->heightValues,(int32_t)*c->surface->currentTile))bits=1;}
        blocked=bits&TerrainMaskNotClear;mode=*c->tool;if(mode==EditorToolInvasionPoint||mode==EditorToolEntryPoint||mode==EditorToolExitPoint||mode==EditorToolEarthquakePoint)blocked&=~(uint32_t)TerrainFlagRoad;
        if(c->walkerIds[cell])blocked=1;
        if(!allInvalid&&!blocked&&!LiveObject(c,cell)&&(!raised||canRaise))mask=0x1fe3;
        DrawMask(c,*c->ghostMaskImage,xx,yy,mask);
    }
}

static CityBuildingGhostResult Availability(int present,uint32_t address)
{
    const CityBuildingGhostResult r={present?BuildingGhostReady:
        BuildingGhostMissingProvider,present?0:address};return r;
}
CityBuildingGhostResult CityBuildingGhostSupport(const CityBuildingGhostContext *c)
{
    const int32_t mode=*c->tool;
    const CityBuildingGhostOperations *o=c->operations;
    if(!*c->selectedTile||(*c->scrollRequested&&!*c->placementByte)||*c->placementOk||mode<=BuildingNone)
        return Availability(1,0);
    if(*c->editor==1) {
        switch(mode) {
        case EditorToolInvasionPoint:case EditorToolFishingPoint:case EditorToolHerdPoint:case EditorToolEntryPoint:case EditorToolExitPoint:case EditorToolEarthquakePoint:case EditorToolRiverEntry:
        case EditorToolRiverExit:case EditorToolPredatorPoint:case EditorToolLandingPoint:case NativeHut:case NativeMeeting:case NativeCrops:case EditorToolAccessRamp:break;
        default:return Availability(1,0);
        }
    }
    switch(mode) {
    case WaterLiftTool:case WaterLift:case FishingWharf:case TransportWharf:return Availability(o&&o->previewWaterLift.draw,FunctionWaterLiftGhostDraw);
    case Road:return Availability(o&&o->roadCanalImage.query,FunctionMapCanalWithRoadImage);
    case IrrigationDitch:return Availability(1,0);
    case SmallBridge:case LargeBridge:return Availability(o&&o->bridgeProbe.draw,FunctionMapFindShortWaterSpan);
    case FortCharioteers:case FortArchers:case FortInfantry:return Availability(o&&o->previewFort.draw,FunctionPairedBuildingGhostDraw);
    case Sphinx:return Availability(o&&o->previewSphinx.draw,FunctionTripleBuildingGhostDraw);
    case SunTemple:return Availability(o&&o->previewSunTemple.draw,FunctionGhostDrawSunTemple);
    case AlexandriaLibrary:return Availability(o&&o->previewLibrary.draw,FunctionLibraryUpdatePartViews);
    case AbuSimbel:return Availability(o&&o->previewAbuSimbel.draw,FunctionAbuSimbelUpdatePartViews);
    case Caesareum:return Availability(o&&o->previewCaesareum.draw,FunctionCaesareumUpdatePartViews);
    case SmallRoyalTomb:return Availability(o&&o->previewSmallTomb.draw,FunctionPreviewDrawTilesA7);
    case MediumRoyalTomb:return Availability(o&&o->previewMediumTomb.draw,FunctionPreviewDrawTiles9e);
    case LargeRoyalTomb:return Availability(o&&o->previewLargeTomb.draw,FunctionPreviewDrawTiles1b5);
    case GrandRoyalTomb:return Availability(o&&o->previewGrandTomb.draw,FunctionPreviewDrawTiles201);
    case Lighthouse:return Availability(o&&o->previewLighthouse.draw,FunctionProjectionUpdateSecond);
    case Mausoleum:return Availability(o&&o->previewMausoleum.draw,FunctionMausoleumPreviewDrawLive);
    case Shipwright:case WarshipWharf:case Dock:case DockUp:return Availability(o&&o->previewWaterside.draw,FunctionWaterBuildingGhost3Draw);
    case Pyramid:return Availability(o&&o->previewPyramid.draw,FunctionPyramidDrawPreviewLive);
    case EditorToolAccessRamp:return Availability(o&&o->previewEditorTool.draw,FunctionEditorToolGhostDraw);
    case TempleComplexOsiris:case TempleComplexRa:case TempleComplexPtah:case TempleComplexSeth:case TempleComplexBast:return Availability(o&&o->previewTempleComplex.draw,FunctionTempleComplexPreviewLive);
    case TempleComplexAltar:case TempleComplexOracle:return Availability(o&&o->previewTempleUpgrade.draw,FunctionTempleUpgradeDrawPreviewLive);
    case Gatehouse:case GatehouseUp:return Availability(o&&o->previewGatehouse.draw,FunctionGhostDrawGatehouse);
    case SmallStatue:case MediumStatue:case LargeStatue:return Availability(o&&o->previewRotating.draw,FunctionRotatingBuildingGhostDraw);
    case FerryLanding:return Availability(o&&o->previewFerry.draw,FunctionFerryGhostDraw);
    case Booth:case Pavilion:case Bandstand:case FestivalSquare:return Availability(o&&o->previewVenue.draw,FunctionVenueGhostDraw);
    default:break;
    }
    if(*c->variant>0&&(!o||!o->keyState))return Availability(0,0x0056f1e4);
    if(!c->requirements->floodplainOrMeadow&&*c->terrainRuleToken) {
        const uint32_t token=*c->terrainRuleToken;
        if(token!=FunctionConstructionTerrainRuleOre&&token!=FunctionConstructionTerrainRulePlainRock&&token!=FunctionConstructionTerrainRuleRock) {
            const CityBuildingGhostResult r={BuildingGhostUnknownTerrainRule,token};return r;
        }
        return Availability(c->terrainPredicate!=NULL,token);
    }
    return Availability(1,0);
}
CityBuildingGhostResult CityBuildingGhost(const CityBuildingGhostContext *c)
{
    const CityBuildingGhostResult result=CityBuildingGhostSupport(c);
    if(result.status==BuildingGhostReady)Draw(c);
    return result;
}
